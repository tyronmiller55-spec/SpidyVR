#pragma once
// ROPE PHYSICS ON THE SWING: the hanging slack's pull (swing_line::Line::pull, m/s^2)
// is a force on the player. The game swing's taut / elastic web already owns the
// radial axis of each bearing, nearly-taut web (swing.cpp, after the body moves).
// Writing both made the body jitter between the path with the hanging-line pull
// and the path the swing would have taken without it (the owner's t71u, beta3t
// session: swing_rope_physics on at 50%, weight 100%, drag 50%, stable and taut
// under load on, elastic web 3). `tangential` drops the component along each taut
// web's radial (one web: the tangent plane; two webs: along their common tangent).
// A slack web (the span is shorter than its length by more than nearlyTaut, or,
// once it was taut, by more than tautLeave) does not own the radial, so that
// pull is left as it is. The trailing drag and the
// coil's fling along the arc are kept. Never writes view yaw. Portable, pure.
#include "spidy/math.hpp"
#include <cmath>

namespace spidy::rope_pull {

inline constexpr float nearlyTaut = .005f;
// Leave the taut set only once the span is this much shorter than the length (metres). Entering
// still uses nearlyTaut (5 mm). Without this, a web that hovers around the 5 mm edge flips
// full hanging pull on and off each frame (beta3v2, t74u).
inline constexpr float tautLeave = .05f;

// `radials[0..count)` are unit vectors from that web's hold toward the body, only
// for webs that are bearing and nearly taut. `count` is 0, 1 or 2.
inline Vec3 tangential(Vec3 pull, const Vec3* radials, int count) {
    if (!finite(pull))
        return {};
    if (!radials || count <= 0)
        return pull;
    if (count == 1) {
        const Vec3 r = radials[0];
        const float n = length(r);
        if (!(n > 1e-5f) || !finite(r))
            return pull;
        const Vec3 u = r / n;
        return pull - u * dot(pull, u);
    }
    const Vec3 a = radials[0], b = radials[1];
    const float na = length(a), nb = length(b);
    if (!(na > 1e-5f) || !finite(a))
        return tangential(pull, radials + 1, 1);
    if (!(nb > 1e-5f) || !finite(b))
        return tangential(pull, radials, 1);
    const Vec3 ua = a / na, ub = b / nb;
    const Vec3 axis = cross(ua, ub);
    const float m = length(axis);
    if (m > 1e-5f) {
        const Vec3 u = axis / m;
        return u * dot(pull, u);
    }
    return pull - ua * dot(pull, ua);
}

// Ease `current` toward `target` with time constant `tau` (the hanging pull's 80 ms ease).
// A non-finite either side is treated as zero. `dt` <= 0 or `tau` <= 0 snaps to the target.
inline Vec3 easeToward(Vec3 current, Vec3 target, float dt, float tau = .08f) {
    if (!finite(target))
        target = {};
    if (!finite(current))
        current = {};
    if (!(dt > 0) || !(tau > 0))
        return target;
    const Vec3 next = current + (target - current) * (1.f - std::exp(-dt / tau));
    return finite(next) ? next : Vec3{};
}

// A web is taut enough to own its radial. `wasTaut` is last step's flag (false if none):
// enter at nearlyTaut, leave only past tautLeave.
inline bool isTautSpan(float dist, float length, bool wasTaut = false) {
    if (!(dist > 1e-5f) || !std::isfinite(dist) || !std::isfinite(length))
        return false;
    return dist >= length - (wasTaut ? tautLeave : nearlyTaut);
}

// `holds` / `lengths` / `bearing` are left and right (index 0 and 1). A bearing
// web whose current span is at least its length minus nearlyTaut owns its radial.
// When `tautState` is given (per hand, 0/1), it is the Schmitt latch: updated here.
// When it is null, each call uses only nearlyTaut (the beta3v one-shot test).
inline Vec3 tangentialFromWebs(Vec3 pull, Vec3 body, const Vec3 holds[2], const float lengths[2],
                               const bool bearing[2], bool tautState[2] = nullptr) {
    if (!finite(pull) || !finite(body) || !holds || !lengths || !bearing)
        return finite(pull) ? pull : Vec3{};
    Vec3 radials[2]{};
    int count = 0;
    for (int i = 0; i < 2; ++i) {
        if (!bearing[i] || !finite(holds[i]) || !std::isfinite(lengths[i])) {
            if (tautState)
                tautState[i] = false;
            continue;
        }
        const Vec3 delta = body - holds[i];
        const float dist = length(delta);
        const bool was = tautState ? tautState[i] : false;
        const bool taut = isTautSpan(dist, lengths[i], was);
        if (tautState)
            tautState[i] = taut;
        if (!taut)
            continue;
        radials[count++] = delta / dist;
    }
    return tangential(pull, radials, count);
}

} // namespace spidy::rope_pull
