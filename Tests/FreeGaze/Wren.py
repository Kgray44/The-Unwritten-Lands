"""Solo offscreen Windward, 24 Hz game clock. Shot is only for visual review."""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args = set(u.SystemLibrary.get_command_line().split())
assert {"-FreeGaze", "-GazeWren", "-unattended", "-WaymarkTest", "-benchmark", "-fps=24"} <= args
assert "-ExplorerCourse" not in args and "-Embodiment" not in args
gs = u.GameplayStatics
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
settled = "-GazeSettled" in args
barrier = "-GazeBarrier" in args
assert not barrier or (settled and "-GazeProbe" in args and "-GazeFilm" not in args)
barrier_frames = "-GazeBarrierFrames" in args
assert not barrier_frames or barrier
plane = None
fixed_z = None
roof_checks = []
shelf_checks = []
return_states = []
checked = []
lead = 48 if settled else 0
count = 5*(lead+72)
deadline = time.monotonic()+210
done = False
walker = None
frame = -24
captures = 0
landing = []
previous = None
previous_step = None


def finish(result):
    global done, deadline
    u.log(f"GAZE_WREN {result} frames={frame} captures={captures}")
    done = True
    deadline = time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def ease(value):
    t = min(1, max(0, value))
    return t*t*(3-2*t)


def body(pawn, near):
    gear = pawn.get_component_by_class(u.ExplorerGear)
    dress = pawn.get_component_by_class(u.ExplorerWardrobe)
    assert gear and dress and bool(gear.near_body) == near
    assert pawn.mesh.get_editor_property("owner_no_see") == near
    for part in (dress.cloak, dress.portrait):
        assert part.get_editor_property("owner_no_see") == near
    for part in (dress.boots, dress.tunic):
        assert not part.get_editor_property("owner_no_see")
        assert part.get_material(0).get_scalar_parameter_value("NearView") == float(near)
    if near:
        assert gear.near_body.get_editor_property("only_owner_see")
        assert gear.near_body.get_collision_enabled() == u.CollisionEnabled.NO_COLLISION


