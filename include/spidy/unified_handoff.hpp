#pragma once
// UNIFIED HANDOFF (0.8.7-na-beta3s, settings revision 29; the owner, Nov 28 t67u;
// plan docs/plans/handoff-rework.md): pre-pose the incoming body to the headset's
// position, heading and velocity, swap authority in one frame, inject momentum on
// the next frame, and release within a few frames. Never writes view yaw. Off
// equals beta3r (landing snap, place, glides, blends and the comfort cap still
// run). Portable, pure.
//
// Pre-pose uses the already-validated placement math in hybrid_handoff.hpp
// (lockedOrigin, adoptEyesOrigin, adoptEyesRigYaw). Actor-transform writes are
// not invented here: if the incoming animation body cannot be placed safely,
// delay the swap (Machine::ready stays false) rather than snapping the view.
#include "spidy/hybrid_handoff.hpp"
#include "spidy/view_step.hpp"
#include "spidy/math.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace spidy::unified_handoff {

inline constexpr float pi = 3.14159265f;
inline constexpr int releaseFrames = 5; // telemetry on N .. N+5, then release
// T→G tracked-eye hold: never wait on a growing body residual. The swap is
// already aligned (beta3w land +0 median 3 cm); holding the eyes on the
// headset while the animation runs is the head drift (t75u). Heading may keep
// the hold a little longer, at most holdMaxSeconds, so a first-frame yaw pop
// still cannot come through. G→T already passes pose at +5 and is unchanged.
inline constexpr float holdMaxSeconds = .2f;
inline constexpr float passPosM = .05f; // body residual at the swap frame
inline constexpr float passYawDeg = 5.f;
inline constexpr float passSpeedMs = .5f;
inline constexpr float shownPassM = .02f; // shown motion the head did not make, N..N+5
inline constexpr float shownPassDeg = 1.f;
inline constexpr float teleportM = view_step::teleportM; // a load or cutscene: log and exclude (shared with view_step)
// A heading-only flip is not a teleport. beta3t treated yaw > 90 deg as one,
// so a 178 deg land heading with a 3 cm body was logged "teleport, pass".
inline constexpr float teleportDeg = 90.f; // kept for call sites that still compare a shown step

enum class Dir : uint8_t { animToVr, vrToAnim };
enum class Phase : uint8_t { idle, prepare, swap, momentum, release };

inline const char* dirName(Dir d) { return d == Dir::animToVr ? "anim->vr" : "vr->anim"; }
inline const char* phaseName(Phase p) {
    switch (p) {
    case Phase::prepare: return "prepare";
    case Phase::swap: return "swap";
    case Phase::momentum: return "momentum";
    case Phase::release: return "release";
    default: return "idle";
    }
}

struct Residual {
    float posM = 0;     // incoming body vs headset / shown eyes, metres
    float yawDeg = 0;   // heading error, degrees (measured only; never written to the view)
    float speedMs = 0;  // speed error, m/s
    float shownM = 0;   // shown step the head did not make this frame, metres
    float shownDeg = 0; // the same, degrees
    bool speedKnown = false; // both body and headset velocities were measured
    bool teleport = false;
};

// Heading residual in degrees, absolute, from two world look yaws (radians).
inline float headingErrorDeg(float fromYaw, float toYaw) {
    return std::abs(hybrid_handoff::wrapPi(toYaw - fromYaw) * 180.f / pi);
}

inline Residual residual(Vec3 bodyPos, float bodyYaw, Vec3 bodyVel, Vec3 headsetPos, float headsetYaw, Vec3 headsetVel,
                         float shownM = 0, float shownDeg = 0, bool speedKnown = false) {
    Residual r;
    r.posM = length(bodyPos - headsetPos);
    r.yawDeg = headingErrorDeg(bodyYaw, headsetYaw);
    r.speedMs = length(bodyVel - headsetVel);
    r.shownM = shownM;
    r.shownDeg = shownDeg;
    r.speedKnown = speedKnown;
    r.teleport = r.posM > teleportM || r.shownM > teleportM;
    if (!std::isfinite(r.posM)) r.posM = 0;
    if (!std::isfinite(r.yawDeg)) r.yawDeg = 0;
    if (!std::isfinite(r.speedMs)) r.speedMs = 0;
    return r;
}

