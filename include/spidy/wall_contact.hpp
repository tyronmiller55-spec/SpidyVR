#pragma once
// WALL CONTACT (0.8.8-na-beta4.6, wall_contact, settings revision 36; the owner's answers of Dec 14,
// docs/plans/walls-1214.md): one state machine for SpidyVR's own wall (GRIP TO STICK's slide), in place of
// four separate rules.
//   1. The run catches on the left stick in ANY direction, measured in the wall's plane. Before, WALL RUN PUSH
//      caught only on the stick's part INTO the wall (-dot(move, n) > wall_feel::pushInto), but stand_on_walls
//      turns the stick into the wall's plane (game_tracking.cpp, surfaceTurn_), so that part was always ~0 and
//      the run never caught (0 catches in the Dec 8 logs; docs/plans/logs-1214-analysis.md, B1.1).
//   2. Any stick hold starts the run at any speed: "Wall run catch hold" (ms the stick must be held) and "Wall
//      run catch speed" (the slide must be at least this fast), both 0 by default (at once, any speed).
//   3. A squeeze, an open palm or a grip never sticks him; each is only a BRAKE. He sticks only when the slide
//      comes to a stop. The four friction paths (wall_slide.hpp's friction, wall_feel::palms' drag, grip.hpp's
//      WALL BRAKE and Swing::stickInputs' squeeze stop) are summed as decelerations and capped at today's
//      strongest single term, the WALL BRAKE's total (grip::Config::aTotal, 32 m/s^2).
//   4-6. (XR) the slide pose for every slide, the wall bodies with hand climbing off, SpidyVR's own stride.
// The run and the slide crossfade over blendSeconds; the stick let go of, the run holds releaseSeconds before
// it drops to a slide.
//
// Pure; no game address. Swing (swing.cpp) runs it; tests: tests/wall_contact_tests.cpp.
#include "grip.hpp"
#include "math.hpp"
#include "wall_feel.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace spidy::wall_contact {
enum class State : uint8_t { none, slide, run, stuck };
inline const char* stateName(State s) {
    switch (s) {
    case State::slide: return "slide";
    case State::run: return "run";
    case State::stuck: return "stuck";
    default: return "none";
    }
}
// The stick counts past hand climbing's own deadzone (Swing::climbInputs: a stick over 0.2 is a walk).
inline constexpr float stickDeadzone = .2f;
inline constexpr float releaseSeconds = .25f; // the run held after the stick is let go of
inline constexpr float blendSeconds = .25f;   // slide <-> run crossfade (wall_feel::defaultBlendMs)
// Slider ranges (docs/plans/walls-1214.md): hold 0..500 ms - the longest a deliberate hold should take is
// the run's own release window doubled (2 x 250 ms); past that a catch feels missed. Speed 0..10 m/s - the
// stuck wall's walk is 6 m/s (SwingConfig::wallWalkSpeed); a slide down a vertical wall at the default 50%
// friction (wall_slide.hpp: 4.9 m/s^2 net) reaches 10 m/s in about 2 s, the longest slide that still reads as a
// slide and not a fall; a higher floor would leave the catch only for falls.
inline constexpr int catchHoldMaxMs = 500, catchSpeedMaxCms = 1000;
// He sticks when the slide comes to a stop: under grip.hpp's stopSpeed (0.5 m/s), the WALL BRAKE's own hold.
inline constexpr float stopSpeed = grip::Config{}.stopSpeed;
// The cap on the summed friction: the strongest single term today (the WALL BRAKE's total, m/s^2).
inline constexpr float frictionCap = grip::Config{}.aTotal;

// The left stick in the wall's plane (0..1): its part along the wall, plus its part into the wall turned up
// the wall (as Swing::wallRun maps it), so every direction counts - stand_on_walls' turned stick (already in
// the plane) and a level stick pushed at the wall alike.
inline Vec3 stickPlane(Vec3 move, Vec3 n) {
    if (!finite(move) || !finite(n) || length(n) < .5f)
        return {};
    n = normalized(n);
    move = limited(move, 1);
    const float into = -dot(move, n);
    const Vec3 up = normalized(Vec3{0, 1, 0} - n * n.y);
    return limited(move + n * into + up * into, 1);
}
inline float stickInPlane(Vec3 move, Vec3 n) {
    return length(stickPlane(move, n));
}

