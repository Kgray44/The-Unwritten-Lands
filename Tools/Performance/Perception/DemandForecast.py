"""Causal, read-only preparation replay at native meadow update boundaries.

The pending suffix is recomputed on each stock scan. It is not a worker queue.
The full array reservation is hypothetical. No allocation or placement occurs.
"""
from dataclasses import dataclass
from math import atan2, sin, cos
from statistics import median

from . import MeadowForecast as F
from .MeadowReplay import ratio
from .RetiredWork import CAP


SLOT = 4096 * 96  # reviewed worst accepted input capacity, excludes workspace and engine data
MARGIN_US = 16_667  # one frame at the 60 Hz target
LATENCIES = (50_000, 200_000, 400_000)
POLICIES = ("sweep", "waiting", "selective")


@dataclass(frozen=True)
class Update:
    pose: F.Pose  # monotonic wall clock and native planar scan eye
    issue_us: int  # earliest optional decision after the update
    live: frozenset
    waiting: tuple  # ordered suffix left after the stock cap
    added: tuple  # (key, population), including bare


def candidate_sets(previous, now, radius, intervals, spent):
    """Compute the same potential demand for every latency. No lookahead."""
    ranked = F.forecast(previous, now, radius)
    if ranked is None:
        return None
    selective = {}
    if len(intervals) >= 2:
        # The demand at the moment of earliest readiness is already too
        # close to the player. Look for later entrants that are still
        # wanted near the end of the horizon. Leave one observed interval
        # for a stock scan. Never read a following pose or remaining route.
        dt = now.t-previous.t
        angle = atan2(sin(now.yaw-previous.yaw), cos(now.yaw-previous.yaw))

        def project(us):
            f = us/dt
            return F.desired(F.Pose(now.t+us, now.x+f*(now.x-previous.x),
                                    now.y+f*(now.y-previous.y), now.yaw+f*angle), radius)

        current = set(F.desired(now, radius))
        end = F.HORIZON-max(intervals)
        stable = set(project(end)).intersection(project(F.HORIZON)).difference(current)
        for latency in LATENCIES:
            ready = spent+latency+MARGIN_US
            if ready >= end:
                continue
            entrants = stable.difference(project(ready))
            selective[latency] = tuple(key for key in ranked if key in entrants)
    return ranked, selective


