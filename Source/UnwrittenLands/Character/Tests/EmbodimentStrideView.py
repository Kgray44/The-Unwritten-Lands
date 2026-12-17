"""Compare a continuous sprint before, during and after local camera changes.

On the existing course in standalone PIE only. The camera moves while holding
the same input. Report the time series before asserting on the matching step.
"""
import math
from pathlib import Path
import statistics
import sys

import unreal as u

args = u.SystemLibrary.get_command_line().split()
assert all(v in args for v in ("-Embodiment", "-ExplorerStride", "-ExplorerOutfit", "-ExplorerBody"))
sys.path.insert(0, str(Path(u.Paths.project_dir()).resolve() / "Source/UnwrittenLands/Character/Tests"))
import EmbodimentCourse as course


class SameStride(course.Course):
    def __init__(self, world, pawn):
        super().__init__(world, pawn)
        self.motion = pawn.get_component_by_class(u.ExplorerMotion)
        self.dress = pawn.get_component_by_class(u.ExplorerWardrobe)
        self.gear = pawn.get_component_by_class(u.ExplorerGear)
        self.stage = 0
        self.spans = []
        self.contacts = []
        self.previous = None
        self.samples = []
        self.slip = []
        assert self.motion and self.dress and self.gear

    def tick(self, pawn):
        assert pawn == self.pawn and pawn.get_controller() == self.pc
        now = course.gs.get_time_seconds(self.world)
        elapsed = now - self.start
        assert elapsed < 6.
        point = pawn.get_actor_location()
        assert abs(point.y-18000.) < 2. and point.z > 16000 and point.x < 2550.
        speed = pawn.get_velocity().length()
        if self.state == "settle":
            if elapsed < .8:
                return
            self.pc.set_control_rotation(u.Rotator(roll=0, pitch=-12, yaw=0))
            self.key("+LeftShift +W")
            self.start = now
            self.state = "run"
            self.plants = self.motion.contacts
            return
        if self.state == "stop":
            if elapsed < .85:
                return
            assert speed < 1 and pawn.mesh.get_editor_property("global_anim_rate_scale") == 1
            assert self.motion.contacts <= self.motion.support_checks
            assert all(1.16 < rate < 1.20 for rate in self.spans), self.spans
            assert self.contacts[1] > 1, self.contacts
            course.finish("PASS same stride, support and speed through two camera changes")
            return
        assert self.move.is_moving_on_ground()
        near = self.stage == 1
        duration = (1., 1.36, .84)[self.stage]
        if elapsed > (.62 if self.stage == 0 else .17):
            assert 759 < speed < 761
            assert bool(self.gear.near_body) == near
            assert self.dress.portrait.get_editor_property("owner_no_see") == near
            assert self.dress.cloak.get_editor_property("owner_no_see") == near
            assert self.dress.boots.is_visible() and not self.dress.boots.get_editor_property("owner_no_see")
            rate = pawn.mesh.get_editor_property("global_anim_rate_scale")
            self.samples.append(rate)
            bones = [pawn.mesh.get_socket_location(k) for k in ("ball_l","ball_r")]
            if near:
                for name, loc in zip(("ball_l","ball_r"), bones):
                    assert (self.gear.near_body.get_socket_location(name)-loc).length() < .5
            if self.previous:
                then, old = self.previous
                for a, b in zip(old, bones):
                    if max(a.z, b.z) < 16009 and 0 < now-then < .05:
                        self.slip.append(math.hypot(b.x-a.x,b.y-a.y)/(now-then))
            self.previous = now, bones
        if elapsed < duration:
            return
        assert self.samples and self.slip
        self.spans.append(statistics.median(self.samples))
        self.contacts.append(self.motion.contacts-self.plants)
        u.log(f"EMBODY_CADENCE stage={self.stage} near={near} speed={speed:.1f} rate={self.spans[-1]:.3f} "
              f"min={min(self.samples):.3f} plants={self.contacts[-1]} toe_n={len(self.slip)} "
              f"toe_median={statistics.median(self.slip):.1f}")
        self.start, self.plants = now, self.motion.contacts
        self.previous = None
        self.samples.clear()
        self.slip.clear()
        self.stage += 1
        if self.stage == 3:
            self.key("-LeftShift -W")
            self.state = "stop"
        else:
            self.pc.toggle_view()
            self.pc.set_control_rotation(u.Rotator(roll=0, pitch=-74 if self.stage == 1 else -12, yaw=0))


course.Course = SameStride
