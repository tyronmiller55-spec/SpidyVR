// Shared blockedBy gates (move_block.hpp): each move matches a copy of the old
// chain in game_xr.cpp (point jump, sidestep, ground flip) for every input mix.
#include "spidy/move_block.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>

using spidy::move_block::Input;
using spidy::move_block::promptA;
using spidy::move_block::promptB;

namespace {
int passed = 0;

void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        std::exit(1);
    }
    ++passed;
}

bool same(const char* a, const char* b) {
    if (a == b)
        return true;
    if (!a || !b)
        return false;
    return std::strcmp(a, b) == 0;
}

// A copy of the point-jump chain in game_xr.cpp as of beta3z (before the helper).
const char* oldPointJump(const Input& in) {
    const char* blockedBy = nullptr;
    if (!in.hasExport)
        blockedBy = "no swing export";
    else if (!in.inPlay)
        blockedBy = "not in play";
    else if (in.phoneOpen || in.wheelOpen)
        blockedBy = "phone or wheel";
    else if (in.padLatched)
        blockedBy = "pad layer";
    else if (in.calibration)
        blockedBy = "calibration";
    else if (in.claimed & (promptA | promptB))
        blockedBy = "prompt";
    else if (in.vent)
        blockedBy = "vent";
    else if (in.onWebLine)
        blockedBy = "line";
    else if (in.fresh && !in.gameWallJump &&
             in.wall == static_cast<uint32_t>(spidy::game_swing::Surface::game))
        blockedBy = "game crawl";
    else if (in.fresh && in.wall == static_cast<uint32_t>(spidy::game_swing::Surface::floor) &&
             in.floorDuct)
        blockedBy = "the game's crawl in a duct (a roof over him)";
    else if (in.fresh && in.takeoff)
        blockedBy = "takeoff";
    return blockedBy;
}

// A copy of the sidestep chain in game_xr.cpp as of beta3z (before the helper).
const char* oldSidestep(const Input& in) {
    const char* blockedBy = nullptr;
    if (!in.hasExport)
        blockedBy = "no swing export";
    else if (!in.inPlay)
        blockedBy = "not in play";
    else if (in.phoneOpen || in.wheelOpen)
        blockedBy = "phone or wheel";
    else if (in.padLatched)
        blockedBy = "pad layer";
    else if (in.calibration)
        blockedBy = "calibration";
    else if (in.claimed & promptA)
        blockedBy = "prompt";
    else if (in.vent)
        blockedBy = "vent";
    else if (in.onWebLine)
        blockedBy = "line";
    else if (in.fresh && in.wall == static_cast<uint32_t>(spidy::game_swing::Surface::floor))
        blockedBy = "the game's floor-crawl flag (a vent, or a fight move's pose; off the game's ground)";
    else if (in.fresh && (in.wall == static_cast<uint32_t>(spidy::game_swing::Surface::game) ||
                          in.wall == static_cast<uint32_t>(spidy::game_swing::Surface::wall)))
        blockedBy = "on a wall or the game's crawl";
    else if (in.fresh && in.takeoff)
        blockedBy = "takeoff";
    else if (in.pointJumpHold)
        blockedBy = "point jump takeoff";
    else if (in.fresh && in.webHeld)
        blockedBy = "a web held";
    return blockedBy;
}

