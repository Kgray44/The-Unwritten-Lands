"""Dedicated unattended listen-server and client in a single editor. No internet connection."""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args = set(u.SystemLibrary.get_command_line().split())
assert {"-GazePair", "-GazeProbe", "-FreeGaze", "-CompanionTest", "-unattended", "-WaymarkTest"} <= args
gs = u.GameplayStatics
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
settings = level.get_play_settings()
original = {key: settings.get_editor_property(key) for key in
            ("play_net_mode", "run_under_one_process", "play_number_of_clients", "launch_separate_server")}
deadline = time.monotonic()+90
done = False
players = []
frame = -18


def finish(result):
    global done, deadline
    u.log(f"GAZE_PAIR {result} frame={frame}")
    done = True
    deadline = time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def check(world, local, near, first, angle):
    pc = local.get_controller()
    cam = gs.get_player_camera_manager(world, 0)
    assert pc and pc.get_view_target() == local
    assert pc.local_walk_state().first_person == first
    assert abs(cam.get_fov_angle()-angle) < .1, cam.get_fov_angle()
    gap = (cam.get_camera_location()-local.get_actor_location()).length()
    assert gap < 100 if near else gap > 150, gap
    team = gs.get_all_actors_of_class(world, u.Character)
    assert len(team) == 2
    for actor in team:
        hidden = near and actor == local
        gear = actor.get_component_by_class(u.ExplorerGear)
        dress = actor.get_component_by_class(u.ExplorerWardrobe)
        assert gear and dress
        assert actor.mesh.get_editor_property("owner_no_see") == hidden
        assert bool(gear.near_body) == hidden
        assert dress.portrait.get_editor_property("owner_no_see") == hidden
        assert dress.cloak.get_editor_property("owner_no_see") == hidden
        for part in (dress.boots, dress.tunic):
            assert not part.get_editor_property("owner_no_see")
            assert part.get_material(0).get_scalar_parameter_value("NearView") == float(hidden)
        if hidden:
            assert gear.near_body.get_editor_property("only_owner_see")
            assert gear.near_body.get_collision_enabled() == u.CollisionEnabled.NO_COLLISION
    u.log(f"GAZE_PAIR_SAMPLE {frame} near={near} V={first} FOV={angle} gap={gap:.2f}")


def tick(dt):
    global frame
    if done:
        if not level.is_in_play_in_editor() or time.monotonic() >= deadline:
            u.unregister_slate_post_tick_callback(handle)
            try:
                for key, value in original.items():
                    settings.set_editor_property(key, value)
                assert all(settings.get_editor_property(k) == v for k, v in original.items())
                u.log("GAZE_PAIR_SETTINGS PASS")
            finally:
                u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER")
            return
        assert time.monotonic() < deadline
        if not level.is_in_play_in_editor():
            return
        worlds = u.EditorLevelLibrary.get_pie_worlds(False)
        host = next((w for w in worlds if gs.get_game_mode(w)), None)
        peer = next((w for w in worlds if not gs.get_game_mode(w)), None)
        if not host or not peer:
            return
        local = [gs.get_player_character(w, 0) for w in (host, peer)]
        if not players:
            if not all(p and p.character_movement.is_moving_on_ground() for p in local):
                return
            if any(len(gs.get_all_actors_of_class(w, u.Character)) != 2 for w in (host, peer)):
                return
            players.extend(local)
        assert players == local
        a, b = players
        def host_test(action):
            u.SystemLibrary.execute_console_command(host, "FreeGaze.Check "+action, a.get_controller())
        if frame == 0:
            # Scope each value to a transient modifier in its own PIE world.
            mods = [gs.get_player_camera_manager(w, 0).find_camera_modifier_by_class(u.FreeGazeCamera)
                    for w in (host, peer)]
            assert all(mods) and mods[0] != mods[1]
            for mod, angle, side in zip(mods, (82., 71.), (22., -22.)):
                mod.set_editor_property("eye_fov", angle)
                mod.set_editor_property("shoulder_cm", side)
            assert mods[0].get_editor_property("eye_fov") == 82.
            assert mods[1].get_editor_property("shoulder_cm") == -22.
            check(host, a, False, False, 90)
            check(peer, b, False, False, 90)
            b.get_controller().toggle_view()
        elif frame == 12:
            check(host, a, False, False, 90)
            cam = gs.get_player_camera_manager(host, 0)
            offset = cam.get_camera_location()-a.get_actor_location()
            yaw = math.radians(cam.get_camera_rotation().yaw)
            side = offset.y*math.cos(yaw)-offset.x*math.sin(yaw)
            partial = gs.get_player_camera_manager(peer, 0).get_fov_angle()
            u.log(f"GAZE_PAIR_BLEND tick={frame} peer={partial:.2f} hostSide={side:.2f}")
            assert 72. < partial < 89. and abs(side-22.) < 2.
        elif frame == 40:
            check(host, a, False, False, 90)
            check(peer, b, True, True, 71)
            host_test("acquire")
        elif frame == 80:
            check(host, a, True, False, 36)
            check(peer, b, True, True, 71)
            b.get_controller().toggle_view()
            a.get_controller().toggle_view()
        elif frame == 120:
            check(host, a, True, True, 36)
            check(peer, b, False, False, 90)
            host_test("release")
        elif frame == 160:
            check(host, a, True, True, 82)
            check(peer, b, False, False, 90)
            a.get_controller().toggle_view()
        elif frame == 200:
            check(host, a, False, False, 90)
            check(peer, b, False, False, 90)
            for current, actor, target in ((host, a, 22.), (peer, b, -22.)):
                cam = gs.get_player_camera_manager(current, 0)
                yaw = math.radians(cam.get_camera_rotation().yaw)
                offset = cam.get_camera_location()-actor.get_actor_location()
                side = offset.y*math.cos(yaw)-offset.x*math.sin(yaw)
                u.log(f"GAZE_PAIR_SHOULDER expected={target} observed={side:.2f}")
                assert abs(target-side) < 2., side
            finish("PASS")
        frame += 1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
try:
    settings.set_editor_property("play_net_mode", u.PlayNetMode.PIE_LISTEN_SERVER)
    settings.set_editor_property("run_under_one_process", True)
    settings.set_editor_property("play_number_of_clients", 2)
    settings.set_editor_property("launch_separate_server", False)
    level.editor_request_begin_play_with_settings(settings)
except Exception:
    u.log_error(traceback.format_exc())
    finish("FAIL")
