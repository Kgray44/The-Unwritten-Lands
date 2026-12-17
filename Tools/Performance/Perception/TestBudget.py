"""Synthetic O11/O08/O06 contracts. Run with python -B -m unittest from root."""
from dataclasses import replace
import unittest

from Tools.Performance.Fidelity.Adaptive import Tier
from .Budget import Cost, Interest, Replay, Window, Work


MiB = 1 << 20
ZERO = Cost(*(0 for _ in range(9)))
CAP = Cost(16666, 16666, 16666, 8192*MiB, 8192*MiB, 4*MiB, 8*MiB, 8, 64000)
BASE = Cost(5000, 6000, 9000, 3072*MiB, 2048*MiB, MiB, MiB, 2, 4096)
TILE = Cost(180, 150, 200, 2*MiB, MiB, 4096, 8192, 1, 0)
HARD = Work(1, 7, "Collision", TILE)
PREDICT = Work(2, 7, "Predict", TILE, "offer", Interest(80, 60, 60, 10, 30, 80, 90))
PENDING = replace(PREDICT, stage="pending")
STRESS = BASE._replace(gpu_us=22200)
CHANGE = ZERO._replace(gt_us=150, rt_us=240, ram_bytes=MiB)
TIERS = {"grass_motion": Tier(1, 2, 3, False), "cloud_shadows": Tier(1, 2, 3, False)}


def step(replay, t, work=(), used=BASE, ms=16, **kwargs):
    sample = kwargs.pop("sample", Window(7, t, ms, used, CAP, True))
    args = dict(mode="opt-in", controls=TIERS, contexts={"meadow", "storm"},
                pass_ms={"grass_motion": 3.5, "cloud_shadows": 1.4},
                transition={("cloud_shadows", 2, 1): CHANGE, ("grass_motion", 2, 3): CHANGE})
    return replay.observe(t, sample, work, **(args | kwargs))


