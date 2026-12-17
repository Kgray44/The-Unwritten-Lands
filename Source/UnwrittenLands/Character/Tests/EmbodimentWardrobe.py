"""Unattended, unsaved Windward fitting, movement and Five Faces route."""
import math
import time
import traceback

import unreal as u
from GenesisPlayer import player_launched

args = u.SystemLibrary.get_command_line().split()
assert all(v in args for v in ("-unattended", "-Embodiment", "-ExplorerOutfit", "-ExplorerStride", "-FaceControls"))
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
gs = u.GameplayStatics
deadline = time.monotonic()+135
start = None
done = False
last = -1
shots = 0
values = []
visited = set()
# Camera moves are local measurements in this disposable test world.
# yaw from behind, distance cm, height relative to capsule, pitch, role
frames = [
    (155, 210, 5, -3, "Three-quarter"), (180, 195, 2, -2, "Front"),
    (167, 86, 54, -2, "Collar"), (188, 56, 75, 0, "Portrait"),
    (115, 69, 73, 0, "Profile"), (73, 90, -64, -6, "Boots"),
    (14, 224, 3, -4, "Back"), (15, 105, 9, -4, "Braid"),
    (150, 211, 10, -3, "Wave"), (168, 159, 34, -3, "Palm"),
    (203, 183, 25, -3, "Lower"), (117, 210, 7, -3, "Side"),
    (161, 211, 4, -3, "Base fabric"), (161, 211, 4, -3, "Road clothes"), (161, 211, 4, -3, "Full outfit"),
]


