"""Single-world stride comparison on the isolated course. No user mappings changed."""
from pathlib import Path
import math
import statistics
import sys

import unreal as u

args = u.SystemLibrary.get_command_line().split()
assert all(flag in args for flag in ("-unattended", "-ExplorerStride", "-Embodiment", "-ExplorerCourse"))
sys.path.insert(0, str(Path(u.Paths.project_dir()).resolve()/"Source/UnwrittenLands/Character/Tests"))
import EmbodimentCourse as course


class Stride(course.Course):
    def __init__(self, world, pawn):
        super().__init__(world, pawn)
        self.motion = pawn.get_component_by_class(u.ExplorerMotion)
        assert self.motion
        self.order = (False, True, True, False)
        self.samples = {False: [], True: []}
        self.index = 0
        self.stick = []

    def tick(self, pawn):
        assert pawn == self.pawn and pawn.get_controller() == self.pc
        now = course.gs.get_time_seconds(self.world)
        elapsed = now - self.start
        pos = pawn.get_actor_location()
        speed = pawn.get_velocity().length()
        assert pos.z > 16000 and elapsed < 5
        self.pc.set_control_rotation(u.Rotator(roll=0, pitch=0, yaw=0))

        def advance(state):
            self.state, self.start = state, now

        if self.state == "settle" and elapsed > .7:
            assert self.move.is_moving_on_ground()
            active = self.order[self.index]
            self.motion.set_component_tick_enabled(active)
            pawn.mesh.set_editor_property("global_anim_rate_scale", 1., u.PropertyAccessChangeNotifyMode.NEVER)
            self.key("+LeftShift +W")
            self.last_sample = None
            advance("run")
        elif self.state == "run":
            if elapsed < .7:
                return
            active = self.order[self.index]
            assert abs(speed-760.) < 1 and self.move.is_moving_on_ground() and pos.x < 2500
            rate = pawn.mesh.get_editor_property("global_anim_rate_scale")
            assert (1.16 < rate <= 1.19) if active else rate == 1.
            points = [pawn.mesh.get_socket_location(n) for n in ("ball_l", "ball_r")]
            if self.last_sample:
                when, previous = self.last_sample
                for a, b in zip(previous, points):
                    if max(a.z, b.z) < 16009 and 0 < now-when < .05:
                        self.slide.append(math.hypot(a.x-b.x, a.y-b.y)/(now-when))
            self.last_sample = now, points
            if elapsed > 3.:
                assert len(self.slide) > 20
                u.log(f"EMBODY_STRIDE lap={self.index+1} rate={rate:.2f} n={len(self.slide)} "
                      f"median={statistics.median(self.slide):.1f} cm/s")
                self.samples[active].extend(self.slide)
                self.slide.clear()
                self.key("-LeftShift -W")
                advance("stop")
        elif self.state == "stop" and elapsed > .65:
            assert speed < 1
            self.index += 1
            pawn.set_actor_location(u.Vector(0, 18000, 16000+self.half+3), False, True)
            if self.index < len(self.order):
                advance("settle")
                return
            self.motion.set_component_tick_enabled(True)
            for active, speeds in self.samples.items():
                q = statistics.quantiles(speeds, n=10)
                u.log(f"EMBODY_STRIDE_SUM enabled={active} n={len(speeds)} median={statistics.median(speeds):.1f} "
                      f"mean={statistics.mean(speeds):.1f} p90={q[8]:.1f} cm/s")
            advance("analog")
        elif self.state == "analog":
            values = (.10, .55, 1.)
            if len(self.stick) < len(values):
                axis = values[len(self.stick)]
                if elapsed > .2 and not getattr(self, "pressed", False):
                    u.SystemLibrary.execute_console_command(self.world, f"Input.+key Gamepad_LeftY {axis}", self.pc)
                    self.pressed = True
                if elapsed > 1.:
                    self.stick.append(speed)
                    u.log(f"EMBODY_ANALOG axis={axis} speed={speed:.1f}")
                    self.key("-Gamepad_LeftY")
                    self.pressed = False
                    advance("analog")
            elif elapsed > .6:
                assert self.stick[0] < self.stick[1] < self.stick[2] and abs(self.stick[2]-430) < 1 and speed < 1
                course.finish("PASS stride and simulated analog")


course.Course = Stride
