"""First-person Wayfinder viewfinder and settings. Run only with a fresh isolated PIE profile."""
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args = set(u.SystemLibrary.get_command_line().split())
assert {"-FreeGaze", "-GazeProbe", "-GazeSettings", "-unattended", "-WaymarkTest", "-benchmark", "-fps=60"} <= args
gs = u.GameplayStatics
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
deadline = time.monotonic()+70
done = False
frame = -15
walker = None


def finish(result):
    global done, deadline
    u.log(f"GAZE_MENU {result} frame={frame}")
    done = True
    deadline = time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(dt):
    global frame, walker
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
        if not world or gs.get_time_seconds(world) < 1:
            return
        pawn = gs.get_player_character(world, 0)
        if not pawn and not walker:
            return
        walker = walker or pawn
        assert walker == pawn
        pc = pawn.get_controller()
        cam = gs.get_player_camera_manager(world, 0)
        gear = pawn.get_component_by_class(u.ExplorerGear)
        assert pc.get_view_target() == pawn and gear
        def test(action):
            u.SystemLibrary.execute_console_command(world, "FreeGaze.Check "+action, pc)
        angle = cam.get_fov_angle()
        gap = (cam.get_camera_location()-pawn.get_actor_location()).length()
        if frame == 0:
            pc.toggle_view()
        elif frame == 35:
            assert gear.near_body and gap < 100 and abs(angle-90) < .1
            test("acquire")
        elif frame == 68:
            assert abs(angle-36) < .1
            test("finder")
        elif frame == 81:
            assert gear.near_body and gap < 100 and abs(angle-42) < .1
            yaw = cam.get_camera_rotation().yaw-pc.get_control_rotation().yaw
            assert abs((yaw-17+180) % 360-180) < .2
            test("close")
        elif frame == 95:
            assert gear.near_body and gap < 100 and abs(angle-90) < .1
            test("acquire")
        elif frame == 130:
            assert abs(angle-36) < .1
            test("draft")
        elif frame == 141:
            assert abs(angle-36) < .1
            test("release")
        elif frame == 143:
            assert abs(angle-74) < .1 and gear.near_body
            pc.toggle_view()
        elif frame == 145:
            assert abs(angle-74) < .1 and not gear.near_body and 210 < gap < 255, gap
            test("defaults")
        elif frame == 190:
            assert abs(angle-90) < .1 and not gear.near_body and 310 < gap < 345
            finish("PASS")
        frame += 1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
