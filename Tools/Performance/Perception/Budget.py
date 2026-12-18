"""O11 offline per-view replay. No admission, cancellation or quality actuation."""
from dataclasses import dataclass
from fractions import Fraction
from math import isfinite
from typing import NamedTuple

from Tools.Performance.Fidelity import Adaptive
from Tools.Performance.Governor.Pressure import LocalPressure, byte_count


# Match Channels.h after dependency closure. Hard lighting reservations also
# protect their cosmetic controls when a contributor is outside the local view.
# Indirect paths can be shared. Keep the uncertain paths together until there
# is measured evidence for a narrower association.
_LIGHTING = frozenset({"shadows", "reflections", "indirect_light"})
RECEIVERS = {
    "Shadow": {"shadows"},
    "Reflection": {"reflections"},
    "Indirect": {"indirect_light"},
    "Sky": {"indirect_light", "clouds", "cloud_shadows"},
    "DistanceField": _LIGHTING,
    "RayScene": _LIGHTING,
    "Light": _LIGHTING,
}
CHANNELS = frozenset((
    "Canonical", "Abstract", "Prepared", "Asset", "Cpu", "Gpu", "Component", "Visual",
    "Audio", "Collision", "Authority", "Interaction", "Cosmetic", "Replication", "Predict",
    *RECEIVERS,
))


class Cost(NamedTuple):
    """Disjoint incremental reservations over the same window, in native units."""
    gt_us: int
    rt_us: int
    gpu_us: int
    ram_bytes: int
    vram_bytes: int
    stream_bytes: int
    io_bytes: int
    slots: int
    net_bytes: int

    def __add__(self, other):
        return Cost(*(a + b for a, b in zip(self, other)))

    def excess(self, limit):
        return tuple(k for k, a, b in zip(self._fields, self, limit) if a > b)


@dataclass(frozen=True)
class Interest:
    """Normalized 0..100 incremental benefit estimates, never a culling test."""
    reveal: int
    area: int
    proximity: int
    motion: int
    indirect: int
    urgency: int
    confidence: int

    def score(self):
        if any(type(x) is not int or not 0 <= x <= 100 for x in vars(self).values()):
            raise ValueError("unbounded interest")
        points = (3*self.reveal + 2*self.area + self.proximity + self.motion
                  + self.indirect + 2*self.urgency)
        return points * self.confidence // 1000


@dataclass(frozen=True)
class Work:
    # Local ordinal bound by caller to one immutable versioned bundle of
    # FTokens, including dependencies. Never pass active owners as pending.
    token: int
    epoch: int
    channel: str
    cost: Cost | None
    stage: str = "required"
    benefit: Interest | None = None


@dataclass(frozen=True)
class Window:
    epoch: int
    at: float
    rendered_ms: float
    used: Cost
    limit: Cost
    trusted: bool = False


@dataclass(frozen=True)
class Plan:
    reason: str
    preserve: tuple
    cancel: tuple = ()
    prepare: tuple = ()
    blocked: tuple = ()
    quality: Adaptive.Recommendation | None = None
    charged: Cost | None = None
    pressure: str = "unknown"
    exceeded: tuple = ()


def _valid(cost):
    return type(cost) is Cost and all(byte_count(v) for v in cost)


def _time(value):
    return type(value) in (float, int) and isfinite(value) and value >= 0


