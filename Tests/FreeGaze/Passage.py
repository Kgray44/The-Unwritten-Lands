"""Temporary collision in a fitted, standalone Windward PIE world."""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

options = set(u.SystemLibrary.get_command_line().split())
assert {"-GazePassage", "-FreeGaze", "-GazeProbe", "-unattended",
        "-WaymarkTest", "-benchmark", "-fps=60"} <= options
assert not options.intersection({"-GazePair","-CompanionTest","-ExplorerCourse","-Embodiment"})
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
gs = u.GameplayStatics
base = u.Vector(0., 18000., 16000.)
done = False
deadline = time.monotonic()+100
walker = None
blocks = []
observations = []
frame = 0


def finish(result):
    global done, deadline
    done = True
    deadline = time.monotonic()+8
    u.log(f"GAZE_PASSAGE {result} frame={frame}")
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def clearance(pos):
    # Signed distance to the closest face of the axis-aligned test boxes.
    # Include the original floor and the back wall at X = -140.
    p = pos-base
    return min(p.z, p.x+140., *(max(abs(p.x-x)-dx/2., abs(p.y-y)-dy/2., abs(p.z-z)-dz/2.)
                               for x, y, z, dx, dy, dz in blocks))


def build(world, pawn):
    assert level.is_in_play_in_editor() and world == pawn.get_world()
    assert world != editor.get_editor_world() and gs.get_game_mode(world)
    assert len(gs.get_all_actors_of_class(world, u.Character)) == 1
    assert pawn.get_component_by_class(u.ExplorerGear)
    u.SystemLibrary.execute_console_command(world,"FreeGaze.Check passage",pawn.get_controller())
    boxes=gs.get_all_actors_with_tag(world,"GazeFixture")
    assert len(boxes)==5
    blocks.extend([(50., -72., 100., 370., 8., 200.),
                   (50., 72., 100., 370., 8., 200.),
                   (50., 0., 210., 370., 152., 20.)])
    for x,y,z,dx,dy,dz in blocks+[(2000.,0.,-25.,5000.,1600.,50.),(-160.,0.,150.,40.,1600.,300.)]:
        actor,=[a for a in boxes if (a.get_actor_location()-base-u.Vector(x,y,z)).length()<.1]
        centre,extent=actor.get_actor_bounds(True)
        assert (centre-base-u.Vector(x,y,z)).length()<.1
        assert (extent-u.Vector(dx*.5,dy*.5,dz*.5)).length()<.1
    pawn.set_actor_location_and_rotation(base+u.Vector(0., 0., 95.), u.Rotator(), False, True)


def verify():
    def gaps(a, b):
        return [gap for i, gap, _ in observations if a <= i <= b]
    wall, side, roof = gaps(10, 22), gaps(30, 47), gaps(65, 95)
    assert max(wall) < 160., wall
    assert max(side) < 115., side
    assert max(roof) < 160., roof
    assert min(gaps(170, 181)) < 100., gaps(170,181)
    assert min(gaps(377, 386)) > 305.
    closest = min(d for _, _, d in observations)
    u.log(f"GAZE_CLEARANCE frames={len(observations)} cornerChecks={4*len(observations)} "
          f"wall={max(wall):.2f} side={max(side):.2f} ceiling={max(roof):.2f} "
          f"minFree={closest:.2f} restored={min(gaps(377,386)):.2f}")


def tick(dt):
    global frame, walker, saved_offset, test_arm, test_camera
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
        pawn = gs.get_player_character(world, 0)
        if walker is None:
            if not pawn or not pawn.get_controller():
                return
            build(world, pawn)
            walker = pawn
        assert pawn == walker
        pc = pawn.get_controller()
        cam = gs.get_player_camera_manager(world, 0)
        arm = pawn.get_component_by_class(u.SpringArmComponent)
        assert pc.get_view_target() == pawn and arm
        if frame >= 6:
            eye = cam.get_camera_location()
            gap = (eye-pawn.get_actor_location()).length()
            assert math.isfinite(gap) and abs(cam.get_camera_rotation().roll)<.01
            width, height = pc.get_viewport_size()
            assert width > 0 and height > 0
            distances = [clearance(eye)]
            for x in (0., float(width-1)):
                for y in (0., float(height-1)):
                    point, direction = pc.deproject_screen_position_to_world(x, y)
                    assert .99 < direction.length() < 1.01
                    distances.append(clearance(point))
            assert min(distances) > 0., (frame, eye-base, distances)
            observations.append((frame, gap, min(distances)))
        if frame == 57:
            # Put only the camera pivot inside the ceiling. The capsule
            # remains clear. The coordinator should retry from the centre.
            # Editor property notifications can reconstruct a Blueprint's
            # components and invalidate the controller's camera references.
            test_arm=arm
            test_camera=pawn.get_component_by_class(u.CameraComponent)
            assert test_camera
            saved_offset = arm.get_editor_property("target_offset").copy()
            # Rig height varies with the fitted body. Aim at the real
            # ceiling centre so this tests penetration on every rig.
            ceiling = base+u.Vector(0., 0., blocks[2][2])
            arm.set_editor_property("target_offset", ceiling-arm.get_world_location(),
                                    notify_mode=u.PropertyAccessChangeNotifyMode.NEVER)
        if frame>=58:
            assert arm==test_arm and test_camera==pawn.get_component_by_class(u.CameraComponent),frame
        if frame == 58:
            start = arm.get_world_location()+arm.get_editor_property("target_offset")
            assert clearance(start)<-4., start-base
            u.log(f"GAZE_START penetration={-clearance(start):.2f}")
        if frame == 100:
            arm.set_editor_property("target_offset", saved_offset,
                                    notify_mode=u.PropertyAccessChangeNotifyMode.NEVER)
        if frame==101:
            assert (arm.get_editor_property("target_offset")-saved_offset).length()<.01
        if frame in (115, 123, 143, 184):
            was_first=pc.local_walk_state().first_person
            pc.toggle_view()
            assert pc.local_walk_state().first_person!=was_first, frame
        pitch = -62. if 50 <= frame < 100 else 0.
        yaw = 90. if 24 <= frame < 50 else 0.
        if 103 <= frame < 142:
            yaw = -135.+(frame-103)*12. if frame < 123 else 105.-(frame-123)*12.
        pc.set_control_rotation(u.Rotator(pitch=pitch, yaw=yaw))
        if frame in (205, 321):
            key = "Input.+key W" if frame == 205 else "Input.-key W"
            u.SystemLibrary.execute_console_command(world, key, pc)
        if frame == 387:
            assert not pc.local_walk_state().first_person
            assert (pawn.get_actor_location()-base).x>650.
            verify()
            finish("PASS")
        frame += 1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
