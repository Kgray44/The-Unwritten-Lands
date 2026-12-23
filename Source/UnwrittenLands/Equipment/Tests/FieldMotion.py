"""Leased, fixed-step Windward motion study. Never use these frames for timing."""
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

flags = set(u.SystemLibrary.get_command_line().lower().split())
assert {"-unattended","-waymarktest","-fieldcamera","-fieldedges","-fieldevidence",
        "-freegaze","-benchmark","-fps=24","-fieldmotion"}<=flags
assert "-fieldtiming" not in flags
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
gs = u.GameplayStatics
deadline = time.monotonic()+130.
done = False
last = None
index = -32
phases = set()


def finish(status):
    global done,deadline
    done = True
    deadline = time.monotonic()+8.
    u.log("FIELD_MOTION "+status)
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(dt):
    global index,last
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER player")
            return
        assert time.monotonic()<deadline
        world = editor.get_game_world()
        if not world or gs.get_time_seconds(world)<1.5:
            return
        now = gs.get_time_seconds(world)
        if last is not None and now<=last:
            return
        pawn = gs.get_player_character(world,0)
        if not pawn or not pawn.get_controller():
            return
        pc = pawn.get_controller()
        kit = pawn.get_component_by_class(u.FieldCamera)
        assert pc.get_view_target()==pawn and kit and pc.local_walk_state().solo
        if last is not None and index>=0:
            assert abs(now-last-1./24.)<.002
        last = now
        if index==144:
            assert kit.camera_phase()==0 and not kit.prop.is_visible() and kit.verified_prints==0
            assert {(0,i) for i in (0,1,2,3,4,7,8)} | {(1,i) for i in (0,1,2,3,4,7,8)} <= phases
            finish("PASS frames=144 hz=24")
            return
        if index in (-25,66):
            pc.set_control_rotation(u.Rotator(roll=0.,pitch=-6. if index<0 else 0.,yaw=150. if index<0 else 0.))
        def cmd(text):
            u.SystemLibrary.execute_console_command(world,text,pc)
        if index>=0:
            frame = index%72
            state = kit.camera_phase()
            first = pc.local_walk_state().first_person
            phases.add((int(first),state))
            fov = gs.get_player_camera_manager(world,0).get_fov_angle()
            if frame in (14,20,53):
                assert state==2 and kit.prop.is_visible()
            if frame==37:
                assert state==4 and abs(fov-39.598)<.1
            if frame==65:
                assert state==0 and not kit.prop.is_visible() and abs(fov-90.)<.2
            if index<66 or index>=72:
                assert first==(index>=72)
            u.log(f"FIELD_FRAME i={index} t={now:.5f} first={int(first)} state={state} fov={fov:.3f}")
            for at,button in ((3,"C"),(21,"RightMouseButton"),(43,"RightMouseButton"),(54,"C")):
                if frame in (at,at+2):
                    cmd("FieldCamera.TestKey "+("+" if frame==at else "-")+button)
            if index in (66,68):
                cmd("FieldCamera.TestKey "+("+" if index==66 else "-")+"V")
            cmd(f"FieldCamera.TestKey +MotionFrame{index}")
        index += 1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
