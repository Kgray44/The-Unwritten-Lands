"""Dedicated standalone PIE, -ExplorerCourse. Add -Embodiment for the candidate."""
import math
import statistics
import time
import traceback

import unreal as u
from GenesisPlayer import player_launched

gs = u.GameplayStatics
args = u.SystemLibrary.get_command_line().split()
assert "-unattended" in args and "-ExplorerCourse" in args
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
deadline = time.monotonic() + 70
route = None
done = False


def finish(result):
    global done, deadline
    done = True
    deadline = time.monotonic() + 10
    u.log("EMBODY_COURSE " + result)
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


class Course:
    def __init__(self, world, pawn):
        self.world, self.pawn, self.pc = world, pawn, pawn.get_controller()
        self.move = pawn.character_movement
        self.cam = gs.get_player_camera_manager(world, 0)
        self.state = "settle"
        self.start = gs.get_time_seconds(world)
        self.frames = 0
        self.half = pawn.capsule_component.get_scaled_capsule_half_height()
        presence = pawn.get_components_by_class(u.ExplorerPresence)
        assert len(presence) == int("-Embodiment" in args)
        mesh = pawn.mesh
        arm = pawn.get_component_by_class(u.SpringArmComponent)
        u.log(f"EMBODY_RIG {pawn.get_class().get_path_name()} half={self.half} "
              f"radius={pawn.capsule_component.get_scaled_capsule_radius()} "
              f"mesh={mesh.get_editor_property('relative_location')} "
              f"rot={mesh.get_editor_property('relative_rotation')} "
              f"anim={mesh.get_anim_instance().get_class().get_name()} "
              f"arm={arm.get_editor_property('target_arm_length')} "
              f"socket={arm.get_editor_property('socket_offset')} "
              f"probe={arm.get_editor_property('probe_size')}")
        for name in ("max_acceleration", "braking_deceleration_walking", "ground_friction",
                     "use_separate_braking_friction", "braking_friction", "braking_friction_factor",
                     "rotation_rate", "orient_rotation_to_movement", "jump_z_velocity",
                     "air_control", "max_step_height", "min_analog_walk_speed"):
            u.log(f"EMBODY_RESPONSE {name}={self.move.get_editor_property(name)}")
        pawn.set_actor_location(u.Vector(0, 18000, 16000+self.half+10), False, True)
        self.first = self.full = self.turn = None
        self.ground_acceleration = self.move.get_editor_property("max_acceleration")
        self.max_height = 0
        self.jumps = 0
        self.last_sample = None
        self.slide = []
        self.heights = []

    def key(self, text):
        for event in text.split():
            u.SystemLibrary.execute_console_command(self.world, "Input."+event[0]+"key "+event[1:], self.pc)

    def tick(self, pawn):
        assert pawn == self.pawn and self.pc == pawn.get_controller()
        now = gs.get_time_seconds(self.world)
        elapsed = now - self.start
        assert elapsed < 8, self.state
        self.frames += 1
        self.pc.set_control_rotation(u.Rotator(roll=0, pitch=0, yaw=0))
        pos = pawn.get_actor_location()
        speed = pawn.get_velocity().length()
        gap = (self.cam.get_camera_location()-pos).length()
        ground = self.move.is_moving_on_ground()
        z = pos.z - self.half - 16000
        assert z > -20 and math.isfinite(speed), pos

        def advance(name, keys=""):
            if keys:
                self.key(keys)
            self.start = now
            self.state = name
            self.origin = pos

        if self.state == "settle" and elapsed >= .65:
            u.log(f"EMBODY_WALL gap_cm={gap:.2f} feet_cm={z:.2f} ground={ground}")
            assert 70 < gap < 200 and ground and abs(z) < 5
            self.rest = z
            advance("walk", "+W")
        elif self.state in ("walk", "sprint"):
            walk = self.state == "walk"
            target = 430 if walk else 760
            if speed > 1 and self.first is None:
                self.first = elapsed
            if speed >= target-1 and self.full is None:
                self.full = elapsed
            # A low toe is only a proxy for planted contact. Compare like speeds
            # over the same flat lane, excluding the acceleration interval.
            if elapsed > .62 and abs(speed-target) < 1:
                pair = [pawn.mesh.get_socket_location(n) for n in ("ball_l", "ball_r")]
                self.heights.extend(p.z-16000 for p in pair)
                if self.last_sample:
                    when, last = self.last_sample
                    for prev, point in zip(last, pair):
                        if max(point.z, prev.z) < 16009 and 0 < now-when < .05:
                            self.slide.append(math.hypot(point.x-prev.x, point.y-prev.y)/(now-when))
                self.last_sample = now, pair
            if elapsed > .95:
                if self.heights:
                    slide = statistics.median(self.slide) if self.slide else None
                    u.log(f"EMBODY_TOE {self.state} samples={len(self.slide)} median_cm_s={slide} "
                          f"height_cm={min(self.heights):.2f}..{max(self.heights):.2f} "
                          f"rate={pawn.mesh.get_editor_property('global_anim_rate_scale')}")
                self.last_sample = None
                self.slide.clear()
                self.heights.clear()
                u.log(f"EMBODY_RUN {self.state} first_s={self.first} full_s={self.full} "
                      f"speed={speed:.1f} gap_cm={gap:.1f}")
                assert self.full and abs(speed-target) < 1 and gap > 250
                self.first = self.full = None
                advance("walk_stop" if walk else "sprint_stop", "-W")
        elif self.state.endswith("_stop") and speed < 1:
            distance = (pos-self.origin).length()
            u.log(f"EMBODY_BRAKE {self.state} seconds={elapsed:.4f} cm={distance:.2f}")
            assert ground and 0 < distance < 180
            if self.state == "walk_stop":
                advance("sprint", "+LeftShift +W")
            else:
                advance("turn", "-LeftShift +D")
        elif self.state == "turn":
            yaw = pawn.get_actor_rotation().yaw
            if self.turn is None and abs(yaw-90) <= 1:
                self.turn = elapsed
            if elapsed > .65:
                u.log(f"EMBODY_TURN degrees={yaw:.2f} seconds={self.turn}")
                assert self.turn and 100 < pos.y-18000 < 400
                advance("align", "-D +W")
        elif self.state == "align" and elapsed > .55:
            advance("jump", "+SpaceBar +V")
        elif self.state == "jump":
            self.max_height = max(self.max_height, z-self.rest)
            if elapsed > .04:
                advance("flight", "-SpaceBar -V")
        elif self.state == "flight":
            self.max_height = max(self.max_height, z-self.rest)
            if elapsed > .25 and not ground:
                self.air_gap = gap
                self.air_acceleration = self.move.get_editor_property("max_acceleration")
                # High template overrides engine defaults. Separate drag is enabled, at zero.
                assert self.move.get_editor_property("use_separate_braking_friction")
                assert self.move.get_editor_property("braking_friction") == 0
                assert self.air_acceleration == 1500
            if elapsed > .3 and ground:
                self.jumps += 1
                u.log(f"EMBODY_LAND n={self.jumps} rise_cm={self.max_height:.2f} "
                      f"feet_cm={z:.2f} air_gap={self.air_gap:.1f} air_accel={self.air_acceleration}")
                assert self.move.get_editor_property("max_acceleration") == self.ground_acceleration
                assert self.max_height > 50 and abs(self.rest-z) < 4
                assert self.air_gap < 120 if self.jumps == 1 else self.air_gap > 220
                self.max_height = 0
                advance("recover")
        elif self.state == "recover" and elapsed > .25:
            if self.jumps < 2:
                advance("jump", "+SpaceBar +V")
            else:
                assert pos.x < 2600
                self.shelf = self.slope = False
                advance("steps")
        elif self.state == "steps":
            if 2900 < pos.x < 3050 and ground and abs(z-72) < 6:
                self.shelf = True
            if 3220 < pos.x < 3320 and ground and 18 < z < 60:
                self.slope = True
            if pos.x > 3820 and speed < 2:
                u.log(f"EMBODY_FINISH x_cm={pos.x:.1f} shelf={self.shelf} "
                      f"slope={self.slope} grounded={ground} frames={self.frames}")
                self.key("-W")
                assert self.slope and self.shelf and ground and pos.x < 3880 and abs(z-self.rest) < 4
                motion = pawn.get_component_by_class(u.ExplorerMotion)
                if motion:
                    assert motion.support_checks >= motion.contacts > 5
                    assert motion.last_support_normal.z > .5 and motion.last_support.z > 15996.
                    u.log(f"EMBODY_SUPPORT checks={motion.support_checks} contacts={motion.contacts} "
                          f"last_normal_z={motion.last_support_normal.z:.3f}")
                finish("PASS")


def tick(dt):
    global route
    if done:
        if not level.is_in_play_in_editor() or time.monotonic() >= deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER player launch")
            return
        if time.monotonic() > deadline:
            raise RuntimeError("course timeout")
        world = editor.get_game_world()
        if not world or gs.get_time_seconds(world) < 1:
            return
        pawn = gs.get_player_character(world, 0)
        if not route:
            if pawn and pawn.get_controller():
                route = Course(world, pawn)
        else:
            route.tick(pawn)
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL " + (route.state if route else "init"))


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
