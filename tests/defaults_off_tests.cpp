// Off equals the previous build: beta3g's new switches come on once at revision 23,
// a 0 chosen after that stays, rope weight 200% becomes 100%, Crime Run stays off
// with no revision bump (missing keys take the struct defaults), and revision 24
// turns WEB GRIP, PUNCH FISTS and WEB IN HAND on once (THICK SWING LINE was removed in beta3n), and
// revision 25 (beta3n) turns WALL RUN PUSH, WALL FLING ANY WAY, STICKY PALMS and
// GRIP HOLDS THE HANDSTAND on once, and revision 26 (beta3o) WALL SLIDE POSE and
// GRIP LOCKS THE WALL JUMP and ROPE GRIP, and revision 27 (beta3p) LEVEL KEEPS HIM WITH YOU and HEAD LEVEL
// as the default (a saved FULL becomes LEVEL once), and revision 28 (beta3q) BODY FOLLOWS VIEW, and revision 29 (beta3s) UNIFIED HANDOFF.
#include "spidy/vr_settings.hpp"
#include <cstdio>
#include <cstdlib>
#include <string>

using spidy::vr_settings::Values;
using spidy::vr_settings::movementDefaultsRevision;
using spidy::vr_settings::withMovementDefaults;
using spidy::vr_settings::withTabOnly;
using spidy::vr_settings::tabOnlyText;

int passed = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        std::exit(1);
    }
    ++passed;
}