// Position and heading only. Speed is not a swap gate unless both velocities
// were measured (the headset velocity is often unknown, and comparing a
// carried swing to zero kept the swap delayed for the whole stint).
inline bool passPose(const Residual& r) {
    return r.teleport || (r.posM <= passPosM && r.yawDeg <= passYawDeg);
}
inline bool passSwap(const Residual& r) {
    return passPose(r) && (!r.speedKnown || r.speedMs <= passSpeedMs || r.teleport);
}
inline bool passShown(const Residual& r) {
    return r.teleport || (r.shownM <= shownPassM && r.shownDeg <= shownPassDeg);
}
inline bool passHeading(const Residual& r) {
    return r.teleport || r.yawDeg <= passYawDeg;
}
// The T→G tracked-eye hold is done: heading and place both match, or the hold
// has reached holdMaxSeconds. A heading match alone used to release while the
// body was still a metre away (beta3x heavy landings grew to 1.7 m / 50 deg),
// and the next anim→VR swap then adopted that gap as a several-metre teleport.
inline bool vrToAnimHoldDone(const Residual& r, float heldSeconds) {
    if (r.teleport)
        return true;
    if (heldSeconds >= holdMaxSeconds)
        return true;
    return passHeading(r) && passPose(r);
}

// The incoming VR rig's origin and yaw so tracked eyes already sit on the
// current shown eyes, heading continuing the headset look. Position lock over
// the feet when they are known; otherwise adoptEyesOrigin. Never writes view yaw.
struct RigPrepose {
    Vec3 origin{};
    float yaw = 0;
    bool locked = false;
};
inline RigPrepose preposeVr(Vec3 shownEyes, float headsetYaw, Vec3 trackedHead, Vec3 feet, bool feetOk,
                            Vec3 trackedLook) {
    RigPrepose p;
    p.yaw = hybrid_handoff::adoptEyesRigYaw(headsetYaw, trackedLook);
    if (feetOk && finite(feet)) {
        p.origin = hybrid_handoff::lockedOrigin(feet, p.yaw, trackedHead);
        p.locked = true;
    } else {
        p.origin = hybrid_handoff::adoptEyesOrigin(shownEyes, headsetYaw, p.yaw, trackedHead, {}, {});
    }
    return p;
}

// Ready to swap on pose (and speed only when it was measured). A teleport is
// swapped anyway and excluded from the pass bar.
inline bool readyToSwap(const Residual& r) { return r.teleport || passPose(r); }

// Mid-air anchor jump (not an owner switch, not a player cut, not a teleport):
// keep the shown eyes on the path they were already on (previous shown + the
// headset + the last anchor travel). This is a one-frame continuity hold with
// no leftover offset — not the beta3q comfort cap, which accumulated mid-swing.
inline Vec3 continuityShown(Vec3 shown, Vec3 leftover) { return shown - leftover; }

// When Unified is on, the classic view-hiding stack (landing snap, place,
// glides, takeover blends, the comfort cap on a switch) is bypassed.
inline bool bypassClassic(bool unifiedOn) { return unifiedOn; }

// A one-line session-log account. `out` must hold at least 256 bytes.
inline void formatResidual(char* out, size_t size, Dir dir, const char* kind, Phase phase, int frame, bool delayed,
                           const Residual& r, bool passed) {
    std::snprintf(out, size,
                  "handoff residual: %s %s %s frame %+d%s, pos %.3f m, heading %.1f deg, speed %.2f m/s, "
                  "shown %.3f m %.1f deg%s, %s",
                  dirName(dir), kind && kind[0] ? kind : "switch", phaseName(phase), frame, delayed ? ", delayed" : "",
                  r.posM, r.yawDeg, r.speedMs, r.shownM, r.shownDeg, r.teleport ? ", teleport" : "",
                  passed ? "pass" : "miss");
}

struct Tick {
    Phase phase = Phase::idle;
    int frame = -1; // 0 = swap (N), 1 = momentum (N+1), ...
    bool log = false;
    bool injectMomentum = false;
    bool released = false;
    bool delayed = false;
    Residual residual{};
    char line[320]{};
};

class Machine {
  public:
    void reset() { *this = {}; }

    // A switch is decided. `body` is the incoming owner's pose/velocity, already
    // pre-posed when possible. `delayed` if the swap is held because the body
    // is not yet on the headset (and this is not a teleport).
    // `swapNow`: the owner already flipped this frame (the usual path). Do not
    // stay in prepare for the rest of the stint; attach the drawn body instead.
    // When false, a gap delays the swap until the body is on the headset.
    void begin(Dir dir, const char* kind, const Residual& atDecide, bool swapNow = false) {
        reset();
        dir_ = dir;
        std::snprintf(kind_, sizeof(kind_), "%s", kind && kind[0] ? kind : "switch");
        decide_ = atDecide;
        phase_ = Phase::prepare;
        frame_ = -1; // prepare, then tick() advances to 0 (swap) when ready
        if (swapNow || readyToSwap(atDecide))
            goSwap_ = true;
        else
            delayed_ = true;
    }

