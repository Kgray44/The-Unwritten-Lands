"""Dedicated unattended Windward PIE only. Camera data here is game space, never hardware latency."""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args = set(u.SystemLibrary.get_command_line().split())
assert {"-unattended", "-WaymarkTest", "-ExplorerCourse", "-GazeRoute"} <= args
trial = "-FreeGaze" in args
gs = u.GameplayStatics
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
deadline = time.monotonic()+90
done = False
route = None


def finish(result):
    global done, deadline
    u.log("GAZE_ROUTE " + result)
    done = True
    deadline = time.monotonic()+6
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def wrap(a):
    return (a+180) % 360-180


class Route:
    def __init__(self, world, pawn):
        self.world, self.pawn, self.pc = world, pawn, pawn.get_controller()
        self.cam = gs.get_player_camera_manager(world, 0)
        self.start = gs.get_time_seconds(world)
        self.half = pawn.capsule_component.get_scaled_capsule_half_height()
        self.events = [(0.5, "+MouseX 10"), (.75, "-MouseX"), (1., "reset"), (1.2, "+W"),
                       (2.2, "+LeftShift"), (2.8, "-LeftShift"), (3., "-W"),
                       (3.4, "+LeftAlt"), (3.45, "+W"), (3.5, "+MouseX 12"),
                       # Removing ANY forced input flushes ALL pressed keys in UE 5.9.
                       # Send zero and postpone unrelated releases until the hold is complete.
                       (3.8, "+MouseX 0"), (4.05, "-LeftAlt"), (4.1, "-MouseX"), (4.15, "-W"),
                       (4.65, "reset"),
                       (4.8, "+RightMouseButton"), (5.6, "-RightMouseButton"),
                       (6.4, "+SpaceBar"), (6.5, "-SpaceBar"), (6.52, "+V"), (6.56, "-V"),
                       (7.5, "+V"), (7.55, "-V"), (8.1, "toggle"), (8.24, "toggle"),
                       (8.35, "toggle"), (8.95, "toggle"), (9.6, "stairs")]
        self.finish_leg = None
        self.samples = []
        self.forward = []
        self.toggles = []
        self.rest_yaw = pawn.get_actor_rotation().yaw
        arm = pawn.get_component_by_class(u.SpringArmComponent)
        u.log(f"GAZE_RIG arm={arm.get_editor_property('target_arm_length')} "
              f"socket={arm.get_editor_property('socket_offset')} probe={arm.get_editor_property('probe_size')} "
              f"orient={pawn.character_movement.get_editor_property('orient_rotation_to_movement')} "
              f"yaw={pawn.get_editor_property('use_controller_rotation_yaw')} half={self.half}")
        self.place(0)

    def place(self, x):
        self.pawn.set_actor_location(u.Vector(x, 18000, 16000+self.half+5), False, True)
        self.pc.set_control_rotation(u.Rotator(roll=0, pitch=0, yaw=0))

    def tick(self, pawn):
        assert pawn == self.pawn and self.pc == pawn.get_controller()
        t = gs.get_time_seconds(self.world) - self.start
        pos = pawn.get_actor_location()
        off = self.cam.get_camera_location()-pos
        yaw = self.cam.get_camera_rotation().yaw
        ground = pawn.character_movement.is_moving_on_ground()
        height = pos.z-self.half-16000
        speed = pawn.get_velocity().length()
        assert off.length() < 650 and height > -8 and math.isfinite(yaw)
        data = (t, pos.x, pos.y, height, speed, off.length(), off.z, yaw, pawn.get_control_rotation().yaw,
                pawn.get_actor_rotation().yaw, self.cam.get_fov_angle(), int(ground), int(self.pc.local_walk_state().first_person))
        self.samples.append(data)
        # Project the actual displayed offset onto the horizontal aim axis.
        # The changing shoulder arc is lateral to this measurement.
        radians = math.radians(yaw)
        self.forward.append(off.x*math.cos(radians)+off.y*math.sin(radians))
        u.log("GAZE_SAMPLE " + " ".join(f"{x:.4f}" for x in data))
        if self.events and t >= self.events[0][0]:
            _, action = self.events.pop(0)
            u.log(f"GAZE_EVENT {t:.4f} {action}")
            if action == "reset":
                self.pc.set_control_rotation(u.Rotator(roll=0, pitch=0, yaw=0))
            elif action == "toggle":
                self.toggles.append(len(self.forward)-1)
                self.pc.toggle_view()
            elif action == "stairs":
                self.place(2350)
                self.key("+W")
            else:
                self.key(action)
        if self.finish_leg is not None:
            self.wall(t, off)
        elif not self.events and pos.x > 3820 and speed < 2:
            self.key("-W")
            self.verify()
            self.finish_leg = t
            self.place(-95)
            self.edge = 0
            self.wall_samples = []

    def wall(self, t, off):
        # Block's near face is x=-140. A 45 cm gap leaves the capsule clear.
        age = t-self.finish_leg
        pitch = self.cam.get_camera_rotation().pitch
        self.wall_samples.append((age, off.x, off.z, pitch))
        tests = [(.4, "toggle"), (.52, "toggle"), (.68, "toggle"), (1.25, "toggle"),
                 (1.9, "high"), (2., "+LeftAlt"), (2.25, "-LeftAlt"),
                 (2.38, "low"), (2.5, "+LeftAlt"), (2.75, "-LeftAlt")]
        if self.edge < len(tests) and age >= tests[self.edge][0]:
            step = tests[self.edge][1]
            self.edge += 1
            if step in ("high", "low"):
                self.pc.set_control_rotation(u.Rotator(yaw=0, pitch=88 if step == "high" else -88))
            elif step == "toggle":
                self.pc.toggle_view()
            else:
                self.key(step)
        if age > 2.88:
            data = self.wall_samples
            level = [s for s in data if .25 <= s[0] < 1.86]
            assert level and min(s[1] for s in level) > -34
            if trial:
                assert min(s[2] for s in level) > 44, min(level, key=lambda row: row[2])
                assert all(s[3] > 87 for s in data if 2.08 < s[0] < 2.2)
                assert all(s[3] < -87 for s in data if 2.58 < s[0] < 2.7)
            u.log(f"GAZE_WALL minX={min(s[1] for s in level):.2f} lowZ={min(s[2] for s in level):.2f}")
            finish("PASS")

    def key(self, event):
        u.SystemLibrary.execute_console_command(self.world, "Input."+event[0]+"key "+event[1:], self.pc)

    def verify(self):
        def at(t):
            return min(self.samples, key=lambda r: abs(t-r[0]))
        assert 80 < at(.4)[5] < 190 and abs(wrap(at(.9)[7])) > 1
        assert abs(wrap(at(.9)[9]-self.rest_yaw)) < 1
        assert abs(at(2.1)[4]-430) < 2 and abs(at(2.7)[4]-760) < 2
        if trial:
            assert abs(wrap(at(3.85)[7]-at(3.85)[8])) > 2 and abs(wrap(at(3.85)[8])) < 1
            held = [s[7] for s in self.samples if 3.85 <= s[0] <= 4.05]
            assert len(held) >= 5 and max(held)-min(held) < .01, held
            assert abs(wrap(at(4.6)[7])) < 1
            inside = [r for r in self.samples if 8.1 <= r[0] <= 8.94]
            assert any(130 < row[5] < 260 for row in inside)
            if {"-benchmark", "-fps=60"} <= args:
                start, back, again, leave = self.toggles
                x = self.forward
                retreat = x[back+1]-x[back]
                reenter = x[again+1]-x[again]
                remaining = x[again]-x[start]
                u.log(f"GAZE_DOUBLE_RETURN out_cm={retreat:.3f} in_cm={reenter:.3f} "
                      f"remaining_cm={remaining:.3f}")
                # Both reversals occur in flight, including the second one.
                assert x[start]+1. < x[again] < x[back]-5. < x[leave]-10.
                assert x[back-1] < x[back] and x[again-1] > x[again]
                assert -8. < retreat < 0. < reenter < 6.
            assert all(abs(b[5]-a[5]) < 1600*(b[0]-a[0]) for a, b in zip(inside, inside[1:]))
        assert abs(at(5.55)[10]-45) < 1 and abs(at(6.35)[10]-90) < 1
        assert at(7.1)[5] < 115 and at(7.1)[12] and at(8.05)[5] > 255 and not at(8.05)[12]
        assert max(r[3] for r in self.samples if not r[11]) > 65 and at(7.9)[11]
        assert at(8.9)[5] < 115 and at(9.56)[5] > 255 and not at(9.56)[12]
        assert any(2900 < r[1] < 3050 and 66 < r[3] < 80 and r[11] for r in self.samples)
        assert any(3220 < r[1] < 3320 and 18 < r[3] < 60 and r[11] for r in self.samples)


def tick(dt):
    global route
    if done:
        if not level.is_in_play_in_editor() or time.monotonic() >= deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER")
            return
        assert time.monotonic() < deadline, "route timeout"
        world = editor.get_game_world()
        if not world or gs.get_time_seconds(world) < 1:
            return
        pawn = gs.get_player_character(world, 0)
        if route:
            route.tick(pawn)
        elif pawn and pawn.get_controller():
            route = Route(world, pawn)
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
