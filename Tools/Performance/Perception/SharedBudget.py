"""One offline O11 decision for multiple local cameras on the same device.

The producer supplies a complete O02 reservation table. Token ordinals are
global within a world epoch, with separate tokens for per-view draw work.
A different device or process needs its own table and pressure lifetime.
No engine state, quality setting or actual ticket is changed by this module.
"""
from dataclasses import dataclass, replace

from Tools.Performance.Fidelity import Adaptive
from Tools.Performance.Governor.Pressure import byte_count
from .Budget import Interest, Plan, Replay, Window, Work


@dataclass(frozen=True)
class View:
    role: int
    epoch: int
    at: float
    contexts: frozenset
    controls: dict
    required: tuple = ()
    offers: tuple = ()  # (reservation token, measured Interest)
    trusted: bool = False
    cut: bool = False
    quality: bool = False


def _require(ok):
    if not ok:
        raise ValueError("Ambiguous shared reservation or view identity")


def _token(i):
    return byte_count(i) and i != 0


def _common_controls(views):
    # Only a control explicitly adjustable by every viewer may change.
    if any(v.quality is not True for v in views):
        return {}
    result = {}
    for name in sorted(set.intersection(*(set(v.controls) for v in views))):
        tiers = [v.controls[name] for v in views]
        if any(t.locked or t.current != tiers[0].current for t in tiers):
            continue
        result[name] = Adaptive.Tier(max(t.minimum for t in tiers), tiers[0].current,
                                    min(t.maximum for t in tiers), False)
    return result


class SharedReplay:
    """One stable local roster. A cut breaks quality dwell, never device pressure.

    Supply the entire authoritative/indirect reservation set even if a view
    is absent. Required work stays hard. The owner of an actual release must
    keep outstanding and fenced work in the table until reclamation.
    """
    def __init__(self, roles, epoch, target_hz):
        _require(1 <= len(roles) <= 4 and all(_token(i) for i in roles)
                 and len(set(roles)) == len(roles))
        self.roles = frozenset(roles)
        self.replay = Replay(epoch, target_hz)
        self.history = None

    def observe(self, now, sample, table, views, *, mode="disabled", pass_ms=None, transition=None):
        """Bind all claims before calling the existing budget advisor exactly once.

        Pass costs and transitions are measured for the entire view family.
        Sharing a token indicates identical incremental work including every
        dependency. Keep distinct work separate even if it serves one tile.
        """
        _require(len(table) <= 256 and len(views) <= 4)
        jobs = {}
        for w in table:
            _require(type(w) is Work and _token(w.token) and w.token not in jobs and w.channel and
                     w.stage in {"required", "pending", "draining", "offer"} and
                     (w.stage == "required" or w.channel in {"Prepared", "Predict"}))
            jobs[w.token] = w

        def hold(reason):
            # Never cancel anything on a partial roster. Even previous-frame
            # work unavailable to this call cannot be released by this result.
            self.history = None
            self.replay.observe(now, None, (), contexts=(), controls={}, pass_ms={})
            return Plan(reason, tuple(sorted(jobs)))

        if mode != "opt-in":
            return hold(mode if mode in ("disabled", "clean", "fixed") else "unsupported")
        if type(sample) is not Window or sample.trusted is not True:
            return hold("untrusted")
        if (type(sample.epoch) is not int or sample.epoch != self.replay.epoch or
                any(type(w.epoch) is not int or w.epoch != sample.epoch for w in table)):
            return hold("stale")
        if (len(views) != len(self.roles) or
                any(type(v) is not View or not _token(v.role) for v in views) or
                frozenset(v.role for v in views) != self.roles):
            return hold("roster")

        demands = {w.token for w in table if w.stage == "required"}
        benefits = {}
        signature = []
        scene = set()
        for v in sorted(views, key=lambda v: v.role):
            if (v.trusted is not True or type(v.epoch) is not int or v.epoch != sample.epoch
                    or type(v.at) not in (int, float) or v.at != sample.at):
                return hold("unaligned")
            if v.cut is not False:
                return hold("cut")
            if (not v.contexts or not v.contexts <= Adaptive.PROTECT.keys() or
                    not v.controls.keys() <= Adaptive.COSMETIC or
                    any(type(t) is not Adaptive.Tier for t in v.controls.values())):
                return hold("missing")
            _require(len(v.required) <= 256 and len(v.offers) <= 256)
            scene.update(v.contexts)
            signature.append((v.role, frozenset(v.contexts), tuple(sorted(v.controls.items())), v.quality is True))
            for token in v.required:
                if not _token(token) or token not in jobs:
                    return hold("unbound")
                demands.add(token)
            seen = set()
            for token, value in v.offers:
                if not _token(token) or token not in jobs or token in seen:
                    return hold("unbound")
                seen.add(token)
                if type(value) is not Interest:
                    return hold("missing")
                # Use the strongest single claim. Counting the same camera
                # twice or summing projected areas must never buy priority.
                score = value.score()
                if token not in benefits or score > benefits[token].score():
                    benefits[token] = value

        if any(jobs[t].stage == "draining" for t in demands):
            return hold("fallback-required")
        combined = []
        for t, w in sorted(jobs.items()):
            if t in demands:
                combined.append(replace(w, stage="required", benefit=None))
            elif w.stage != "offer" or t in benefits:
                combined.append(replace(w, benefit=benefits.get(t)))
        if self.history is not None and signature != self.history:
            return hold("view-change")
        self.history = signature
        return self.replay.observe(now, sample, combined, mode=mode, contexts=scene,
                                   controls=_common_controls(views), pass_ms=pass_ms or {},
                                   transition=transition)
