"""Compare a continuous sprint before, during and after local camera changes.

On the existing course in standalone PIE only. The camera moves while holding
the same input. Report the time series before asserting on the matching step.
Use -benchmark -fps=60 for the matched control and candidate. A screenshot
can block a variable-step editor long enough to overshoot the flat runway.
"""
import math
from pathlib import Path
import statistics
import sys

import unreal as u

args = u.SystemLibrary.get_command_line().split()
assert all(v in args for v in ("-Embodiment", "-ExplorerStride", "-ExplorerOutfit", "-ExplorerBody"))
if "-ExplorerShots" in args:
    assert "-benchmark" in args and "-fps=60" in args
sys.path.insert(0, str(Path(u.Paths.project_dir()).resolve() / "Source/UnwrittenLands/Character/Tests"))
assert "-unattended" in args and "-ExplorerCourse" in args
legacy = "-LegacyStride" in args
import EmbodimentCourse as course
from EmbodimentSupport import Supports


class SameStride(course.Course):
    def __init__(self, world, pawn):
        super().__init__(world, pawn)
        self.motion = pawn.get_component_by_class(u.ExplorerMotion)
        self.dress = pawn.get_component_by_class(u.ExplorerWardrobe)
        self.gear = pawn.get_component_by_class(u.ExplorerGear)
        self.stage = 0
        self.fitting = "-FitCamera" in args
        self.fit_step = 0
        self.arm = pawn.get_component_by_class(u.SpringArmComponent)
        self.spans = []
        self.contacts = []
        self.previous = None
        self.samples = []
        self.slip = []
        self.transition = []
        self.skipped = 0
        self.supports = Supports()
        self.view_samples = set()
        assert self.motion and self.dress and self.gear
        if "-EarlierPlant" in args:
            self.motion.set_editor_property("sprint_contact_cm",7.,u.PropertyAccessChangeNotifyMode.NEVER)
        band = self.motion.get_editor_property("sprint_contact_cm")
        assert abs(band-(7. if "-EarlierPlant" in args else 3.15))<.001
        u.log(f"EMBODY_PLANT threshold_cm={band:.2f}")
        # The comparison applies its settings before registering the component.
        active = self.motion.get_editor_property("fit_near_stride")
        assert active != legacy
        u.log(f"EMBODY_CADENCE active={active} control={legacy}")

    def preview(self, now):
        def arm():
            return self.arm.get_editor_property("target_arm_length")

        def offset():
            return self.arm.get_editor_property("socket_offset").copy()

        def fit(distance, shoulder, tolerance=.02):
            assert abs(arm()-distance) < tolerance, arm()
            assert (offset()-self.socket-u.Vector(0,shoulder,0)).length() < tolerance, offset()

        def request(name):
            u.SystemLibrary.execute_console_command(self.world, "Wanderer "+name, self.pc)

        if now-self.start < .59:
            return
        assert self.pawn == self.pc.get_view_target()
        if self.fit_step == 0:
            self.pc.set_control_rotation(u.Rotator(roll=0, pitch=0, yaw=0))
            self.length, self.socket = arm(), offset()
            request("camera 395 27")
        elif self.fit_step == 1:
            fit(395, 27, .2)
            wall = (self.cam.get_camera_location()-self.pawn.get_actor_location()).length()
            u.log(f"EMBODY_FOLLOW wall_gap={wall:.2f} arm={arm():.2f}")
            assert 70. < wall < 200., wall
            request("camera 155 broken")
        elif self.fit_step == 2:
            fit(395, 27)
            request("portrait")
            assert abs(arm()-99.) < .01
        elif self.fit_step == 3:
            request("follow")
            fit(395, 27)
            request("camera 635 -67 steady")
        elif self.fit_step == 4:
            fit(600, -55)
            self.pc.toggle_view()
        elif self.fit_step == 5:
            assert self.gear.near_body and arm() < .01
            request("camera 260 10")
            self.pc.toggle_view()
        elif self.fit_step == 6:
            assert not self.gear.near_body
            fit(600, -55)
            request("camera reset")
            fit(self.length, 0)
            u.log(f"EMBODY_FOLLOW PASS arm={self.length:.1f} easing, clamp, invalid input, portrait, V and reset")
            request("camera 395 27 steady")
            self.fitting = False
        self.start = now
        self.fit_step += 1

    def tick(self, pawn):
        assert pawn == self.pawn and pawn.get_controller() == self.pc
        now = course.gs.get_time_seconds(self.world)
        elapsed = now - self.start
        assert elapsed < 6.
        point = pawn.get_actor_location()
        assert abs(point.y-18000.) < 2. and point.z > 16000 and point.x < 2550., point
        speed = pawn.get_velocity().length()
        if self.state == "settle":
            if self.fitting:
                self.preview(now)
                return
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
            assert len(self.view_samples)==3 and self.transition
            u.log(f"EMBODY_CHANGE min_rate={min(self.transition):.3f} n={len(self.transition)} "
                  f"skipped_intervals={self.skipped}")
            if "-FitCamera" in args:
                u.SystemLibrary.execute_console_command(self.world, "Wanderer camera reset", self.pc)
                assert self.arm.get_editor_property("target_arm_length") == self.length
            assert len(self.spans)==3 and self.spans[0] > 1.16 and self.spans[2] > 1.16, self.spans
            if legacy:
                assert self.spans[1] == 1. and self.contacts[1] <= 1, self.contacts
                course.finish("PASS measured the near-view cadence gap in the comparison configuration")
                return
            assert all(1.16 < rate < 1.20 for rate in self.spans), self.spans
            assert self.contacts[1] > 1, self.contacts
            assert min(self.transition) > 1.155, [(i,r) for i,r in enumerate(self.transition) if r <= 1.155][:10]
            course.finish("PASS same stride, support and speed through two camera changes")
            return
        assert self.move.is_moving_on_ground()
        near = self.stage == 1
        # Include the last descending right toe and 50 ms of follow-through
        # in both traces. The old sprint ended mid-strike at 3.77 cm.
        duration = (1., 1.36, .93 if "-SoleTrace" in args else .84)[self.stage]
        if self.stage > 0:
            self.transition.append(pawn.mesh.get_editor_property("global_anim_rate_scale"))
        if self.stage == 1 and .48 < elapsed < .67:
            self.pc.set_control_rotation(u.Rotator(roll=0, pitch=22, yaw=0))
        elif self.stage == 1 and elapsed >= .67:
            self.pc.set_control_rotation(u.Rotator(roll=0, pitch=-74, yaw=0))
        measuring = elapsed > (.62 if self.stage == 0 else .17)
        if not measuring:
            self.supports.count = self.motion.contacts
        if measuring:
            assert 759 < speed < 761
            assert bool(self.gear.near_body) == near
            assert self.dress.portrait.get_editor_property("owner_no_see") == near
            assert self.dress.cloak.get_editor_property("owner_no_see") == near
            assert self.dress.boots.is_visible() and not self.dress.boots.get_editor_property("owner_no_see")
            assert self.dress.tunic.is_visible() and not self.dress.tunic.get_editor_property("owner_no_see")
            if self.stage not in self.view_samples and elapsed >= (.84 if self.stage == 0 else .35):
                eye = self.cam.get_camera_location()-point
                u.log(f"EMBODY_CAMERA stage={self.stage} actual_cm={eye}")
                if near:
                    assert abs(eye.z-72.49) < 3 and abs(eye.x-30.) < 3, eye
                elif "-FitCamera" in args:
                    assert abs(eye.y-self.socket.y-27.) < 2. and 370. < eye.length() < 420., eye
                if "-ExplorerShots" in args:
                    u.SystemLibrary.execute_console_command(self.world,"Shot",self.pc)
                self.view_samples.add(self.stage)
            rate = pawn.mesh.get_editor_property("global_anim_rate_scale")
            self.samples.append(rate)
            bones = [pawn.mesh.get_socket_location(k) for k in ("ball_l","ball_r")]
            if "-SoleTrace" in args:
                # Static flat course lies at 16000 cm. Compare the rising
                # ankle to the toe as the shoe rolls off the ground.
                ankles = [pawn.mesh.get_socket_location(k) for k in ("foot_l","foot_r")]
                values = [now, point.x, self.motion.contacts]
                for toe, ankle in zip(bones, ankles):
                    values.extend((toe.x, toe.y-18000., toe.z-16000., ankle.x, ankle.z-16000.))
                u.log(f"EMBODY_SOLES {self.stage} " + " ".join(f"{v:.5f}" for v in values))
            if near:
                for name, loc in zip(("ball_l","ball_r"), bones):
                    assert (self.gear.near_body.get_socket_location(name)-loc).length() < .5
            def xyz(v):
                return v.x, v.y, v.z
            if self.motion.contacts != self.supports.count:
                pair = [math.dist(xyz(v)[:2],xyz(self.motion.last_support)[:2]) for v in bones]
                which = pair.index(min(pair))
                impact = bones[which]-self.motion.last_support
                u.log(f"EMBODY_PLANT stage={self.stage} foot={which} height_cm={impact.z:.3f} xy_cm={min(pair):.4f}")
            self.supports.sample(now, self.motion.contacts, [xyz(v) for v in bones],
                                 xyz(self.motion.last_support), xyz(self.motion.last_support_normal))
            if self.previous:
                then, old = self.previous
                self.skipped += int(not 0 < now-then < .05)
                for a, b in zip(old, bones):
                    if max(a.z, b.z) < 16009 and 0 < now-then < .05:
                        self.slip.append(math.hypot(b.x-a.x,b.y-a.y)/(now-then))
            self.previous = now, bones
        if elapsed < duration:
            return
        assert self.samples and self.slip
        self.supports.close()
        tracks = [("LR"[foot], round(peak,2)) for foot,peak in self.supports.accepted]
        u.log(f"EMBODY_SUPPORT stage={self.stage} peak_cm_50ms={tracks} "
              f"short={self.supports.short} unresolved={self.supports.unresolved}")
        self.supports = Supports()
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
