"""Stop the sprint against a real blocking mesh in the disposable solo PIE course."""
import math
import time
import traceback

import unreal as u
from GenesisPlayer import player_launched

args = set(u.SystemLibrary.get_command_line().split())
assert {"-ExplorerCourse", "-GazeProbe", "-GazeSteps", "-FreeGaze", "-WaymarkTest", "-unattended",
        "-RenderOffscreen", "-benchmark", "-fps=60", "-SprintStop"} <= args
assert not args.intersection({"-Embodiment", "-FiveFaces", "-StockCamera", "-ClassicWalker"})
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
source_world = editor.get_editor_world()
gs = u.GameplayStatics
deadline = time.monotonic()+120
done = False
last = None
walker = None
frame = 0
speed_peak = pinned = 0
minimum = math.inf
jumping = False
air = 0


def check_mouth(world):
    # Windward v7, before moving the explorer onto the disposable board.
    island = gs.get_actor_of_class(world, u.Island)
    assert abs(island.get_editor_property("boot_trail_opacity")-.8)<1.e-6
    path = island.trace_creek_course()
    assert len(path)>4
    end = path[-1]
    along = end-path[-4]
    along.z=0.
    along=along/along.length()
    peak = 0.
    wet = 0
    for i in range(-4,33):
        state=island.sample_environment(end+along*(50.*i))
        coast=state.water.valid and not state.water.is_creek
        assert state.has_coastal_drift==coast
        if coast:
            wet+=1
            v=state.coastal_drift_mps
            speed=math.hypot(v.x,v.y)
            assert speed<=.48001 and v.x*along.x+v.y*along.y>=speed-.0001
            peak=max(peak,speed)
    assert peak>0.,wet
    u.log(f"GENESIS_OUTLET_DRIFT PASS coast={wet} peak_mps={peak:.5f}")


def finish(status):
    global done, deadline
    u.log(f"GENESIS_SPRINT_STOP {status} frame={frame} peak={speed_peak:.3f} pinned={pinned} min_cm={minimum:.3f}")
    done = True
    deadline = time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(dt):
    global last, walker, frame, minimum, pinned, speed_peak, jumping, air
    if done:
        if not level.is_in_play_in_editor() or time.monotonic() >= deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER")
            return
        assert time.monotonic() < deadline
        world = editor.get_game_world()
        if not world or gs.get_time_seconds(world)<1. or gs.get_time_seconds(world)==last:
            return
        last = gs.get_time_seconds(world)
        pawn = gs.get_player_character(world, 0)
        if not pawn and walker is None:
            return
        pc = pawn.get_controller()
        camera = gs.get_player_camera_manager(world, 0)

        def cmd(value):
            u.SystemLibrary.execute_console_command(world, value, pc)

        if walker is None:
            assert level.is_in_play_in_editor() and world!=source_world and gs.get_game_mode(world)
            assert pc and len(gs.get_all_actors_of_class(world,u.Character))==1
            # Require both systems. Isolated character trials disable Free Gaze.
            assert camera.find_camera_modifier_by_class(u.FreeGazeCamera)
            for cls in (u.ExplorerGear, u.ExplorerWardrobe, u.ExplorerMotion):
                assert pawn.get_component_by_class(cls), cls
            u.log("GENESIS_SPRINT_FITTED FreeGaze gear wardrobe motion")
            check_mouth(world)
            walls = [a for a in gs.get_all_actors_of_class(world,u.StaticMeshActor)
                     if (a.get_actor_location()-u.Vector(-160.,18000.,16150.)).length()<.1]
            assert len(walls)==1
            centre, extent = walls[0].get_actor_bounds(True)
            assert abs(centre.x+extent.x+140.)<.1
            walker = pawn
            pose = u.Rotator(yaw=180.)
            pawn.set_actor_location_and_rotation(u.Vector(1320.,18000.,16100.),pose,False,True)
            pc.set_control_rotation(pose)
            cmd("FreeGaze.Check full")
            if not pc.local_walk_state().first_person:
                pc.toggle_view()
        assert walker==pawn and pc.get_view_target()==pawn
        if frame in (65,66,260,261):
            cmd("Input."+{65:"+key W",66:"+key LeftShift",260:"-key W",261:"-key LeftShift"}[frame])
        if jumping and frame in (166,170):
            cmd("Input."+("+" if frame==166 else "-")+"key SpaceBar")
        if frame>=55:
            assert pc.local_walk_state().first_person
            pos = pawn.get_actor_location()
            speed = pawn.get_velocity().length()
            speed_peak = max(speed_peak,speed)
            radius = pawn.capsule_component.get_scaled_capsule_radius()
            gap = pos.x+140.-radius
            assert abs(pos.y-18000.)<1. and gap>-.2 and 16000.<pos.z<16295.
            if jumping and pos.z>16115.:
                air+=1
            if gap<1. and speed<1. and frame<260:
                pinned+=1
                if pinned in (1,12,24):
                    cmd("Shot")
            width,height = pc.get_viewport_size()
            assert width>0 and height>0
            eye = camera.get_camera_location()
            corners = [pc.deproject_screen_position_to_world(x,y)[0].x+140.
                       for x in (0.,float(width-1)) for y in (0.,float(height-1))]
            clearance=min(corners)
            assert 0.<clearance<eye.x+140., (frame,clearance,eye)
            minimum=min(minimum,clearance)
            if frame==285:
                assert pinned>=24 and speed_peak>550. and gap<1., (pinned,speed_peak,gap)
                if not jumping:
                    u.log(f"GENESIS_STOP_GROUND PASS peak={speed_peak:.3f} pinned={pinned} min_cm={minimum:.3f}")
                    jumping=True
                    frame=pinned=speed_peak=0
                    pawn.set_actor_location_and_rotation(u.Vector(1320.,18000.,16100.),u.Rotator(yaw=180.),False,True)
                    return
                assert air>=10 and pawn.character_movement.is_moving_on_ground(), air
                u.log(f"GENESIS_STOP_JUMP PASS airborne={air}")
                finish("PASS")
                return
        frame+=1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle=u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
