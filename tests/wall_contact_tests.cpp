// WALL CONTACT (wall_contact.hpp, 0.8.8-na-beta4.6, revision 36): the run caught on the stick in the wall's
// plane (any direction; B1.1), the catch sliders, the 250 ms release and crossfade, brakes that never stick
// (he sticks when the slide stops), the friction cap, and off as beta4.5.2. Portable: no Windows, no game.
#include "spidy/game_swing.hpp"
#include "spidy/swing.hpp"
#include "spidy/wall_contact.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>

using namespace spidy;
using wall_contact::State;
namespace {
int passed = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        std::exit(1);
    }
    ++passed;
}
// A block from x = 5 to 15: its face at x = 5 looks down -x (wall_feel_tests' Building).
struct Building : World {
    Vec3 low{5, 0, -200}, high{15, 300, 200};
    std::optional<RayHit> raycast(Vec3 o, Vec3 d, float distance) const override {
        const float from[3]{o.x, o.y, o.z}, way[3]{d.x, d.y, d.z}, lo[3]{low.x, low.y, low.z},
            hi[3]{high.x, high.y, high.z};
        float enter = 0, leave = distance, normal[3]{};
        for (int axis = 0; axis < 3; ++axis) {
            if (std::abs(way[axis]) < 1e-8f) {
                if (from[axis] < lo[axis] || from[axis] > hi[axis])
                    return {};
                continue;
            }
            float first = (lo[axis] - from[axis]) / way[axis], second = (hi[axis] - from[axis]) / way[axis];
            float out = -1;
            if (first > second) {
                std::swap(first, second);
                out = 1;
            }
            if (first > enter) {
                enter = first;
                normal[0] = normal[1] = normal[2] = 0;
                normal[axis] = out;
            }
            leave = std::min(leave, second);
            if (enter > leave)
                return {};
        }
        if (enter <= 0)
            return {};
        return RayHit{o + d * enter, {normal[0], normal[1], normal[2]}, 7, true};
    }
    MoveResult sweep(Vec3, Vec3 to, float) const override {
        return {to, {}, false};
    }
    bool exists(std::uint64_t id) const override {
        return id == 7;
    }
};
SwingConfig walled() {
    SwingConfig c;
    c.walls = true;
    return c;
}
constexpr float dt = 1.f / 60;
struct WallRig {
    Building w;
    Swing s{walled()};
    Input in;
    Body body{{3.5f, 100, 0}, {10, 0, -10}, false};
    void advance(int frames = 1) {
        for (int i = 0; i < frames; ++i) {
            const auto motion = s.predictNativeStep(dt, in, w, body);
            check(motion.valid, "a prediction failed");
            body = {motion.target, motion.velocity, false};
        }
    }
    void onWall(bool contact) {
        s.wallGripToStick(true, 50);
        s.wallRunPush(true, 250); // the owner's beta4.5.2 settings: WALL RUN PUSH on
        s.stickyPalms(true, 100);
        s.wallContact(contact, 0, 0);
        for (int i = 0; i < 30 && !s.wall().on; ++i)
            advance();
        check(s.wall().on && !s.wall().stuck, "the wall did not take the body, sliding");
    }
    void hand(int i, float squeeze) {
        auto& h = in.hands[i];
        h.tracked = true;
        h.aim.orientation = arc({0, 0, -1}, {1, 0, 0});
        h.gripRelativeToHead = {.4f, 0, 0};
        h.wallGrip = squeeze;
        h.wallPosition = {4.95f, body.position.y, body.position.z};
    }
};
wall_contact::In sliding(float stick, float speed = 5) {
    wall_contact::In in;
    in.on = true;
    in.stick = stick;
    in.speed = speed;
    in.dt = dt;
    return in;
}
} // namespace

