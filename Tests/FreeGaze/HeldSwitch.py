"""Windward solo. Keep walking during V, Alt release, a wide orbit and a reversal."""
import math
import time
import traceback

import unreal as u
from GenesisPlayer import player_launched

args=set(u.SystemLibrary.get_command_line().split())
assert {"-FreeGaze","-GazeHeldSwitch","-WaymarkTest","-unattended","-RenderOffscreen",
        "-GazeProbe","-Deterministic","-benchmark","-fps=60","-WayfinderSkipFront"}<=args
assert not args.intersection({"-ExplorerCourse","-StockCamera","-ClassicWalker","-Embodiment"})
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
gs=u.GameplayStatics
timeout=time.monotonic()+150.
frame=-15
last=pawn=None
done=False
film="-GazeFilm" in args
# Each digital edge goes through the real controller. W is pressed
# once and never re-injected when either V or Alt is released.
views=(44,86,120,178,250,292,370,382)
edges={
    4:("+W",),12:("+LeftAlt",),18:("+MouseX 14",),36:("+MouseX 0",),
    52:("+MouseX 14",),60:("+MouseX 0",),94:("+MouseX -14",),102:("+MouseX 0",),
    132:("-LeftAlt",),210:("+LeftAlt",),216:("+MouseX -35",),242:("+MouseX 0",),
    260:("+MouseX -14",),267:("+MouseX 0",),304:("-LeftAlt",),
    350:("+LeftAlt",),355:("+MouseX 14",),367:("+MouseX 0",),391:("-LeftAlt",),
    410:("-W",),435:("+MouseX 5",),445:("+MouseX 0",),460:("-MouseX",)}
probes=(46,54,96,108,137,253,263,310,384,395)


def finish(state):
    global done,timeout
    u.log(f"GAZE_SWITCH {state} frame={frame}")
    timeout=time.monotonic()+8.
    done=True
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(_):
    global last,frame,pawn,base,facing,origin,previous,expected,pc
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>timeout:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            return finish("DEFER")
        assert time.monotonic()<timeout
        world=editor.get_game_world()
        if not world or gs.get_time_seconds(world)<2.:
            return
        now=gs.get_time_seconds(world)
        if now==last:
            return
        assert last is None or abs(now-last-1./60.)<.0002
        last=now
        walker=gs.get_player_character(world,0)
        if not pawn:
            if not walker or not walker.character_movement.is_moving_on_ground():
                return
            pawn=walker
            pc=pawn.get_controller()
            assert pawn.get_component_by_class(u.ExplorerWardrobe)
            assert gs.get_player_camera_manager(world,0).find_camera_modifier_by_class(u.FreeGazeCamera)
            pc.get_hud().set_editor_property("show_hud",False)
        state=pc.local_walk_state()
        assert walker==pawn and pc.get_view_target()==pawn and state.ready and state.solo
        cam=gs.get_player_camera_manager(world,0)
        direction=cam.get_camera_rotation()
        heading=pc.get_control_rotation().yaw
        body=pawn.get_actor_rotation().yaw
        position=pawn.get_actor_location()
        offset=math.remainder(direction.yaw-heading,360.)
        if frame==0:
            assert not state.first_person
            base,facing,origin,previous,expected=heading,body,position.copy(),offset,False
        if frame>=0:
            yaw=math.remainder(heading-base,360.)
            drift=math.remainder(body-facing,360.)
            distance=(cam.get_camera_location()-position).length()
            assert expected==state.first_person and 0.<distance<410.
            assert abs(cam.get_fov_angle()-90.)<.01 and abs(direction.roll)<.01
            u.log(f"GAZE_SWITCH_VIEW {frame} {int(expected)} {offset:.5f} {yaw:.5f} "
                  f"{drift:.5f} {distance:.4f} {position.x:.4f} {position.y:.4f}")
            if frame<=434:
                assert abs(yaw)<.01 and abs(drift)<.1
                assert abs(math.remainder(offset-previous,360.))<=6.2
            previous=offset
            if frame in (43,70,114,131,249,289,303,381,389):
                goal={43:44.1,70:63.7,114:44.1,131:44.1,249:-159.25,289:-82.,
                      303:-82.,381:29.4,389:29.4}[frame]
                assert abs(offset-goal)<.2,(frame,offset,goal)
            if frame in (174,349,432):
                assert abs(offset)<.1
            if frame in probes:
                u.SystemLibrary.execute_console_command(world,"FreeGaze.Check heldSwitch",pc)
            if frame==479:
                assert (position-origin).length()>2000. and pawn.get_velocity().length()<1.
                assert abs(yaw)>5. and not expected
                return finish("PASS")
            if film and frame%2==0:
                u.SystemLibrary.execute_console_command(world,"Shot",pc)
        if frame+2 in views:
            u.SystemLibrary.execute_console_command(world,"FreeGaze.Check viewDown",pc)
        if frame in views:
            u.SystemLibrary.execute_console_command(world,"FreeGaze.Check viewUp",pc)
            expected=not expected
        for edge in edges.get(frame,()):
            key={"W":"walk","LeftAlt":"look"}.get(edge[1:])
            command=("FreeGaze.Check "+key+("Down" if edge[0]=="+" else "Up") if key else
                     "Input."+edge[0]+"key "+edge[1:])
            u.SystemLibrary.execute_console_command(world,command,pc)
        frame+=1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle=u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
