// Off equals the previous build: beta3g's new switches come on once at revision 23,
// a 0 chosen after that stays, rope weight 200% becomes 100%, Crime Run stays off
// with no revision bump (missing keys take the struct defaults), and revision 24
// turns WEB GRIP, PUNCH FISTS and WEB IN HAND on once (THICK SWING LINE was removed in beta3n), and
// revision 25 (beta3n) turns WALL RUN PUSH, WALL FLING ANY WAY, STICKY PALMS and
// GRIP HOLDS THE HANDSTAND on once, and revision 26 (beta3o) WALL SLIDE POSE and
// GRIP LOCKS THE WALL JUMP and ROPE GRIP, and revision 27 (beta3p) LEVEL KEEPS HIM WITH YOU and HEAD LEVEL
// as the default (a saved FULL becomes LEVEL once), and revision 28 (beta3q) BODY FOLLOWS VIEW, and revision 29 (beta3s) UNIFIED HANDOFF, and revision 30 (beta4b) HANDSTAND LANDING TOUCHDOWN, and revision 31 EASIER HANDSTAND CATCH, and revision 32 KICKS PLAY OUT, and revision 33 (0.8.8-na-beta4.5) TURN OFF ASW (QUEST LINK), and revision 34 SIDE FLIPS ON A HELD A, and revision 35 UNIFIED FEET LOCK, and revision 36 (0.8.8-na-beta4.6) HEAD FOLLOW IN ANIMATIONS, WALL CONTACT and POINT-JUMP PERCH.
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
    check(movementDefaultsRevision == 36, "this tree is not at revision 36");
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
    check(text.find("movement_defaults=36\n") != std::string::npos, "the defaults' text did not carry movement_defaults=36");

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
    check(Values{}.handstandLandTouch, "HANDSTAND LANDING TOUCHDOWN's default (on)");
    const std::string rev29 = "movement_defaults=29\nhandstand_land_touch=0\n";
    check(withMovementDefaults(withTabOnly({}, rev29), rev29).handstandLandTouch,
          "revision 30 did not turn HANDSTAND LANDING TOUCHDOWN on once");
    const std::string kept30 = "movement_defaults=30\nhandstand_land_touch=0\n";
    check(!withMovementDefaults(withTabOnly({}, kept30), kept30).handstandLandTouch,
          "a 0 chosen after revision 30 was overwritten");
    check(Values{}.handstandCatchLoose, "EASIER HANDSTAND CATCH's default (on)");
    const std::string rev30 = "movement_defaults=30\nhandstand_catch_loose=0\n";
    check(withMovementDefaults(withTabOnly({}, rev30), rev30).handstandCatchLoose,
          "revision 31 did not turn EASIER HANDSTAND CATCH on once");
    const std::string kept31 = "movement_defaults=31\nhandstand_catch_loose=0\n";
    check(!withMovementDefaults(withTabOnly({}, kept31), kept31).handstandCatchLoose,
          "a 0 chosen after revision 31 was overwritten");
    check(Values{}.kickFinish, "KICKS PLAY OUT's default (on)");
    const std::string rev31 = "movement_defaults=31\nkick_finish=0\n";
    check(withMovementDefaults(withTabOnly({}, rev31), rev31).kickFinish,
          "revision 32 did not turn KICKS PLAY OUT on once");
    const std::string kept32 = "movement_defaults=32\nkick_finish=0\n";
    check(!withMovementDefaults(withTabOnly({}, kept32), kept32).kickFinish,
          "a 0 chosen after revision 32 was overwritten");
    // Revision 33 (0.8.8-na-beta4.5): TURN OFF ASW (QUEST LINK) comes on once; a 0 chosen after it stays.
    check(Values{}.turnOffAsw, "TURN OFF ASW (QUEST LINK)'s default (on)");
    const std::string rev32 = "movement_defaults=32\nkick_finish=0\n";
    const Values m32 = withMovementDefaults(withTabOnly({}, rev32), rev32);
    check(m32.turnOffAsw, "revision 33 did not turn TURN OFF ASW (QUEST LINK) on once");
    check(!m32.kickFinish, "revision 33 changed a kick switch chosen before it");
    check(m32.sideFlipHold, "revision 34 did not turn SIDE FLIPS ON A HELD A on a beta4b file");
    check(m32.unifiedFeetLock == 1, "revision 35 did not turn UNIFIED FEET LOCK on a beta4b file");
    check(m32.movementDefaults == 36, "a beta4b file was not marked revision 36");
    const std::string kept33 = "movement_defaults=33\nturn_off_asw=0\n";
    check(!withMovementDefaults(withTabOnly({}, kept33), kept33).turnOffAsw,
          "a 0 chosen after revision 33 was overwritten");
    check(tabOnlyText(Values{}).find("turn_off_asw=1\n") != std::string::npos, "turn_off_asw is not written");
    const std::string read33 = "turn_off_asw=0\n";
    check(!withTabOnly({}, read33).turnOffAsw, "turn_off_asw=0 was not read");
    // A 0.8.7-na-beta3aa ini used revision 31 for turn_off_asw / side flips / feet lock, not
    // for the beta4b handstand and kick keys. Keep the 0.8.7 choices and still apply 30-32.
    const std::string from087 = "movement_defaults=31\nturn_off_asw=0\n";
    const Values m087 = withMovementDefaults(withTabOnly({}, from087), from087);
    check(!m087.turnOffAsw, "a 0.8.7-na-beta3aa turn_off_asw=0 was overwritten");
    check(m087.handstandLandTouch && m087.handstandCatchLoose && m087.kickFinish,
          "a 0.8.7-na-beta3aa ini did not get the beta4b handstand and kick defaults");
    check(m087.movementDefaults == 36, "a 0.8.7-na-beta3aa ini was not marked revision 36");
    check(m087.unifiedFeetLock == 1, "a 0.8.7-na-beta3aa ini without unified_feet_lock did not get EVERY SWITCH");
    check(Values{}.sideFlipHold, "SIDE FLIPS ON A HELD A's default (on)");
    const std::string rev33 = "movement_defaults=33\nturn_off_asw=0\n";
    const Values m33 = withMovementDefaults(withTabOnly({}, rev33), rev33);
    check(m33.sideFlipHold, "revision 34 did not turn SIDE FLIPS ON A HELD A on once");
    check(!m33.turnOffAsw, "revision 34 changed an ASW switch chosen before it");
    const std::string kept34 = "movement_defaults=34\nside_flip_hold=0\n";
    check(!withMovementDefaults(withTabOnly({}, kept34), kept34).sideFlipHold,
          "a 0 chosen after revision 34 was overwritten");
    const std::string from087flips = "movement_defaults=31\nturn_off_asw=1\nside_flip_hold=0\n";
    const Values m087f = withMovementDefaults(withTabOnly({}, from087flips), from087flips);
    check(!m087f.sideFlipHold, "a 0.8.7-na-beta3aa side_flip_hold=0 was overwritten");
    check(m087f.handstandLandTouch && m087f.kickFinish, "a 0.8.7 side-flip ini missed beta4b defaults");
    check(Values{}.unifiedFeetLock == 1, "UNIFIED FEET LOCK's default (every switch)");
    const std::string rev34 = "movement_defaults=34\nside_flip_hold=0\n";
    const Values m34 = withMovementDefaults(withTabOnly({}, rev34), rev34);
    check(m34.unifiedFeetLock == 1, "revision 35 did not turn UNIFIED FEET LOCK on once");
    check(!m34.sideFlipHold, "revision 35 changed a side-flip switch chosen before it");
    const std::string kept35 = "movement_defaults=35\nunified_feet_lock=0\n";
    check(withMovementDefaults(withTabOnly({}, kept35), kept35).unifiedFeetLock == 0,
          "a 0 chosen after revision 35 was overwritten");
    const std::string kept35b = "movement_defaults=35\nunified_feet_lock=2\n";
    check(withMovementDefaults(withTabOnly({}, kept35b), kept35b).unifiedFeetLock == 2,
          "a 2 chosen after revision 35 was overwritten");
    const std::string from087feet = "movement_defaults=31\nturn_off_asw=1\nunified_feet_lock=0\n";
    const Values m087feet = withMovementDefaults(withTabOnly({}, from087feet), from087feet);
    check(m087feet.unifiedFeetLock == 0, "a 0.8.7-na-beta3aa unified_feet_lock=0 was overwritten");
    check(m087feet.handstandLandTouch && m087feet.sideFlipHold, "a 0.8.7 feet-lock ini missed later defaults");
    // Revision 36 (0.8.8-na-beta4.6): HEAD FOLLOW IN ANIMATIONS comes on once; a 0 chosen after it stays.
    check(Values{}.headFollowAnimations, "HEAD FOLLOW IN ANIMATIONS' default (on)");
    const std::string rev35 = "movement_defaults=35\nhead_follow_animations=0\n";
    const Values m35 = withMovementDefaults(withTabOnly({}, rev35), rev35);
    check(m35.headFollowAnimations, "revision 36 did not turn HEAD FOLLOW IN ANIMATIONS on once");
    check(m35.movementDefaults == 36, "a revision 35 file was not marked revision 36");
    const std::string kept36 = "movement_defaults=36\nhead_follow_animations=0\n";
    check(!withMovementDefaults(withTabOnly({}, kept36), kept36).headFollowAnimations,
          "a 0 chosen after revision 36 was overwritten (head_follow_animations)");
    check(Values{}.pointJumpPerch, "POINT-JUMP PERCH's default (on)");
    check(m35.pointJumpPerch, "revision 36 did not turn POINT-JUMP PERCH on once");
    const std::string kept36p = "movement_defaults=36\npoint_jump_perch=0\n";
    check(!withMovementDefaults(withTabOnly({}, kept36p), kept36p).pointJumpPerch,
          "a 0 chosen after revision 36 was overwritten (point_jump_perch)");
    check(Values{}.wallContact && Values{}.wallRunCatchHoldMs == 0 && Values{}.wallRunCatchSpeedCms == 0,
          "WALL CONTACT's defaults (on; catch hold 0 ms, catch speed 0)");
    check(m35.wallContact, "revision 36 did not turn WALL CONTACT on once");
    const std::string kept36w = "movement_defaults=36\nwall_contact=0\nwall_run_catch_hold_ms=900\nwall_run_catch_speed_cms=-5\n";
    const Values m36w = withMovementDefaults(withTabOnly({}, kept36w), kept36w);
    check(!m36w.wallContact, "a 0 chosen after revision 36 was overwritten (wall_contact)");
    check(m36w.wallRunCatchHoldMs == 500 && m36w.wallRunCatchSpeedCms == 0, "the catch sliders are clamped (0-500 ms, 0-1000 cm/s)");

    // Off of Crime Run matches "no mode": the previous build has no run, no HUD key, no fifth app.
    Values off;
    off.crimeRun = false;
    check(off.crimeRun == Values{}.crimeRun, "crime_run off was not the default");
    std::printf("%d/%d defaults-off checks passed\n", passed, passed);
    return 0;
}