def finish(result):
    global done, deadline
    u.log("EMBODY_OUTFIT " + result)
    done = True
    deadline = time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(dt):
    global start, done, shots, last, first, arm, coast, origin, yaw, wet_peak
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
            raise RuntimeError("Wardrobe route timeout")
        world = editor.get_game_world()
        if not world:
            return
        pawn = gs.get_player_character(world, 0)
        now = gs.get_time_seconds(world)
        if not pawn or not pawn.get_controller() or now < 1.7:
            return
        pc = pawn.get_controller()
        gear = pawn.get_component_by_class(u.ExplorerGear)
        outfit = pawn.get_component_by_class(u.ExplorerWardrobe)
        motion = pawn.get_component_by_class(u.ExplorerMotion)
        assert gear and gear.has_sample and motion and outfit
        pieces = [outfit.tunic, outfit.boots, outfit.portrait, outfit.cloak]
        assert all(pieces), pieces

        def cmd(s):
            u.SystemLibrary.execute_console_command(world, s, pc)

        def camera(angle, distance, height, pitch):
            # Target offset is world space. Socket offset is relative to the boom.
            pc.set_control_rotation(u.Rotator(roll=0, pitch=pitch, yaw=angle))
            mode = u.PropertyAccessChangeNotifyMode.NEVER
            arm.set_editor_property("target_arm_length", distance, mode)
            arm.set_editor_property("socket_offset", u.Vector(0, 0, 0), mode)
            arm.set_editor_property("target_offset", u.Vector(0, 0, height), mode)

        def photo(label):
            global shots
            if "-ExplorerShots" in args:
                u.log(f"EMBODY_TAKE {shots} {label}")
                cmd("Shot")
            shots += 1

        if start is None:
            start, first = now, pawn
            origin = pawn.get_actor_location()
            yaw = pawn.get_actor_rotation().yaw
            arm = pawn.get_component_by_class(u.SpringArmComponent)
            coast = gs.get_actor_of_class(world, u.Island)
            coast.set_editor_property("transition_seconds", 3.)
            pc.toggle_clean_view()
            assert coast.select_face(1)
            assert all(p.get_collision_enabled() == u.CollisionEnabled.NO_COLLISION for p in pieces)
            base = pawn.mesh.get_material(0)
            for name in ("HeadOn", "BootsOn", "TunicOn"):
                assert base.get_scalar_parameter_value(name) > .9
            assert outfit.cloth_steps > 0
            assert outfit.cloak.get_num_sections() == 1
            assert str(outfit.portrait.get_attach_socket_name()) == "head"
            u.log(f"EMBODY_FIT head={outfit.portrait.get_world_rotation()} actor={pawn.get_actor_rotation()} "
                  f"cloak={outfit.cloak.get_world_rotation()} head_cm={outfit.portrait.get_world_location()-origin}")
            assert (outfit.portrait.get_world_location()-pawn.mesh.get_socket_location("head")).length() < 2.
            ahead = pawn.get_actor_forward_vector()
            for part in (outfit.cloak, outfit.portrait):
                axis = part.get_forward_vector()
                assert axis.x*ahead.x+axis.y*ahead.y+axis.z*ahead.z > .5
            wet_peak = 0.
        assert first == pawn
        t = now-start
        assert 0 <= outfit.hem_wetness <= 1 and 0 <= outfit.shoulder_wetness <= 1
        assert outfit.hair_drift.length() <= 2.501
        assert math.isfinite(outfit.hem.length()) and outfit.hem.length() < 170
        assert (outfit.boots.get_socket_location("ball_l")-pawn.mesh.get_socket_location("ball_l")).length() < .5
        assert abs(outfit.boots.get_material(0).get_scalar_parameter_value("BootWetness")-gear.boot_wetness) < .001
        beat = .93
        index = int(t/beat)
        if index < len(frames):
            if index != last:
                last = index
                a, d, z, p, label = frames[index]
                camera(yaw+a, d, z, p)
                if index >= 12:
                    attire = pawn.get_component_by_class(u.ExplorerAttire)
                    assert attire.wear(pc, index > 12, index > 12, index == 14)
                    base = pawn.mesh.get_material(0)
                    assert outfit.portrait.is_visible() and base.get_scalar_parameter_value("HeadOn") == 1.
                    assert outfit.cloak.is_visible() == (index == 14)
                    for part, name in ((outfit.tunic,"TunicOn"), (outfit.boots,"BootsOn")):
                        assert part.is_visible() == (index > 12)
                        assert base.get_scalar_parameter_value(name) == float(index > 12)
                if index == 8 and "-ExplorerExpression" in args:
                    action = pawn.get_component_by_class(u.ExplorerExpression)
                    assert action.perform_gesture(pc, u.ExplorerGesture.WAVE)
            if t-beat*index > .67 and shots == index:
                photo(frames[index][4])
            return
        if "-FitOnly" in args:
            assert shots == len(frames)
            finish(f"PASS fitting only frames={shots}")
            return
        t -= len(frames)*beat
        phase = int(t/6.)
        local = t-6.*phase
        if phase >= 5:
            assert len(visited) == 5 and wet_peak > .25 and outfit.hem_wetness < wet_peak
            assert max(v[0] for v in values)-min(v[0] for v in values) > 12
            assert max(v[1] for v in values) > 1. and max(v[2] for v in values) > .3
            assert motion.support_checks >= motion.contacts > 5 and outfit.cloth_steps > 1700
            assert motion.last_support_normal.z > .5
            lean = max(abs(v[3]) for v in values)
            bank = max(abs(v[4]) for v in values)
            assert .35 < lean <= 10. and .2 < bank <= 6.
            u.log(f"EMBODY_BALANCE max_pitch={lean:.2f} max_roll={bank:.2f}")
            assert shots == len(frames)+35
            finish(f"PASS frames={shots} steps={outfit.cloth_steps} checks={motion.support_checks} contacts={motion.contacts} "
                   f"max_wet={wet_peak:.3f} end={outfit.hem_wetness:.3f}")
            return
        if phase not in visited:
            visited.add(phase)
            assert coast.select_face(phase)
            if phase == 0:
                cmd("Input.+key W")
            if phase == 1:
                cmd("Input.+key LeftShift")
            if phase == 2:
                cmd("Input.-key LeftShift")
            if phase == 4:
                cmd("Input.-key W")
        if phase == 1 and 3.92 < local < 4.27:
            cmd("Input.+key SpaceBar")
        elif phase == 1 and 4.27 <= local < 4.6:
            cmd("Input.-key SpaceBar")
        camera(yaw+(t*45 if phase < 4 else min(180.,local*33.)), 256, 6, -6)
        wet_peak = max(wet_peak, outfit.hem_wetness)
        values.append((outfit.hem.x, outfit.hair_drift.length(), outfit.sun_exposure, motion.torso_pitch, motion.torso_roll))
        k = shots-len(frames)-7*phase
        if 0 <= k < 7 and local >= 3.46+k*.34:
            if k == 3:
                u.log(f"EMBODY_WOOL phase={phase} hem={outfit.hem} steps={outfit.cloth_steps} "
                      f"rain={coast.rain_at(pawn.get_actor_location(),now):.3f} "
                      f"shoulder={outfit.shoulder_wetness:.3f} wet={outfit.hem_wetness:.3f} "
                      f"sun={outfit.sun_exposure:.3f} dry={outfit.dry_rate:.4f} "
                      f"hair_cm={outfit.hair_drift.length():.2f} speed={motion.speed:.1f}")
            photo(f"Weather {phase+1} frame {k+1}")
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