int main() {
    check(movementDefaultsRevision == 31, "this tree is not at revision 31");
    check(!Values{}.crimeRun && Values{}.crimeStartScore == 20000 && Values{}.crimeHud && Values{}.crimeRealCrimes,
          "Crime Run's defaults (off, 20,000, HUD, real crimes)");
    const std::string onlyRev = "movement_defaults=23\n";
    const Values fromFile = withMovementDefaults(withTabOnly({}, onlyRev), onlyRev);
    check(!fromFile.crimeRun && fromFile.crimeStartScore == 20000,
          "a revision 23 file without crime_* keys did not stay off");
    check(fromFile.animatedWebGrip && fromFile.animatedPunchFists && fromFile.webHoldInHand,
          "revision 24 did not turn WEB GRIP, PUNCH FISTS and WEB IN HAND on once");
    const std::string prior = "movement_defaults=22\n";
    check(!withMovementDefaults(withTabOnly({}, prior), prior).crimeRun,
          "an older file turned Crime Run on (it has no migration and must stay off)");

    const std::string rev22 = "movement_defaults=22\nswing_rope_weight_pct=200\n";
    const Values g = withMovementDefaults(withTabOnly({}, rev22), rev22);
    check(g.swingRopeStable && g.swingRopeLoadTaut && g.webWrapKeep,
          "revision 23 did not turn the new rope switches on once");
    check(g.kickTargetRing && g.kickGroundLunge && g.kickLean && g.kickMomentum && g.kickRebound && g.kickRopeAssist &&
              g.kickChamber,
          "revision 23 did not turn the new kick switches on once");
    check(g.kickGroundSpeedCms == 450, "revision 23 did not raise the ground kick speed once");
    check(g.swingRopeWeightPct == 100, "beta3f's 200% weight did not become the new 100%");

    const std::string kept = "swing_rope_stable=0\nkick_chamber=0\nkick_ground_speed_cms=300\nmovement_defaults=23\n";
    const Values chosen = withMovementDefaults(withTabOnly({}, kept), kept);
    check(!chosen.swingRopeStable && !chosen.kickChamber && chosen.kickGroundSpeedCms == 300,
          "a 0 or a tuned value chosen after revision 23 was overwritten");

    // A file that already sat at 23 with the old 200 default was rescaled; a later 80 stays.
    const std::string later = "swing_rope_weight_pct=80\nmovement_defaults=23\n";
    check(withMovementDefaults(withTabOnly({}, later), later).swingRopeWeightPct == 80,
          "a rope weight chosen after revision 23 was rescaled");

    Values already;
    already.animatedWebGrip = already.animatedPunchFists = already.webHoldInHand = false;
    const Values chosen24 = withMovementDefaults(already, "movement_defaults=24\n");
    check(!chosen24.animatedWebGrip && !chosen24.animatedPunchFists && !chosen24.webHoldInHand,
          "a 0 chosen after revision 24 was overwritten");

    const std::string text = tabOnlyText(Values{});
    check(text.find("crime_run=0\n") != std::string::npos, "the defaults' text did not carry crime_run=0");
    check(text.find("movement_defaults=31\n") != std::string::npos, "the defaults' text did not carry movement_defaults=31");

    // Revision 25 (beta3n): the walls' feel comes on once; a 0 chosen after it stays; off is beta3m's wall.
    const std::string rev24 = "movement_defaults=24\nwall_run_push=0\nwall_fling_any_way=0\nsticky_palms=0\nhandstand_grip_hold=0\n";
    const Values n = withMovementDefaults(withTabOnly({}, rev24), rev24);
    check(n.wallRunPush && n.wallRunBlendMs == 250, "revision 25 did not turn WALL RUN PUSH on once");
    check(n.wallFlingAnyWay, "revision 25 did not turn WALL FLING ANY WAY on once");
    check(n.stickyPalms && n.stickyPalmsPct == 100, "revision 25 did not turn STICKY PALMS on once");
    check(n.handstandGripHold, "revision 25 did not turn GRIP HOLDS THE HANDSTAND on once");
    const std::string kept25 = "movement_defaults=25\nwall_run_push=0\nwall_run_blend_ms=0\nwall_fling_any_way=0\nsticky_palms=0\nsticky_palms_pct=30\nhandstand_grip_hold=0\n";
    const Values k = withMovementDefaults(withTabOnly({}, kept25), kept25);
    check(!k.wallRunPush && k.wallRunBlendMs == 0 && !k.wallFlingAnyWay && !k.stickyPalms && k.stickyPalmsPct == 30 && !k.handstandGripHold, "a 0 chosen after revision 25 was overwritten");
    check(withTabOnly({}, "wall_run_blend_ms=5000\n").wallRunBlendMs == 1000, "the blend is not held to 1000 ms");

    // Revision 26 (beta3o): WALL SLIDE POSE and GRIP LOCKS THE WALL JUMP come on once; a 0 chosen after it stays.
    const std::string rev25 = "movement_defaults=25\nwall_slide_pose=0\nwall_grip_jump_lock=0\nweb_rope_grip=0\n";
    const Values r26 = withMovementDefaults(withTabOnly({}, rev25), rev25);
    check(r26.wallSlidePose, "revision 26 did not turn WALL SLIDE POSE on once");
    check(r26.wallGripJumpLock, "revision 26 did not turn GRIP LOCKS THE WALL JUMP on once");
    check(r26.webRopeGrip, "revision 26 did not turn ROPE GRIP on once");
    const std::string kept26 = "movement_defaults=26\nwall_slide_pose=0\nwall_grip_jump_lock=0\nweb_rope_grip=0\n";
    const Values k26 = withMovementDefaults(withTabOnly({}, kept26), kept26);
    check(!k26.wallSlidePose && !k26.wallGripJumpLock && !k26.webRopeGrip, "a 0 chosen after revision 26 was overwritten");

    // Revision 27 (beta3p): LEVEL KEEPS HIM WITH YOU comes on once; a 0 chosen after it stays.
    const std::string rev26 = "movement_defaults=26\nlevel_head_lock=0\n";
    check(withMovementDefaults(withTabOnly({}, rev26), rev26).levelHeadLock,
          "revision 27 did not turn LEVEL KEEPS HIM WITH YOU on once");
    const std::string kept27 = "movement_defaults=27\nlevel_head_lock=0\n";
    check(!withMovementDefaults(withTabOnly({}, kept27), kept27).levelHeadLock,
          "a 0 chosen after revision 27 was overwritten");
    // Revision 27 (beta3p): HEAD LEVEL is the default; a saved FULL becomes LEVEL once, OFF stays, and FULL
    // chosen after it stays.
    check(Values{}.animatedHead == 1, "HEAD's default is not LEVEL");
    const std::string full26 = "movement_defaults=26\nanimated_head=2\n";
    check(withMovementDefaults(withTabOnly({}, full26), full26).animatedHead == 1,
          "revision 27 did not turn a saved FULL into LEVEL");
    const std::string off26 = "movement_defaults=26\nanimated_head=0\n";
    check(withMovementDefaults(withTabOnly({}, off26), off26).animatedHead == 0, "revision 27 changed a saved OFF");
    const std::string full27 = "movement_defaults=27\nanimated_head=2\n";
    check(withMovementDefaults(withTabOnly({}, full27), full27).animatedHead == 2,
          "a FULL chosen after revision 27 was overwritten");
    // Revision 28 (beta3q): BODY FOLLOWS VIEW comes on once; a 0 chosen after it stays; BODY FOLLOW IN FIGHTS stays off.
    check(Values{}.bodyFollowsView && !Values{}.bodyFollowFights, "BODY FOLLOWS VIEW's defaults (on, fights off)");
    const std::string rev27 = "movement_defaults=27\nbody_follows_view=0\n";
    const Values m27 = withMovementDefaults(withTabOnly({}, rev27), rev27);
    check(m27.bodyFollowsView && !m27.bodyFollowFights, "revision 28 did not turn BODY FOLLOWS VIEW on once");
    const std::string kept28 = "movement_defaults=28\nbody_follows_view=0\n";
    check(!withMovementDefaults(withTabOnly({}, kept28), kept28).bodyFollowsView,
          "a 0 chosen after revision 28 was overwritten");
    check(Values{}.unifiedHandoff, "UNIFIED HANDOFF's default (on)");
    const std::string rev28 = "movement_defaults=28\nunified_handoff=0\n";
    check(withMovementDefaults(withTabOnly({}, rev28), rev28).unifiedHandoff,
          "revision 29 did not turn UNIFIED HANDOFF on once");
    const std::string kept29 = "movement_defaults=29\nunified_handoff=0\n";
    check(!withMovementDefaults(withTabOnly({}, kept29), kept29).unifiedHandoff,
          "a 0 chosen after revision 29 was overwritten");
    // Revision 30 (beta3y): TURN OFF ASW (QUEST LINK) comes on once; a 0 chosen after it stays; others untouched.
    check(Values{}.turnOffAsw, "TURN OFF ASW (QUEST LINK)'s default (on)");
    const std::string rev29 = "movement_defaults=29\nturn_off_asw=0\nunified_handoff=0\nbody_follows_view=0\n";
    const Values m29 = withMovementDefaults(withTabOnly({}, rev29), rev29);
    check(m29.turnOffAsw, "revision 30 did not turn TURN OFF ASW (QUEST LINK) on once");
    check(!m29.unifiedHandoff && !m29.bodyFollowsView, "revision 30 changed another switch chosen before it");
    check(m29.movementDefaults == spidy::vr_settings::movementDefaultsRevision, "revision 30 was not remembered");
    const std::string kept30 = "movement_defaults=30\nturn_off_asw=0\n";
    check(!withMovementDefaults(withTabOnly({}, kept30), kept30).turnOffAsw,
          "a 0 chosen after revision 30 was overwritten");
    check(tabOnlyText(Values{}).find("turn_off_asw=1\n") != std::string::npos, "turn_off_asw is not written");
    const std::string read30 = "turn_off_asw=0\n";
    check(!withTabOnly({}, read30).turnOffAsw, "turn_off_asw=0 was not read");
    // Revision 31 (beta3z+): SIDE FLIPS ON A HELD A comes on once; a 0 chosen after it stays; others untouched.
    check(Values{}.sideFlipHold, "SIDE FLIPS ON A HELD A's default (on)");
    const std::string rev30 = "movement_defaults=30\nside_flip_hold=0\nturn_off_asw=0\nunified_handoff=0\n";
    const Values m30 = withMovementDefaults(withTabOnly({}, rev30), rev30);
    check(m30.sideFlipHold, "revision 31 did not turn SIDE FLIPS ON A HELD A on once");
    check(!m30.turnOffAsw && !m30.unifiedHandoff, "revision 31 changed another switch chosen before it");
    check(m30.movementDefaults == 31, "revision 31 was not remembered");
    const std::string kept31 = "movement_defaults=31\nside_flip_hold=0\n";
    check(!withMovementDefaults(withTabOnly({}, kept31), kept31).sideFlipHold,
          "a 0 chosen after revision 31 was overwritten");
    check(tabOnlyText(Values{}).find("side_flip_hold=1\n") != std::string::npos, "side_flip_hold is not written");
    check(!withTabOnly({}, "side_flip_hold=0\n").sideFlipHold, "side_flip_hold=0 was not read");
    // UNIFIED FEET LOCK (revision 31; the owner, Dec 4 t175u): default 1 (every switch), 0 is beta3z, 2 surfaces only.
    check(Values{}.unifiedFeetLock == 1, "UNIFIED FEET LOCK's default (1, every switch)");
    check(m30.unifiedFeetLock == 1, "revision 31 did not turn UNIFIED FEET LOCK on once");
    const std::string rev30b = "movement_defaults=30\nunified_feet_lock=0\n";
    check(withMovementDefaults(withTabOnly({}, rev30b), rev30b).unifiedFeetLock == 1,
          "revision 31 left a pre-31 unified_feet_lock=0");
    for (int mode = 0; mode <= 2; ++mode) {
        const std::string kept = "movement_defaults=31\nunified_feet_lock=" + std::to_string(mode) + "\n";
        check(withMovementDefaults(withTabOnly({}, kept), kept).unifiedFeetLock == mode,
              "a unified_feet_lock chosen after revision 31 was overwritten");
    }
    check(withTabOnly({}, "unified_feet_lock=7\n").unifiedFeetLock == 2, "unified_feet_lock=7 was not clamped to 2");
    check(withTabOnly({}, "unified_feet_lock=-3\n").unifiedFeetLock == 0, "unified_feet_lock=-3 was not clamped to 0");
    check(tabOnlyText(Values{}).find("unified_feet_lock=1\n") != std::string::npos, "unified_feet_lock is not written");
    // The beta3p restore file (docs/plans/spidy_vr-beta3p-restore.ini) keeps all later switches off at revision 31.
    const std::string restore = "movement_defaults=31\nunified_handoff=0\nturn_off_asw=0\nside_flip_hold=0\nunified_feet_lock=0\n"
                                "body_follows_view=0\nsmooth_view_handoff=0\nview_jump_log=0\n";
    const Values rs = withMovementDefaults(withTabOnly({}, restore), restore);
    check(!rs.sideFlipHold && !rs.unifiedHandoff && !rs.turnOffAsw && !rs.bodyFollowsView && !rs.smoothViewHandoff &&
              !rs.viewJumpLog && rs.unifiedFeetLock == 0,
          "the restore file's switches did not stay off at revision 31");

    // Off of Crime Run matches "no mode": the previous build has no run, no HUD key, no fifth app.
    Values off;
    off.crimeRun = false;
    check(off.crimeRun == Values{}.crimeRun, "crime_run off was not the default");
    std::printf("%d/%d defaults-off checks passed\n", passed, passed);
    return 0;
}
