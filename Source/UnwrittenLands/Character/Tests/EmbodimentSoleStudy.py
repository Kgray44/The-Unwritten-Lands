"""Flat and four slope stances. Use EmbodimentSoleReport on the resulting log."""
import math
import time
import traceback

import unreal as u
from GenesisPlayer import player_launched

args = set(u.SystemLibrary.get_command_line().split())
assert {"-Embodiment","-ExplorerCourse","-ExplorerSoleStudy","-ExplorerOutfit",
        "-ExplorerStride","-ExplorerWelt","-ExplorerExpression","-WaymarkTest","-RenderOffscreen",
        "-unattended","-benchmark","-fps=60"} <= args
moving_fit = "-ExplorerFooting" in args
if moving_fit:
    assert not {"-ExplorerSoleWalk","-ExplorerSoleFit"} & args, "Run the moving comparison with EmbodimentGround"
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
gs = u.GameplayStatics
deadline = time.monotonic()+115.
done = False
start = None
stage = -1
views = (0.,0.,180.,90.,-90.)
departure = airborne = landing = 0
first_motion = None
frames = 0


def finish(result):
    global done, deadline
    u.log("EMBODY_COURSE "+result)
    done = True
    deadline = time.monotonic()+8.
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def advance(now,pawn):
    global start, stage, frames, last_checks
    stage += 1
    if stage==len(views):
        if "-ExplorerSoleWalk" in args:
            start = now
            return
        finish("PASS sole study stances=5 samples=60")
        return
    frames = 0
    last_checks = pawn.get_component_by_class(u.ExplorerMotion).sole_checks
    start = now
    half = pawn.capsule_component.get_scaled_capsule_half_height()
    here = u.Vector(3270.,18000.,16036.) if stage else u.Vector(2000.,18000.,16000.)
    pawn.set_actor_location(here+u.Vector(0.,0.,half+12.),False,True)
    pawn.set_actor_rotation(u.Rotator(yaw=views[stage]),False)
    pawn.get_controller().set_control_rotation(u.Rotator(yaw=90.,pitch=-1.5))
    boom = pawn.get_component_by_class(u.SpringArmComponent)
    mode = u.PropertyAccessChangeNotifyMode.NEVER
    boom.set_editor_property("socket_offset",u.Vector(0.,0.,0.),mode)
    boom.set_editor_property("target_offset",u.Vector(0.,0.,9.-half),mode)
    boom.set_editor_property("target_arm_length",98.,mode)


def depart(pawn,motion,world):
    # Camera faces +Y. Walk backwards relative to the camera along -Y,
    # then jump and land on the same plane. Never move the character by hand.
    global departure, airborne, landing, first_motion
    pc = pawn.get_controller()
    pos = pawn.get_actor_location()
    vel = pawn.get_velocity()
    grounded = pawn.character_movement.is_moving_on_ground()

    def key(change):
        u.SystemLibrary.execute_console_command(world,"Input."+change[0]+"key "+change[1:],pc)

    if departure == 0:
        assert grounded and vel.length()<1.
        key("+S")
    if departure == 19:
        key("+SpaceBar")
    if departure == 23:
        key("-SpaceBar")
    if departure == 73:
        key("-S")
    if vel.length()>1. and first_motion is None:
        first_motion = motion.sole_checks
    if 6<=departure<73:
        assert vel.y < -50. and motion.sole_checks==first_motion, (vel,motion.sole_checks,first_motion)
    if not grounded:
        airborne += 1
    elif airborne and not landing:
        landing = departure
    mesh = pawn.mesh
    joints = [mesh.get_socket_location(name+"_"+side)-pos
              for side in ("l","r") for name in ("thigh","calf","foot","ball")]
    coords = [x for p in joints for x in (p.x,p.y,p.z)]
    assert all(math.isfinite(k) and abs(k)<170. for k in coords)
    values = ",".join("%.4f"%v for v in coords)
    u.log(f"EMBODY_DEPART frame={departure} ground={int(grounded)} checks={motion.sole_checks} "
          f"position={pos.x:.4f},{pos.y:.4f},{pos.z:.4f} joints={values}")
    if departure == 142:
        assert airborne>15 and landing>30 and 17300.<pos.y<17700. and grounded and vel.length()<1.
        assert abs(pos.x-3270.)<10.
        if "-ExplorerSoleFit" in args:
            assert first_motion is not None and motion.sole_checks>first_motion
        else:
            assert motion.sole_checks==0
        u.log(f"EMBODY_DEPART PASS flight={airborne} landing={landing}")
        finish("PASS sole study stances=5 samples=60")
    departure += 1


def tick(dt):
    global first, contacts, frames, last_checks
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>=deadline:
            u.unregister_slate_post_tick_callback(token)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER player")
            return
        assert time.monotonic()<deadline
        world = editor.get_game_world()
        if not world or gs.get_time_seconds(world)<2.:
            return
        now = gs.get_time_seconds(world)
        pawn = gs.get_player_character(world,0)
        if start is None:
            first = pawn
            dress = pawn.get_component_by_class(u.ExplorerWardrobe)
            assert dress.boots.is_visible()
            assert dress.boots.get_skinned_asset().get_name()=="SK_HillBoots"
            assert dress.boots.get_material(0).get_editor_property("parent").get_name()=="M_WeltLeather"
            pawn.get_controller().toggle_clean_view()
            advance(now,pawn)
            return
        assert pawn==first and now-start<4.
        if stage==len(views):
            depart(pawn,pawn.get_component_by_class(u.ExplorerMotion),world)
            return
        if now-start<1.8:
            return
        motion = pawn.get_component_by_class(u.ExplorerMotion)
        if not frames:
            assert motion.get_editor_property("fit_standing_boots")==("-ExplorerSoleFit" in args)
            assert motion.get_editor_property("plant_feet")==moving_fit
            if "-ExplorerSoleFit" in args or moving_fit:
                old = last_checks
                assert 4<=motion.sole_checks-old<=36,(old,motion.sole_checks)
                last_checks = motion.sole_checks
                u.log(f"EMBODY_SOLE_CHECKS stage={stage} additional={last_checks-old}")
            else:
                assert motion.sole_checks==0
            contacts = motion.contacts
        assert contacts==motion.contacts and pawn.get_velocity().length()<1.
        assert pawn.character_movement.is_moving_on_ground()
        yaw = pawn.get_actor_rotation().yaw
        assert abs(math.remainder(yaw-views[stage],360.))<.1, yaw
        if frames==12:
            advance(now,pawn)
            return

        def cmd(name):
            u.SystemLibrary.execute_console_command(world,name,pawn.get_controller())

        cmd(f"ExplorerSoleSurvey {stage} {frames}")
        if frames==6 and "-ExplorerShots" in args:
            u.log(f"EMBODY_SOLE_VIEW stage={stage} yaw={yaw:.2f} pitch={motion.slope_degrees:.3f}")
            cmd("Shot")
        frames += 1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


token = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
