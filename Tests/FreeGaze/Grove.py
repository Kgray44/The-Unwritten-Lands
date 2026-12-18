"""Real collidable Windward instances. Use only in a disposable solo PIE session."""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args = set(u.SystemLibrary.get_command_line().split())
assert {"-FreeGaze", "-GazeGrove", "-unattended", "-WaymarkTest", "-benchmark", "-fps=60"} <= args
assert "-ExplorerCourse" not in args
gs = u.GameplayStatics
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
done = False
drain = 0
deadline = time.monotonic()+120
walker = None
obstacles = []
frame = 0
samples = []


def finish(state):
    global done, deadline
    done = True
    u.log(f"GAZE_GROVE {state} frame={frame}")
    deadline = time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def places(island, origin, radius):
    # Approach from the spawn side. Confirm collision with the component's
    # own simple trace before choosing the nearest reachable trunk and rock.
    for kind, names in (("fir", {"SM_FirNanite", "SM_Fir", "SM_FirRange", "SM_Spruce"}),
                        ("rock", {"SM_BoulderFit"})):
        candidates = []
        for batch in island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent):
            asset = batch.get_editor_property("static_mesh")
            if not asset or asset.get_name() not in names or batch.get_collision_enabled() == u.CollisionEnabled.NO_COLLISION:
                continue
            for j in range(batch.get_instance_count()):
                p = batch.get_instance_transform(j, True).translation
                d = (p-origin).length()
                if d < 4800:
                    candidates.append((d, batch, p))
        for d, batch, p in sorted(candidates, key=lambda row: row[0]):
            if d < 300:
                continue
            yaw = math.atan2(origin.y-p.y, origin.x-p.x)
            forward = u.Vector(math.cos(yaw), math.sin(yaw), 0.)
            here = p+forward*215.
            here.z = island.sample_environment(here).floor_z+92.
            to = here-forward*320.
            to.z -= 20. if kind == "rock" else 0.
            hit = batch.line_trace_component(here, to, False, False, False)
            if hit and radius+40 < (hit[0]-here).length() < 275:
                yield kind, batch, here, math.degrees(yaw)
                break
        else:
            raise AssertionError(f"No collidable {kind} within local route")


def corners(pc, cam, batch, eye):
    # FSceneView deprojects z=1 at the current view's near plane. The
    # returned origins exercise the actual camera cache and viewport.
    width, height = pc.get_viewport_size()
    assert width > 0 and height > 0
    aim = cam.get_camera_rotation()
    yaw, pitch = math.radians(aim.yaw), math.radians(aim.pitch)
    forward = (math.cos(yaw)*math.cos(pitch), math.sin(yaw)*math.cos(pitch), math.sin(pitch))
    depths = []
    for x, y in ((0, 0), (width-1, 0), (0, height-1), (width-1, height-1)):
        origin, direction = pc.deproject_screen_position_to_world(float(x), float(y))
        assert .99 < direction.length() < 1.01
        delta = origin-eye
        depth = delta.x*forward[0]+delta.y*forward[1]+delta.z*forward[2]
        assert 0. < depth < 50., depth
        depths.append(depth)
        assert not batch.line_trace_component(eye, origin, False, False, False), (x, y, depth)
    assert max(depths)-min(depths) < .05
    return max(depths)


def tick(dt):
    global frame, walker, drain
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
        if not world or gs.get_time_seconds(world) < 1.:
            return
        # Shot is serviced by the next draw. Keep PIE and the last
        # camera alive until the final requested frame has been consumed.
        if drain:
            drain -= 1
            if not drain:
                finish("PASS")
            return
        pawn = gs.get_player_character(world, 0)
        if not walker:
            if not pawn or not pawn.character_movement.is_moving_on_ground():
                return
            walker = pawn
            island = gs.get_actor_of_class(world, u.Island)
            obstacles.extend(places(island, pawn.get_actor_location(), pawn.capsule_component.get_scaled_capsule_radius()))
        assert walker == pawn
        pc = pawn.get_controller()
        cam = gs.get_player_camera_manager(world, 0)
        leg, i = divmod(frame, 246)
        kind, batch, here, yaw = obstacles[leg]
        if i == 0:
            samples.clear()
            pawn.set_actor_location(here+u.Vector(0., 0., 4.), False, True)
        # Centre the diagonal shoulder on this collider. Try a rapid reverse
        # through both sides of the edge, then V during compression.
        angle = 0. if i < 30 else min(110., (i-30)*5., max(0., (118-i)*5.))
        pitch = 11. if kind == "rock" else 0.
        pc.set_control_rotation(u.Rotator(yaw=yaw+4.+angle, pitch=pitch))
        if i in (135, 149, 155, 201):
            pc.toggle_view()
        if i > 10:
            centre = pawn.get_actor_location()
            eye = cam.get_camera_location()
            distance = (eye-centre).length()
            assert math.isfinite(distance) and distance < 400.
            assert (centre-here).length() < 24.
            assert not batch.line_trace_component(centre, eye, False, False, False), (kind, i, distance)
            plane = corners(pc, cam, batch, eye)
            samples.append((i, distance, plane))
        if "-GazeFilm" in args and i >= 6:
            if i == 6:
                u.log(f"GAZE_GROVE_FILM {kind} first={frame}")
            u.SystemLibrary.execute_console_command(world,"Shot",pc)
        if i == 245:
            blocked = min(d for t, d, _ in samples if t < 30)
            clear = max(d for t, d, _ in samples if 70 < t < 97)
            near = max(d for t, d, _ in samples if 188 < t < 200)
            u.log(f"GAZE_OBSTACLE {kind} blocked={blocked:.1f} clear={clear:.1f} near={near:.1f}")
            contact = max(plane for t, d, plane in samples if t < 30 and d < 285)
            released = max(plane for t, _, plane in samples if 70 < t < 97)
            u.log(f"GAZE_CORNERS {kind} checked={4*len(samples)} near={contact:.3f} recovered={released:.3f}")
            assert contact <= 4.05 and released >= contact-.05
            assert blocked < 285 and clear > 285 and near < 100
            assert not pc.local_walk_state().first_person
            if leg == 1:
                if "-GazeFilm" in args:
                    drain = 6
                else:
                    finish("PASS")
                return
        frame += 1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
