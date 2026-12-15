// POINT-JUMP PERCH (point_jump_perch.hpp, 0.8.8-na-beta4.6, revision 36): the takeoff wait, the watcher that
// hands a still perch on SpidyVR's hold to the game's perch, the wall face it leaves alone, and the diag owner.
#include "spidy/point_jump_perch.hpp"
#include <cstdio>
#include <string_view>
#include <cstdlib>

using namespace spidy;
using namespace spidy::point_jump_perch;

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++failures;
    }
}
constexpr float dt = 1.f / 72;
In flying() {
    In in;
    in.enabled = true;
    in.dt = dt;
    in.vrOwns = in.owned = true;
    in.holdOver = true;
    in.speed = 12;
    in.up = 4;
    return in;
}
} // namespace

int main() {
    // The wait: 300 ms on, 80 ms off (Beta 4a), 400 ms without unified handoff; the longest game takeoff in the
    // Dec 8 logs (234 ms) fits inside with a few 72 Hz frames to spare, and stays under Beta 4's 400 ms.
    check(surfaceWait(true, false) == .08f, "off: Beta 4a's 80 ms");
    check(surfaceWait(false, true) == .4f && surfaceWait(false, false) == .4f, "unified off: 400 ms either way");
    check(surfaceWait(true, true) >= .234f + 3 * dt && surfaceWait(true, true) < .4f,
          "on: the 234 ms takeoff plus frames, under 400 ms");

    // A flight that ends still on SpidyVR's hold on top of something: hand back after PerchWatch's 250 ms.
    {
        Watch w;
        In in = flying();
        in.launched = true;
        w.update(in);
        in.launched = false;
        for (int i = 0; i < 30; ++i)
            check(!w.update(in).handBack, "flying: no hand-back");
        in.speed = .1f;
        in.up = 0;
        in.spidyWall = true;
        in.wallNormal = {0, 1, 0}; // a top
        Out o;
        int frames = 0;
        for (; frames < 40 && !(o = w.update(in)).handBack; ++frames) {
        }
        check(o.handBack, "still on a top: handed back");
        check(std::abs(frames * dt - camera_mode::PerchWatch::enterSeconds) < 2 * dt, "after PerchWatch's 250 ms");
        check(w.update(in).handBack, "the hand-back holds until the animation takes him");
        in.enteredAnim = true;
        o = w.update(in);
        check(o.report && o.owner == Owner::gamePerch && !o.handBack, "the animation took him: game perch");
        check(!w.armed(), "one report per point jump");
    }
    // Floating in the air, held by nothing the game sees (Surface none), still: handed back as well.
    {
        Watch w;
        In in = flying();
        in.launched = true;
        w.update(in);
        in.launched = false;
        in.speed = 0;
        in.up = .1f;
        bool back = false;
        for (int i = 0; i < 40; ++i)
            back |= w.update(in).handBack;
        check(back, "still and floating on SpidyVR's hold: handed back");
    }
    // A wall face (the player's own wall cling): left alone, reported as SpidyVR's wall hold.
    {
        Watch w;
        In in = flying();
        in.launched = true;
        w.update(in);
        in.launched = false;
        in.speed = 0;
        in.up = 0;
        in.spidyWall = true;
        in.wallNormal = {1, .2f, 0};
        Out o;
        bool back = false, reported = false;
        for (int i = 0; i < 40 && !reported; ++i) {
            o = w.update(in);
            back |= o.handBack;
            reported = o.report;
        }
        check(!back && reported && o.owner == Owner::spidyWallHold, "a wall face: SpidyVR's wall hold, no hand-back");
    }
    // Off: never a hand-back; a still hold is reported as SpidyVR's.
    {
        Watch w;
        In in = flying();
        in.enabled = false;
        in.launched = true;
        w.update(in);
        in.launched = false;
        in.speed = 0;
        in.up = 0;
        Out o;
        bool back = false, reported = false;
        for (int i = 0; i < 40 && !reported; ++i) {
            o = w.update(in);
            back |= o.handBack;
            reported = o.report;
        }
        check(!back && o.owner == Owner::spidyHold, "off: SpidyVR keeps holding him (beta4.5.2), reported");
    }
    // The game's ground or landing: no hand-back needed; the report says game landing.
    {
        Watch w;
        In in = flying();
        in.launched = true;
        w.update(in);
        in.launched = false;
        in.supported = true;
        in.speed = 0;
        in.up = 0;
        for (int i = 0; i < 40; ++i)
            check(!w.update(in).handBack, "supported: the ground path lands him, no hand-back");
        in.enteredAnim = true;
        const auto o = w.update(in);
        check(o.report && o.owner == Owner::gameLanding, "landing: game landing");
    }
    // The takeoff hold not over yet, a web, the watch window.
    {
        Watch w;
        In in = flying();
        in.launched = true;
        w.update(in);
        in.launched = false;
        in.holdOver = false;
        in.speed = 0;
        in.up = 0;
        for (int i = 0; i < 40; ++i)
            check(!w.update(in).handBack, "still on the launch surface during the takeoff hold: no hand-back");
        in.line = true;
        const auto o = w.update(in);
        check(o.report && o.owner == Owner::web, "a web: reported, no hand-back");
        Watch t;
        In f = flying();
        f.launched = true;
        t.update(f);
        f.launched = false;
        Out last;
        for (int i = 0; i < 400 && !last.report; ++i)
            last = t.update(f);
        check(last.report && last.owner == Owner::none && last.seconds > watchSeconds, "the watch window ends");
        Watch idle;
        check(!idle.update(flying()).report, "no launch: nothing");
    }
    check(std::string_view(ownerName(Owner::gamePerch)) == "game perch" &&
              std::string_view(ownerName(Owner::spidyWallHold)) == "SpidyVR wall hold",
          "the diag owner names");
    if (failures)
        return EXIT_FAILURE;
    std::puts("point_jump_perch: all checks passed");
    return EXIT_SUCCESS;
}