    // Call once a frame after begin, with the live residual (body vs headset,
    // plus this frame's shown step). Returns whether to log and/or inject.
    Tick tick(const Residual& now) {
        Tick t;
        if (phase_ == Phase::idle)
            return t;
        if (phase_ == Phase::prepare) {
            if (!goSwap_ && readyToSwap(now))
                goSwap_ = true;
            if (!goSwap_) {
                delayed_ = true;
                t.phase = Phase::prepare;
                t.delayed = true;
                t.residual = now;
                t.log = true;
                t.frame = -1;
                const bool ok = readyToSwap(now) && passShown(now);
                formatResidual(t.line, sizeof(t.line), dir_, kind_, Phase::prepare, -1, true, now, ok);
                return t;
            }
            phase_ = Phase::swap;
            frame_ = 0;
        } else {
            frame_++;
            if (frame_ == 1)
                phase_ = Phase::momentum;
            else if (frame_ >= 2)
                phase_ = Phase::release;
        }
        t.phase = phase_;
        t.frame = frame_;
        t.residual = now;
        t.delayed = delayed_;
        t.injectMomentum = (phase_ == Phase::momentum);
        t.log = true;
        const bool ok = (frame_ == 0 ? passSwap(now) : true) && passShown(now);
        formatResidual(t.line, sizeof(t.line), dir_, kind_, phase_, frame_, delayed_, now, ok);
        if (frame_ >= releaseFrames) {
            t.released = true;
            phase_ = Phase::idle;
        }
        return t;
    }

    bool active() const { return phase_ != Phase::idle; }
    Phase phase() const { return phase_; }
    Dir dir() const { return dir_; }
    const char* kind() const { return kind_; }
    bool delayed() const { return delayed_; }
    const Residual& decide() const { return decide_; }

  private:
    Dir dir_ = Dir::animToVr;
    char kind_[48]{"switch"};
    Phase phase_ = Phase::idle;
    int frame_ = -1;
    bool goSwap_ = false, delayed_ = false;
    Residual decide_{};
};

// Shown eyes sit on the animation head (Full / Level / softlock) only when this
// is true. UNIFIED HANDOFF keeps the view 1:1 with the headset during a Native
// Animation stint and during the tracked-eye hold, so a point jump cannot adopt
// a metres-off animation head (beta3x: 4.17 m). It must not also disable head
// follow in SpidyVR gameplay: that tore down the view yaw lock and stopped
// right-stick smooth and snap turn (0.8.8-na-beta4.5, t80u / t81u). Off of
// UNIFIED HANDOFF is unchanged.
// HEAD FOLLOW IN ANIMATIONS (0.8.8-na-beta4.6, head_follow_anim.hpp): animHeadEyes puts the eyes back on the
// animation head in a stint under UNIFIED (Beta 4's term), behind head_follow_anim::Guard. False: as above.
inline bool headFollowEyesOn(bool animHeadFollowNow, bool headFollowEnabled, bool flatScreen,
                             bool unifiedHoldTracked, bool unifiedHandoff, bool animationStint,
                             bool animHeadEyes = false) {
    return animHeadFollowNow && headFollowEnabled && !flatScreen && !unifiedHoldTracked &&
           !(unifiedHandoff && animationStint && !animHeadEyes);
}

// RIGHT-STICK TURN ON TRACKED EYES (0.8.8-na-beta4.5.2, t80u / t81u).
//
// Under HYBRID, animHeadFollowNow is only ever true while the animation owns
// (followsHead needs yieldAnim, which is hybridOwner.animOwns, which needs
// Domain::anim). So with UNIFIED HANDOFF on, headFollowEyesOn is false on every
// reachable frame (beta4.5.1's stint-only term changed nothing from beta4.5's
// blanket rule). Everything that turns the view with the right stick (the view
// yaw lock, snap realign, LEVEL's own turn) lived inside head follow, and the
// tracking rig hands R-stick yaw to it while the animation owns
// (GameTrackingRig::animatedYawOwner): the stick was dead in every stint.
//
// The split: the shown eyes keep beta4.5's rule (`eyesOnHead`: with UNIFIED on,
// 1:1 with the headset for the whole stint, ground or air, so a point jump can
// never adopt a metres-off animation head). The head lock itself (`lock`: the
// head reference, the view yaw lock, the heading, the stick's turn paths and
// HEADSET FIRST's steering) runs as in Beta 4 (4155d10). When the lock runs on
// tracked eyes (`trackedLock`), the view the player sees is the rig's, so the
// stick's turn is applied to the rig (trackedStickTurn), about the head: the
// view turns, the head does not move, and the rig carries the turn through
// every handoff (no offset to hand over, nothing to pop).
struct HeadFollowGates {
    bool eyesOnHead = false; // the shown eyes sit on the animation head (anchored 2 / 4)
    bool lock = false;       // the head lock runs (reference, view yaw lock, stick turn, steering)
    bool trackedLock() const { return lock && !eyesOnHead; }
};
// animHeadEyes (HEAD FOLLOW IN ANIMATIONS): on head-follow eyes the lock is Beta 4's (trackedLock false); on
// the headset's eyes (off, a point jump, the guard dropped) the 4.5.2 tracked path, unchanged.
inline HeadFollowGates headFollowGates(bool animHeadFollowNow, bool headFollowEnabled, bool flatScreen,
                                       bool unifiedHoldTracked, bool unifiedHandoff, bool animationStint,
                                       bool animHeadEyes = false) {
    HeadFollowGates g;
    g.eyesOnHead = headFollowEyesOn(animHeadFollowNow, headFollowEnabled, flatScreen, unifiedHoldTracked,
                                    unifiedHandoff, animationStint, animHeadEyes);
    // The tracked-eye hold guards eye placement only; with UNIFIED on the eyes are
    // tracked through the stint anyway, so the lock (and the stick) keeps going
    // through a switch. Off of UNIFIED: Beta 4's term, unchanged.
    g.lock = animHeadFollowNow && headFollowEnabled && !flatScreen && (unifiedHandoff || !unifiedHoldTracked);
    return g;
}

