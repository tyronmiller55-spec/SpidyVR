// UNIFIED HANDOFF (unified_handoff.hpp, beta3t): pre-pose math, residual, the
// prepare / swap / momentum / release machine, the pass bar, continuity hold,
// and the session-log line. Off (bypassClassic(false)) leaves the classic stack.
#include "spidy/unified_handoff.hpp"
#include "spidy/camera_mode.hpp"
#include "spidy/math.hpp"
#include "spidy/view_yaw_lock.hpp"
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

// RIGHT-STICK TURN ON TRACKED EYES (0.8.8-na-beta4.5.2): game_xr.cpp's frame order, reduced to what
// turns the view - the rig's stick yield, the lock's step waiting for the rig, the rig's own stick turn
// (GameTrackingRig::update), the turn section (snap realign + view yaw lock + trackedStickTurn) and the
// eye section (headFollowGates, the HYBRID latch, the shown eyes). UNIFIED HANDOFF on, HEADSET FIRST.
struct Sim {
    Rig rig{};
    view_yaw_lock::Lock lock{};
    camera_mode::SnapRealign realign{};
    bool turnHeld = false, trackedLockWas = false, lockTurnPathWas = false, yieldedToLockWas = false;
    float stickWas = 0, pending = 0, lastView = 0;
    int smoothDeg = 180, snapDeg = 30;
    float dt = 1.f / 90.f;
    Vec3 trackedHead{.3f, 1.6f, -.2f};
    Vec3 shownEye{};
    bool eyesOnHead = false;
    uint32_t snaps = 0, holds = 0;
    float view() const {
        return view_yaw_lock::yawOf(rig.orientation().rotate({0, 0, -1}));
    }
    Vec3 head() const {
        return rig.toWorld({trackedHead, {}}).position;
    }
    void frame(bool animOwns, float x, Vec3 animHead, bool unified = true) {
        // 1. the rig's stick (game_xr.cpp, before rig.update)
        const bool yields = rigYieldsStick(animOwns, trackedLockWas, lockTurnPathWas, pending);
        if (rigHoldsHeldStick(yieldedToLockWas, yields, stickWas, x)) {
            ++holds;
            if (smoothDeg <= 0)
                turnHeld = true; // holdSnapTurn
        }
        yieldedToLockWas = yields && (trackedLockWas || pending != 0.f);
        stickWas = x;
        // 2. the lock's last step, about the tracked head
        if (pending != 0.f)
            rig.turn(pending, trackedHead);
        pending = 0;
        // 3. GameTrackingRig::update's own stick turn
        const float rate = static_cast<float>(smoothDeg) * view_yaw_lock::degrees;
        const float snap = static_cast<float>(snapDeg) * view_yaw_lock::degrees;
        if (yields) {
            turnHeld = false;
        } else if (smoothDeg > 0) {
            const float tilt = std::clamp((std::abs(x) - .2f) / .7f, 0.f, 1.f);
            if (tilt > 0 && !turnHeld)
                rig.turn(std::copysign(rate * tilt * dt, -x), trackedHead);
        } else if (std::abs(x) > .7f && !turnHeld && snapDeg > 0) {
            rig.turn(x > 0 ? -snap : snap, trackedHead);
            turnHeld = true;
            ++snaps;
        }
        if (std::abs(x) < .3f)
            turnHeld = false;
        // 4. the turn section (last frame's gates: lockTurnPathWas is fullLockGate there)
        const bool gate = lockTurnPathWas && lock.set;
        const auto tap = realign.update(dt, gate ? x : 0.f, smoothDeg > 0, snapDeg);
        if (tap.began)
            realign.began();
        bool realignNow = false;
        float realignTo = NAN;
        if (tap.fire && gate) {
            realignNow = true;
            realignTo = view_yaw_lock::wrap(realign.from(lastView, smoothDeg > 0) + tap.turn);
            ++snaps;
        }
        const float turnX = smoothDeg <= 0 ? 0.f : x;
        float delta = 0;
        if (gate) {
            delta = lock.turn(dt, turnX, smoothDeg, snapDeg);
            realign.turned(delta);
        } else {
            lock.turn(dt, 0.f, smoothDeg, snapDeg);
        }
        pending = trackedStickTurn(trackedLockWas, delta, 0.f, realignNow, realignTo, lastView);
        if (realignNow)
            lock.yaw = realignTo;
        // 5. the eye section
        const HeadFollowGates g = headFollowGates(animOwns, true, false, false, unified, animOwns);
        eyesOnHead = g.eyesOnHead;
        if (g.lock) {
            if (!lock.set) {
                lock.yaw = trackedLatchHeading(view(), 0.f, lock.yaw);
                if (g.trackedLock() && std::abs(x) > view_yaw_lock::flickOff) {
                    lock.flick = true;
                    realign.heldThrough(x);
                }
                lock.set = true;
            }
            trackedLockWas = g.trackedLock();
            lockTurnPathWas = g.trackedLock();
        } else {
            lock.reset();
            trackedLockWas = lockTurnPathWas = false;
        }
        shownEye = g.eyesOnHead ? animHead : head();
        lastView = view();
    }
};
float stepDeg(float a, float b) {
    return std::abs(view_yaw_lock::wrap(b - a)) / view_yaw_lock::degrees;
}

