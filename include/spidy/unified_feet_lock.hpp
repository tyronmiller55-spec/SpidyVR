#pragma once
// UNIFIED FEET LOCK (0.8.8-na-beta4.5, settings revision 35, ported from 0.8.7-na-beta3aa; the owner, Dec 4 t175u: "Do both feet pins";
// research docs/plans/floating-1204.md). Unified handoff's anim -> SpidyVR switch put the tracking space on the
// shown eyes (hybrid_handoff::adoptEyesOrigin) and kept it there for the whole stint, so the drawn body, hands and
// view sat off the ground, a perch or a wall by the offset the position lock (hybrid_handoff::lockedOrigin, the
// actor's feet) used to remove: median 0.28 m across and 0.27 m (up to 1.1 m) below, in the pre-unified logs.
//   0 OFF            exactly beta4b (adoptEyesOrigin, nothing re-locks).
//   1 EVERY SWITCH   the origin goes over the feet (lockToFeet) at every switch; the shown eyes stay 1:1 on the
//                    swap frame (GameTrackingRig::beginViewEase) and ease onto the lock at most 2 m/s, the height
//                    on its own fade (head_height_fade_ms).
//   2 SURFACES ONLY  as 1 where a surface is under him at the switch (ground, perch, wall); a pure-air entry keeps
//                    the 1:1 view and bleeds the offset toward the lock (at least 0.3 m/s, faster as the predicted
//                    landing nears, at most 2 m/s) so it is nearly zero by touchdown.
// Never writes view yaw. Portable, pure.
#include "spidy/math.hpp"
#include <algorithm>
#include <cmath>

namespace spidy::unified_feet_lock {

inline constexpr int off = 0, everySwitch = 1, surfacesOnly = 2;
inline constexpr float glideCapMs = 2.f;   // the ease and the bleed never cross faster than this (m/s)
inline constexpr float bleedBaseMs = .3f;  // the air bleed's floor (m/s)
inline constexpr int fallbackEaseMs = 250; // Values::punchViewEaseMs' default, when no classic ease is set

inline int clampMode(int mode) { return std::clamp(mode, off, surfacesOnly); }

// Lock at this switch? `surfaceUnder`: grounded, perched (the swing's ground contact) or on a wall at the switch.
inline bool lockAtSwitch(int mode, bool surfaceUnder) {
    mode = clampMode(mode);
    return mode == everySwitch || (mode == surfacesOnly && surfaceUnder);
}
// Pure-air entry that bleeds toward the lock instead (mode 2 only).
inline bool bleedAtSwitch(int mode, bool surfaceUnder) { return clampMode(mode) == surfacesOnly && !surfaceUnder; }

// The ease's length: the classic reason's own when it has one, else the air ease, else the punch ease's default.
inline int easeMs(int classicMs, int airMs, int punchMs) {
    if (classicMs > 0)
        return classicMs;
    if (airMs > 0)
        return airMs;
    return punchMs > 0 ? punchMs : fallbackEaseMs;
}
// The glide speed: the player's own, never above the 2 m/s cap (cm/s in, cm/s out; 0 or less is the cap).
inline int glideCmS(int settingCmS) {
    const int cap = static_cast<int>(glideCapMs * 100.f + .5f);
    return settingCmS > 0 ? std::min(settingCmS, cap) : cap;
}

// The air bleed's speed (m/s): `remaining` metres to go, `eta` seconds to the predicted touchdown (NaN: none).
inline float bleedRate(float remaining, float eta) {
    float rate = bleedBaseMs;
    if (std::isfinite(eta) && eta > 0.f && std::isfinite(remaining) && remaining > 0.f)
        rate = std::max(rate, remaining / std::max(eta, .1f));
    return std::min(rate, glideCapMs);
}
// The shift to add to the rig's origin this frame: `pending` is origin minus the lock, so the step is toward
// zero, at most `rate` m/s over `seconds`. Arrives exactly (no overshoot).
inline Vec3 bleedStep(Vec3 pending, float rate, float seconds) {
    if (!finite(pending) || !(rate > 0.f) || !(seconds > 0.f) || !std::isfinite(seconds))
        return {};
    const float n = length(pending);
    if (!(n > 1e-6f))
        return {};
    const float move = std::min(n, rate * std::min(seconds, .1f));
    return pending * (-move / n);
}

} // namespace spidy::unified_feet_lock
