"""Free Gaze on the ordinary fitted explorer, using the existing seated gesture in solo PIE."""
import math
import time
import traceback

import unreal as u
from GenesisPlayer import player_launched

args = set(u.SystemLibrary.get_command_line().split())
assert {"-FreeGaze", "-WaymarkTest", "-GazeSeat", "-GazeProbe", "-RenderOffscreen",
        "-unattended", "-Deterministic", "-benchmark", "-fps=24"} <= args
assert not args.intersection({"-Embodiment", "-ClassicWalker", "-ExplorerCourse"})
gs = u.GameplayStatics
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
deadline = time.monotonic()+135
done = False
walker = None
frame = -30
samples = []
shots = 0


def finish(result):
    global done, deadline
    u.log(f"GAZE_SEAT {result} frame={frame} shots={shots}")
    done = True
    deadline = time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def ease_pitch(pitch):
    t=min(1.,max(0.,(-pitch-12.)/44.))
    return t*t*(3.-2.*t)


def tick(dt):
    global walker, frame, pc, half, radius, origin, ticket, last, shots
    if done:
        if not level.is_in_play_in_editor() or time.monotonic() >= deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER player")
            return
        assert time.monotonic() < deadline
        world = editor.get_game_world()
        if not world or gs.get_time_seconds(world) < 2.:
            return
        pawn = gs.get_player_character(world, 0)
        capsule = pawn.capsule_component
        if not walker:
            walker, pc = pawn, pawn.get_controller()
            half = capsule.get_scaled_capsule_half_height()
            radius = capsule.get_scaled_capsule_radius()
            pc.get_hud().set_editor_property("show_hud",False)
            u.SystemLibrary.execute_console_command(world,"FreeGaze.Check seatFloor",pc)
            floor,=gs.get_all_actors_with_tag(world,"GazeFixture")
            centre,extent=floor.get_actor_bounds(True)
            assert abs(centre.z+extent.z-16000.)<.01 and extent.x>=2000.
            # Place once on the flat, disposable course before recording anything.
            pawn.set_actor_location(u.Vector(2000.,18000.,16000.+half+5.),False,True)
            pawn.set_actor_rotation(u.Rotator(yaw=0.),False)
            pc.set_control_rotation(u.Rotator(pitch=-12.,yaw=0.))
            return
        assert pawn==walker and pc.get_view_target()==pawn and pc==pawn.get_controller()
        assert half==capsule.get_scaled_capsule_half_height() and radius==capsule.get_scaled_capsule_radius()
        if frame<0:
            frame += 1
            return

        pos = pawn.get_actor_location()
        now = gs.get_time_seconds(world)
        if frame==0:
            origin = pos.copy()
        else:
            assert abs(now-last-1./24.)<.003
        last = now
        assert (pos-origin).length()<.5 and pawn.get_velocity().length()<1.
        assert pawn.character_movement.is_moving_on_ground()
        expr = pawn.get_component_by_class(u.ExplorerExpression)
        gear = pawn.get_component_by_class(u.ExplorerGear)
        dress = pawn.get_component_by_class(u.ExplorerWardrobe)
        assert expr and gear and dress
        cam = gs.get_player_camera_manager(world,0)
        eye = cam.get_camera_location()-pos
        tilt = cam.get_camera_rotation()
        drop = expr.seated_amount()
        assert math.isfinite(eye.length()) and abs(tilt.roll)<.1 and 0.<=drop<=1.
        near = bool(gear.near_body)
        for part in (pawn.mesh,dress.portrait,dress.cloak):
            assert part.get_editor_property("owner_no_see")==near
        for part in (dress.tunic,dress.boots):
            assert not part.get_editor_property("owner_no_see")
            assert part.get_material(0).get_scalar_parameter_value("NearView")==float(near)
        if near:
            assert gear.near_body.get_editor_property("only_owner_see")
            assert gear.near_body.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION
        if frame in (0,85,155):
            assert not near and eye.length()>200. and not pc.local_walk_state().first_person
        if 62<=frame<=94:
            assert drop>.999 and expr.expression.gesture==u.ExplorerGesture.SIT
        if 17<=frame<=68 or 97<=frame<=138:
            assert near and eye.length()<100. and pc.local_walk_state().first_person
            assert abs(eye.z-(64.-76.*drop))<12.,(frame,eye.z,drop)
        if frame in (18,64,105,137):
            wanted=14.+16.*max(drop, ease_pitch(tilt.pitch))
            assert abs(eye.z-(64.-76.*drop))<1. and abs(eye.x-wanted)<1.,(frame,eye,drop)
            u.log(f"GAZE_SEAT_EYE frame={frame} height={eye.z:.2f} x={eye.x:.2f} drop={drop:.3f}")
        if frame in (4,69,86,139):
            pc.toggle_view()
        if frame==20:
            assert expr.can_express() and expr.perform_gesture(pc,u.ExplorerGesture.SIT)
            ticket = expr.expression.ticket.copy()
        if frame==110:
            assert expr.cancel_expression(pc,ticket) and not expr.cancel_expression(pc,ticket)
        if frame>=132:
            assert drop==0. and expr.expression.gesture==u.ExplorerGesture.IDLE
        look = min(1.,max(0.,min((frame-52)/9.,(81-frame)/9.)))
        pc.set_control_rotation(u.Rotator(pitch=-12.-56.*look*look*(3.-2.*look),yaw=0.))
        samples.append(eye.z)
        if "-GazeFilm" in args:
            u.SystemLibrary.execute_console_command(world,"Shot",pc)
            shots += 1
        if frame==155:
            def peak(lo,hi):
                return max(abs(samples[i]-samples[i-1]) for i in range(lo+1,hi+1))
            down, up = peak(18,67), peak(102,138)
            u.log(f"GAZE_SEAT_STEPS down={down:.2f} up={up:.2f} delta={samples[18]-samples[64]:.2f}")
            assert down<6. and up<14. and abs(samples[18]-samples[64]-76.)<1.
            assert shots==(156 if "-GazeFilm" in args else 0)
            finish("PASS")
            return
        frame += 1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