class Replay:
    """One view, world epoch and O06 adapter lifetime. Recreate at travel/cuts."""
    def __init__(self, epoch, target_hz):
        if not byte_count(epoch) or not epoch:
            raise ValueError("missing world epoch")
        self.epoch = epoch
        self.advisor = Adaptive.Advisor(target_hz)
        self.pressure = LocalPressure()
        self.last_sample = self.busy_since = None
        self.prepare_after = 0

    def observe(self, now, sample, work, *, contexts, controls, pass_ms,
                mode="disabled", transition=None):
        """Pass complete required + outstanding reservations before new offers.

        transition maps (control, previous, proposed) to measured peak extra
        cost during that change. No speculative credit for a predicted saving.
        """
        if not _time(now) or (self.advisor.last is not None and now <= self.advisor.last):
            raise ValueError("replay requires strictly increasing seconds")
        if len(work) > 256 or len({w.token for w in work}) != len(work):
            raise ValueError("oversized or ambiguous bundle set")
        for w in work:
            if (not byte_count(w.token) or not w.token or type(w.channel) is not str or not w.channel or
                    w.stage not in ("required", "pending", "draining", "offer") or
                    (w.stage != "required" and w.channel not in ("Predict", "Prepared"))):
                raise ValueError("only unactivated speculative preparation can be optional")
        hard = tuple(w.token for w in work if w.stage == "required")
        pending = tuple(w.token for w in work if w.stage == "pending")

        def pause(reason, level=None, charged=None, cancel=(), exceeded=()):
            self.advisor.observe(now, contexts=(), controls={}, pass_ms={},
                                 rendered_ms=None, gpu_ms=None, cpu_ms=None)
            if level is None:
                self.pressure.sample(now, None, None)
                self.busy_since = None
            if cancel or reason == "draining":
                self.prepare_after = now + 2
            return Plan(reason, hard, cancel, charged=charged, pressure=level or "unknown",
                        exceeded=exceeded)

        if mode in ("disabled", "fixed", "clean"):
            return pause(mode)
        if mode != "opt-in" or sample is None or sample.trusted is not True:
            return pause("untrusted")
        if (type(sample.epoch) is not int or sample.epoch != self.epoch or
                any(type(w.epoch) is not int or w.epoch != self.epoch for w in work) or
                not _time(sample.at) or not 0 <= now - sample.at <= .5 or
                (self.last_sample is not None and sample.at <= self.last_sample)):
            return pause("stale")
        prior, self.last_sample = self.last_sample, sample.at
        if prior is not None and sample.at - prior > 1:
            return pause("gap")
        used, cap = sample.used, sample.limit
        scene = frozenset(contexts)
        if (not _valid(used) or not _valid(cap) or min(cap) <= 0 or min(used[:3]) <= 0
                or not Adaptive.positive(sample.rendered_ms)
                or not scene or not scene <= Adaptive.PROTECT.keys()
                or not controls.keys() <= Adaptive.COSMETIC
                or any(type(t) is not Adaptive.Tier for t in controls.values())
                or any(not _valid(w.cost) for w in work if w.stage != "offer")):
            return pause("missing")

        # Charge until the caller has positively observed release, even while
        # cancellation is awaiting a worker drain or render fence.
        level = self.pressure.sample(now, used.vram_bytes, cap.vram_bytes)
        charged = used
        for w in work:
            if w.stage != "offer":
                charged += w.cost
        # Never predict up to the warning edge. O06 sees actual samples only.
        n, d = self.pressure.warning.as_integer_ratio()
        safe = cap._replace(vram_bytes=(n * cap.vram_bytes - 1) // d)
        over = charged.excess(safe)
        gpu_ms = used.gpu_us / 1000
        gpu_bound = (gpu_ms > self.advisor.budget and sample.rendered_ms > self.advisor.budget)
        timed = gpu_bound or any(k.endswith("_us") for k in over)
        if not timed:
            self.busy_since = None
        elif self.busy_since is None or now - self.advisor.last > 1:
            self.busy_since = now

        if level != "normal" or any(not k.endswith("_us") for k in over):
            return pause("resource-pressure", level, charged, pending, over)
        cancel = pending if timed and now - self.busy_since >= 2 else ()
        if any(w.stage == "draining" for w in work):
            return pause("draining", level, charged, cancel, over)
        if timed and pending:
            return pause("cancel-first" if cancel else "transient", level, charged, cancel, over)

        required = {w.channel for w in work if w.stage == "required"}
        protected = set().union(*(RECEIVERS.get(c, ()) for c in required))
        # Unknown channel names must not authorize quality advice. Keep
        # workload accounting and pressure handling independent of advice.
        quality = self.advisor.observe(
            now, contexts=scene, controls=controls, pass_ms=pass_ms,
            rendered_ms=sample.rendered_ms, gpu_ms=gpu_ms,
            cpu_ms=max(used.gt_us, used.rt_us) / 1000, opted_in=True,
            trusted=required <= CHANNELS, required_controls=protected)
        if quality:
            delta = (transition or {}).get((quality.control, quality.previous, quality.proposed))
            # A downstep may leave an existing GPU overrun unchanged. It must
            # not increase that peak or compound another constrained axis.
            down = quality.proposed < quality.previous
            ceiling = safe._replace(gpu_us=max(safe.gpu_us, charged.gpu_us)) if down else safe
            if _valid(delta) and not (charged + delta).excess(ceiling) and (down or not timed):
                return Plan("tier", hard, quality=quality, charged=charged + delta, pressure=level)
            return Plan("transition-unproven", hard, charged=charged, pressure=level)
        if timed or sample.rendered_ms > self.advisor.budget * 1.05:
            return Plan("timing-pressure", hard, charged=charged, pressure=level, exceeded=over)
        if now < self.prepare_after:
            return Plan("hold", hard, charged=charged, pressure=level)

        # Rank on one actual bottleneck. Every axis is still a veto.
        axis = max(range(len(safe)), key=lambda i: Fraction(charged[i], safe[i] or 1))
        ranked, blocked, prepare = [], [], []
        for w in work:
            if w.stage != "offer":
                continue
            score = w.benefit.score() if w.benefit is not None else 0
            if not _valid(w.cost) or not score or not w.cost.slots:
                blocked.append((w.token, ("unknown-or-no-benefit",)))
                continue
            ranked.append((w.cost[axis] != 0, -Fraction(score, w.cost[axis] or 1),
                           -score, w.token, w))
        for *_, w in sorted(ranked):
            extra = (charged + w.cost).excess(safe)
            if extra:
                blocked.append((w.token, extra))
            else:
                prepare.append(w.token)
                charged += w.cost
        return Plan("rank-" + safe._fields[axis], hard, prepare=tuple(prepare),
                    blocked=tuple(blocked), charged=charged, pressure=level)
