// SIDE FLIPS ON A HELD A (ground_flip.hpp TapTrigger::sideHold, beta3z+; the owner, Dec 4 t172s1080): the held-A
// release window, that a quick tap and the charged leap are never touched, the no-steal cases (B, Y+X, the point jump
// chord, blocks), and that off is beta3z's tap exactly (a copy of the old trigger is the reference).
#include "spidy/game_pad.hpp"
#include "spidy/ground_flip.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>

using namespace spidy::ground_flip;
namespace {
int passed = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        std::exit(1);
    }
    ++passed;
}

// ---- The beta3z TapTrigger, copied (the reference for "off equals beta3z") ----
namespace ref {
using spidy::ground_flip::Kind;
using spidy::ground_flip::Deny;
struct RefTapParams {
    float deflect = .8f, steadySeconds = .15f, tapSeconds = .18f, maxSpeed = 3.f;
    float sideMinDegrees = 55, sideMaxDegrees = 100;
    float cooldownSeconds = .6f;
    float straightDegrees = 25, straightMaxSpeed = 2.f;
    float backSoftMin = .3f, backSoftMax = .5f; // HYBRID's rear snap fires at 0.5 (hybrid_movement::snapTilt)
};
class RefTapTrigger {
  public:
    struct Input {
        float seconds{};
        bool stickValid{};
        float stickX{}, stickY{}; // the left stick (x right, y ahead)
        bool a{}, b{}, legs{};
        bool ground{}, blocked{};
        float speed{}; // horizontal, m/s (NaN: refused)
        bool sides = true, straight = true; // DIRECTIONAL FLIPS: side taps; forward and back taps
        bool rearSnap{}, snapHeld{};        // HYBRID's rear snap live; it has snapped and holds (see above)
    };
    struct Out {
        Kind fire = Kind::none;
        bool a{};       // A to pass on
        bool late{};    // this A is a held-back press let go on to the game (held past tapSeconds)
        bool waiting{}; // an A is held back to see whether it is a tap
        Deny denied = Deny::none;
        float speed{};
        float limit{}; // F4: the speed limit this tap's side had (m/s)
    };
    Out update(const Input& in, const RefTapParams& p) {
        Out out;
        const float dt = std::isfinite(in.seconds) ? std::clamp(in.seconds, 0.f, .1f) : 0.f;
        clock_ += dt;
        Kind side = Kind::none; // the held direction (any of the four)
        if (in.stickValid && std::isfinite(in.stickX) && std::isfinite(in.stickY)) {
            const float tilt = std::hypot(in.stickX, in.stickY);
            const float off = std::atan2(std::abs(in.stickX), in.stickY) * 57.29578f; // 0 ahead, 180 behind
            if (in.sides && tilt >= p.deflect && off >= p.sideMinDegrees && off <= p.sideMaxDegrees)
                side = in.stickX > 0 ? Kind::right : Kind::left;
            else if (in.straight && tilt >= p.deflect && off <= p.straightDegrees)
                side = Kind::front;
            else if (in.straight && off >= 180 - p.straightDegrees && !in.snapHeld &&
                     (in.rearSnap ? tilt >= p.backSoftMin && tilt < p.backSoftMax : tilt >= p.deflect))
                side = Kind::back;
        }
        steady_ = side != Kind::none && side == side_ ? steady_ + dt : 0.f;
        side_ = side;
        const bool rising = in.a && !aWas_;
        aWas_ = in.a;
        if (consuming_) {
            if (!in.a)
                consuming_ = false;
            return out;
        }
        if (pending_ != Kind::none) {
            pendingAge_ += dt;
            if (!in.a) { // let go of in time: the tap
                out.fire = pending_;
                pending_ = Kind::none;
                lastFire_ = clock_;
                return out;
            }
            if (pendingAge_ > p.tapSeconds + 1e-5f) { // held: the game's jump after all
                pending_ = Kind::none;
                out.a = out.late = true;
                return out;
            }
            out.waiting = true;
            return out;
        }
        out.a = in.a;
        if (!rising || !in.ground || side == Kind::none || steady_ < p.steadySeconds - 1e-5f)
            return out;
        out.speed = in.speed;
        out.limit = side == Kind::front || side == Kind::back ? p.straightMaxSpeed : p.maxSpeed;
        if (in.blocked)
            out.denied = Deny::blocked;
        else if (in.legs)
            out.denied = Deny::legs;
        else if (in.b)
            out.denied = Deny::b;
        else if (!(in.speed <= out.limit))
            out.denied = Deny::moving;
        else if (lastFire_ >= 0 && clock_ - lastFire_ < p.cooldownSeconds)
            out.denied = Deny::cooldown;
        if (out.denied != Deny::none)
            return out;
        pending_ = side;
        pendingAge_ = 0;
        out.a = false;
        out.waiting = true;
        return out;
    }
    void refused() {
        lastFire_ = -1;
    }