def tick(dt):
    global frame, walker, captures, previous, previous_step, plane, fixed_z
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
        assert pawn == walker
        pc = pawn.get_controller()
        cam = gs.get_player_camera_manager(world, 0)
        coast = gs.get_actor_of_class(world, u.Island)
        assert pc.get_view_target() == pawn
        def cmd(s):
            u.SystemLibrary.execute_console_command(world, s, pc)
        if frame < 0:
            if frame == -24:
                if settled:
                    # This actor is the temporary PIE copy. Wait 2 s before
                    # each walk to include the full 1.8 s environmental settle.
                    coast.set_editor_property("transition_seconds", 1.)
                assert coast.select_face(0)
                pc.set_control_rotation(u.Rotator(yaw=0, pitch=-10))
            frame += 1
            return
        if frame >= count:
            assert captures == (35 if barrier_frames else count if "-GazeFilm" in args else 0)
            body(pawn, False)
            if settled:
                touchdown = next(i for (i, ground, _, _), prior in zip(landing[1:], landing)
                                 if not prior[1] and ground)
                before = [side for i, _, side, pitch in landing if 32 <= i <= 37 and pitch > -55.]
                reach = [side for i, _, side, pitch in landing
                         if touchdown-4 <= i <= touchdown+12 and pitch < -78.]
                assert reach and before and 15 < touchdown < 58, (touchdown, landing)
                u.log(f"GAZE_TOUCHDOWN tick={touchdown} baseline={min(before):.2f} "
                      f"maxReach={max(reach):.2f} forwardDelta={max(reach)-min(before):.2f}")
                assert max(reach) <= 54.1 and max(reach)-min(before) > .25, reach
                if barrier:
                    assert 33 <= touchdown <= 50
                    assert any(33 <= i <= 50 and abs(i-touchdown)<=4 and pitch < -78. and checked[i-33][0]<14.
                               for i, _, _, pitch in landing)
                    assert len(roof_checks)==len(shelf_checks)==12
                    assert len(return_states)==29 and all(return_states[:19]) and not return_states[-1]
                    assert sum(a!=b for a,b in zip(return_states,return_states[1:]))==1
                    u.log(f"GAZE_ANCHORS shelf={min(shelf_checks):.2f} roof={max(roof_checks):.2f} "
                          f"restore={33+return_states.index(False)}")
                    closest = min(r[0] for r in checked)
                    margin = min(r[1] for r in checked)
                    low = min(r[2] for r in checked)
                    u.log(f"GAZE_WALL_EYE samples={len(checked)} closest={closest:.2f} "
                          f"corners={margin:.2f} low={low:.2f}")
                    assert len(checked)==18 and 11.9 <= closest < 14 and margin > 0 and low >= 58.9 and max(r[2] for r in checked)<=69.1
            finish("PASS")
            return
        face, index = divmod(frame, 72+lead)
        i = index-lead
        if index == 0 and face:
            assert coast.select_face(face)
        here = pawn.get_actor_location()
        eye = cam.get_camera_location()-here
        aim = cam.get_camera_rotation()
        assert math.isfinite(eye.length()) and eye.length() < 480 and abs(aim.roll) < .1
        if barrier and face in (0,1):
            if i == 33:
                fixed_z = here.z
                cmd("FreeGaze.Check "+("shelf" if face==0 else "roof"))
            if 34 <= i <= 45:
                body(pawn, True)
                relative = cam.get_camera_location().z-fixed_z
                assert abs(here.z-fixed_z)<1.
                width, height = pc.get_viewport_size()
                z = [pc.deproject_screen_position_to_world(px,py)[0].z-fixed_z
                     for px in (0.,float(width-1)) for py in (0.,float(height-1))]
                if face == 0:
                    # Top is at +54, enclosing the capsule centre and +48 retry.
                    assert 65.9 <= relative < 80. and min(z)>54., (i,relative,z)
                    shelf_checks.append(relative)
                else:
                    # Underside at +66. Returning to +64 would intersect the roof.
                    assert 49. < relative <= 54.1 and max(z)<66., (i,relative,z)
                    roof_checks.append(relative)
                if i in (40,44):
                    assert 27. < math.hypot(eye.x,eye.y) < 36., (i,eye)
                if i == 45:
                    cmd("FreeGaze.Check clear")
            if 46 <= i <= 50:
                expected = 14.+16.*ease((-aim.pitch-12.)/44.)
                assert 49. < eye.z < 70. and abs(math.hypot(eye.x,eye.y)-expected)<1., (i,eye,expected)
                if i == 50:
                    assert eye.z > 55., eye
        if barrier and face==2:
            if i == 39:
                cmd("FreeGaze.Check acquire")
            if i == 40:
                cmd("FreeGaze.Check seal")
            if i == 42:
                cmd("FreeGaze.Check enclosed")
                cmd("FreeGaze.Check clear")
            if i == 45:
                cmd("FreeGaze.Check recovered")
        if barrier and face==3 and 33 <= i <= 61:
            near = bool(pawn.get_component_by_class(u.ExplorerGear).near_body)
            body(pawn, near)
            return_states.append(near)
        if face == 3 and settled and 10 <= i <= 60:
            if barrier:
                if i == 32:
                    yaw = math.radians(pawn.get_actor_rotation().yaw)
                    plane = (here, math.cos(yaw), math.sin(yaw))
                    cmd("FreeGaze.Check wall")
                elif 33 <= i <= 50:
                    base, x, y = plane
                    def margin(point):
                        offset = point-base
                        return 45.-x*offset.x-y*offset.y
                    width, height = pc.get_viewport_size()
                    assert width>0 and height>0
                    corners = [margin(pc.deproject_screen_position_to_world(px,py)[0])
                               for px in (0.,float(width-1)) for py in (0.,float(height-1))]
                    checked.append((margin(cam.get_camera_location()), min(corners), eye.z))
                    if i == 50:
                        cmd("FreeGaze.Check clear")
            landing.append((i, pawn.character_movement.is_moving_on_ground(),
                            math.hypot(eye.x, eye.y), aim.pitch))
        if i in (0, 71):
            body(pawn, False)
        if i in (39, 46):
            body(pawn, True)
            # The falling/landing leg permits a bounded forward lean to
            # clear the collar. Upright views should not move forward.
            reach = math.hypot(eye.x, eye.y)
            assert 49 < eye.z < 80 and reach < (55 if face == 3 else 36), eye
            if face == 3:
                u.log(f"GAZE_LANDING frame={frame} reach={reach:.2f} height={eye.z:.2f}")
        if i == -43:
            cmd("Input.+key LeftAlt")
        if i == -41:
            cmd("Input.+key MouseX 8")
        if i == -26:
            cmd("Input.+key MouseX 0")
        if i == -16:
            cmd("Input.-key LeftAlt")
        if i == -12:
            cmd("Input.-key MouseX")
        if i == 0:
            cmd("Input.+key W")
        if i == 14:
            cmd("Input.-key W")
        if i in (22, 51):
            pc.toggle_view()
        if face == 2 and i in (25, 28):
            pc.toggle_view()
        if face == 3 and i == 15:
            cmd("Input.+key SpaceBar")
        if face == 3 and i == 17:
            cmd("Input.-key SpaceBar")
        # Tilt to boots after entry and back toward the horizon before exit.
        pitch = -10.-66.*(ease((i-29)/10.)-ease((i-44)/10.))
        if face == 4:
            pitch += 85.*(ease((i-9)/11.)-ease((i-24)/9.))
        angle = 30.*math.sin(math.pi*max(0,i)/36.)
        if settled and face != 4:
            look = ease((i-29)/10.)-ease((i-44)/10.)
            pitch -= 9.*look
            angle += look*((pawn.get_actor_rotation().yaw-angle+180.) % 360.-180.)
        pc.set_control_rotation(u.Rotator(yaw=angle, pitch=pitch))
        step = eye-previous if previous is not None else None
        change = step.length() if step is not None else 0.
        if settled and face == 2 and i == 26:
            # One sample after the squall reversal. Compare actual displacements
            # in the same fixed 24 Hz world axes relative to the walker.
            delta = (step-previous_step).length()
            u.log(f"GAZE_REVERSAL frame={frame} first_cm={change:.2f} delta_cm={delta:.2f}")
            dot = step.x*previous_step.x+step.y*previous_step.y+step.z*previous_step.z
            assert 0. < change < 32. and delta < 75. and dot < 0.
        if settled and face == 2 and i in (27,28):
            # Check the rest of the return too, before the second inward leg.
            u.log(f"GAZE_RETRACE frame={frame} step_cm={change:.2f} reach={eye.length():.2f}")
            assert step.x < 0. and 0. < change < 48.
            if i == 28:
                # The input for the next switch was submitted above. Check
                # the rendered endpoint, independent of that new intent.
                assert eye.length() > 310.
                body(pawn, False)
        previous_step = step
        if settled and face == 4 and 22 <= i <= 31:
            assert change < 74., (frame, change)
        previous = eye
        u.log(f"GAZE_WREN_SAMPLE {frame} {face} {eye.x:.2f} {eye.y:.2f} {eye.z:.2f} "
              f"{aim.pitch:.1f} {aim.yaw:.1f} {change:.2f} {here.x:.1f}")
        if "-GazeFilm" in args or (barrier_frames and (
                (face==3 and 33 <= i <= 61) or (face in (0,1) and i in (40,46)) or
                (face==2 and i in (42,45)))):
            cmd("Shot")
            captures += 1
        frame += 1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
