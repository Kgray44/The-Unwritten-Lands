"""Extend Core's WadeBoots PIE route with V while wet and across the dry return."""
import math
import traceback
import unreal as u
import Wade as route

flags = set(u.SystemLibrary.get_command_line().split())
assert {"-GazeFord", "-WadeTest", "-WadeBoots", "-FreeGaze", "-unattended",
        "-WaymarkTest", "-benchmark", "-fps=60"} <= flags
assert not flags.intersection({"-CoastShots", "-OpticsTrial", "-ExplorerCourse"})
seen = set()
walker = None
wet = []
film_samples = 0
gs = u.GameplayStatics


def observe(dt):
    global walker, film_samples
    if route.done:
        u.unregister_slate_post_tick_callback(handle)
        if "dry" not in seen:
            u.log("GAZE_FORD INCOMPLETE")
        return
    if route.stage < 2:
        return
    try:
        world = route.editor.get_game_world()
        pawn = gs.get_player_character(world, 0)
        pc = pawn.get_controller()
        cam = gs.get_player_camera_manager(world, 0)
        walker = walker or pawn
        assert pawn == walker and pc.get_view_target() == pawn
        gear = pawn.get_component_by_class(u.ExplorerGear)
        position = pawn.get_actor_location()
        feet = position.z-pawn.capsule_component.get_scaled_capsule_half_height()
        eye = cam.get_camera_location()-position
        assert eye.length() < 430 and abs(cam.get_camera_rotation().roll) < .1
        assert math.isfinite(cam.get_fov_angle())
        # Capture an uninterrupted leg on both sides of recovery. Exclude
        # the approach from the visual clip. Never mix it with a timing run.
        if "-GazeFilm" in flags and (film_samples or route.stage in (3,4) or feet < 6.) and film_samples < 480:
            if not film_samples:
                u.log(f"GAZE_FORD_FILM begin feet={feet:.2f}")
            u.SystemLibrary.execute_console_command(world,"Shot",pc)
            film_samples += 1
        if route.stage == 3:
            wet.append(eye.length())
            if feet < -20. and "out" not in seen:
                assert pc.local_walk_state().first_person
                pc.toggle_view()
                seen.add("out")
                u.log(f"GAZE_FORD third feet={feet:.2f} gap={eye.length():.1f}")
            elif feet < -120. and "in" not in seen:
                assert "out" in seen and not pc.local_walk_state().first_person
                pc.toggle_view()
                assert pc.local_walk_state().first_person
                seen.add("in")
                u.log(f"GAZE_FORD eye feet={feet:.2f} gap={eye.length():.1f}")
        if route.stage == 4 and "dry" not in seen:
            assert "in" in seen and not pc.local_walk_state().first_person
            age = gs.get_time_seconds(world)-route.returned
            if age > 1.:
                assert feet > 10 and eye.length() > 200. and not gear.near_body
                assert min(wet) < 100 and max(wet) > 160
                if "-GazeFilm" in flags:
                    u.log(f"GAZE_FORD_FILM dry samples={film_samples}")
                    assert 120 < film_samples < 480
                seen.add("dry")
                u.log(f"GAZE_FORD PASS wet={len(wet)} min={min(wet):.1f} max={max(wet):.1f} "
                      f"dry={eye.length():.1f} feet={feet:.1f} age={age:.3f}")
    except Exception:
        u.log_error(traceback.format_exc())
        u.log("GAZE_FORD FAIL")
        route.finish()


handle = u.register_slate_post_tick_callback(observe)