class Replay:
    """One owner, one horizon. No imported cache hits or cost credits."""

    def __init__(self, policy, latency, cap):
        if policy not in POLICIES or type(latency) is not int or latency <= 0 or type(cap) is not int or cap < 0:
            raise ValueError("Bad prediction parameters")
        self.policy, self.latency = policy, latency
        self.slots = min(cap//SLOT, F.MAX_COLD)
        self.jobs = {}
        self.credits = self.peak_jobs = self.blocked = 0
        self.issued = self.hits = self.late = self.cancelled = 0
        self.from_waiting = self.waiting_hits = self.populated_hits = 0
        self.owners = set()
        self.slack = []

    def consider(self, frame, projections, intervals):
        """A short stable history gates optional work. Never gate stock admission."""
        if self.latency > F.HORIZON or projections is None:
            return ()
        sweep, selective = projections
        if self.policy == "sweep":
            return (k for k in sweep if k not in frame.waiting)
        if len(intervals) < 2:
            return ()
        # Only the elapsed intervals already observed count. Treat the
        # nearest pending key as due on the next update. Leave one frame
        # for dispatch uncertainty. Avoid paying twice for overdue work.
        period = min(intervals)
        until_next = period-(frame.issue_us-frame.pose.t)
        waiting = frame.waiting if until_next >= self.latency+MARGIN_US else ()
        if self.policy == "waiting" or frame.waiting:
            return waiting
        return selective.get(self.latency, ())

    def step(self, frame, projections, intervals, elapsed):
        now = frame.pose.t
        for key, job in tuple(self.jobs.items()):
            if not job.cancelled and (projections is None or now-job.issued > F.HORIZON):
                job.cancelled = True
                self.cancelled += 1
            if job.cancelled and job.ready <= now:
                del self.jobs[key]
                self.owners.discard(key)
        for key, count in frame.added:
            job = self.jobs.get(key)
            if job and not job.cancelled:
                if job.ready <= now:
                    self.hits += 1
                    self.waiting_hits += key in self.owners
                    self.populated_hits += bool(count)
                    self.slack.append(now-job.ready)
                    del self.jobs[key]
                    self.owners.discard(key)
                else:
                    self.late += 1
                    job.cancelled = True
        self.credits = min(100_000, self.credits+elapsed) if projections is not None else 0
        for key in self.consider(frame, projections, intervals):
            if key in frame.live or key in self.jobs:
                continue
            if len(self.jobs) >= self.slots or self.credits < 50_000:
                self.blocked += 1
                break
            self.jobs[key] = F.Job(frame.issue_us, frame.issue_us+self.latency)
            self.credits -= 50_000
            self.issued += 1
            if key in frame.waiting:
                self.owners.add(key)
                self.from_waiting += 1
        self.peak_jobs = max(self.peak_jobs, len(self.jobs))

    def score(self, total, populated):
        unused = sum(not j.cancelled for j in self.jobs.values())
        if self.issued != self.hits+self.late+self.cancelled+unused or self.hits > total:
            raise ValueError("Unbalanced forecast")
        return dict(policy=self.policy, assumed_ready_us=self.latency, issued=self.issued, hits=self.hits,
                    populated_hits=self.populated_hits, bare_hits=self.hits-self.populated_hits,
                    from_waiting=self.from_waiting, waiting_hits=self.waiting_hits,
                    blocked_updates=self.blocked, late=self.late, cancelled=self.cancelled, unused=unused,
                    wasted=self.issued-self.hits, fallback=total-self.hits, starts=total+self.issued-self.hits,
                    precision=ratio(self.hits,self.issued), recall=ratio(self.hits,total),
                    populated_recall=ratio(self.populated_hits,populated),
                    median_margin_us=median(self.slack) if self.slack else None,
                    peak_jobs=self.peak_jobs, peak_reserved_bytes=self.peak_jobs*SLOT)


def compare(frames, radius=4800, cap=CAP):
    """Include exactly one opening snapshot. No issued request earns a hit at the same update."""
    if not 2 <= len(frames) <= F.MAX_FRAMES or not 2000 <= radius <= 6200:
        raise ValueError("Bad demand route")
    models = [Replay(p, l, cap) for l in LATENCIES for p in POLICIES]
    previous = frames[0]
    total = populated = waiting = peak = cuts = delayed = dropped = carried = 0
    intervals = []
    for frame in frames[1:]:
        if not previous.pose.t <= previous.issue_us <= frame.pose.t <= frame.issue_us:
            raise ValueError("Overlapping stock updates")
        elapsed = frame.pose.t-previous.pose.t
        intervals = (intervals+[elapsed])[-3:]
        projections = candidate_sets(previous.pose, frame.pose, radius, intervals, frame.issue_us-frame.pose.t)
        if projections is None:
            cuts += 1
            intervals.clear()
        total += len(frame.added)
        populated += sum(bool(n) for _, n in frame.added)
        waiting += bool(frame.waiting)
        peak = max(peak,len(frame.waiting))
        prior = set(previous.waiting)
        admitted = {k for k,_ in frame.added}
        delayed += len(prior & admitted)
        carried += len(prior.intersection(frame.waiting))
        dropped += len(prior.difference(admitted, frame.waiting))
        for model in models:
            model.step(frame, projections, intervals, elapsed)
        previous = frame
    return dict(scope="Replay on supplied stock decisions. No renderer or saving estimate.",
                updates=len(frames)-1, arrivals=total, populated=populated, invalid_history=cuts,
                waiting_updates=waiting, peak_waiting=peak, pending_then_added=delayed,
                pending_then_dropped=dropped, pending_still_waiting=carried,
                pending_at_end=len(previous.waiting), horizon_us=F.HORIZON, reservation_per_job=SLOT,
                budget_bytes=cap, models=[model.score(total,populated) for model in models])