// A copy of the ground-flip chain in game_xr.cpp as of beta3z (before the helper).
const char* oldGroundFlip(const Input& in) {
    const char* blockedBy = nullptr;
    if (!in.hasExport)
        blockedBy = "no swing export";
    else if (!in.flipModeOn)
        blockedBy = "no flip mode on (the spin is the flips')";
    else if (!in.inPlay)
        blockedBy = "not in play";
    else if (in.phoneOpen || in.wheelOpen || in.padLatched || in.calibration)
        blockedBy = "phone, wheel, pad layer or calibration";
    else if (in.claimed & promptA)
        blockedBy = "prompt";
    else if (in.vent)
        blockedBy = "vent";
    else if (in.onWebLine)
        blockedBy = "line";
    else if (in.fresh && in.wall == static_cast<uint32_t>(spidy::game_swing::Surface::floor) &&
             in.floorDuct)
        blockedBy = "the game's crawl in a duct (a roof over him)";
    else if (in.fresh && in.wall != 0 &&
             in.wall != static_cast<uint32_t>(spidy::game_swing::Surface::floor))
        blockedBy = "on a wall or the game's wall crawl";
    else if (in.fresh && in.takeoff)
        blockedBy = "takeoff";
    else if (in.pointJumpHold || in.sidestepHold || in.sidestepFired)
        blockedBy = "a point jump or sidestep under way";
    else if (in.fresh && in.webHeld)
        blockedBy = "a web held";
    return blockedBy;
}

const char* label(const char* r) {
    return r ? r : "allowed";
}

void failMismatch(const char* move, const char* oldR, const char* newR, const Input& in, uint64_t bits) {
    std::fprintf(stderr,
                 "FAIL: %s old=%s new=%s bits=0x%llx wall=%u claimed=%u\n",
                 move, label(oldR), label(newR), static_cast<unsigned long long>(bits), in.wall,
                 in.claimed);
    std::exit(1);
}

Input fromBits(uint64_t bits, uint32_t wall) {
    Input in;
    in.hasExport = bits & 1;
    in.inPlay = bits & 2;
    in.phoneOpen = bits & 4;
    in.wheelOpen = bits & 8;
    in.padLatched = bits & 16;
    in.calibration = bits & 32;
    in.flipModeOn = bits & 64;
    const bool claimA = bits & 128;
    const bool claimB = bits & 256;
    in.claimed = (claimA ? promptA : 0) | (claimB ? promptB : 0);
    in.vent = bits & 512;
    in.onWebLine = bits & 1024;
    in.fresh = bits & 2048;
    in.gameWallJump = bits & 4096;
    in.floorDuct = bits & 8192;
    in.takeoff = bits & 16384;
    in.pointJumpHold = bits & 32768;
    in.sidestepHold = bits & 65536;
    in.sidestepFired = bits & 131072;
    in.webHeld = bits & 262144;
    in.wall = wall;
    return in;
}

} // namespace

int main() {
    using spidy::game_swing::Surface;
    const uint32_t walls[] = {static_cast<uint32_t>(Surface::none), static_cast<uint32_t>(Surface::wall),
                              static_cast<uint32_t>(Surface::game), static_cast<uint32_t>(Surface::floor)};

    // 19 flags (bits 0..18) x 4 surfaces. Each move is compared to its old chain.
    constexpr uint64_t combos = 1ull << 19;
    for (uint32_t wall : walls) {
        for (uint64_t bits = 0; bits < combos; ++bits) {
            const Input in = fromBits(bits, wall);
            const char* pjOld = oldPointJump(in);
            const char* pjNew = spidy::move_block::pointJump(in);
            if (!same(pjOld, pjNew))
                failMismatch("point jump", pjOld, pjNew, in, bits);
            const char* ssOld = oldSidestep(in);
            const char* ssNew = spidy::move_block::sidestep(in);
            if (!same(ssOld, ssNew))
                failMismatch("sidestep", ssOld, ssNew, in, bits);
            const char* gfOld = oldGroundFlip(in);
            const char* gfNew = spidy::move_block::groundFlip(in);
            if (!same(gfOld, gfNew))
                failMismatch("ground flip", gfOld, gfNew, in, bits);
        }
    }
    const int cases = static_cast<int>(combos * 4);
    // Three moves per case; record as checks so the count is visible.
    passed = cases * 3;
    std::printf("%d checks passed (%d input mixes x 3 moves, 4 surfaces)\n", passed, cases);
    return 0;
}
