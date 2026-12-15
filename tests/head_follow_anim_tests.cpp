// HEAD FOLLOW IN ANIMATIONS (head_follow_anim.hpp, 0.8.8-na-beta4.6, revision 36): the guarded offset's
// ease-in (at most 5 cm a frame), the 4.17 m point-jump gap never shown, turns stacking with the lock, the
// drop with no pop, and the gates (head-follow eyes take Beta 4's lock path; the headset's eyes 4.5.2's).
#include "spidy/head_follow_anim.hpp"
#include "spidy/unified_handoff.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace spidy;
using namespace spidy::head_follow_anim;

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++failures;
    }
}
constexpr float dt = 1.f / 72;
} // namespace

int main() {
    // 1) Ease-in: the first frame shows the view where it was; then at most 5 cm a frame, to zero in ~250 ms.
    {
        Guard g;
        const Vec3 view{0, 1.7f, 0};
        const Vec3 head{.84f, 1.6f, 0}; // the logs' median landing gap
        In in{true, true, head, view, true, true, dt};
        auto o = g.update(in);
        check(o.entered && o.show, "entry shows the head-follow eyes");
        check(std::fabs(o.gap - length(view - head)) < 1e-4f, "entry gap is the view minus the head");
        Vec3 shown = head + o.offset;
        check(length(shown - view) < 1e-4f, "nothing moves on the entry frame");
        float worst = 0;
        int frames = 0;
        for (; frames < 200 && length(g.offset()) > 1e-5f; ++frames) {
            in.view = shown;
            o = g.update(in);
            const Vec3 next = head + o.offset;
            worst = std::max(worst, length(next - shown));
            shown = next;
        }
        check(worst <= .05f + 1e-5f, "ease-in moves at most 5 cm a frame");
        check(length(g.offset()) < 1e-4f, "the offset eases to zero");
        check(frames * dt < .5f, "the ease finishes in about the planned time (5 cm cap included)");
        // A small gap eases in about 250 ms.
        Guard s;
        In si{true, true, {.2f, 1.7f, 0}, {0, 1.7f, 0}, true, true, dt};
        s.update(si);
        int f2 = 0;
        for (; f2 < 100 && length(s.offset()) > 1e-5f; ++f2)
            s.update(si);
        check(std::fabs(f2 * dt - easeSeconds) < 2.5f * dt, "a 0.2 m gap eases over ~250 ms");
    }
    // 2) The 4.17 m point-jump gap: never shown at entry, and a 4.17 m head step mid-stint never moves the view.
    {
        Guard g;
        In in{true, true, {4.17f, 1.7f, 0}, {0, 1.7f, 0}, true, true, dt};
        auto o = g.update(in);
        check(!o.show && o.dropped && !o.entered, "a 4.17 m entry gap is never shown");
        for (int i = 0; i < 30; ++i)
            check(!g.update(in).show, "the stint stays on the headset after a refused gap");
        in.stint = in.want = false;
        g.update(in);
        check(!g.dropped(), "the next stint may try again");

        Guard m;
        Vec3 head{.3f, 1.6f, 0}, view{0, 1.7f, 0};
        In mi{true, true, head, view, true, true, dt};
        o = m.update(mi);
        Vec3 shown = head + o.offset;
        float worstJump = 0;
        for (int i = 0; i < 40; ++i) {
            if (i == 10)
                head = head + Vec3{4.17f, 0, 0}; // the head jumps 4.17 m in one frame
            mi.head = head;
            mi.view = shown;
            o = m.update(mi);
            if (!o.show)
                break;
            const Vec3 next = head + o.offset;
            worstJump = std::max(worstJump, length(next - shown));
            shown = next;
        }
        check(worstJump < 3.f, "a 4.17 m head jump never makes a view jump of 3 m or more");
        check(worstJump <= .05f + 1e-4f, "the jump frame is held where it was (offset absorbed)");
        check(m.dropped(), "the 4.17 m gap dropped the stint to the headset");
    }
    // 3) A 0.6 m step (over the 0.5 m guard, under the 1.5 m drop) is absorbed, then eased out.
    {
        Guard g;
        Vec3 head{0, 1.6f, 0};
        In in{true, true, head, head, true, true, dt};
        auto o = g.update(in);
        Vec3 shown = head + o.offset;
        head = head + Vec3{0, 0, .6f};
        in.head = head;
        in.view = shown;
        o = g.update(in);
        check(o.step > .59f && o.show && !o.dropped, "a 0.6 m step goes into the offset");
        check(length(head + o.offset - shown) <= .05f + 1e-4f, "the step is not shown as a jump");
    }
    // 4) Turns stack cleanly: the lock turning the head about the eyes each frame (small steps) does not trip
    // the guard, the ease keeps going, and the gates keep Beta 4's lock path on head-follow eyes.
    {
        Guard g;
        Vec3 view{0, 1.7f, 0};
        In in{true, true, {.5f, 1.7f, 0}, view, true, true, dt};
        g.update(in);
        float last = length(g.offset());
        bool monotonic = true, stepped = false;
        for (int i = 0; i < 40; ++i) {
            const float yaw = .05f * i; // ~200 deg/s smooth turn
            in.head = Vec3{.5f + .08f * std::sin(yaw), 1.7f, .08f * (1 - std::cos(yaw))};
            const auto o = g.update(in);
            stepped |= o.step > 0;
            const float now = length(o.offset);
            monotonic &= now <= last + 1e-5f;
            last = now;
        }
        check(!stepped && monotonic, "a stick turn on the head does not trip the guard or undo the ease");
        const auto onHead = unified_handoff::headFollowGates(true, true, false, false, true, true, true);
        check(onHead.eyesOnHead && onHead.lock && !onHead.trackedLock(), "head-follow eyes: Beta 4's lock path");
        const auto tracked = unified_handoff::headFollowGates(true, true, false, false, true, true, false);
        check(!tracked.eyesOnHead && tracked.trackedLock(), "headset eyes: the 4.5.2 tracked path");
        check(unified_handoff::headFollowGates(true, true, false, false, true, true).trackedLock(),
              "the default argument is 4.5.2's gates");
        // The frame the eyes leave the head, the tracked turn is zero (the lock's step already ran), so a turn
        // is never applied twice across the switch.
        check(unified_handoff::trackedStickTurn(false, .1f, 0, false, 0, 0) == 0.f,
              "no tracked turn on the switch frame");
        check(!unified_handoff::headFollowGates(true, true, false, true, true, true, true).eyesOnHead,
              "the tracked-eye hold still keeps the headset's eyes");
    }
    // 5) The drop has no pop: the frame it drops shows the view where it was, and the exit reports it so the
    // rig is put there (Rig::preserveHead puts the tracked head exactly on the shown head).
    {
        Guard g;
        Vec3 head{0, 1.6f, 0};
        In in{true, true, head, head + Vec3{1.2f, 0, 0}, true, true, dt};
        auto o = g.update(in);
        Vec3 shown = head + o.offset;
        head = head + Vec3{-.9f, 0, 0}; // a 0.9 m step: absorbed, total over 1.5 m
        in.head = head;
        in.view = shown;
        o = g.update(in);
        check(o.dropped && o.exited && o.show, "a total gap over 1.5 m drops, shown once more");
        check(length(head + o.offset - shown) < 1e-4f, "the drop frame shows the view where it was");
        Rig rig;
        rig.origin = {3, 0, -2};
        rig.yaw = .7f;
        const Pose tracked{{.1f, 1.65f, .2f}, Quat::yaw(.3f)};
        const Pose shownHead{shown, Quat::yaw(1.1f)};
        rig.preserveHead(shownHead, tracked);
        const Pose after = rig.toWorld(tracked);
        check(length(after.position - shownHead.position) < 1e-4f, "the rig puts the headset where the view was");
        const Vec3 fa = after.orientation.rotate({0, 0, -1}), fs = shownHead.orientation.rotate({0, 0, -1});
        check(length(fa - fs) < 1e-3f, "the rig keeps the heading shown (never written by the guard)");
        in.view = shown;
        check(!g.update(in).show, "after the drop the stint stays on the headset");
    }
    // 6) Leaving (want off: a point jump, the stint's end) shows the last frame and reports the exit.
    {
        Guard g;
        In in{true, true, {0, 1.6f, 0}, {.3f, 1.6f, 0}, true, true, dt};
        g.update(in);
        in.want = false;
        const auto o = g.update(in);
        check(o.exited && o.show && !o.dropped && !g.showing(), "an exit shows the last frame once and ends");
        in.want = true;
        check(g.update(in).entered, "the eyes may go back on the head later in the stint");
        check(!g.update({false, false, {}, {}, false, false, dt}).show, "no head: nothing shown");
    }
    // inHeadAxes: a world offset carried into a turned head's axes lands on the same world offset.
    {
        Mat4 head{};
        const float c = std::cos(.6f), s = std::sin(.6f);
        head = {c, 0, -s, 0, 0, 1, 0, 0, s, 0, c, 0, 1, 2, 3, 1};
        const Vec3 w{.3f, -.2f, .5f};
        const Vec3 l = inHeadAxes(head, w);
        const Vec3 back{head[0] * l.x + head[4] * l.y + head[8] * l.z, head[1] * l.x + head[5] * l.y + head[9] * l.z,
                        head[2] * l.x + head[6] * l.y + head[10] * l.z};
        check(length(back - w) < 1e-5f, "inHeadAxes round-trips");
    }
    if (failures)
        return EXIT_FAILURE;
    std::puts("head_follow_anim: all checks passed");
    return EXIT_SUCCESS;
}
