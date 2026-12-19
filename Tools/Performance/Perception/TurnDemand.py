"""Verify -TurnDemand against the selected scan rule and full pending set."""
from math import atan2, cos, degrees, hypot, isfinite

from . import DemandForecast as D, MeadowForecast as F
from .TurnForecast import decode
from .TurnSurvey import LEG, TOTAL, yaw_error
from .TurnWork import integer, require


def vector(value, bound):
    require(type(value) is list and len(value) == 2 and
            all(type(x) in (float,int) and -bound <= x <= bound and isfinite(x) for x in value))
    return value


def validate_scan(pose, previous, live, added, removed, waiting, scan, *, edge=False):
    """Reconstruct the complete pending set. Respect Unreal's order on priority ties."""
    due = (not previous or previous.waiting or
           (pose.x-previous.pose.x)**2+(pose.y-previous.pose.y)**2 >= 10000 or
           2-2*cos(pose.yaw-previous.pose.yaw) >= .008)
    old = live.difference(added).union(removed)
    probe = None
    if not due:
        from .TurnEdge import test_skip, CAPACITY
        require(previous.live==old)
        probe = test_skip(previous.pose,pose,old)
        require(probe is not None)
        count,eligible = probe
        due = edge and (bool(eligible) or count>CAPACITY)
    require(bool(due) == bool(scan))
    if not scan:
        require(not waiting and not added and not removed)
        return probe
    require(not waiting or added)
    departing = set()
    for k in old:
        distance, ahead = pose.relative(k)
        if distance > 6700 or (distance >= 3700 and ahead <= -.58*distance):
            departing.add(k)
    require(set(removed) == departing)
    expected = set(F.desired(pose,4800)).difference(old-departing)
    ordered = added+waiting
    require(len(expected) == len(ordered) and set(ordered) == expected)
    last = -1.
    for k in ordered:
        d, a = pose.relative(k)
        priority = d-.46*a
        require(priority >= last-1.e-6)
        last = priority
    return probe


class Demand:
    """One native island census with an independent end-of-frame camera witness."""

    def __init__(self,edge=False):
        self.edge = edge
        self.scan = self.last = None
        self.opening = None
        self.frames = []
        self.previous_tick = 0
        self.same = self.prior = 0
        self.suppressed = self.triggered = self.tiles = self.peak_watch = self.overflow = 0

    def observe(self, record, live, removed, added, tick, samples):
        data = record["demand"]
        require(type(data) is dict and set(data) == {"eye","look","waiting","issue_us"})
        x,y = vector(data["eye"],20000)
        dx,dy = vector(data["look"],1.000001)
        require(abs(hypot(dx,dy)-1.) <= 1.e-6)
        yaw = atan2(dy,dx)
        start = record["wall_us"]
        issue = integer(data["issue_us"],start,2**63-1)
        require((issue-start+1)*1000 >= record["update"] and issue-start < 60_000_000)
        require(self.last is None or self.last.issue_us <= start)
        require(type(data["waiting"]) is list and len(data["waiting"]) <= F.MAX_LIVE-len(live))
        waiting = tuple(decode(integer(k,1,10201)) for k in data["waiting"])
        # The cut is known when the input changes. The forecast also
        # invalidates on actual large camera discontinuities.
        cut = any(self.previous_tick < i <= tick for i in (LEG+1, 2*LEG+1, 3*LEG+1))
        pose = F.Pose(start,x,y,yaw,cut)
        frame = D.Update(pose,issue,frozenset(map(decode,live)),waiting,
                         tuple((decode(k),n) for k,n,_,_ in added))
        probe = validate_scan(pose, self.scan, frame.live, tuple(k for k,_ in frame.added),
                              tuple(map(decode,removed)), waiting, record["scan"],edge=self.edge)
        if 0 < tick <= TOTAL and probe is not None:
            from .TurnEdge import CAPACITY
            count,due = probe
            self.peak_watch = max(count,self.peak_watch)
            self.suppressed += 1
            self.overflow += count>CAPACITY
            self.triggered += bool(due) or count>CAPACITY
            self.tiles += len(due)
        if record["scan"]:
            self.scan = frame
        if 0 < tick <= TOTAL:
            # The camera can be refreshed before or after the actor tick.
            # Do not search more widely for a plausible pose.
            def matches(i):
                _, px, py, angle, _ = samples[i]
                return hypot(x-px,y-py) < .02 and yaw_error(degrees(yaw),angle) < .0001

            if matches(tick):
                self.same += 1
            else:
                require(matches(tick-1))
                self.prior += 1
            self.frames.append(frame)
        elif tick <= 0:
            self.opening = frame
        self.last = frame
        self.previous_tick = tick

    def report(self):
        require(self.opening is not None and self.frames)
        report = D.compare([self.opening]+self.frames)
        report.update(same_tick_camera=self.same, preceding_tick_camera=self.prior)
        if self.edge:
            require(self.triggered>0)
        report["edge_trial" if self.edge else "edge_shadow"] = dict(
            stock_skip_gates=self.suppressed,triggers=self.triggered,
            eligible_tile_updates=self.tiles,peak_watch=self.peak_watch,overflow_skips=self.overflow)
        return report
