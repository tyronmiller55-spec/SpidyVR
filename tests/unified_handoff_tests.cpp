// UNIFIED HANDOFF (unified_handoff.hpp, beta3t): pre-pose math, residual, the
// prepare / swap / momentum / release machine, the pass bar, continuity hold,
// and the session-log line. Off (bypassClassic(false)) leaves the classic stack.
#include "spidy/unified_handoff.hpp"
#include "spidy/vr_settings.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace spidy;
using namespace spidy::unified_handoff;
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
    check(!bypassClassic(false), "off leaves the classic view-hiding stack");
    check(bypassClassic(true), "on bypasses the classic stack");
    check(vr_settings::Values{}.unifiedHandoff, "UNIFIED HANDOFF defaults on");
    check(vr_settings::movementDefaultsRevision == 35, "this tree is at revision 35");

    // Already matched: residual is zero, ready to swap, pass bar holds.
    const Residual z = residual({0, 1, 0}, 0, {0, 0, 5}, {0, 1, 0}, 0, {0, 0, 5});
    check(near(z.posM, 0) && near(z.yawDeg, 0) && near(z.speedMs, 0), "matched residual is zero");
    check(readyToSwap(z) && passSwap(z) && passShown(z) && !z.teleport, "matched swap passes");

    // A 1.18 m / 20 deg / 2 m/s miss (the session's median head gap) is not ready.
    const Residual gap = residual({1.18f, 0, 0}, 0, {}, {}, 20.f * pi / 180.f, {});
    check(gap.posM > 1.f && gap.yawDeg > 15.f, "the session's median gap is measured");
    check(!readyToSwap(gap) && !passSwap(gap), "a metre-class gap delays the swap");

    // Heading wrap: 179 deg vs -179 deg is a 2 degree error, not 358.
    const float almost = 179.f * pi / 180.f;
    const float theOther = -179.f * pi / 180.f;
    check(headingErrorDeg(almost, theOther) < 3.f, "heading wraps across the cut");

    // A 4 m cut is a teleport: swap is allowed, and the pass bar excludes it.
    const Residual cut = residual({4, 0, 0}, 0, {}, {}, 0, {});
    check(cut.teleport && readyToSwap(cut) && passSwap(cut), "a real teleport is logged and excluded");

    // beta3t logs: a 178 deg land heading with a 3 cm body was wrongly a teleport/pass.
    const Residual spin = residual({0.03f, 0, 0}, 0, {}, {}, 178.f * pi / 180.f, {}, 0.15f, 48.f);
    check(!spin.teleport && !passPose(spin) && !passShown(spin),
          "a 178 deg heading with a 3 cm body is a miss, not a teleport");
    const Residual shownCut = residual({0, 0, 0}, 0, {}, {}, 0, {}, 4.f, 10.f);
    check(shownCut.teleport && readyToSwap(shownCut), "a 4 m shown jump is a teleport");

    // Pre-pose: with feet, the origin is lockedOrigin (the validated position lock).
    const Vec3 eyes{0, 1.6f, 0}, head{0, 0.1f, 0}, feet{0, 0, 0}, look{0, 0, -1};
    const auto locked = preposeVr(eyes, 0, head, feet, true, look);
    const auto expect = hybrid_handoff::lockedOrigin(feet, locked.yaw, head);
    check(locked.locked && near(length(locked.origin - expect), 0), "VR pre-pose uses lockedOrigin");
    const auto adopted = preposeVr(eyes, 0, head, {}, false, look);
    check(!adopted.locked, "without feet, adoptEyesOrigin is used");

    // Continuity hold: leftover 0.5 m is cancelled this frame, no leftover offset.
    const Vec3 shown{10, 2, 3}, leftover{0.5f, 0, 0};
    const Vec3 held = continuityShown(shown, leftover);
    check(near(length(held - (shown - leftover)), 0), "continuity holds the shown eyes on path");

    // Machine: already-matched begin goes prepare -> swap (N) -> momentum (N+1) -> release, then idle.
    Machine m;
    m.begin(Dir::animToVr, "point-jump", z);
    check(m.active() && m.phase() == Phase::prepare, "begin starts in prepare");
    Residual shownOk = z;
    shownOk.shownM = 0.01f;
    shownOk.shownDeg = 0.4f;
    const Tick n = m.tick(shownOk);
    check(n.phase == Phase::swap && n.frame == 0 && n.log && !n.injectMomentum && !n.released,
          "first ready tick is the swap frame");
    check(std::strstr(n.line, "handoff residual: anim->vr point-jump swap frame +0") != nullptr, "swap log line");
    check(std::strstr(n.line, "pass") != nullptr, "a matched swap is a pass");
    const Tick n1 = m.tick(shownOk);
    check(n1.phase == Phase::momentum && n1.frame == 1 && n1.injectMomentum && !n1.released,
          "the next frame injects momentum");
    check(std::strstr(n1.line, "momentum frame +1") != nullptr, "momentum log line");
    int last = 1;
    Tick t{};
    for (int i = 0; i < 8 && m.active(); ++i) {
        t = m.tick(shownOk);
        last = t.frame;
    }
    check(t.released && last == releaseFrames && !m.active(), "release by frame N+5, then idle");

    // A gap delays the swap until the body is on the headset; no momentum yet.
    Machine d;
    d.begin(Dir::vrToAnim, "land", gap);
    const Tick wait = d.tick(gap);
    check(wait.phase == Phase::prepare && wait.delayed && !wait.injectMomentum && !wait.released,
          "a gap delays the swap");
    check(std::strstr(wait.line, "delayed") != nullptr && std::strstr(wait.line, "miss") != nullptr,
          "the delay is logged as a miss");
    const Tick go = d.tick(shownOk);
    check(go.phase == Phase::swap && go.frame == 0 && go.delayed, "the swap runs once the body is ready");

    // The log never looks like a view-yaw write (it reports heading error only).
    check(std::strstr(go.line, "heading") != nullptr, "the line names heading error");

    // A carried swing versus an unknown headset velocity is not a delay (beta3s
    // left the machine in prepare for the whole stint, and the body drifted off).
    const Residual air = residual({0, 1, 0}, 0, {0, 0, 15}, {0, 1, 0}, 0, {});
    check(near(air.speedMs, 15.f, .01f) && !air.speedKnown && readyToSwap(air) && passSwap(air),
          "an unmeasured headset velocity does not delay a placed body");
    const Residual airKnown = residual({0, 1, 0}, 0, {0, 0, 15}, {0, 1, 0}, 0, {}, 0, 0, true);
    check(airKnown.speedKnown && readyToSwap(airKnown) && !passSwap(airKnown),
          "when both speeds are known, a 15 m/s error is a miss but not a delay");

    // The owner already flipped: swap this frame even if the body is still a
    // metre off (the drawn body is kept with the headset; do not stay in prepare).
    Machine now;
    now.begin(Dir::vrToAnim, "land", gap, true);
    const Tick forced = now.tick(gap);
    check(forced.phase == Phase::swap && forced.frame == 0 && !forced.delayed && std::strstr(forced.line, "miss"),
          "an already-flipped owner swaps at once and the residual still says miss");

    // T→G hold: a heading match with a body still off the headset must not
    // release (beta3x heavy landings grew to 1.7 m / 50 deg after a heading
    // pass; the next G→T then teleported). Timeout still ends the hold.
    const Residual drifted = residual({0.4f, 1, 0}, 0, {0, 0, 5}, {0, 1, 0}, 0, {0, 0, 5});
    check(drifted.posM > passPosM && passHeading(drifted) && !passPose(drifted),
          "a drifted body with a matching heading fails passPose but passes heading");
    check(!vrToAnimHoldDone(drifted, 0.08f),
          "T→G hold stays while the body is still off the headset");
    check(vrToAnimHoldDone(drifted, holdMaxSeconds),
          "T→G hold ends at 200 ms if the body never catches up");
    check(vrToAnimHoldDone(z, 0.08f), "T→G hold ends early when heading and place both match");
    const Residual yawed = residual({0, 1, 0}, 0, {}, {0, 1, 0}, 20.f * pi / 180.f, {});
    check(!passHeading(yawed) && !vrToAnimHoldDone(yawed, 0.08f),
          "a 20 deg heading miss keeps the T→G hold at 80 ms");
    check(vrToAnimHoldDone(yawed, holdMaxSeconds), "the T→G hold ends at 200 ms even if heading is still off");

    // Unified "no view glide" uses noBlendNs: duration 0 still means the
    // classic 180 ms one-blend, which was the mid-landing 0.35 m/frame pull.
    check(hybrid_handoff::noBlendNs < 0, "noBlendNs is negative");
    check(hybrid_handoff::blendDoneFor(0, hybrid_handoff::noBlendNs) &&
              hybrid_handoff::blendAlphaFor(0, hybrid_handoff::noBlendNs) == 1.f,
          "a negative duration is already at the destination");
    check(!hybrid_handoff::blendDoneFor(0, 0) && hybrid_handoff::blendAlphaFor(0, 0) == 0.f,
          "duration 0 still means the default 180 ms blend");
    check(!hybrid_handoff::blendDoneFor(90'000'000, 0) &&
              hybrid_handoff::blendDoneFor(hybrid_handoff::handoffNs, 0),
          "duration 0 finishes at 180 ms, not on the first frame");

    // Right-stick turn (t80u / t81u): UNIFIED HANDOFF must not disable head
    // follow in SpidyVR gameplay. The 4.2 m point-jump fix stays a stint-only
    // rule (and the tracked-eye hold).
    const bool follow = true, enabled = true, flat = false, noHold = false;
    check(headFollowEyesOn(follow, enabled, flat, noHold, true, false),
          "unified on, SpidyVR gameplay: head follow stays on (view yaw lock can latch)");
    check(!headFollowEyesOn(follow, enabled, flat, noHold, true, true),
          "unified on, Native Animation stint: eyes stay on the headset");
    check(headFollowEyesOn(follow, enabled, flat, noHold, false, true),
          "unified off, animation stint: head follow is unchanged (Beta 4)");
    check(headFollowEyesOn(follow, enabled, flat, noHold, false, false),
          "unified off, SpidyVR gameplay: head follow stays on");
    check(!headFollowEyesOn(follow, enabled, flat, true, true, false),
          "the tracked-eye hold still keeps eyes on the headset");
    check(!headFollowEyesOn(follow, enabled, true, noHold, true, false),
          "a flat game screen still turns head follow off");
    check(!headFollowEyesOn(false, enabled, flat, noHold, true, false),
          "no animation head follow this frame: stay off");
    check(!headFollowEyesOn(follow, false, flat, noHold, true, false),
          "head follow setting off: stay off");
    check(preferTrackedEyes(true, false, true),
          "unified on, no shown view: keep the tracked (headset) eyes");
    check(!preferTrackedEyes(true, true, true),
          "a shown view is not replaced by this rule");
    check(!preferTrackedEyes(false, false, true),
          "unified off: do not force tracked eyes (Beta 4 / classic)");
    check(!preferTrackedEyes(true, false, false),
          "no live motion: do not force tracked eyes");
    // A metres-off animation head must not become the shown view when there
    // is no shown view of our own (beta3x point jump: 4.17 m, then 4.24 m).
    {
        const Vec3 animHead{4.17f, 1.6f, 0.f};
        const Vec3 tracked{0.f, 1.6f, 0.f};
        Vec3 worldEyes = animHead;
        bool eyesOk = true;
        if (preferTrackedEyes(true, false, true)) {
            worldEyes = tracked;
            eyesOk = true;
        }
        check(eyesOk && length(worldEyes - tracked) < 1e-6f && length(worldEyes - animHead) > 4.f,
              "a 4.17 m animation head is not adopted when the shown view is missing");
    }

    std::printf("%d checks\n", passed);
    return 0;
}
