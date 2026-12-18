"""Unattended two-pass Windward walk. Start at the ordinary arrival and walk across the ford."""
import math
import time
import traceback

import unreal as u
from GenesisPlayer import player_launched

flags=set(u.SystemLibrary.get_command_line().split())
assert {"-GazeProbe","-GazeCrossing","-FreeGaze","-Deterministic","-WaymarkTest","-unattended",
        "-WayfinderSkipFront","-RenderOffscreen","-benchmark","-fps=60"}<=flags
assert not {"-CreekReview","-ExplorerCourse","-StockCamera","-Embodiment","-FiveFaces"}&flags
gs=u.GameplayStatics
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
walker=last=motion=None
contacts=[]
listening=False
frame=-30
shots=wet=0
done=False
deadline=time.monotonic()+135.


def planted(left,position):
    # Read before the next foot can overwrite the shared LastFooting.
    step=gear.last_footing
    contacts.append((motion.contacts,left,step.left,step.server_seconds,step.has_environment,
                     step.creek,step.water_depth_cm,gear.water_contact))


def finish(result):
    global deadline,done,listening
    done=True
    if listening and motion and u.SystemLibrary.is_valid(motion):
        motion.on_foot_plant.remove_callable(planted)
    listening=False
    u.log(f"GAZE_CROSS {result} frame={frame} wet={wet} shots={shots}")
    deadline=time.monotonic()+8.
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(_):
    global frame,last,walker,gear,motion,pc,cam,count,shots,wet,listening
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            return finish("DEFER player")
        assert time.monotonic()<deadline
        world=editor.get_game_world()
        if not world or gs.get_time_seconds(world)<2.:
            return
        now=gs.get_time_seconds(world)
        if now==last:
            return
        pawn=gs.get_player_character(world,0)
        if not walker:
            if not pawn or not pawn.character_movement.is_moving_on_ground():
                return
            walker=pawn
            pc=pawn.get_controller()
            cam=gs.get_player_camera_manager(world,0)
            assert cam.find_camera_modifier_by_class(u.FreeGazeCamera)
            gear=pawn.get_component_by_class(u.ExplorerGear)
            motion=pawn.get_component_by_class(u.ExplorerMotion)
            assert gear and motion and pawn.get_component_by_class(u.ExplorerWardrobe)
            count=motion.contacts
            pc.get_hud().set_editor_property("show_hud",False)
        if last is not None:
            assert abs(now-last-1./60.)<.0002
        last=now
        pos=walker.get_actor_location()
        state=pc.local_walk_state()
        assert pawn==walker and pc.get_view_target()==walker and state.solo and state.ready
        def cmd(s):
            u.SystemLibrary.execute_console_command(world,s,pc)
        if frame==0:
            assert not state.first_person and math.hypot(pos.x,pos.y)<1.
            # Set direction once. No pawn relocation or camera transform override.
            pc.set_control_rotation(u.Rotator(pitch=-39.,yaw=-90.))
            cmd("FreeGaze.Check "+("stepControl" if "-GazeStepControl" in flags else "stepLive"))
            cmd("Input.+key V")
        if frame==4:
            cmd("Input.-key V")
        if frame==60:
            cmd("Input.+key W")
        if frame==486:
            cmd("Input.-key W")
        if frame==49:
            count=motion.contacts
            motion.on_foot_plant.add_callable(planted)
            listening=True
        if frame>=50:
            assert state.first_person and gear.near_body and abs(cam.get_fov_angle()-90.)<.01
            eye=cam.get_camera_location()-pos
            aim=cam.get_camera_rotation()
            speed=pawn.get_velocity().length()
            assert abs(math.remainder(aim.yaw+90.,360.))<.01 and abs(aim.roll)<.01 and eye.length()<112.
            u.log(f"GAZE_CROSS_SAMPLE {frame} {pos.x:.4f} {pos.y:.4f} {pos.z:.4f} {speed:.4f} "
                  f"{eye.x:.4f} {eye.y:.4f} {eye.z:.4f} {aim.pitch:.4f} {int(gear.water_contact)}")
            assert motion.contacts-count==len(contacts)<=2
            for index,left,reported,at,valid,creek,depth,body in contacts:
                count+=1
                assert index==count and left==reported and valid and abs(at-now)<.04
                if creek:
                    wet+=1
                u.log(f"GAZE_CROSS_PLANT {frame} {int(left)} {int(creek)} {depth:.4f} {int(body)}")
            if contacts:
                assert gear.last_footing.left==contacts[-1][1]
                contacts.clear()
            if 180<=frame<480 and frame%2==0 and "-GazeFilm" in flags:
                cmd("Shot")
                shots+=1
            if frame==540:
                assert pos.y< -2700. and speed<1. and wet>0 and not gear.water_contact
                assert shots==(150 if "-GazeFilm" in flags else 0)
                return finish("PASS")
        frame+=1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle=u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
