"""Rendered Windward trial in an unattended editor. Never save levels or settings."""
import time
import traceback

import unreal as u
from GenesisPlayer import player_launched

args = u.SystemLibrary.get_command_line().split()
assert all(flag in args for flag in ("-unattended", "-Embodiment", "-ExplorerPack", "-ExplorerStride", "-FaceControls"))
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
gs = u.GameplayStatics
deadline = time.monotonic()+105
done = False
start = None
last = -1
peak = 0.
seen = set()
angles = []
n = 0


def finish(result):
    global done, deadline
    u.log("EMBODY_ROUTE " + result)
    done = True
    deadline = time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(dt):
    global start, last, peak, coast, first, done, n
    if done:
        if not level.is_in_play_in_editor() or time.monotonic() > deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER player launch")
            return
        if time.monotonic() > deadline:
            raise RuntimeError("Five Faces timeout")
        world = editor.get_game_world()
        if not world:
            return
        now = gs.get_time_seconds(world)
        pawn = gs.get_player_character(world, 0)
        if not pawn or not pawn.get_controller() or now < 1.:
            return
        pc = pawn.get_controller()
        gear = pawn.get_component_by_class(u.ExplorerGear)
        motion = pawn.get_component_by_class(u.ExplorerMotion)
        assert gear and motion and gear.pack and gear.has_sample

        def key(k):
            u.SystemLibrary.execute_console_command(world, "Input."+k, pc)

        if start is None:
            start, first = now, pawn
            coast = gs.get_actor_of_class(world, u.Island)
            coast.set_editor_property("transition_seconds", 3.)
            pc.toggle_clean_view()
            key("+key W")
        assert pawn == first
        t = now-start
        phase = int(t/6)
        elapsed = t-6*phase
        if phase != last:
            last = phase
            if phase < 5:
                assert coast.select_face(phase)
            if phase == 1:
                key("+key LeftShift")
            if phase == 2:
                key("-key LeftShift")
            if phase == 4:
                key("-key W")
        # Controlled turns keep the route in the clearing.
        pc.set_control_rotation(u.Rotator(roll=0, pitch=-6, yaw=(t*45 if phase < 4 else 45*min(3., elapsed))))
        wet = gear.fabric_wetness
        assert 0 <= wet <= 1 and gear.strap_offset.length() <= 4.01
        peak = max(wet, peak)
        if phase >= 5:
            assert len(seen) == 5 and peak > .18 and wet < peak
            assert motion.contacts > 5 and pawn.character_movement.is_moving_on_ground()
            assert max(angles) > 1.
            finish(f"PASS shots={n} contacts={motion.contacts} peak={peak:.3f} final={wet:.3f}")
            return
        if elapsed > 4. and phase not in seen:
            seen.add(phase)
            if "-ExplorerLayers" in args:
                material = pawn.mesh.get_material(0)
                assert isinstance(material, u.MaterialInstanceDynamic)
                assert abs(material.get_scalar_parameter_value("FabricWetness") - wet) < .001
            pos = pawn.get_actor_location()
            local = pawn.get_actor_transform().inverse_transform_location(gear.pack.get_world_location())
            u.log(f"EMBODY_FACE index={phase} rain={coast.rain_at(pos,now):.3f} pack={local} "
                  f"wind_cm={gear.strap_offset.length():.2f} wet={wet:.3f} contacts={motion.contacts} "
                  f"speed={motion.speed:.1f} slope={motion.slope_degrees:.2f}")
            assert -50 < local.x < -2 and abs(local.y) < 30 and 5 < local.z < 80
        angles.append(gear.strap_offset.length())
        if "-ExplorerShots" in args and n < 25 and t >= (n//5)*6+3.6+(n%5)*.33:
            u.SystemLibrary.execute_console_command(world, "Shot", pc)
            n += 1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
