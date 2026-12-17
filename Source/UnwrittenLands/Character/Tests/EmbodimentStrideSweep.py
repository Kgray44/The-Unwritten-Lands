"""Matched sprint cadence sweep on the isolated 60 Hz PIE course.

Time within a contact is independent of the 7 cm footfall notification.
Measure the ball only in the lower band and count short tracks separately.
Run without -ExplorerShots. No assets or controller settings are saved.
"""
import math
from pathlib import Path
import statistics as stats
import sys

import unreal as u

args = u.SystemLibrary.get_command_line().split()
assert all(flag in args for flag in ("-unattended", "-ExplorerStride", "-Embodiment",
                                     "-ExplorerCourse", "-benchmark", "-fps=60"))
assert "-ExplorerShots" not in args
sys.path.insert(0, str(Path(u.Paths.project_dir()).resolve()/"Source/UnwrittenLands/Character/Tests"))
import EmbodimentCourse as course

# Twelve laps take at least 53 seconds at real time.
course.deadline += 70


def report(band, rate, laps):
    speeds, moves, signed = [], [], []
    short = 0
    for lap, trial in enumerate(laps,1):
        for side in (0,1):
            ns, nm, start_short = len(speeds), len(moves), short
            chain = []
            for points in trial + [None]:
                if points is None or not -6. <= points[side][2] <= band:
                    if chain and len(chain)<4:
                        short += 1
                    chain.clear()
                    continue
                p = points[side][:2]
                if chain:
                    speeds.append(60.*math.dist(p,chain[-1]))
                    signed.append(60.*(p[0]-chain[-1][0]))
                chain.append(p)
                if len(chain)==4:
                    moves.append(max(math.dist(q,chain[0]) for q in chain))
            velocity, tracks = speeds[ns:], moves[nm:]
            if len(velocity)>1 and tracks:
                u.log(f"EMBODY_FOOT band={band:.2f} rate={rate:.2f} lap={lap} side={side} "
                      f"n={len(velocity)} p90={stats.quantiles(velocity,n=10)[8]:.2f} "
                      f"tracks={len(tracks)} short={short-start_short} "
                      f"median_cm={stats.median(tracks):.2f} max_cm={max(tracks):.2f}")
    assert len(speeds)>40 and len(moves)>8
    u.log(f"EMBODY_SWEEP band={band:.2f} rate={rate:.2f} n={len(speeds)} "
          f"median={stats.median(speeds):.2f} mean={stats.mean(speeds):.2f} "
          f"p90={stats.quantiles(speeds,n=10)[8]:.2f} signed_median={stats.median(signed):.2f} "
          f"tracks={len(moves)} short={short} median_cm={stats.median(moves):.2f} "
          f"max_cm={max(moves):.2f}")


class Strides(course.Course):
    def __init__(self,world,pawn):
        super().__init__(world,pawn)
        self.motion = pawn.get_component_by_class(u.ExplorerMotion)
        assert self.motion
        self.default = self.motion.get_editor_property("max_rate")
        self.order = (1.18,1.24,1.30,1.21,1.27,1.33)
        self.results = {rate: [] for rate in self.order}
        self.laps = self.order + self.order[::-1]
        self.index = 0

    def rate(self,value):
        self.motion.set_editor_property("max_rate", value, u.PropertyAccessChangeNotifyMode.NEVER)
        assert abs(self.motion.get_editor_property("max_rate")-value) < .001

    def tick(self,pawn):
        now = course.gs.get_time_seconds(self.world)
        t = now-self.start
        assert 0. <= t < 5. and pawn == self.pawn and pawn.get_controller() == self.pc
        pos = pawn.get_actor_location()
        assert pos.z>16000 and pos.x<2500 and abs(pos.y-18000.)<2.
        self.pc.set_control_rotation(u.Rotator(yaw=0.,pitch=-12.))
        target = self.laps[self.index]
        if self.state=="settle" and t>=.72:
            self.rate(target)
            self.samples = []
            self.plants = self.motion.contacts
            self.key("+LeftShift +W")
            self.state,self.start = "run",now
        elif self.state=="run" and t>=.70:
            assert self.move.is_moving_on_ground()
            assert abs(pawn.get_velocity().length()-760.)<1.
            assert abs(pawn.mesh.get_editor_property("global_anim_rate_scale")-target)<.002
            if self.samples:
                assert abs(now-self.last_sample-1./60.)<.0001
            self.last_sample = now
            points = [pawn.mesh.get_socket_location(bone) for bone in ("ball_l","ball_r")]
            self.samples.append([(p.x,p.y-18000.,p.z-16000.) for p in points])
            if len(self.samples)==138:
                assert self.motion.contacts-self.plants>7
                self.results[target].append(self.samples)
                u.log(f"EMBODY_LAP pass={self.index+1} rate={target:.2f} "
                      f"contacts={self.motion.contacts-self.plants} samples={len(self.samples)}")
                self.key("-LeftShift -W")
                self.state,self.start = "stop",now
        elif self.state=="stop" and t>=.7:
            assert pawn.get_velocity().length()<1 and pawn.mesh.get_editor_property("global_anim_rate_scale")==1.
            self.index+=1
            if self.index==len(self.laps):
                self.rate(self.default)
                for band in (3.15,5.,9.):
                    for rate,laps in sorted(self.results.items()):
                        assert len(laps)==2
                        report(band,rate,laps)
                course.finish("PASS 12 sprints, fixed speed, six transient caps, three measurement bands")
                return
            pawn.set_actor_location(u.Vector(0,18000,16000+self.half+3),False,True)
            self.state,self.start = "settle",now


course.Course = Strides