class BudgetTests(unittest.TestCase):
    def setUp(self):
        self.replay = Replay(7, 60)

    def test_default_fixed_and_clean(self):
        for mode in ("disabled", "fixed", "clean", "unsupported"):
            r = Replay(7, 60)
            for t in range(10):
                p = step(r, t, (HARD, PENDING), STRESS, 24, mode=mode)
                self.assertEqual(p.preserve, (1,))
                self.assertFalse(p.cancel or p.quality or p.prepare)
            self.assertIsNone(step(r, 10, used=STRESS, ms=24).quality)

    def test_missing_stale_and_replayed_receipts(self):
        valid = Window(7, 0, 16, BASE, CAP, True)
        self.assertEqual(step(self.replay, 0, (PREDICT,), sample=valid).prepare, (2,))
        for t, record in enumerate((valid, None, replace(valid, at=.4),
                                    replace(valid, at=.3, epoch=8),
                                    replace(valid, at=.4, trusted=False),
                                    replace(valid, at=.5, used=BASE._replace(rt_us=0)),
                                    replace(valid, at=.6, used=BASE._replace(slots=True)),
                                    replace(valid, at=.7, limit=CAP._replace(net_bytes=0))), 1):
            p = step(self.replay, t/10, (PREDICT,), sample=record)
            self.assertIn(p.reason, {"stale", "untrusted", "missing"})
            self.assertFalse(p.prepare or p.quality)
        self.assertEqual(step(self.replay, 2, sample=replace(valid, at=1)).reason, "stale")

    def test_all_axes_veto_and_indivisible_jobs(self):
        for axis, limit in zip(CAP._fields, CAP):
            huge = replace(PREDICT, cost=TILE._replace(**{axis: limit}))
            p = step(Replay(7, 60), 0, (HARD, huge))
            self.assertEqual(p.blocked, ((2, (axis,)),))
            self.assertEqual(p.charged, BASE + TILE)

    def test_stale_work_and_gap(self):
        step(self.replay, 0)
        self.assertEqual(step(self.replay, 1, (replace(PENDING, epoch=6),)).reason, "stale")
        self.assertEqual(step(self.replay, 2, (PREDICT,)).reason, "gap")

    def test_measured_bottleneck_reverses_order_with_one_slot(self):
        a = replace(PREDICT, cost=TILE._replace(gpu_us=500, ram_bytes=MiB))
        b = replace(PREDICT, token=3, cost=TILE._replace(gpu_us=100, ram_bytes=4*MiB))
        for used, axis, winner in ((BASE._replace(gpu_us=15000, slots=7), "gpu_us", 3),
                                   (BASE._replace(ram_bytes=7500*MiB, slots=7), "ram_bytes", 2)):
            for order in ((a, b), (b, a)):
                p = step(Replay(7, 60), 0, order, used)
                self.assertEqual((p.reason, p.prepare), ("rank-" + axis, (winner,)))

    def test_confidence_and_marginal_value(self):
        low = replace(PREDICT, token=3, benefit=replace(PREDICT.benefit, confidence=10))
        p = step(self.replay, 0, (low, PREDICT), BASE._replace(slots=7))
        self.assertEqual(p.prepare, (2,))
        self.assertEqual(Interest(*([100]*7)).score(), 100)
        with self.assertRaises(ValueError):
            replace(low.benefit, proximity=101).score()
        self.assertFalse(step(self.replay, 1, (replace(low, cost=None),)).prepare)

    def test_cancellation_keeps_hard_demand_and_all_bytes(self):
        channels = ("Collision", "Canonical", "Abstract", "Authority", "Visual",
                    "Shadow", "Audio", "Interaction", "Replication", "Prepared")
        hard = tuple(Work(10+i, 7, c, ZERO) for i, c in enumerate(channels))
        for w in hard:
            if w.channel != "Prepared":
                with self.assertRaises(ValueError):
                    step(self.replay, 0, (replace(w, stage="pending"),))
        used = BASE._replace(slots=8)
        p = step(self.replay, 0, hard + (PENDING,), used)
        self.assertEqual(p.preserve, tuple(w.token for w in hard))
        self.assertEqual(p.cancel, (2,))
        self.assertEqual(p.exceeded, ("slots",))
        self.assertEqual(p.charged, used + TILE)
        p = step(self.replay, 1, (replace(PENDING, stage="draining"),))
        self.assertEqual(p.reason, "draining")
        self.assertEqual(p.charged, BASE + TILE)
        self.assertFalse(p.cancel or p.quality)
        self.assertEqual(step(self.replay, 2, (PREDICT,)).reason, "hold")
        self.assertEqual(step(self.replay, 3, (PREDICT,)).prepare, (2,))

    def test_governor_hysteresis_and_warning_edge(self):
        p = step(self.replay, 0, (PENDING,), BASE._replace(vram_bytes=6143*MiB))
        self.assertEqual((p.pressure, p.cancel), ("normal", (2,)))
        p = step(self.replay, 1, (PENDING,), BASE._replace(vram_bytes=6144*MiB))
        self.assertEqual((p.pressure, p.cancel), ("warning", (2,)))
        for t in range(2, 12):
            self.assertFalse(step(self.replay, t, (PREDICT,)).prepare)
        self.assertEqual(step(self.replay, 12, (PREDICT,)).prepare, (2,))

    def test_render_thread_pressure(self):
        for t in range(12):
            p = step(self.replay, t, used=STRESS._replace(rt_us=24000), ms=25)
            self.assertFalse(p.quality)

    def test_isolated_hitch(self):
        step(self.replay, 0, (PENDING,))
        p = step(self.replay, 1, (PENDING,), BASE._replace(gt_us=35480, gpu_us=15670), 180.94)
        self.assertFalse(p.cancel or p.quality)
        self.assertFalse(step(self.replay, 2, (PENDING,)).cancel)

    def test_cancel_before_quality_and_restart_dwell(self):
        for t in range(3):
            p = step(self.replay, t, (PENDING,), STRESS, 24)
            self.assertEqual(p.cancel, (2,) if t == 2 else ())
            self.assertIsNone(p.quality)
        advice = [(t, p.quality.control) for t in range(3, 12)
                  if (p := step(self.replay, t, used=STRESS, ms=24)).quality]
        self.assertEqual(advice, [(5, "cloud_shadows"), (10, "cloud_shadows")])

    def test_locks_bounds_and_upgrade_transition(self):
        for tier in (Tier(1, 2, 3), Tier(2, 2, 3, False)):
            r = Replay(7, 60)
            for t in range(5):
                p = step(r, t, used=STRESS, ms=24, controls=TIERS | {"cloud_shadows": tier})
                self.assertIsNone(p.quality)
        for cost in (None, CAP, CHANGE):
            r = Replay(7, 60)
            for t in range(9):
                p = step(r, t, transition={("grass_motion", 2, 3): cost})
                self.assertEqual(bool(p.quality), cost == CHANGE and t == 8)

    def test_unknown_required_cost_and_bounds(self):
        for jobs in ((PENDING, PREDICT), tuple(replace(HARD, token=i+1) for i in range(257))):
            with self.assertRaises(ValueError):
                step(self.replay, 0, jobs)
        p = step(self.replay, 0, (replace(HARD, cost=None), PREDICT))
        self.assertEqual((p.reason, p.preserve, p.prepare), ("missing", (1,), ()))


if __name__ == "__main__":
    unittest.main()