  private:
    float clock_{}, steady_{}, pendingAge_{}, lastFire_ = -1;
    Kind side_ = Kind::none, pending_ = Kind::none;
    bool aWas_{}, consuming_{};
};

} // namespace ref

constexpr float dt = 1.f / 90.f;
TapParams on() {
    TapParams p;
    p.sideHold = true;
    return p;
}
TapTrigger::Input base(float stickX = 1.f, float stickY = 0.f) {
    TapTrigger::Input in;
    in.seconds = dt;
    in.stickValid = true;
    in.stickX = stickX;
    in.stickY = stickY;
    in.ground = true;
    in.speed = 0.f;
    return in;
}
// Steady the stick for steadySeconds with A up.
void settle(TapTrigger& t, const TapParams& p, float x = 1.f, float y = 0.f) {
    auto in = base(x, y);
    for (int i = 0; i < 20; ++i)
        t.update(in, p);
}
struct Run {
    Kind fire = Kind::none;
    bool cancelLeap{}, held{}, expired{}, anyHoldBack{}, aAlwaysThrough = true, holding{};
    int frames = 0;
    Deny denied = Deny::none;
};
// Press A, hold it for `seconds` (frames of dt), release, then a few frames. `mid` may change an input on a frame.
template <class F>
Run press(TapTrigger& t, const TapParams& p, float seconds, F mid, float x = 1.f, float y = 0.f) {
    Run r;
    const int n = static_cast<int>(std::lround(seconds / dt));
    for (int i = 0; i <= n + 3; ++i) {
        auto in = base(x, y);
        in.a = i >= 0 && i < n; // frames 0..n-1 held, then released
        mid(i, in);
        const auto o = t.update(in, p);
        if (o.fire != Kind::none) {
            r.fire = o.fire;
            r.cancelLeap = o.cancelLeap;
            r.held = o.held;
        }
        r.expired = r.expired || o.expired;
        r.holding = r.holding || o.holding;
        r.denied = o.denied != Deny::none ? o.denied : r.denied;
        if (o.waiting && !o.holding)
            r.anyHoldBack = true;
        if (in.a && !o.a && !o.waiting)
            r.aAlwaysThrough = false;
        if (in.a && !o.a && o.waiting)
            r.aAlwaysThrough = false;
        ++r.frames;
    }
    return r;
}
auto none = [](int, TapTrigger::Input&) {};
} // namespace

