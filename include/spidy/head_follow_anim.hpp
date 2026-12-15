#pragma once
// HEAD FOLLOW IN ANIMATIONS (0.8.8-na-beta4.6, head_follow_animations, settings revision 36; owner-approved
// Plan A, Dec 14: the camera rides his animated head again during Native Animation clips).
//
// Under UNIFIED HANDOFF the shown eyes stayed 1:1 on the headset for the whole Native Animation stint (Beta 4a,
// kept by 4.5.2's unified_handoff::headFollowGates), so the camera never rode his animated head. The Dec 8
// session (docs/plans/logs-1214-analysis.md) measured why that rule was made: at a landing the animated head is
// a median 0.84 m from the headset's eyes, 1.5 m or more in 6 of 79 landings, and Beta 3x's point jump adopted
// a 4.17 m gap as a teleport. This puts the eyes back on the animated head (FULL or LEVEL as ANIMATED HEAD says
// on the ground; Beta 4's midair softlock, level, in the air) behind a guarded offset, so no gap is ever shown
// as a jump:
//   - the offset starts as the view shown minus the animated head (nothing moves on the first frame) and eases
//     to zero over easeSeconds, never more than easeMostPerFrame in one frame;
//   - a head step over stepGuard in one frame (a teleport, a scene cut, a bad read) goes into the offset instead
//     of moving the view;
//   - a total gap over gapDrop drops that animation back to the headset's eyes (no pop: the eyes shown once more
//     where they were and the rig put there, GameTrackingRig::preserveShownHead, Rig::preserveHead);
//   - point jumps stay on the headset's eyes (the caller's "want").
// The heading is never written: the view's yaw is carried into the rig at every exit by Rig::preserveHead.
//
// Pure and engine independent; no game address. Tests: tests/head_follow_anim_tests.cpp.
#include "math.hpp"
#include <algorithm>
#include <cmath>

namespace spidy::head_follow_anim {
inline constexpr float easeSeconds = .25f;      // the offset's ease to zero (the owner's plan: about 250 ms)
inline constexpr float easeMostPerFrame = .05f; // never more than 5 cm of eased offset in one frame
inline constexpr float stepGuard = .5f;         // a head step over this in one frame goes into the offset
inline constexpr float gapDrop = 1.5f;          // a total gap over this drops the animation to the headset's eyes

struct In {
    bool want = false;  // the eyes may ride the animated head now (setting, stint, head follow, no point jump)
    bool stint = false; // an animation stint is under way (false resets the drop for the next one)
    Vec3 head{};        // where the head-follow eyes would be shown this frame with no offset (world, eye centre)
    Vec3 view{};        // the view shown last frame (world, eye centre): the offset's start
    bool headOk = false, viewOk = false;
    float dt = 0;
};
struct Out {
    bool show = false;    // show the head-follow eyes this frame (head + offset)
    Vec3 offset{};        // add to the head-follow eyes (world)
    bool entered = false; // the eyes went onto the animated head this frame
    bool exited = false;  // the head-follow eyes end after this frame: put the rig on the view shown now
    bool dropped = false; // ... because the guard dropped them (gapDrop), or never entered for it
    float gap = 0;        // |offset| at entry or at the drop (m)
    float step = 0;       // the head's step this frame (m), when it was guarded
};

class Guard {
  public:
    Out update(const In& in) {
        Out o;
        if (!in.stint)
            dropped_ = false;
        const bool ok = in.headOk && finite(in.head);
        if (!showing_) {
            if (!in.want || dropped_ || !ok || !in.viewOk || !finite(in.view))
                return o;
            offset_ = in.view - in.head;
            o.gap = length(offset_);
            if (!(o.gap <= gapDrop)) {
                // Never shown: the stint stays on the headset's eyes.
                dropped_ = true;
                o.dropped = true;
                offset_ = {};
                return o;
            }
            showing_ = true;
            o.entered = true;
            rate_ = std::max(o.gap / easeSeconds, .1f);
            lastHead_ = in.head;
            o.show = true;
            o.offset = offset_;
            return o;
        }
        if (!in.want || !ok) {
            // Leave on this frame: shown once more where it was, the rig put there.
            showing_ = false;
            o.show = ok;
            o.exited = true;
            o.offset = offset_;
            return o;
        }
        const Vec3 step = in.head - lastHead_;
        lastHead_ = in.head;
        if (finite(step) && length(step) > stepGuard) {
            offset_ -= step; // the view stays where it was shown
            o.step = length(step);
        }
        if (!finite(offset_))
            offset_ = {};
        if (length(offset_) > gapDrop) {
            showing_ = false;
            dropped_ = true;
            o.show = true; // shown once more where it was, then the headset's eyes
            o.exited = o.dropped = true;
            o.gap = length(offset_);
            o.offset = offset_;
            return o;
        }
        const float left = length(offset_);
        const float dt = std::isfinite(in.dt) ? std::clamp(in.dt, 0.f, .1f) : 0.f;
        const float take = std::min({left, rate_ * dt, easeMostPerFrame});
        if (left > 1e-6f)
            offset_ -= offset_ * (take / left);
        o.show = true;
        o.offset = offset_;
        return o;
    }
    bool showing() const { return showing_; }
    bool dropped() const { return dropped_; }
    Vec3 offset() const { return offset_; }
    void reset() { *this = {}; }

  private:
    bool showing_ = false, dropped_ = false;
    Vec3 offset_{}, lastHead_{};
    float rate_ = 0;
};

// A world offset as a translation in a head's own axes (rows 0..2 of a column-major 4x4: right, up/down,
// forward as the head matrix holds them), so a relative eye pose put on that head lands "world" further on.
inline Vec3 inHeadAxes(const Mat4& head, Vec3 world) {
    const Vec3 a{head[0], head[1], head[2]}, b{head[4], head[5], head[6]}, c{head[8], head[9], head[10]};
    const auto along = [&](Vec3 axis) {
        const float l = dot(axis, axis);
        return l > 1e-8f ? dot(world, axis) / l : 0.f;
    };
    return {along(a), along(b), along(c)};
}
} // namespace spidy::head_follow_anim
