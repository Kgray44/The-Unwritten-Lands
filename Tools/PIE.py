"""Run in an unattended, dedicated editor process, never a shared session."""
import math
import traceback
import unreal as u

level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
events = [(1, "Input.+key W"), (1.35, "Input.+key MouseX 1"),
          (1.65, "Input.-key MouseX"), (1.7, "Input.+key SpaceBar"),
          (1.95, "Input.-key SpaceBar"), (2.3, "Input.-key W")]
start = None
peak = -1e9
ending = False
frames = 0

def test_tick(dt):
    global start, peak, ending, frames
    try:
        if ending:
            if level.is_in_play_in_editor():
                return
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
            return
        world = editor.get_game_world()
        if not world:
            return
        pawn = u.GameplayStatics.get_player_character(world, 0)
        if not pawn or not pawn.get_controller():
            return
        now = u.GameplayStatics.get_time_seconds(world)
        pos = pawn.get_actor_location()
        yaw = pawn.get_control_rotation().yaw
        grounded = pawn.get_character_movement().is_moving_on_ground() if hasattr(pawn, 'get_character_movement') else pawn.character_movement.is_moving_on_ground()
        if not start:
            if not grounded and now < 8:
                return
            start = now, pos, yaw
            u.log(f"GENESIS_START {pawn.get_name()} {pos} yaw={yaw} grounded={grounded}")
        t = now - start[0]
        frames += 1
        peak = max(peak, pos.z)
        if events and t >= events[0][0]:
            cmd = events.pop(0)[1]
            u.log(f"GENESIS_INPUT {cmd} at {pos} yaw={yaw}")
            u.SystemLibrary.execute_console_command(world, cmd, pawn.get_controller())
        if t >= 4 and not events:
            p = start[1]
            distance = math.hypot(pos.x-p.x, pos.y-p.y)
            turn = abs((yaw-start[2]+180)%360-180)
            rise = peak-p.z
            ok = distance > 60 and turn > 0.1 and rise > 20 and grounded
            u.log(f"GENESIS_PIE {'PASS' if ok else 'FAIL'} distance_cm={distance} turn_deg={turn} jump_cm={rise} grounded={grounded} frames={frames}")
            ending = True
            level.editor_request_end_play()
    except Exception:
        u.log_error(traceback.format_exc())
        ending = True
        level.editor_request_end_play()

u.log("GENESIS_REQUEST_PIE")
level.editor_request_begin_play()
handle = u.register_slate_post_tick_callback(test_tick)
