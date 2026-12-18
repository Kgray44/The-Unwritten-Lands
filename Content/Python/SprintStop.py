"""Stop the sprint against a real blocking mesh in the disposable solo PIE course."""
import math
import time
import traceback

import unreal as u
from GenesisPlayer import player_launched

args = set(u.SystemLibrary.get_command_line().split())
assert {"-ExplorerCourse", "-GazeProbe", "-GazeSteps", "-FreeGaze", "-WaymarkTest", "-unattended",
        "-Embodiment", "-ExplorerStride", "-ExplorerOutfit", "-ExplorerBody", "-ExplorerWelt",
        "-ExplorerRidge", "-ExplorerFullHair", "-ExplorerExpression", "-ExplorerHeels",
        "-RenderOffscreen", "-benchmark", "-fps=60", "-SprintStop"} <= args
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


def finish(status):
    global done, deadline
    u.log(f"GENESIS_SPRINT_STOP {status} frame={frame} peak={speed_peak:.3f} pinned={pinned} min_cm={minimum:.3f}")
    done = True
    deadline = time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(dt):
    global last, walker, frame, minimum, pinned, speed_peak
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
            # The isolated course bypasses the ordinary island installer.
            # A template-only run cannot exercise the fitted first-person view.
            for cls in (u.ExplorerGear, u.ExplorerWardrobe, u.ExplorerMotion):
                assert pawn.get_component_by_class(cls), cls
            u.log("GENESIS_SPRINT_FITTED gear wardrobe motion")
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
        if frame>=55:
            assert pc.local_walk_state().first_person
            pos = pawn.get_actor_location()
            speed = pawn.get_velocity().length()
            speed_peak = max(speed_peak,speed)
            radius = pawn.capsule_component.get_scaled_capsule_radius()
            gap = pos.x+140.-radius
            assert abs(pos.y-18000.)<1. and gap>-.2 and 16000.<pos.z<16250.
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
                finish("PASS")
                return
        frame+=1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle=u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
