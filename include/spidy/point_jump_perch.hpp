#pragma once
// POINT-JUMP PERCH (0.8.8-na-beta4.6, point_jump_perch, settings revision 36; owner-approved Dec 14: "floats
// above the point, only the animation perch wanted").
//
// Two parts (docs/plans/logs-1214-analysis.md 4a / 4b):
//  1. The takeoff wait. Under UNIFIED HANDOFF the point jump held SpidyVR for the takeoff at most 80 ms
//     (Beta 4a, game_xr.cpp "surfaceWait"). The Dec 8 session: 33 of 33 ground launches hit that 80 ms ceiling;
//     the game's own jump leaves the ground at +156 to +234 ms (median 203 ms, 11.0 m/s up) and the swing takes
//     the body at +172 to +265 ms (median 219 ms). 0 of 11 wall launches needed more than 69 ms. surfaceWait is
//     the longest takeoff seen (234 ms) plus about four frames at 72 Hz (56 ms), rounded: 300 ms. Beta 4's
//     original 400 ms made a landing on the launch frame feel late; 300 ms stays under it, and a launch that
//     leaves sooner (every wall launch) ends the wait at once as before.
//  2. Who holds him at the end of the flight. 33 point jumps, no game perch after any of them; 9 swing-driven
//     touchdowns where SpidyVR, not the game, held him on a surface for up to 4.6 s (median 0.36 s). The game's
//     PerchWatch only looks while SpidyVR does not own him (camera_mode::PerchWatch "free" needs !owned), so it
//     cannot see a perch while SpidyVR holds him. Watcher: armed by a point-jump launch; when SpidyVR owns him,
//     no web, zip or fight, he is still (PerchWatch's own 0.4 m/s across, 0.4 m/s up, for its 250 ms) off the
//     game's ground and not on a wall face (SpidyVR's wall hold on a face, normal more level than 45 degrees, is
//     the player's own wall cling and is left alone), it hands him to the animation as a landing
//     (hybrid_owner::Frame::perchHandBack -> EnterAnim::land) so the game's perch owns him.
// One diag line per point jump names who took him: game perch, game landing, SpidyVR wall hold, SpidyVR hold,
// web, or nothing within the watch window.
//
// Pure; no game address. Tests: tests/point_jump_perch_tests.cpp.
#include "camera_mode.hpp"
#include "math.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace spidy::point_jump_perch {
inline constexpr float unifiedWaitOff = .08f; // Beta 4a's wait (point_jump_perch off), unchanged
inline constexpr float classicWait = .4f;     // unified handoff off, unchanged
inline constexpr float perchWait = .30f;      // 234 ms longest game takeoff + ~4 frames at 72 Hz, rounded
inline float surfaceWait(bool unifiedHandoff, bool perch) {
    if (!unifiedHandoff)
        return classicWait;
    return perch ? perchWait : unifiedWaitOff;
}

inline constexpr float watchSeconds = 3.f;   // a flight and its touchdown; past this nothing is said
inline constexpr float wallFaceUp = .7071f;  // a SpidyVR surface whose normal is under 45 deg from up is a top

enum class Owner : uint8_t { none, gamePerch, gameLanding, spidyWallHold, spidyHold, web };
inline const char* ownerName(Owner o) {
    switch (o) {
    case Owner::gamePerch: return "game perch";
    case Owner::gameLanding: return "game landing";
    case Owner::spidyWallHold: return "SpidyVR wall hold";
    case Owner::spidyHold: return "SpidyVR hold";
    case Owner::web: return "web";
    default: return "nothing seen";
    }
}

struct In {
    bool enabled = false;   // point_jump_perch
    bool launched = false;  // a point jump launched this frame
    float dt = 0;
    bool vrOwns = false;    // the hybrid owner is SpidyVR's
    bool owned = false;     // the swing owns the body (game_swing Data::owned)
    bool line = false;      // a web, a zip or a fight has him
    bool supported = false; // the game's ground, perch or crawl (hybrid_owner::supported)
    bool spidyWall = false; // SpidyVR's own wall/surface hold (Surface::wall)
    Vec3 wallNormal{};      // its normal (world, +Y up)
    float speed = 0, up = 0; // across and up (m/s)
    bool enteredAnim = false; // the owner went to the animation this frame
    bool gamePerch = false;   // camera_mode::PerchWatch sees the game's perch
    bool holdOver = false;    // the takeoff hold is over (pointJumpHold false)
};
struct Out {
    bool handBack = false; // hand him to the animation as a landing now (hybrid_owner::Frame::perchHandBack)
    bool report = false;   // the flight ended: say who took him
    Owner owner = Owner::none;
    float seconds = 0;     // since the launch
};

class Watch {
  public:
    Out update(const In& in) {
        Out o;
        const float dt = std::isfinite(in.dt) ? std::clamp(in.dt, 0.f, .1f) : 0.f;
        if (in.launched) {
            armed_ = true;
            age_ = still_ = 0;
            handBack_ = false;
            return o;
        }
        if (!armed_)
            return o;
        age_ += dt;
        const auto end = [&](Owner who) {
            armed_ = false;
            o.report = true;
            o.owner = who;
            o.seconds = age_;
            o.handBack = false;
            handBack_ = false;
            return o;
        };
        if (in.enteredAnim)
            return end(handBack_ || in.gamePerch ? Owner::gamePerch : Owner::gameLanding);
        if (age_ > watchSeconds)
            return end(Owner::none);
        if (in.line)
            return end(Owner::web);
        if (!in.holdOver || !in.vrOwns || in.supported) {
            still_ = 0;
            o.handBack = handBack_;
            return o;
        }
        const bool still = std::isfinite(in.speed) && std::isfinite(in.up) &&
                           in.speed < camera_mode::PerchWatch::stillSpeed &&
                           std::fabs(in.up) < camera_mode::PerchWatch::stillUp;
        const bool face = in.spidyWall && !(finite(in.wallNormal) && in.wallNormal.y > wallFaceUp);
        if (!still || !in.owned) {
            still_ = 0;
            o.handBack = handBack_;
            return o;
        }
        still_ += dt;
        if (still_ < camera_mode::PerchWatch::enterSeconds) {
            o.handBack = handBack_;
            return o;
        }
        if (face)
            return end(Owner::spidyWallHold); // the player's own wall cling: left alone
        if (!in.enabled)
            return end(Owner::spidyHold); // off: SpidyVR keeps holding him, as beta4.5.2
        handBack_ = true;
        o.handBack = true;
        return o;
    }
    bool armed() const { return armed_; }

  private:
    bool armed_ = false, handBack_ = false;
    float age_ = 0, still_ = 0;
};
} // namespace spidy::point_jump_perch
