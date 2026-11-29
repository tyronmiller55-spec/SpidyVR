// Rope-physics pull: the hanging slack must not write a taut game web's radial.
#include "spidy/rope_pull.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>

using spidy::Vec3;
using spidy::dot;
using spidy::length;
using spidy::rope_pull::easeToward;
using spidy::rope_pull::isTautSpan;
using spidy::rope_pull::nearlyTaut;
using spidy::rope_pull::tautLeave;
using spidy::rope_pull::tangential;
using spidy::rope_pull::tangentialFromWebs;

static int fails = 0;

static void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++fails;
    }
}

static bool near(float a, float b, float eps = 1e-4f) {
    return std::fabs(a - b) <= eps;
}

static bool nearV(Vec3 a, Vec3 b, float eps = 1e-4f) {
    return near(a.x, b.x, eps) && near(a.y, b.y, eps) && near(a.z, b.z, eps);
}

int main() {
    const Vec3 down{0, -2, 0};
    const Vec3 radial{0, 1, 0}; // body below an anchor: hold is above, body-hold is down, so radial is down... 
    // Convention: radial is hold toward body. If hold is (0,10,0) and body is (0,0,0), radial is (0,-1,0).
    const Vec3 rDown{0, -1, 0};
    const Vec3 along{1, 0, 0};

    // No taut web: the pull is unchanged.
    check(nearV(tangential(down, nullptr, 0), down), "no web: pull unchanged");
    Vec3 none{};
    check(nearV(tangential(down, &none, 0), down), "count 0: pull unchanged");

    // One taut web along Y: drop the downward part, keep a sideways fling.
    const Vec3 mixed = down + along * 3.f; // (3, -2, 0)
    const Vec3 one = tangential(mixed, &rDown, 1);
    check(nearV(one, along * 3.f), "one taut web: radial dropped, tangent kept");
    check(near(dot(one, rDown), 0.f), "one taut web: result is perpendicular to the radial");

    // A slack web does not own the radial (span is 1 m shorter than the length).
    const Vec3 body{0, 0, 0};
    const Vec3 holds[2] = {{0, 10, 0}, {0, 0, 0}};
    const float lengths[2] = {11.f, 0.f}; // span is 10, length 11: slack 1 m
    const bool bearing[2] = {true, false};
    check(nearV(tangentialFromWebs(mixed, body, holds, lengths, bearing), mixed),
          "slack web: pull unchanged");

    // Nearly taut (span == length): radial dropped.
    const float tautLen[2] = {10.f, 0.f};
    const Vec3 stripped = tangentialFromWebs(mixed, body, holds, tautLen, bearing);
    check(nearV(stripped, along * 3.f), "nearly taut: radial dropped");

    // Within nearlyTaut (4 mm short) still owns the radial.
    const float close[2] = {10.f + nearlyTaut - 1e-4f, 0.f};
    const Vec3 closePull = tangentialFromWebs(mixed, body, holds, close, bearing);
    check(nearV(closePull, along * 3.f), "within nearlyTaut: still taut");

    // Just slacker than nearlyTaut: left alone.
    const float loose[2] = {10.f + nearlyTaut + 1e-3f, 0.f};
    check(nearV(tangentialFromWebs(mixed, body, holds, loose, bearing), mixed),
          "past nearlyTaut: slack, pull unchanged");

    // Two taut webs at right angles: only the common tangent remains.
    const Vec3 hold2[2] = {{0, 10, 0}, {10, 0, 0}};
    const float twoLen[2] = {10.f, 10.f};
    const bool twoBear[2] = {true, true};
    const Vec3 both = Vec3{1, 1, 4}; // radial-Y, radial-X, and Z tangent
    const Vec3 kept = tangentialFromWebs(both, body, hold2, twoLen, twoBear);
    check(nearV(kept, Vec3{0, 0, 4}), "two taut webs: only the common tangent");

    // Parallel radials: same as one web.
    const Vec3 holdP[2] = {{0, 10, 0}, {0, 20, 0}};
    // body at origin: radials (0,-1,0) and (0,-1,0), lengths 10 and 20
    const float parLen[2] = {10.f, 20.f};
    const bool parBear[2] = {true, true};
    const Vec3 par = tangentialFromWebs(mixed, body, holdP, parLen, parBear);
    check(nearV(par, along * 3.f), "parallel taut webs: like one web");

    // A non-finite pull is zero, not passed through.
    check(nearV(tangential({NAN, 0, 0}, &rDown, 1), {}), "NaN pull: zero");

    // Hysteresis: once taut, a 2 cm gap still owns the radial; past tautLeave it does not.
    bool state[2] = {true, false};
    const float twoCm[2] = {10.f + 0.02f, 0.f}; // span 10, length 10.02: 2 cm slack
    check(isTautSpan(10.f, 10.f + 0.02f, true), "isTautSpan: 2 cm still taut after taut");
    check(!isTautSpan(10.f, 10.f + 0.02f, false), "isTautSpan: 2 cm is slack if it was not taut");
    check(!isTautSpan(10.f, 10.f + tautLeave + 0.001f, true), "isTautSpan: past tautLeave leaves taut");
    const Vec3 still = tangentialFromWebs(mixed, body, holds, twoCm, bearing, state);
    check(nearV(still, along * 3.f), "hysteresis: 2 cm slack still strips radial");
    check(state[0], "hysteresis: state stays taut at 2 cm");
    const float sixCm[2] = {10.f + tautLeave + 0.01f, 0.f};
    const Vec3 left = tangentialFromWebs(mixed, body, holds, sixCm, bearing, state);
    check(nearV(left, mixed), "hysteresis: past tautLeave, full pull");
    check(!state[0], "hysteresis: state leaves taut past tautLeave");
    // Entering still uses nearlyTaut (same as beta3v with no state).
    const float closeEnter[2] = {10.f + nearlyTaut - 1e-4f, 0.f};
    check(nearV(tangentialFromWebs(mixed, body, holds, closeEnter, bearing, state), along * 3.f),
          "hysteresis: enter at nearlyTaut");
    check(state[0], "hysteresis: state enters taut at nearlyTaut");

    // Ease toward zero does not snap in one 14 ms frame; after many frames it is gone.
    const Vec3 start{0, -2, 0};
    const Vec3 oneFrame = easeToward(start, {}, 0.014f, 0.08f);
    check(length(oneFrame) > 1.5f && length(oneFrame) < 2.f, "easeToward: one frame is not a snap");
    Vec3 eased = start;
    for (int i = 0; i < 20; ++i)
        eased = easeToward(eased, {}, 0.014f, 0.08f);
    check(length(eased) < 0.2f, "easeToward: ~280 ms is nearly at the target");
    check(nearV(easeToward(start, along, 0.f, 0.08f), along), "easeToward: dt 0 snaps to target");

    if (fails) {
        std::printf("%d checks failed\n", fails);
        return 1;
    }
    std::printf("ok 23 rope_pull checks\n");
    return 0;
}
