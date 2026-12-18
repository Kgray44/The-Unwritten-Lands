"""Extend Core's WadeBoots PIE route with V while wet and across the dry return."""
import math
import traceback
import unreal as u

flags = set(u.SystemLibrary.get_command_line().split())
assert {"-GazeFord", "-WadeTest", "-WadeBoots", "-Deterministic", "-unattended",
        "-WaymarkTest", "-benchmark", "-fps=60"} <= flags
assert not flags.intersection({"-CoastShots", "-OpticsTrial", "-ExplorerCourse", "-CompanionTest",
                               "-StormWalk", "-FieldCamera", "-StockCamera", "-FiveFaces", "-Embodiment"})
stock = "-GazeFordStock" in flags
lens = "-GazeFordLens" in flags
assert stock != ("-FreeGaze" in flags)
assert not lens or (not stock and "-GazeProbe" in flags and "-GazeFilm" not in flags)
assert not stock or "-GazeFilm" not in flags
# Wade starts play at import. Validate the isolated setup before that happens.
import Wade as route

mode = "lens" if lens else "stock" if stock else "gaze"
seen = set()
walker = None
wet = []
last_eye = None
film_samples = 0
gs = u.GameplayStatics


def observe(dt):
    global walker, film_samples, last_eye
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
        angle = cam.get_fov_angle()
        assert math.isfinite(angle)

        def probe(step):
            u.SystemLibrary.execute_console_command(world, "FreeGaze.Check "+step, pc)

        # Distances are relative to this same pawn, including the return.
        # Do not mistake the authority's shore teleport for a camera step.
        step = (eye-last_eye).length() if last_eye is not None else 0.
        last_eye = eye
        u.log(f"GAZE_WATER {mode} {route.stage} {gs.get_time_seconds(world):.4f} "
              f"{position.x:.3f} {position.y:.3f} {feet:.3f} {eye.length():.3f} {step:.3f} "
              f"{angle:.3f} {int(pc.local_walk_state().first_person)} {int(bool(gear.near_body))}")
        # Capture an uninterrupted leg on both sides of recovery. Exclude
        # the approach from the visual clip. Never mix it with a timing run.
        if "-GazeFilm" in flags and (film_samples or route.stage in (3,4) or feet < 6.) and film_samples < 480:
            if not film_samples:
                u.log(f"GAZE_FORD_FILM begin feet={feet:.2f}")
            u.SystemLibrary.execute_console_command(world,"Shot",pc)
            film_samples += 1
        if route.stage == 3:
            if lens and not wet:
                assert pc.local_walk_state().first_person and abs(angle-90.) < .1
                probe("gradeStart")
                probe("acquire")
            wet.append(eye.length())
            if feet < -20. and "out" not in seen:
                assert pc.local_walk_state().first_person
                pc.toggle_view()
                seen.add("out")
                u.log(f"GAZE_FORD third feet={feet:.2f} gap={eye.length():.1f}")
            # Leave enough depth for a complete second switch before Core
            # returns the same walker. Wade still requires crossing -120 cm.
            elif feet < -90. and "in" not in seen:
                assert "out" in seen and not pc.local_walk_state().first_person
                if lens:
                    assert abs(angle-36.) < .1 and gear.near_body
                    probe("gradeFull")
                pc.toggle_view()
                assert pc.local_walk_state().first_person
                seen.add("in")
                u.log(f"GAZE_FORD eye feet={feet:.2f} gap={eye.length():.1f}")
            elif "in" in seen and "settled" not in seen and gear.near_body and eye.length() < 100:
                seen.add("settled")
                u.log(f"GAZE_FORD near feet={feet:.2f} gap={eye.length():.1f}")
        if route.stage == 4 and "dry" not in seen:
            assert "in" in seen and not pc.local_walk_state().first_person
            if not stock:
                assert "settled" in seen, "Eye view interrupted by the shore return"
            age = gs.get_time_seconds(world)-route.returned
            if lens:
                # No release on entry to deep water. Core's normal recovery
                # must revoke ownership, clear the grade and allow a fresh grip.
                if age > .08 and "returned" not in seen:
                    assert abs(angle-90.) < .1
                    probe("gradeEnd")
                    probe("acquire")
                    seen.add("returned")
                elif age > .56 and "released" not in seen:
                    assert "returned" in seen and gear.near_body and abs(angle-36.) < .1
                    probe("gradeFull")
                    probe("release")
                    seen.add("released")
            if age > 1.1:
                assert feet > 10 and eye.length() > 200. and not gear.near_body
                assert min(wet) < 100 and abs(angle-90.) < .1
                if lens:
                    assert "released" in seen
                    probe("gradeEnd")
                else:
                    assert max(wet) > 160
                if "-GazeFilm" in flags:
                    u.log(f"GAZE_FORD_FILM dry samples={film_samples}")
                    assert 120 < film_samples < 480
                seen.add("dry")
                u.log(f"GAZE_FORD PASS wet={len(wet)} min={min(wet):.1f} max={max(wet):.1f} "
                      f"dry={eye.length():.1f} feet={feet:.1f} age={age:.3f} mode={mode}")
    except Exception:
        u.log_error(traceback.format_exc())
        u.log("GAZE_FORD FAIL")
        route.finish()


handle = u.register_slate_post_tick_callback(observe)
