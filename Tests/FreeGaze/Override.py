"""Use a disposable solo Windward session with -FreeGaze -GazeProbe -benchmark -fps=60.
Require the thirty-five native GAZE_PROBE PASS records as well as the end marker.
"""
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args = set(u.SystemLibrary.get_command_line().split())
assert {"-FreeGaze", "-GazeProbe", "-unattended", "-WaymarkTest", "-benchmark", "-fps=60"} <= args
gs = u.GameplayStatics
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
deadline = time.monotonic()+70
done = False
frame = -15
walker = None
before_gap = None
returns = ([], [])
exchange = []


def finish(result):
    global done, deadline
    u.log(f"GAZE_RESTORE {result} frame={frame}")
    done = True
    deadline = time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(dt):
    global frame, walker, before_gap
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
        if 252 <= frame <= 284 or 318 <= frame <= 350:
            index = 0 if frame <= 284 else 1
            path = returns[index]
            path.append((angle, cam.get_camera_location()-pawn.get_actor_location(), bool(gear.near_body)))
            if len(path)==33:
                increments = [b[0]-a[0] for a,b in zip(path,path[1:])]
                distances = [(b[1]-a[1]).length() for a,b in zip(path,path[1:])]
                swaps = [i for i in range(1,len(path)) if path[i-1][2]!=path[i][2]]
                u.log(f"GAZE_LOWER removed={1-index} peak_deg={max(increments):.3f} "
                      f"peak_cm={max(distances):.3f} swaps={swaps}")
                assert min(increments)>=-.001 and max(increments)<4.
                assert max(distances)<36. and path[0][2] and not path[-1][2] and len(swaps)==1
                assert abs(path[24][0]-90.)<.1
                if index:
                    pairs = list(zip(*returns))
                    error = max((a[1]-b[1]).length() for a,b in pairs)
                    degrees = max(abs(a[0]-b[0]) for a,b in pairs)
                    u.log(f"GAZE_LOWER_COMPARE samples={len(pairs)} cm={error:.3f} deg={degrees:.4f}")
                    assert error<.25 and degrees<.01 and all(a[2]==b[2] for a,b in pairs)
        if frame==220:
            test("gradeStart")
        elif frame in (252,318):
            test("gradeFull")
        elif frame in (253,319):
            test("gradeFirst")
        elif frame in (276,284,342,350):
            test("gradeEnd")
        if frame in (0, 91, 180):
            assert abs(angle-90) < .1
            test("acquire")
        elif frame in (10, 102):
            pc.toggle_view()
        elif frame == 20:
            test("raiseForecast")
        elif frame == 37:
            assert abs(angle-36) < .1 and gear.near_body
            test("zoom")
        elif frame == 41:
            assert abs(angle-22) < .1
            test("renew")
        elif frame == 42:
            assert 22. < angle < 24., angle
        elif frame == 50:
            assert abs(angle-36.) < .1
            test("release")
        elif frame == 85:
            assert pc.local_walk_state().first_person and gear.near_body and gap < 100
        elif frame == 128:
            assert abs(angle-36) < .1
            before_gap = cam.get_camera_location(), cam.get_camera_rotation()
            test("hitch")
        elif frame == 129:
            position, rotation = before_gap
            movement = (cam.get_camera_location()-position).length()
            turn = cam.get_camera_rotation()
            change = max(abs((a-b+180.)%360.-180.) for a,b in
                         ((rotation.pitch,turn.pitch),(rotation.yaw,turn.yaw),(rotation.roll,turn.roll)))
            u.log(f"GAZE_AFTER_GAP fov={angle:.3f} shift={movement:.4f} turn={change:.4f}")
            assert abs(angle-36.) < .1 and movement < .1 and change < .01 and gear.near_body
        elif frame == 130:
            assert not pc.local_walk_state().first_person and gear.near_body and abs(angle-36) < .1
            test("release")
        elif frame == 150:
            test("lowerForecast")
        elif frame == 170:
            assert not gear.near_body and gap > 200
        elif frame == 189:
            test("cut")
        elif frame == 220:
            assert abs(angle-90) < .1 and gap > 200 and not gear.near_body
            test("attach")
        elif frame == 252:
            assert abs(angle-36) < .1 and gear.near_body
            test("detach")
        elif frame in (264, 330):
            test("grade")
        elif frame == 286:
            assert abs(angle-90) < .1 and gap > 200 and not gear.near_body
            test("acquire")
        elif frame == 318:
            assert abs(angle-36) < .1 and gear.near_body
            test("release")
        elif frame == 350:
            assert abs(angle-90) < .1 and gap > 200 and not gear.near_body
            test("acquire")
        elif frame == 382:
            assert abs(angle-36.) < .1 and gear.near_body
            test("release")
        elif 388 <= frame <= 400:
            exchange.append((angle,cam.get_camera_location()-pawn.get_actor_location()))
            if frame == 388:
                assert abs(angle-44.4375) < .1
                test("exchange")
            if frame == 389:
                # A token change must not apply the replacement lens at the
                # previous lens's high weight or jump to its offset.
                assert 0 < exchange[0][0]-angle < 2.
                assert (exchange[0][1]-exchange[1][1]).length() < 9.
            if frame in (392,394,395):
                test("exchanging")
            if frame == 400:
                assert len(exchange)==13 and abs(angle-22.) < .01 and gear.near_body
                assert all(-.001 <= a[0]-b[0] < 6. for a,b in zip(exchange,exchange[1:]))
                test("exchanged")
        elif frame == 401:
            shifted = cam.get_camera_location()-pawn.get_actor_location()
            assert abs((shifted-exchange[-1][1]).length()-12.) < .1
            assert abs(angle-22.) < .01
            test("offset")
        elif frame == 432:
            assert abs(angle-90.) < .1 and gap > 200 and not gear.near_body
            test("gradeEnd")
            finish("PASS")
        frame += 1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