int main() {
    const TapParams p = on();
    check(!TapParams{}.sideHold, "off by default in TapParams (beta3z's tap)");
    check(p.holdMinSeconds == .25f && p.holdMaxSeconds == .5f, "the window: 0.25 to 0.5 s");
    check(spidy::game_pad::ChargeJump::tapSeconds == .18f && spidy::game_pad::ChargeJump::quickTapSeconds == .1f,
          "the leap's charge start the window is told apart by (0.18 s, 0.1 s with EARLY JUMP)");

    // The window.
    for (Kind side : {Kind::right, Kind::left}) {
        const float x = side == Kind::right ? 1.f : -1.f;
        for (float hold : {.26f, .3f, .4f, .49f}) {
            TapTrigger t;
            settle(t, p, x);
            const Run r = press(t, p, hold, none, x);
            check(r.fire == side, "A held 0.26-0.49 s and let go: the side flip that way");
            check(r.cancelLeap && r.held, "the flip takes the held A and ends its leap unsent");
            check(r.aAlwaysThrough && !r.anyHoldBack, "A is never held back: it goes on as it is held");
        }
        for (float hold : {.05f, .1f, .15f, .2f, .23f}) {
            TapTrigger t;
            settle(t, p, x);
            const Run r = press(t, p, hold, none, x);
            check(r.fire == Kind::none && !r.cancelLeap, "a tap (under 0.25 s) is no flip");
            check(r.aAlwaysThrough && !r.anyHoldBack, "a tap is never delayed: A goes on every frame as pressed");
        }
        for (float hold : {.56f, .7f, 1.f, 2.f}) {
            TapTrigger t;
            settle(t, p, x);
            const Run r = press(t, p, hold, none, x);
            check(r.fire == Kind::none && !r.cancelLeap, "A held past 0.5 s: the leap/jump, no flip");
            check(r.expired, "the late hold is reported once");
            check(r.aAlwaysThrough, "A goes on while held past the window");
        }
    }
    // The press's own frame passes A at once.
    {
        TapTrigger t;
        settle(t, p);
        auto in = base();
        in.a = true;
        const auto o = t.update(in, p);
        check(o.a && o.holding && !o.waiting, "the press frame: A goes on, the hold only counted");
    }

    // No steal: B, Y+X, the point jump chord, blocks, not steady, moving, no stick, not on the ground.
    {
        TapTrigger t;
        settle(t, p);
        const Run r = press(t, p, .3f, [](int, TapTrigger::Input& in) { in.b = true; });
        check(r.fire == Kind::none && r.denied == Deny::b, "B down at the press: no flip (the dodge/point jump chord)");
        check(r.aAlwaysThrough, "...and A goes on");
    }
    {
        TapTrigger t;
        settle(t, p);
        const Run r = press(t, p, .3f, [](int i, TapTrigger::Input& in) { in.b = i >= 6; });
        check(r.fire == Kind::none, "B pressed while A is held (A then B, the chord): the flip is dropped");
    }
    {
        TapTrigger t;
        settle(t, p);
        const Run r = press(t, p, .3f, [](int, TapTrigger::Input& in) { in.legs = true; });
        check(r.fire == Kind::none && r.denied == Deny::legs, "Y+X legs engaged at the press: no flip");
    }
    {
        TapTrigger t;
        settle(t, p);
        const Run r = press(t, p, .3f, [](int i, TapTrigger::Input& in) { in.legs = i >= 8; });
        check(r.fire == Kind::none, "Y+X engaged while A is held: the flip is dropped");
    }
    {
        TapTrigger t;
        settle(t, p);
        const Run r = press(t, p, .3f, [](int i, TapTrigger::Input& in) { in.chord = i >= 4; });
        check(r.fire == Kind::none, "a point jump chord charging: the flip stands aside");
    }
    {
        TapTrigger t;
        settle(t, p);
        const Run r = press(t, p, .3f, [](int, TapTrigger::Input& in) { in.blocked = true; });
        check(r.fire == Kind::none && r.denied == Deny::blocked, "blocked at the press: no flip");
    }
    {
        TapTrigger t;
        settle(t, p);
        const Run r = press(t, p, .3f, [](int i, TapTrigger::Input& in) { in.blocked = i >= 10; });
        check(r.fire == Kind::none, "blocked while A is held (a takeoff, a sidestep): dropped");
    }
    {
        TapTrigger t;
        settle(t, p);
        const Run r = press(t, p, .3f, [](int i, TapTrigger::Input& in) { in.ground = i < 12; });
        check(r.fire == Kind::none, "off the ground while A is held: dropped");
    }
    {
        TapTrigger t; // stick just pushed: not steady
        const Run r = press(t, p, .3f, none);
        check(r.fire == Kind::none && !r.holding, "a stick only just pushed has not held 0.15 s: a plain jump");
    }
    {
        TapTrigger t;
        settle(t, p);
        const Run r = press(t, p, .3f, [](int, TapTrigger::Input& in) { in.speed = 4.f; });
        check(r.fire == Kind::none && r.denied == Deny::moving, "moving over 3 m/s: no flip, as the tap");
    }
    {
        TapTrigger t;
        settle(t, p, 0.f, 0.f); // no stick
        const Run r = press(t, p, .3f, none, 0.f, 0.f);
        check(r.fire == Kind::none && !r.holding, "no stick held: nothing (the leap is ChargeJump's alone)");
    }
    {
        TapTrigger t;
        settle(t, p);
        const Run r = press(t, p, .3f, [](int i, TapTrigger::Input& in) { if (i >= 5) in.stickX = 0.f, in.stickY = 1.f; });
        check(r.fire == Kind::none, "the stick leaves the side band while A is held: dropped");
    }
    {
        TapTrigger t; // the thumb comes off with the finger: the release frame's stick is not asked
        settle(t, p);
        const int n = static_cast<int>(std::lround(.3f / dt));
        const Run r = press(t, p, .3f, [n](int i, TapTrigger::Input& in) { if (i >= n) in.stickX = 0.f; });
        check(r.fire == Kind::right, "the stick let go on the release frame still flips");
    }
    {
        TapTrigger t; // cooldown
        settle(t, p);
        check(press(t, p, .3f, none).fire == Kind::right, "first flip");
        const Run r = press(t, p, .3f, none);
        check(r.fire == Kind::none && r.denied == Deny::cooldown, "a second flip inside 0.6 s: cooldown");
    }
    {
        TapTrigger t; // refused() clears the cooldown, as the tap
        settle(t, p);
        press(t, p, .3f, none);
        t.refused();
        check(press(t, p, .3f, none).fire == Kind::right, "refused() clears the cooldown");
    }

    // Forward and back stay taps (A held back, fires on the quick release).
    for (float y : {1.f, -1.f}) {
        TapTrigger t;
        settle(t, p, 0.f, y);
        const Run r = press(t, p, .1f, none, 0.f, y);
        check(r.fire == (y > 0 ? Kind::front : Kind::back) && !r.held && !r.cancelLeap,
              "forward / back flips stay A taps with the held-A switch on");
        check(r.anyHoldBack, "...with A held back as before");
        TapTrigger u;
        settle(u, p, 0.f, y);
        const Run held = press(u, p, .3f, none, 0.f, y);
        check(held.fire == Kind::none, "forward / back held A: the game's jump (late), not a flip");
    }
    // Where ChargeJump cannot hold A (holdOk false), the side flip is the tap of beta3z.
    {
        TapTrigger t;
        settle(t, p);
        const Run r = press(t, p, .1f, [](int, TapTrigger::Input& in) { in.holdOk = false; });
        check(r.fire == Kind::right && !r.held && !r.cancelLeap, "holdOk false: the A tap flips, as beta3z");
        TapTrigger u;
        settle(u, p);
        const Run h = press(u, p, .3f, [](int, TapTrigger::Input& in) { in.holdOk = false; });
        check(h.fire == Kind::none, "holdOk false: a held A is a jump, not a flip");
    }

    // OFF is beta3z: the same randomized inputs through the copy of the old trigger and the new one (sideHold off).
    {
        uint32_t seed = 12345;
        auto rnd = [&seed] {
            seed = seed * 1664525u + 1013904223u;
            return static_cast<float>((seed >> 8) & 0xffff) / 65535.f;
        };
        ref::RefTapTrigger old;
        TapTrigger now;
        const ref::RefTapParams rp;
        const TapParams np; // sideHold false
        int fires = 0, waits = 0;
        float x = 1.f, y = 0.f;
        bool a = false;
        for (int i = 0; i < 400000; ++i) {
            if (rnd() < .02f) {
                const int pick = static_cast<int>(rnd() * 6);
                x = pick == 0 ? 1.f : pick == 1 ? -1.f : pick == 2 ? 0.f : pick == 3 ? .5f : pick == 4 ? .1f : -.9f;
                y = pick == 2 ? 1.f : pick == 3 ? -.8f : rnd() * .3f - .15f;
            }
            if (rnd() < (a ? .08f : .03f))
                a = !a;
            ref::RefTapTrigger::Input ri;
            TapTrigger::Input ni;
            ri.seconds = ni.seconds = dt;
            ri.stickValid = ni.stickValid = rnd() > .02f;
            ri.stickX = ni.stickX = x;
            ri.stickY = ni.stickY = y;
            ri.a = ni.a = a;
            ri.b = ni.b = rnd() < .05f;
            ri.legs = ni.legs = rnd() < .03f;
            ri.ground = ni.ground = rnd() > .1f;
            ri.blocked = ni.blocked = rnd() < .03f;
            ri.speed = ni.speed = rnd() * 5.f;
            ri.rearSnap = ni.rearSnap = rnd() < .5f;
            ri.snapHeld = ni.snapHeld = rnd() < .1f;
            ni.chord = rnd() < .05f; // ignored with sideHold off
            ni.holdOk = rnd() < .5f; // ignored with sideHold off
            const auto ro = old.update(ri, rp);
            const auto no = now.update(ni, np);
            fires += ro.fire != ref::Kind::none;
            waits += ro.waiting;
            check(static_cast<int>(ro.fire) == static_cast<int>(no.fire) && ro.a == no.a && ro.late == no.late &&
                      ro.waiting == no.waiting && static_cast<int>(ro.denied) == static_cast<int>(no.denied) &&
                      ro.speed == no.speed && ro.limit == no.limit,
                  "off: the new trigger matches beta3z's on every frame");
            check(!no.holding && !no.cancelLeap && !no.held && !no.expired, "off: no held-A outputs");
        }
        check(fires > 200 && waits > 500, "the off comparison saw flips and waits");
    }

    // With ChargeJump (the leap): a tap, the flip's hold, a long hold and no stick, side stick held.
    {
        using spidy::game_pad::ChargeJump;
        struct Result {
            int gameAFrames = 0; // frames the game's A went out
            uint32_t leaps = 0;
            uint32_t flips = 0;
            bool pulse = false;
        };
        auto drive = [&](float holdSeconds, float stickX, bool sideHold, int early) {
            TapTrigger t;
            ChargeJump cj;
            cj.earlyJump(early);
            TapParams tp = on();
            tp.sideHold = sideHold;
            Result res;
            auto frame = [&](bool a) {
                auto in = base(stickX, 0.f);
                in.a = a;
                const auto o = t.update(in, tp);
                if (o.cancelLeap)
                    cj.consume();
                if (o.fire != Kind::none)
                    ++res.flips;
                const auto k = cj.update(dt, o.a, true);
                if (k.jump)
                    ++res.gameAFrames;
            };
            for (int i = 0; i < 20; ++i)
                frame(false);
            const int n = static_cast<int>(std::lround(holdSeconds / dt));
            for (int i = 0; i < n; ++i)
                frame(true);
            for (int i = 0; i < 30; ++i)
                frame(false);
            res.leaps = cj.leaps();
            return res;
        };
        for (int early : {0, 1}) {
            // A quick tap with the side stick held: the game's jump pulse goes out, no flip, no leap.
            const auto tap = drive(.08f, 1.f, true, early);
            check(tap.flips == 0 && tap.leaps == 0 && tap.gameAFrames > 0, "tap + side stick: the jump, as with no flip");
            const auto tapOff = drive(.08f, 1.f, false, early);
            check(tapOff.gameAFrames == 0 && tapOff.flips == 1, "off: the tap flips and the game gets no A (beta3z)");
        }
        // Held 0.3 s: the flip; ChargeJump's leap is ended unsent and the game never got A.
        for (int early : {0, 1}) {
            const auto fl = drive(.3f, 1.f, true, early);
            check(fl.flips == 1 && fl.leaps == 0 && fl.gameAFrames == 0,
                  "A held 0.3 s + side stick: one flip, no leap, no A to the game");
            // Held 0.7 s: the leap is ChargeJump's, untouched; no flip.
            const auto leap = drive(.7f, 1.f, true, early);
            check(leap.flips == 0 && leap.leaps == 1 && leap.gameAFrames == 0,
                  "A held 0.7 s + side stick: the charged leap, no flip");
            // No stick: the leap at 0.3 s is ChargeJump's, whatever the switch.
            const auto stickless = drive(.3f, 0.f, true, early);
            const auto stickOff = drive(.3f, 0.f, false, early);
            check(stickless.leaps == 1 && stickless.flips == 0 && stickless.leaps == stickOff.leaps &&
                      stickless.gameAFrames == stickOff.gameAFrames,
                  "no stick: a 0.3 s hold is the leap, the same with the switch on or off");
            // Forward stick: a plain hold is never a flip here (taps only).
        }
        // The window edge where the leap would be the shortest: just over 0.25 s is the flip, just under is the jump.
        check(drive(.24f, 1.f, true, 1).flips == 0 && drive(.27f, 1.f, true, 1).flips == 1, "the 0.25 s edge");
    }

    std::printf("%d checks passed\n", passed);
    return 0;
}
