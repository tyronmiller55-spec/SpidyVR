// UNIFIED FEET LOCK (unified_feet_lock.hpp, 0.8.8-na-beta4.5, revision 35, ported from 0.8.7-na-beta3aa): the three modes' decisions, the rig's
// lock against adoptEyes (what beta4b leaves, what the lock removes), the ease's start and speed cap, the air bleed,
// the settings, and that OFF is beta4b (adoptEyes alone, no lock, no bleed).
#include "spidy/game_tracking.hpp"
#include "spidy/hybrid_handoff.hpp"
#include "spidy/hybrid_owner.hpp"
#include "spidy/unified_feet_lock.hpp"
#include "spidy/vr_settings.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace spidy;
using namespace spidy::unified_feet_lock;
namespace {
int passed = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        std::exit(1);
    }
    ++passed;
}
bool near(float a, float b, float e = 1e-3f) { return std::abs(a - b) <= e; }
} // namespace

int main() {
    // Decisions: 0 never, 1 always, 2 only with a surface under him; pure air bleeds only in mode 2.
    for (const bool surface : {false, true}) {
        check(!lockAtSwitch(off, surface) && !bleedAtSwitch(off, surface), "OFF locks and bleeds nothing");
        check(lockAtSwitch(everySwitch, surface) && !bleedAtSwitch(everySwitch, surface), "EVERY SWITCH locks, no bleed");
    }
    check(lockAtSwitch(surfacesOnly, true) && !bleedAtSwitch(surfacesOnly, true), "SURFACES: a surface locks");
    check(!lockAtSwitch(surfacesOnly, false) && bleedAtSwitch(surfacesOnly, false), "SURFACES: the air bleeds");
    check(clampMode(-4) == 0 && clampMode(9) == 2 && clampMode(1) == 1, "the mode clamps to 0-2");
    check(lockAtSwitch(77, true) && !lockAtSwitch(77, false) && !lockAtSwitch(-5, true), "a stray mode clamps before it decides");

    // The ease: its own length, else the air ease, else the punch default, else 250; the 2 m/s cap.
    check(easeMs(200, 100, 250) == 200 && easeMs(0, 100, 250) == 100 && easeMs(0, 0, 300) == 300 &&
              easeMs(0, 0, 0) == fallbackEaseMs && fallbackEaseMs == vr_settings::Values{}.punchViewEaseMs,
          "the ease's length");
    check(glideCmS(350) == 200 && glideCmS(120) == 120 && glideCmS(0) == 200 && glideCmS(-1) == 200,
          "the glide never exceeds 2 m/s");

    // The rig. beta3z's adoptEyes leaves the rig floor off the feet (the owner's floating); the lock removes it.
    const Pose head{{.2f, 1.68f, -.1f}, {}};
    const Vec3 feet{10, 5, -3};
    const Vec3 shown{10.3f, 5.f + 1.4f, -3.2f}; // the animation's eyes 0.28 m under the headset's over the feet
    {
        GameTrackingRig rig;
        rig.adoptEyes(shown, 0, head);
        const Vec3 off = rig.offsetFromLock(feet, head);
        check(finite(off) && near(off.x, .3f) && near(off.z, -.2f) && near(off.y, -.28f),
              "adoptEyes leaves the rig 0.36 m across and 0.28 m under the feet's lock");
        // OFF == beta4b: nothing re-locks; the tracked eyes sit exactly on the shown eyes (adoptEyesOrigin).
        const Vec3 want = hybrid_handoff::adoptEyesOrigin(shown, 0, 0, head.position, {}, {}, {});
        const Vec3 lock = hybrid_handoff::lockedOrigin(feet, 0, head.position);
        check(length((want - lock) - off) < 1e-4f, "mode 0: the origin is adoptEyesOrigin, nothing re-locks");
    }
    {
        GameTrackingRig rig;
        rig.lockToFeet(feet, shown, 0, head);
        const Vec3 off = rig.offsetFromLock(feet, head);
        check(finite(off) && length(off) < 1e-4f, "the lock leaves no offset (floor on the feet, head floor point over them)");
        check(near(rig.residualAcross(head, feet), 0), "and no across residual");
        // The view stays 1:1 on the swap frame: the ease starts at shown minus the locked eyes.
        check(rig.beginViewEase(shown, head, .25f, .275f, 0, true, 0), "the ease begins");
        const Vec3 locked = feet + Vec3{0, head.position.y, 0};
        const Vec3 start = shown - locked;
        check(near(rig.viewEase().startOffset(), std::hypot(start.x, start.z), 1e-3f) &&
                  near(rig.viewEase().startHeight(), start.y, 1e-3f),
              "ease start = shown eyes minus the locked eyes (level and height)");
        check(rig.viewEase().heightSeconds() > 0, "the height fades on its own");
        // Speed cap: the glide is long enough that the camera never crosses the offset faster than 2 m/s
        // (smootherstep peak), unless it hits the player's longest glide.
        const float peak = hybrid_handoff::peakSmootherstep;
        const int ms = hybrid_handoff::glideMs(rig.viewEase().startOffset(), 250, glideCmS(350), 700, peak);
        check(peak * rig.viewEase().startOffset() / (static_cast<float>(ms) * .001f) <= glideCapMs + 1e-3f,
              "the level ease peaks at no more than 2 m/s");
        // An offset the ease refuses (over 3 m, a teleport) is not eased: no half-measure.
        GameTrackingRig far;
        far.lockToFeet(feet, shown + Vec3{9, 0, 0}, 0, head);
        check(!far.beginViewEase(shown + Vec3{9, 0, 0}, head, .25f), "a 9 m offset is no ease");
    }
    // The shift moves the origin and the last head together; a bad shift is refused.
    {
        GameTrackingRig rig;
        rig.adoptEyes(shown, 0, head);
        const Vec3 before = rig.offsetFromLock(feet, head);
        rig.shiftOrigin({0, .1f, 0});
        const Vec3 after = rig.offsetFromLock(feet, head);
        check(near(after.y - before.y, .1f) && near(after.x, before.x), "shiftOrigin moves the origin");
        rig.shiftOrigin({NAN, 0, 0});
        check(near(rig.offsetFromLock(feet, head).y, after.y), "a NaN shift is refused");
        check(!finite(rig.offsetFromLock({NAN, 0, 0}, head)), "no feet: no offset");
    }

    // The air bleed: toward zero at the rate, never past it, exactly at zero, 0.3 m/s floor, 2 m/s cap, faster near landing.
    {
        check(near(bleedRate(.5f, NAN), .3f) && near(bleedRate(.5f, 3.f), .3f), "no prediction / far: 0.3 m/s");
        check(near(bleedRate(.5f, .5f), 1.f) && near(bleedRate(.5f, .1f), glideCapMs) && near(bleedRate(5.f, .2f), glideCapMs),
              "a near landing speeds it, capped at 2 m/s");
        check(bleedRate(NAN, .5f) == bleedBaseMs && bleedRate(.5f, -1.f) == bleedBaseMs, "bad inputs: the floor");
        Vec3 pending{.3f, -.28f, -.2f};
        const float total = length(pending);
        float seconds = 0, lastLen = total;
        for (int i = 0; i < 2000 && length(pending) > 1e-6f; ++i) {
            const Vec3 step = bleedStep(pending, bleedRate(length(pending), NAN), 1.f / 90.f);
            check(length(step) <= bleedBaseMs / 90.f + 1e-6f, "a step is at most rate * dt");
            // the step points straight back toward zero: no overshoot, no sideways drift
            check(dot(step, pending) <= 0 && length(pending + step) <= lastLen + 1e-6f, "monotonic toward the lock");
            pending += step;
            lastLen = length(pending);
            seconds += 1.f / 90.f;
        }
        check(length(pending) < 1e-5f, "the bleed arrives exactly");
        check(near(seconds, total / bleedBaseMs, .05f), "at the floor rate it takes offset / 0.3 s");
        // A long frame is capped at 0.1 s; bad input is no step.
        check(length(bleedStep({1, 0, 0}, .3f, 5.f)) <= .03f + 1e-6f, "one long frame moves at most rate * 0.1 s");
        check(length(bleedStep({NAN, 0, 0}, .3f, .01f)) == 0 && length(bleedStep({1, 0, 0}, 0.f, .01f)) == 0 &&
                  length(bleedStep({1, 0, 0}, .3f, 0.f)) == 0 && length(bleedStep({}, .3f, .01f)) == 0,
              "bad input or nothing pending: no step");
        // Through the rig: bleeding the adoptEyes offset ends exactly on the lock.
        GameTrackingRig rig;
        rig.adoptEyes(shown, 0, head);
        for (int i = 0; i < 2000; ++i) {
            const Vec3 off = rig.offsetFromLock(feet, head);
            if (length(off) < 1e-5f)
                break;
            rig.shiftOrigin(bleedStep(off, 2.f, 1.f / 90.f));
        }
        check(length(rig.offsetFromLock(feet, head)) < 1e-4f, "the rig bleeds onto the lock");
    }

    // Surfaces under him, by the swing's report: the ground or a perch, or any wall surface.
    {
        head_probe::StateInputs s;
        check(!(s.grounded || s.wall != 0), "air: no surface");
        s.grounded = true;
        check(s.grounded || s.wall != 0, "the ground or a perch: a surface");
        s.grounded = false;
        s.wall = hybrid_owner::surfaceWall;
        check(s.grounded || s.wall != 0, "Spidy's wall: a surface");
        s.wall = hybrid_owner::surfaceGame;
        check(s.grounded || s.wall != 0, "the game's crawl: a surface");
    }

    // The setting: default 1, clamped 0-2, a personal tab-only key.
    {
        using vr_settings::Values;
        check(Values{}.unifiedFeetLock == 1, "default: every switch");
        check(vr_settings::withTabOnly({}, "unified_feet_lock=2\n").unifiedFeetLock == 2, "2 is read");
        check(vr_settings::withTabOnly({}, "unified_feet_lock=0\n").unifiedFeetLock == 0, "0 is read");
    }
    std::printf("unified feet lock tests passed: %d checks\n", passed);
    return 0;
}