int main() {
    const Vec3 n{-1, 0, 0}; // the face at x = 5 looks down -x
    // 1. The stick in the wall's plane: every direction counts (B1.1: stand_on_walls' stick is already in the
    // plane, so its part into the wall was always ~0).
    check(std::abs(wall_contact::stickInPlane({0, 0, -1}, n) - 1) < 1e-4f, "along the wall counts");
    check(std::abs(wall_contact::stickInPlane({0, 1, 0}, n) - 1) < 1e-4f, "up the wall counts");
    check(std::abs(wall_contact::stickInPlane({0, -.6f, 0}, n) - .6f) < 1e-4f, "down the wall counts");
    const Vec3 into = wall_contact::stickPlane({1, 0, 0}, n);
    check(std::abs(into.y - 1) < 1e-4f && std::abs(into.x) < 1e-4f, "into the wall goes up it (wallRun's map)");
    check(-dot(Vec3{0, 0, -1}, n) < wall_feel::pushInto, "the old rule saw no push along the wall (B1.1)");
    check(wall_contact::stickInPlane({NAN, 0, 0}, n) == 0, "a bad stick is none");

    // 2. The machine: defaults catch at once at any speed; the release holds 250 ms; the blend takes 250 ms.
    {
        wall_contact::Machine m;
        auto o = m.update(sliding(0));
        check(o.state == State::slide, "on the wall: a slide");
        o = m.update(sliding(.1f));
        check(o.state == State::slide, "inside the 0.2 deadzone: still a slide");
        o = m.update(sliding(.5f, 0));
        check(o.caught && o.state == State::run, "any stick hold, any speed (0 / 0): caught at once");
        int frames = 1;
        for (; frames < 60 && m.blend() < 1; ++frames)
            m.update(sliding(.5f));
        check(std::abs(frames * dt - wall_contact::blendSeconds) <= 1.5f * dt, "the crossfade takes ~250 ms");
        int held = 0;
        for (; held < 60; ++held) {
            o = m.update(sliding(0));
            if (o.dropped)
                break;
        }
        check(std::abs((held + 1) * dt - wall_contact::releaseSeconds) <= 1.5f * dt,
              "let go, the run holds ~250 ms before the slide");
        check(m.catches() == 1 && m.drops() == 1, "the counts");
        o = m.update(sliding(.5f));
        check(o.state == State::run, "caught again");
        m.update(sliding(0));
        o = m.update(sliding(.5f));
        check(o.state == State::run && !o.dropped, "a short let-go keeps the run");
        wall_contact::In stuck = sliding(0);
        stuck.stuck = true;
        check(m.update(stuck).state == State::stuck && m.blend() == 0, "stuck");
        wall_contact::In off;
        check(m.update(off).state == State::none && m.catches() == 2, "off the wall: none, counts kept");
    }
    // The sliders: the hold and the slide's speed.
    {
        wall_contact::Machine m;
        auto in = sliding(.8f, 3);
        in.catchHold = .2f;
        int frames = 0;
        for (; frames < 60 && !m.update(in).caught; ++frames) {
        }
        check(std::abs(frames * dt - .2f) <= 1.5f * dt, "the catch hold waits its time");
        wall_contact::Machine s;
        auto slow = sliding(.8f, 2);
        slow.catchSpeed = 4;
        for (int i = 0; i < 30; ++i)
            check(!s.update(slow).caught, "under the catch speed: no catch");
        slow.speed = 4.5f;
        check(s.update(slow).caught, "at the catch speed: caught");
        check(wall_contact::catchHoldMaxMs == 500 && wall_contact::catchSpeedMaxCms == 1000, "the slider ranges");
    }
    // 3. Friction: summed, capped at the strongest single term (the WALL BRAKE's 32 m/s^2).
    {
        wall_contact::Friction f{4.9f, 30, 20};
        check(f.total() == wall_contact::frictionCap && wall_contact::frictionCap == 32.f, "the sum is capped");
        wall_contact::Friction g{4.9f, 0, 0};
        check(std::abs(g.total() - 4.9f) < 1e-5f && !g.handBrake(), "the wall's own friction is no hand brake");
        check(wall_contact::brake({0, -3, 0}, 32, 1).y == 0, "a brake never reverses the slide");
        check(std::abs(wall_contact::brake({0, -3, 0}, 6, .25f).y + 1.5f) < 1e-4f, "the brake's step");
        check(wall_contact::palmDrag({0, -4, 0}, n, {}, 1, 1) == 16.f, "a still palm's drag (4/s x 4 m/s)");
    }
    // 4. On a simulated wall.
    // The stick along the wall (in the plane) catches the run and the body runs along it, not falling.
    {
        WallRig r;
        r.onWall(true);
        r.advance(20);
        check(r.body.velocity.y < -1, "the slide slid first");
        r.in.move = {0, 0, -1};
        r.advance(30);
        check(r.s.wallContactState() == State::run && std::abs(r.s.wallRunBlend() - 1) < 1e-4f,
              "along the wall: the run caught");
        check(r.s.wallRunCatches() == 1 && r.s.wallStickInPlane() > .9f, "counted, the stick in the plane");
        check(r.body.velocity.z < -3 && r.body.velocity.y > -1, "the run goes along the wall");
        r.in.move = {};
        r.advance(10);
        check(r.s.wallContactState() == State::run, "let go 167 ms: still the run");
        r.advance(10);
        check(r.s.wallContactState() == State::slide && r.s.wallRunDrops() == 1, "let go 333 ms: a slide");
        r.advance(40);
        check(r.body.velocity.y < -1 && !r.s.wall().stuck, "and he slides again");
        // Off (beta4.5.2): the same stick along the wall catches nothing.
        WallRig off;
        off.onWall(false);
        off.advance(20);
        off.in.move = {0, 0, -1};
        off.advance(30);
        check(off.s.wallRunBlend() == 0 && off.body.velocity.y < -1, "off: along the wall is no run (B1.1)");
    }
    // A squeeze on the wall is a brake: the slide slows, he is not stuck at once, and sticks once it stops.
    {
        WallRig r;
        r.onWall(true);
        r.advance(30);
        const float before = length(Vec3{0, r.body.velocity.y, r.body.velocity.z});
        check(before > 2, "a slide to brake");
        r.hand(1, 1);
        r.advance();
        check(!r.s.wall().stuck, "a squeeze did not stick at once");
        bool stuck = false;
        int frames = 0;
        float last = before;
        bool slowing = true;
        for (; frames < 120 && !stuck; ++frames) {
            r.hand(1, 1);
            r.advance();
            stuck = r.s.wall().stuck;
            const float now = length(Vec3{0, r.body.velocity.y, r.body.velocity.z});
            if (!stuck)
                slowing &= now <= last + 1e-3f;
            last = now;
        }
        check(slowing, "the brake slowed the slide every frame");
        check(stuck && frames > 3, "he stuck when the slide stopped, not on the squeeze");
        check(r.s.wallContactState() == State::stuck, "the machine says stuck");
        // Off: beta4.5.2's squeeze sticks at once.
        WallRig off;
        off.onWall(false);
        off.advance(30);
        off.hand(1, 1);
        off.advance();
        check(off.s.wall().stuck, "off: the squeeze sticks at once (beta4.5.2)");
    }
    // An open palm only brakes: one still palm slows a slide and never sticks him by itself.
    {
        WallRig r;
        r.onWall(true);
        r.advance(30);
        const float before = r.body.velocity.y;
        for (int i = 0; i < 60; ++i) {
            r.hand(0, 0);
            r.advance();
        }
        check(r.s.stickyPalmHands() == 1u, "the palm touched");
        check(r.body.velocity.y > before && !r.s.wall().stuck, "the palm slowed the slide and did not stick him");
        check(r.s.wallContactFriction() <= wall_contact::frictionCap, "the friction stayed under the cap");
    }
    // The ask: version 3 carries the switch and the catch; the live account is version 2.
    {
        game_swing::WallStickAsk a;
        a.flags = 31;
        a.catchHoldMs = 500;
        a.catchSpeedCms = 1000;
        check(game_swing::validWallStick(a), "a version 3 ask with WALL CONTACT was refused");
        a.catchHoldMs = 501;
        check(!game_swing::validWallStick(a), "a catch hold past 500 ms was taken");
        a.catchHoldMs = 0;
        a.version = 2;
        check(!game_swing::validWallStick(a), "a version 2 ask with the version 3 switch was taken");
        check(game_swing::WallStickLive{}.version == 2 && sizeof(game_swing::WallStickLive) == 56, "the live v2");
    }
    std::printf("wall_contact: %d checks passed\n", passed);
    return EXIT_SUCCESS;
}