// Summed friction (m/s^2): base (wall_slide friction x gravity), the grip hands' WALL BRAKE (summed
// grip::brakeDecel, the squeeze hands included), the open palms' drag (their rate x the speed).
struct Friction {
    float base = 0, grip = 0, palms = 0;
    float total() const {
        const auto f = [](float x) { return std::isfinite(x) ? std::max(0.f, x) : 0.f; };
        return std::min(f(base) + f(grip) + f(palms), frictionCap);
    }
    bool handBrake() const { return (grip > 0) || (palms > 0); }
};
// The slide after dt with friction taken off its speed (direction kept; never reversed).
inline Vec3 brake(Vec3 along, float decel, float dt) {
    if (!finite(along) || !(dt > 0) || !std::isfinite(decel))
        return finite(along) ? along : Vec3{};
    const float speed = length(along);
    const float slower = speed - std::max(0.f, decel) * dt;
    if (!(slower > 0) || speed <= 1e-6f)
        return {};
    return along * (slower / speed);
}
// An open palm's drag as a deceleration (wall_feel::palms' still-palm rate x the speed, the stroke's fade
// kept), and its stroke as a push (not friction: a palm swept on purpose carries the body).
inline float palmDrag(Vec3 along, Vec3 n, Vec3 sweep, unsigned count, float strength) {
    if (!count || !(strength > 0) || !finite(along) || !finite(n))
        return 0;
    Vec3 stroke = finite(sweep) ? -sweep : Vec3{};
    stroke -= n * dot(stroke, n);
    stroke = limited(stroke, wall_feel::sweepMost);
    const float drag = std::clamp(1 - length(stroke) / wall_feel::strokeFull, 0.f, 1.f);
    return wall_feel::stickyRate * strength * static_cast<float>(std::min(count, 2u)) * drag * length(along);
}
inline Vec3 palmStroke(Vec3 n, Vec3 sweep, unsigned count, float strength, float dt) {
    if (!count || !(strength > 0) || !(dt > 0) || !finite(n))
        return {};
    Vec3 stroke = finite(sweep) ? -sweep : Vec3{};
    stroke -= n * dot(stroke, n);
    stroke = limited(stroke, wall_feel::sweepMost);
    const float rate = wall_feel::stickyRate * strength * static_cast<float>(std::min(count, 2u));
    return stroke * wall_feel::strokeGain * (1 - std::exp(-rate * dt));
}

struct In {
    bool on = false;      // on SpidyVR's wall, sliding is possible (GRIP TO STICK on, not wrapping an edge)
    bool stuck = false;   // the wall holds him (Swing's wall stuck)
    float stick = 0;      // stickInPlane
    float speed = 0;      // along the wall now (m/s)
    float dt = 0;
    float catchHold = 0;  // s
    float catchSpeed = 0; // m/s
};
struct Out {
    State state = State::none;
    float blend = 0;       // 0 slide .. 1 run, eased over blendSeconds
    bool caught = false;   // the run caught this step
    bool dropped = false;  // the run dropped to a slide this step
    float held = 0;        // how long the stick has been held (s)
};

class Machine {
  public:
    Out update(const In& in) {
        Out o;
        const float dt = std::isfinite(in.dt) ? std::clamp(in.dt, 0.f, .1f) : 0.f;
        const bool pushed = std::isfinite(in.stick) && in.stick > stickDeadzone;
        if (!in.on) {
            reset();
            return o;
        }
        if (in.stuck) {
            state_ = State::stuck;
            hold_ = release_ = 0;
            blend_ = 0;
            o.state = state_;
            return o;
        }
        if (state_ == State::none || state_ == State::stuck)
            state_ = State::slide;
        hold_ = pushed ? hold_ + dt : 0.f;
        if (state_ == State::slide) {
            const float holdNeeded = std::isfinite(in.catchHold) ? std::max(0.f, in.catchHold) : 0.f;
            const float speedNeeded = std::isfinite(in.catchSpeed) ? std::max(0.f, in.catchSpeed) : 0.f;
            if (pushed && hold_ + 1e-6f >= holdNeeded && std::isfinite(in.speed) && in.speed + 1e-6f >= speedNeeded) {
                state_ = State::run;
                release_ = 0;
                o.caught = true;
                ++catches_;
            }
        } else if (state_ == State::run) {
            release_ = pushed ? 0.f : release_ + dt;
            if (release_ >= releaseSeconds - 1e-6f) {
                state_ = State::slide;
                release_ = 0;
                o.dropped = true;
                ++drops_;
            }
        }
        const float target = state_ == State::run ? 1.f : 0.f;
        const float step = dt / blendSeconds;
        blend_ = blend_ < target ? std::min(target, blend_ + step) : std::max(target, blend_ - step);
        o.state = state_;
        o.blend = blend_;
        o.held = hold_;
        return o;
    }
    State state() const { return state_; }
    float blend() const { return blend_; }
    std::uint32_t catches() const { return catches_; }
    std::uint32_t drops() const { return drops_; }
    void reset() {
        const auto c = catches_, d = drops_;
        *this = {};
        catches_ = c;
        drops_ = d;
    }

  private:
    State state_ = State::none;
    float hold_ = 0, release_ = 0, blend_ = 0;
    std::uint32_t catches_ = 0, drops_ = 0;
};
} // namespace spidy::wall_contact