void trackedTurnTests() {
    // The gates: a ground hybrid frame (the animation owns, UNIFIED on) keeps the tracked eyes and runs the lock.
    {
        const HeadFollowGates g = headFollowGates(true, true, false, false, true, true);
        check(!g.eyesOnHead && g.lock && g.trackedLock(), "a hybrid anim frame: tracked eyes, the head lock runs");
        const HeadFollowGates hold = headFollowGates(true, true, false, true, true, true);
        check(!hold.eyesOnHead && hold.lock, "the tracked-eye hold keeps the lock running under UNIFIED");
        const HeadFollowGates b4 = headFollowGates(true, true, false, false, false, true);
        check(b4.eyesOnHead && b4.lock && !b4.trackedLock(), "UNIFIED off: Beta 4 (eyes on the head, lock on)");
        const HeadFollowGates b4hold = headFollowGates(true, true, false, true, false, true);
        check(!b4hold.eyesOnHead && !b4hold.lock, "UNIFIED off, hold: Beta 4 (neither)");
        check(!headFollowGates(false, true, false, false, true, false).lock, "VR owns: no lock");
        check(!headFollowGates(true, false, false, false, true, true).lock, "head follow off: no lock");
        check(!headFollowGates(true, true, true, false, true, true).lock, "flat screen: no lock");
    }
    // Who turns the rig.
    check(rigYieldsStick(false, true, true, 0) && !rigYieldsStick(true, true, false, 0),
          "on tracked eyes the rig yields exactly where a lock turn path ran");
    check(rigYieldsStick(true, false, false, 0) && !rigYieldsStick(false, false, false, 0),
          "elsewhere HYBRID's rule");
    check(rigYieldsStick(false, false, false, .02f), "the lock's last step waiting: the rig's own waits a frame");
    check(rigHoldsHeldStick(true, false, .9f, .9f) && !rigHoldsHeldStick(true, false, .1f, .9f) &&
              !rigHoldsHeldStick(false, false, .9f, .9f) && !rigHoldsHeldStick(true, true, .9f, .9f),
          "a stick still pushed when the rig takes it back from the lock is held");
    // The turn handed to the rig.
    check(trackedStickTurn(false, .1f, .1f, false, 0, 0) == 0.f, "no lock on tracked eyes last frame: no turn");
    check(near(trackedStickTurn(true, -.03f, 0, false, 0, 0), -.03f), "the lock's step");
    check(near(trackedStickTurn(true, 0, .02f, false, 0, 0), .02f), "LEVEL's own turn");
    check(near(trackedStickTurn(true, -.03f, 0, true, 1.f, .5f), .5f), "a realign sets the view outright");
    check(near(trackedStickTurn(true, 0, 0, true, -3.f, 3.f), wrapYaw(-6.f)), "a realign takes the short way");
    check(near(trackedStickTurn(true, NAN, 0, false, 0, 0), 0.f), "NaN step: none");
    check(near(trackedLatchHeading(.4f, .1f, 9.f), .3f) && trackedLatchHeading(NAN, 0, 9.f) == 9.f,
          "the latch puts the lock's view on the shown view");
    // A ground hybrid frame turns: smooth 180 deg/s, 1 s of full right stick, the animation owning.
    {
        Sim s;
        for (int i = 0; i < 10; ++i)
            s.frame(true, 0, {0, 1.6f, 0});
        const Vec3 head0 = s.head();
        const float v0 = s.view();
        float maxStep = 0;
        float was = v0;
        float turned = 0; // signed, summed per frame (a wrap at 180 would hide the sign)
        for (int i = 0; i < 93; ++i) {
            s.frame(true, i < 90 ? 1.f : 0.f, {0, 1.6f, 0});
            maxStep = std::max(maxStep, stepDeg(was, s.view()));
            turned += view_yaw_lock::wrap(s.view() - was) / view_yaw_lock::degrees;
            was = s.view();
        }
        (void)v0;
        check(std::abs(turned + 180.f) < 2.5f, "ground hybrid: the right stick turns the view 180 deg in 1 s (right)");
        check(maxStep <= 2.f + 1e-3f, "ground hybrid: no step over one frame's turn");
        check(length(s.head() - head0) < 1e-4f, "ground hybrid: the head stays where it is");
        check(!s.eyesOnHead, "ground hybrid: the eyes are the headset's");
    }
    // A midair animation stint with the stick held turns (the stint is the gate's input, ground or air).
    {
        Sim s;
        s.frame(false, 0, {});
        const float v0 = s.view();
        for (int i = 0; i < 45; ++i)
            s.frame(true, -1.f, {0, 12.f, 0});
        const float turned = view_yaw_lock::wrap(s.view() - v0) / view_yaw_lock::degrees;
        check(turned > 80.f && turned < 92.f, "midair stint, smooth: the held stick turns the view left");
    }
    {
        Sim s;
        s.smoothDeg = 0;
        s.frame(false, 0, {});
        for (int i = 0; i < 5; ++i)
            s.frame(true, 0, {0, 12.f, 0});
        const float v0 = s.view();
        for (int i = 0; i < 30; ++i)
            s.frame(true, 1.f, {0, 12.f, 0});
        for (int i = 0; i < 5; ++i)
            s.frame(true, 0, {0, 12.f, 0});
        check(near(view_yaw_lock::wrap(s.view() - v0) / view_yaw_lock::degrees, -30.f, .01f),
              "midair stint, snap: one flick is one 30 deg snap");
        for (int i = 0; i < 30; ++i)
            s.frame(true, -1.f, {0, 12.f, 0});
        for (int i = 0; i < 5; ++i)
            s.frame(true, 0, {0, 12.f, 0});
        check(near(view_yaw_lock::wrap(s.view() - v0) / view_yaw_lock::degrees, 0.f, .01f),
              "midair stint, snap: a flick back snaps back");
    }
    // A point jump: the animation head metres off is never shown; no view jump of 3 m or more.
    {
        Sim s;
        Vec3 was{};
        bool first = true;
        float maxJump = 0;
        for (int i = 0; i < 200; ++i) {
            const bool anim = (i / 25) % 2 == 1;
            const Vec3 animHead = anim ? Vec3{4.17f + .01f * i, 1.6f, 0} : Vec3{};
            s.frame(anim, i % 50 < 40 ? 1.f : 0.f, animHead);
            if (!first)
                maxJump = std::max(maxJump, length(s.shownEye - was));
            check(!anim || length(s.shownEye - animHead) > 3.f, "point jump: the 4.17 m animation head is not shown");
            was = s.shownEye;
            first = false;
        }
        check(maxJump < 3.f && maxJump < 1e-3f, "point jump: no view jump (>= 3 m), the eye stays on the head");
    }
    // A handoff switch with the stick held: smooth, no step over one frame's turn and no position pop.
    {
        Sim s;
        s.frame(false, 0, {});
        const Vec3 head0 = s.head();
        float was = s.view(), maxStep = 0, total = 0;
        int stalls = 0, intoAnim = 0;
        bool animWas = false;
        for (int i = 0; i < 180; ++i) {
            const bool anim = (i / 13) % 2 == 1;
            intoAnim += anim && !animWas;
            animWas = anim;
            s.frame(anim, 1.f, {3.f, 1.6f, 0});
            const float step = stepDeg(was, s.view());
            maxStep = std::max(maxStep, step);
            stalls += i > 0 && step < 1e-3f;
            total += view_yaw_lock::wrap(s.view() - was);
            was = s.view();
        }
        check(maxStep <= 2.f + 1e-3f, "switch, smooth held: never two frames' turn at once");
        // VR -> anim: the latch frame and the next (the lock's first step reaches the rig a frame later);
        // anim -> VR: none (the lock's last step is that frame's turn, the rig's own waits for it).
        check(stalls <= 2 * intoAnim, "switch, smooth held: at most two frames' pause into the animation, none out");
        check(total < 0 && length(s.head() - head0) < 1e-4f, "switch, smooth held: keeps turning, no position pop");
    }
    // ... and snap: a flick held through switches is one snap.
    {
        Sim s;
        s.smoothDeg = 0;
        s.frame(false, 0, {});
        const float v0 = s.view();
        for (int i = 0; i < 120; ++i)
            s.frame((i / 13) % 2 == 1, 1.f, {3.f, 1.6f, 0});
        for (int i = 0; i < 5; ++i)
            s.frame(false, 0, {});
        check(near(view_yaw_lock::wrap(s.view() - v0) / view_yaw_lock::degrees, -30.f, .01f),
              "switch, snap held: a flick held through VR/anim switches is one snap");
        check(s.holds > 0, "switch, snap held: the rig took the stick back held");
    }
    // ... and smooth, a short push across a switch is no tap realign.
    {
        Sim s;
        s.frame(false, 0, {});
        const float v0 = s.view();
        for (int i = 0; i < 6; ++i)
            s.frame(false, 1.f, {});
        for (int i = 0; i < 6; ++i)
            s.frame(true, 1.f, {});
        for (int i = 0; i < 5; ++i)
            s.frame(true, 0, {});
        const float turned = view_yaw_lock::wrap(s.view() - v0) / view_yaw_lock::degrees;
        check(turned < 0 && turned > -25.f, "switch, smooth: a push carried into the lock is no snap realign");
    }
}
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

    trackedTurnTests();
    std::printf("%d checks\n", passed);
    return 0;
}
