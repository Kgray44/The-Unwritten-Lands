"""Repeat the packaged Windward creek crossing with ordinary inputs at 24 Hz.
The optional second leg stops among the needles and reverses through the same view.
Use the saved fir variant only in a separate private material trial.
"""
from pathlib import Path
import math
import runpy
import time
import traceback

import unreal as u
from GenesisPlayer import player_launched

args=set(u.SystemLibrary.get_command_line().split())
gs=u.GameplayStatics
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
hold="-GazeBankHold" in args
film="-GazeFilm" in args
variant="-GazeFirTest" in args
branch=walker=last=None
frame=-12
shots=0
samples=[]
done=False
deadline=time.monotonic()+155.
try:
    assert {"-GazeBank","-FreeGaze","-GazeTrail","-unattended","-RenderOffscreen",
            "-WaymarkTest","-Deterministic","-benchmark","-fps=24"}<=args
    assert not args.intersection({"-GazeWriteFir","-GazeNeedles","-StockCamera","-ExplorerCourse",
                                  "-FiveFaces","-Embodiment","-GazeSteps","-GazeProbe"})
    assert variant==("-GazeReadFir" in args)
    assert variant or "-GazeSightline" not in args
    if variant:
        helper=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/"Tests/FreeGaze/Sightline.py"
        branch=runpy.run_path(str(helper))["prepare"](args)
except Exception:
    u.SystemLibrary.quit_editor()
    raise


def finish(result):
    global done,deadline
    done=True
    deadline=time.monotonic()+8.
    try:
        if branch:
            branch.restore()
        u.log(f"GAZE_BANK {result} hold={int(hold)} variant={int(variant)} frame={frame} shots={shots}")
    finally:
        if level.is_in_play_in_editor():
            level.editor_request_end_play()


def tick(_):
    global frame,walker,last,shots
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER")
            return
        assert time.monotonic()<deadline
        world=editor.get_game_world()
        if not world or gs.get_time_seconds(world)<1.:
            return
        now=gs.get_time_seconds(world)
        if now==last:
            return
        pawn=gs.get_player_character(world,0)
        if not walker:
            if not pawn or not pawn.character_movement.is_moving_on_ground():
                return
            walker=pawn
        if last is not None:
            assert abs(now-last-1./24.)<.0002
        last=now
        pc=walker.get_controller()
        assert pc and pawn==walker and pc.get_view_target()==pawn
        state=pc.local_walk_state()
        assert state.solo and state.ready and not state.first_person
        cam=gs.get_player_camera_manager(world,0)
        pos=pawn.get_actor_location()
        eye=cam.get_camera_location()
        view=cam.get_camera_rotation()
        if branch:
            branch.update(world,pawn,frame)
        def cmd(s):
            u.SystemLibrary.execute_console_command(world,s,pc)
        if frame==0:
            assert math.hypot(pos.x,pos.y)<1. and abs(view.yaw)<.1
        if frame>=0:
            values=(pos.x,pos.y,pos.z,pawn.get_actor_rotation().yaw,eye.x,eye.y,eye.z,
                    view.pitch,view.yaw,view.roll,cam.get_fov_angle())
            assert all(map(math.isfinite,values)) and abs(view.roll)<.01 and abs(values[-1]-90.)<.01
            samples.append(values)
            u.log(f"GAZE_BANK_POSE {frame} "+" ".join(f"{x:.5f}" for x in values))
        if frame==5:
            cmd("Input.+key S")
            cmd("Input.+key A")
        if frame==53:
            cmd("Input.-key S")
        if frame==(91 if hold else 116):
            cmd("Input.-key A")
        # Script a repeatable sweep only on the extra stationary leg.
        if hold and frame>=108:
            t=min(frame-108,60)
            yaw=7.*min(t,30-t) if t<=30 else -7.*min(t-30,60-t)
            pc.set_control_rotation(u.Rotator(yaw=yaw,pitch=-22.*abs(yaw)/105.))
        if film and 48<=frame<(192 if hold else 144):
            cmd("Shot")
            shots+=1
        if frame==(195 if hold else 147):
            assert len(samples)==frame+1 and shots==((144 if hold else 96) if film else 0)
            near=min(math.hypot(r[0]+584.327,r[1]+1309.293) for r in samples[87:106])
            assert near<(65. if hold else 10.),(near,pos)
            assert abs(pos.x+584.327)<2. and pawn.get_velocity().length()<1.
            if hold:
                assert abs(pos.y+1309.293)<65. and abs(view.yaw)<.01
                assert max(r[8] for r in samples)>100. and min(r[8] for r in samples)<-100.
            else:
                assert abs(pos.y+1697.608)<2. and abs(pos.z-968.995)<2.,pos
            finish("PASS")
            return
        frame+=1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle=u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