// Who turns the rig with the right stick this frame. On tracked eyes under the
// head lock the lock's own turn is applied to the rig (trackedStickTurn), so the
// rig's ordinary turn must yield (no double turn) - but only where a lock turn
// path ran last frame; otherwise the rig keeps the stick (nothing else would
// turn the view the player sees). The lock's last step, still waiting for the
// rig (pendingTurn) after the lock has ended, is that frame's turn: the rig's
// own waits one frame, so a handoff never turns twice in one frame.
// Elsewhere: HYBRID's rule (hybrid_steer::ownsYaw).
inline bool rigYieldsStick(bool hybridOwnsYaw, bool trackedLockWas, bool lockTurnPathWas, float pendingTurn) {
    if (trackedLockWas)
        return lockTurnPathWas;
    return hybridOwnsYaw || (std::isfinite(pendingTurn) && pendingTurn != 0.f);
}

// The rig takes the stick back from the head lock on tracked eyes with it still
// pushed (held last frame and now): a snap the lock already made is not made
// again (GameTrackingRig::holdSnapTurn; the rig's own "held into play" rule).
inline constexpr float heldStick = .3f; // the rig's release threshold
inline bool rigHoldsHeldStick(bool rigYieldedToLockWas, bool rigYieldsNow, float stickWas, float stickNow) {
    return rigYieldedToLockWas && !rigYieldsNow && std::isfinite(stickWas) && std::isfinite(stickNow) &&
           std::abs(stickWas) > heldStick && std::abs(stickNow) > heldStick;
}

inline float wrapYaw(float r) {
    return std::isfinite(r) ? std::remainder(r, 6.2831853f) : 0.f;
}

// The right stick's turn of this frame, for the rig on tracked eyes (radians,
// the lock's sign: + turns the look left). lockDelta: the view yaw lock's smooth
// or snap step (viewLock.turn); levelDelta: LEVEL's own turn (animHeadTurn's
// change); a realign: from the view the player saw (viewWas) to realignTo, in
// place of the steps (it sets the view outright).
// Zero unless the lock ran on tracked eyes last frame.
inline float trackedStickTurn(bool trackedLockWas, float lockDelta, float levelDelta, bool realigned,
                              float realignTo, float viewWas) {
    if (!trackedLockWas)
        return 0.f;
    // A realign sets the view outright (the lock's own step this frame is overwritten by it, as in Beta 4).
    if (realigned && std::isfinite(realignTo) && std::isfinite(viewWas))
        return wrapYaw(realignTo - viewWas);
    return wrapYaw((std::isfinite(lockDelta) ? lockDelta : 0.f) + (std::isfinite(levelDelta) ? levelDelta : 0.f));
}

// A latch of the lock on tracked eyes: the heading that puts the lock's view
// (heading + the headset's turn off the reference) on the view the player sees,
// so steering and the shown view agree from the first frame. NaN in: keep `was`.
inline float trackedLatchHeading(float shownYaw, float hmdRel, float was) {
    if (!std::isfinite(shownYaw) || !std::isfinite(hmdRel))
        return was;
    return wrapYaw(shownYaw - hmdRel);
}

// When UNIFIED HANDOFF is on and there is no shown view, keep the tracked
// (headset) eyes rather than the animation head, which can already be metres
// off (beta3x point jump at 534.453: 4.17 m head probe, then 4.24 m shown
// teleport).
inline bool preferTrackedEyes(bool unifiedHandoff, bool haveShownView, bool motionActive) {
    return unifiedHandoff && !haveShownView && motionActive;
}

} // namespace spidy::unified_handoff
