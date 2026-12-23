"""Real Windward input route, without test camera overrides or teleportation."""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

flags=set(u.SystemLibrary.get_command_line().split())
assert {"-GazeWalk","-FreeGaze","-FieldCamera","-WaymarkTest","-RenderOffscreen","-unattended",
        "-Deterministic","-benchmark","-fps=60"}<=flags
assert not flags.intersection({"-ExplorerCourse","-FiveFaces","-FieldEdges","-GazeProbe","-StockCamera"})
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
gs=u.GameplayStatics
frame=-30
pawn=kit=last=None
done=False
shots=0
timeout=time.monotonic()+200.
film="-GazeFilm" in flags
# A PNG readback can consume five or more steps of real time at fixed
# 60 Hz. Preserve every input, tick, lens deadline and shutter callback.
# Sample each continuous section independently when recording at 20 fps.
sampled="-GazeFilm20" in flags
assert not sampled or (film and "-FieldLatency" in flags)
stride=3 if sampled else 1
keys={12:"+LeftAlt",18:"+MouseX 14",47:"+MouseX 0",79:"-LeftAlt",
      124:"+V",129:"-V",179:"+W",244:"-W",275:"+V",280:"-V",
      325:"+C",330:"-C",385:"+RightMouseButton",390:"-RightMouseButton",
      460:"+F",465:"-F",500:"+LeftMouseButton",505:"-LeftMouseButton",
      553:"+RightMouseButton",558:"-RightMouseButton",613:"+C",618:"-C",
      682:"+W",737:"-W"}
def finish(result):
    global done,timeout
    u.log(f"GAZE_HUMAN {result} frame={frame} shots={shots}")
    done=True
    timeout=time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()

def tick(_):
    global frame,pawn,kit,last,origin,heading,control,shots,prints,stop
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>timeout:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER")
            return
        assert time.monotonic()<timeout
        world=editor.get_game_world()
        if not world or gs.get_time_seconds(world)<1.:
            return
        now=gs.get_time_seconds(world)
        if last==now:
            return
        actor=gs.get_player_character(world,0)
        if not pawn:
            if not actor or not actor.get_controller() or not actor.character_movement.is_moving_on_ground():
                return
            pawn=actor
            kit=pawn.get_component_by_class(u.FieldCamera)
            assert kit
            prints=kit.verified_prints
        if last is not None:
            assert abs(now-last-1./60.)<.0002
        last=now
        pc=pawn.get_controller()
        cam=gs.get_player_camera_manager(world,0)
        state=pc.local_walk_state()
        assert pawn==actor and pc.get_view_target()==pawn and state.solo and state.ready
        location=pawn.get_actor_location()
        facing=pawn.get_actor_rotation().yaw
        yaw=pc.get_control_rotation().yaw
        angle=cam.get_camera_rotation()
        gap=(location-cam.get_camera_location()).length()
        fov=cam.get_fov_angle()
        phase=kit.camera_phase()
        def delta(a,b):
            return abs((a-b+180.)%360.-180.)
        def cmd(s):
            u.SystemLibrary.execute_console_command(world,s,pc)
        assert math.isfinite(gap+fov+angle.yaw+angle.pitch) and 0.<gap<650.
        if frame==0:
            origin,heading,control=location,facing,yaw
            assert not state.first_person and phase==0 and abs(fov-90.)<.1
        if frame in (0,60,119,172,265,316,379,452,492,548,608,678,758):
            u.log(f"GAZE_WALK sample={frame} phase={phase} first={int(state.first_person)} "
                  f"gap={gap:.3f} fov={fov:.3f} orbit={delta(angle.yaw,yaw):.3f} "
                  f"heading={delta(facing,heading):.3f} prints={kit.verified_prints-prints}")
        if 385<=frame<=452 and sampled:
            u.log(f"GAZE_FINDER sample={frame} phase={phase} gap={gap:.3f} fov={fov:.3f}")
        if frame==60:
            assert delta(angle.yaw,yaw)>18. and delta(yaw,control)<.01
            assert delta(facing,heading)<.05 and (location-origin).length()<1.
        if frame==119:
            assert delta(angle.yaw,yaw)<1.
        if frame in (172,265):
            assert state.first_person and gap<100. and abs(fov-90.)<.1
        if frame==316:
            assert not state.first_person and gap>110. and (location-origin).length()>240.
            stop=location
        if frame in (379,608):
            assert phase==2
        if frame in (452,492,548):
            assert phase==4 and not state.first_person
        if frame in (548,678,758):
            assert kit.verified_prints==prints+1
        if frame in (678,758):
            assert phase==0 and not state.first_person and abs(fov-90.)<.1
            if frame==758:
                assert (location-stop).length()>180.
        if frame in keys:
            edge=keys[frame]
            cmd("Input."+edge[0]+"key "+edge[1:])
        # Give the actual shutter sole access to the screenshot request.
        # The two continuous film sections are exported with an explicit cut.
        if film and ((0<=frame<492 and frame%stride==0) or
                     (548<=frame<764 and (frame-548)%stride==0)):
            cmd("Shot")
            shots+=1
        if frame==767:
            assert shots==(708//stride if film else 0)
            finish("PASS")
        frame+=1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")

handle=u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
