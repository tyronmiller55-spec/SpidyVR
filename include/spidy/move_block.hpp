// Shared leading gates for the point jump, sidestep, and ground flip
// (game_xr.cpp). The three chains share an export / in-play / overlay prefix,
// then each keeps its own later reasons in the same order as before, including
// prompt A (sidestep, flip) vs A|B (point jump). Reason strings are unchanged.
// Pure; no Windows.
#pragma once
#include "game_swing.hpp"
#include <cstdint>

namespace spidy::move_block {

inline constexpr const char* noSwingExport = "no swing export";
inline constexpr const char* noFlipMode = "no flip mode on (the spin is the flips')";
inline constexpr const char* notInPlay = "not in play";
inline constexpr const char* phoneOrWheel = "phone or wheel";
inline constexpr const char* padLayer = "pad layer";
inline constexpr const char* calibration = "calibration";
inline constexpr const char* phoneWheelPadOrCal = "phone, wheel, pad layer or calibration";
inline constexpr const char* prompt = "prompt";
inline constexpr const char* vent = "vent";
inline constexpr const char* line = "line";
inline constexpr const char* gameCrawl = "game crawl";
inline constexpr const char* ductRoof = "the game's crawl in a duct (a roof over him)";
inline constexpr const char* floorCrawlFlag =
    "the game's floor-crawl flag (a vent, or a fight move's pose; off the game's ground)";
inline constexpr const char* wallOrCrawl = "on a wall or the game's crawl";
inline constexpr const char* wallOrWallCrawl = "on a wall or the game's wall crawl";
inline constexpr const char* takeoff = "takeoff";
inline constexpr const char* pointJumpTakeoff = "point jump takeoff";
inline constexpr const char* pointJumpOrSidestep = "a point jump or sidestep under way";
inline constexpr const char* webHeld = "a web held";

// Same bits as game_pad::NamedPress::controlA / controlB.
inline constexpr uint32_t promptA = 1u;
inline constexpr uint32_t promptB = 2u;

enum class Prompt { a, aOrB };

struct Input {
    bool hasExport = false;
    bool inPlay = false; // the caller includes recentPresentation only where that site did
    bool phoneOpen = false;
    bool wheelOpen = false;
    bool padLatched = false;
    bool calibration = false;
    bool flipModeOn = true; // ground flip only: any of realistic / controlled / flips
    uint32_t claimed = 0;
    bool vent = false;
    bool onWebLine = false;
    bool fresh = false;
    bool gameWallJump = false; // point jump: POINT JUMP CANCELS WALL GRABS on a game wall
    uint32_t wall = 0;         // game_swing::Surface
    bool floorDuct = false;    // FloorCrawlRoof::duct()
    bool takeoff = false;
    bool pointJumpHold = false;
    bool sidestepHold = false;
    bool sidestepFired = false;
    bool webHeld = false;
};

// The shared prefix through calibration (split overlay reasons). Ground flip
// inserts the flip-mode reason after export and uses one combined overlay
// reason; those differences stay in groundFlip(), not here.
inline const char* prefix(const Input& in, bool combinedOverlay = false, bool checkFlipMode = false) {
    if (!in.hasExport)
        return noSwingExport;
    if (checkFlipMode && !in.flipModeOn)
        return noFlipMode;
    if (!in.inPlay)
        return notInPlay;
    if (combinedOverlay) {
        if (in.phoneOpen || in.wheelOpen || in.padLatched || in.calibration)
            return phoneWheelPadOrCal;
        return nullptr;
    }
    if (in.phoneOpen || in.wheelOpen)
        return phoneOrWheel;
    if (in.padLatched)
        return padLayer;
    if (in.calibration)
        return calibration;
    return nullptr;
}

inline const char* promptIf(uint32_t claimed, Prompt which) {
    const uint32_t mask = which == Prompt::aOrB ? (promptA | promptB) : promptA;
    return (claimed & mask) ? prompt : nullptr;
}

inline const char* ventOrLine(bool ventCrawl, bool onWebLine) {
    if (ventCrawl)
        return vent;
    if (onWebLine)
        return line;
    return nullptr;
}

// Later point-jump reasons, same order as the old chain (game crawl, duct roof, takeoff).
inline const char* pointJumpRest(const Input& in) {
    const auto wall = static_cast<game_swing::Surface>(in.wall);
    if (in.fresh && !in.gameWallJump && wall == game_swing::Surface::game)
        return gameCrawl;
    // The game's FLOOR crawl flag (beta3f; the owner, Nov 22 t96u): as ground flips
    // since Nov 18, a refusal only in a duct, a roof confirmed over him (FloorCrawlRoof).
    if (in.fresh && wall == game_swing::Surface::floor && in.floorDuct)
        return ductRoof;
    if (in.fresh && in.takeoff)
        return takeoff;
    return nullptr;
}

// Later sidestep reasons (Nov 13: floor-crawl flag named apart; wall / takeoff /
// a point jump under way / a web held).
inline const char* sidestepRest(const Input& in) {
    const auto wall = static_cast<game_swing::Surface>(in.wall);
    if (in.fresh && wall == game_swing::Surface::floor)
        return floorCrawlFlag;
    if (in.fresh && (wall == game_swing::Surface::game || wall == game_swing::Surface::wall))
        return wallOrCrawl;
    if (in.fresh && in.takeoff)
        return takeoff;
    if (in.pointJumpHold)
        return pointJumpTakeoff;
    if (in.fresh && in.webHeld)
        return webHeld;
    return nullptr;
}

// Later ground-flip reasons (duct roof only when confirmed; a wall still refuses;
// takeoff; a point jump or sidestep under way; a web held).
inline const char* groundFlipRest(const Input& in) {
    const auto wall = static_cast<game_swing::Surface>(in.wall);
    if (in.fresh && wall == game_swing::Surface::floor && in.floorDuct)
        return ductRoof;
    if (in.fresh && in.wall != 0 && wall != game_swing::Surface::floor)
        return wallOrWallCrawl;
    if (in.fresh && in.takeoff)
        return takeoff;
    if (in.pointJumpHold || in.sidestepHold || in.sidestepFired)
        return pointJumpOrSidestep;
    if (in.fresh && in.webHeld)
        return webHeld;
    return nullptr;
}


inline const char* pointJump(const Input& in) {
    if (const char* r = prefix(in))
        return r;
    if (const char* r = promptIf(in.claimed, Prompt::aOrB))
        return r;
    if (const char* r = ventOrLine(in.vent, in.onWebLine))
        return r;
    return pointJumpRest(in);
}

inline const char* sidestep(const Input& in) {
    if (const char* r = prefix(in))
        return r;
    if (const char* r = promptIf(in.claimed, Prompt::a))
        return r;
    if (const char* r = ventOrLine(in.vent, in.onWebLine))
        return r;
    return sidestepRest(in);
}

inline const char* groundFlip(const Input& in) {
    if (const char* r = prefix(in, true, true))
        return r;
    if (const char* r = promptIf(in.claimed, Prompt::a))
        return r;
    if (const char* r = ventOrLine(in.vent, in.onWebLine))
        return r;
    return groundFlipRest(in);
}

} // namespace spidy::move_block
