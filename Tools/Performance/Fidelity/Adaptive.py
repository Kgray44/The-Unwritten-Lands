"""Offline O08 policy experiment. No engine, settings or persistent state changes."""
from dataclasses import dataclass
from math import expm1, isfinite


# Strictly cosmetic trials. Values are approved local tiers, never engine CVars.
PROTECT = {
    "forest": {"canopy_motion", "shadows", "indirect_light"},
    "ocean": {"water_detail", "reflections", "shadows", "fog"},
    "beach": {"shore_detail", "spray", "water_detail", "reflections", "shadows"},
    "ford": {"shore_detail", "spray", "water_detail", "reflections", "shadows"},
    "meadow": {"grass_motion", "canopy_motion"},
    "ridge": {"distant_detail", "clouds", "fog"},
    "night": {"shadows", "indirect_light", "distant_detail"},
    "storm": {"rain", "spray", "clouds", "canopy_motion"},
}
COSMETIC = set.union(*PROTECT.values()) | {"cloud_shadows"}


def positive(value):
    return type(value) in (int, float) and isfinite(value) and value > 0


@dataclass(frozen=True)
class Tier:
    minimum: int
    current: int
    maximum: int
    locked: bool = True

    def __post_init__(self):
        if (type(self.locked) is not bool or
                any(type(v) is not int for v in (self.minimum, self.current, self.maximum)) or
                not 0 <= self.minimum <= self.current <= self.maximum <= 4):
            raise ValueError("expected ordered, user-approved visual tiers in [0,4]")


@dataclass(frozen=True)
class Recommendation:
    control: str
    previous: int
    proposed: int
    reason: str
    smoothed_gpu_ms: float


class Advisor:
    """Replay one local view. Caller supplies validated rendered and GPU windows.

    CPU time is the slowest relevant busy thread, excluding idle/wait. Pass
    estimates rank candidates only. They cannot predict an additive saving.
    """
    def __init__(self, rendered_target_hz):
        if not positive(rendered_target_hz):
            raise ValueError("invalid rendered target")
        self.budget = 1000 / rendered_target_hz
        self.last = None
        self.ready_after = 0
        self._reset()

    def _reset(self):
        self.context = self.average = self.direction = self.since = None

    def observe(self, now, *, contexts, controls, pass_ms, rendered_ms, gpu_ms, cpu_ms,
                opted_in=False, benchmark=False, trusted=False, required_controls=()):
        if (type(now) not in (int, float) or not isfinite(now) or now < 0 or
                (self.last is not None and now <= self.last)):
            raise ValueError("expected strictly increasing seconds")
        dt = now - self.last if self.last is not None else 0
        self.last = now
        scene = frozenset(contexts)
        extra = frozenset(required_controls)
        if (opted_in is not True or benchmark is not False or trusted is not True or
                not extra <= COSMETIC or
                not scene or not scene <= PROTECT.keys() or not controls.keys() <= COSMETIC or
                not all(positive(t) for t in (rendered_ms, gpu_ms, cpu_ms))):
            self._reset()
            return None

        # A change in required receivers breaks dwell even in the same biome.
        # Keep the previous adjustment's cooldown across that change.
        if dt > 1 or self.context != (scene, extra):
            self._reset()
            self.context = (scene, extra)
        times = (rendered_ms, gpu_ms, cpu_ms)
        alpha = -expm1(-dt / .75)
        if self.average is None:
            self.average = times
        else:
            self.average = tuple(old + alpha * (new - old) for old, new in zip(self.average, times))
        frame, gpu, cpu = self.average
        # Require sustained GPU pressure and a separate recovery band.
        if (frame > self.budget * 1.05 and gpu > self.budget and cpu < gpu * .90
                and rendered_ms > self.budget and gpu_ms > self.budget and cpu_ms < gpu_ms):
            step, dwell = -1, 2
        elif (frame <= self.budget * 1.02 and max(cpu, gpu) < self.budget * .75
              and max(cpu_ms, gpu_ms) < self.budget * .9 and rendered_ms <= self.budget * 1.05):
            step, dwell = 1, 8
        else:
            self.direction = None
            return None
        if self.direction != step:
            self.since, self.direction = now, step
        if now - self.since < dwell or now < self.ready_after:
            return None

        protected = extra.union(*(PROTECT[name] for name in scene))
        candidates = []
        for name, tier in controls.items():
            if tier.locked or not tier.minimum <= tier.current + step <= tier.maximum:
                continue
            cost = pass_ms.get(name)
            if not positive(cost) or (step < 0 and name in protected):
                continue
            # Restore salient details first. Prefer cheaper recoveries within a class.
            candidates.append((name not in protected, cost * step, name))
        if not candidates:
            return None
        name = min(candidates)[-1]
        self.ready_after = now + 5
        self.direction = None
        current = controls[name].current
        return Recommendation(name, current, current + step,
                              "sustained GPU pressure" if step < 0 else "sustained headroom", gpu)
