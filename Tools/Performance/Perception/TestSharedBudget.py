"""Two local cameras, one device budget. No inference about separate clients."""
from dataclasses import replace
import unittest

from .Budget import Replay, Window
from .SharedBudget import SharedReplay, View
from .TestBudget import BASE, CAP, CHANGE, HARD, MiB, PENDING, PREDICT, STRESS, TILE, Tier, step

CONTROLS = {k: Tier(1, 2, 3, False) for k in ("grass_motion", "spray", "cloud_shadows")}
MEADOW = View(1, 7, 0, frozenset({"meadow"}), CONTROLS, trusted=True, quality=True)
BEACH = replace(MEADOW, role=2, contexts=frozenset({"beach"}))
BOTH = (MEADOW, BEACH)
SPLIT = (replace(MEADOW, offers=((2, PREDICT.benefit),)),
         replace(BEACH, offers=((3, PREDICT.benefit),)))
OTHER = replace(PREDICT, token=3)


def family(r, t, jobs, views=BOTH, used=BASE, mode="opt-in", **kw):
    return r.observe(t, Window(7, t, 24 if used == STRESS else 16, used, CAP, True), jobs,
                     [replace(v, at=t) for v in views], mode=mode,
                     pass_ms={"grass_motion": 6., "spray": 3., "cloud_shadows": 1.},
                     transition={("cloud_shadows", 2, 1): CHANGE}, **kw)


class Shared(unittest.TestCase):
    def setUp(self):
        self.r = SharedReplay([1, 2], 7, 60)

    def test_double_spend_counterexample(self):
        used = BASE._replace(slots=7, vram_bytes=6142*MiB)
        for w in (PREDICT, OTHER):
            self.assertEqual(step(Replay(7, 60), 0, (w,), used).prepare, (w.token,))
        self.assertEqual((used+TILE+TILE).slots, 9)
        for order in (1, -1):
            p = family(SharedReplay([1, 2], 7, 60), 0, (PREDICT, OTHER)[::order], SPLIT[::order], used)
            self.assertEqual(p.prepare, (2,))
            self.assertEqual(p.charged, used+TILE)
            self.assertEqual(p.blocked, ((3, ("vram_bytes", "slots")),))

    def test_one_copy_distinct_draws(self):
        views = (SPLIT[0], replace(BEACH, offers=SPLIT[0].offers))
        draws = [replace(HARD, channel="Visual", token=t) for t in (4, 5)]
        p = family(self.r, 0, (HARD, PREDICT, *draws), views)
        self.assertEqual(p.preserve, (1, 4, 5))
        self.assertEqual(p.prepare, (2,))
        self.assertEqual(p.charged, BASE+TILE+TILE+TILE+TILE)
        self.assertEqual(family(self.r, 1, (PREDICT,), BOTH).prepare, ())

    def test_promotion_on_cancellation_tick(self):
        for order in (1, -1):
            r = SharedReplay([1, 2], 7, 60)
            jobs = (HARD, PENDING, replace(OTHER, stage="pending"), replace(HARD, token=4, channel="Shadow"))
            for t in range(2):
                self.assertFalse(family(r, t, jobs, SPLIT, STRESS).cancel)
            views = (SPLIT[0], replace(BEACH, required=(2, 4)))
            p = family(r, 2, jobs[::order], views[::order], STRESS)
            self.assertEqual((p.preserve, p.cancel), ((1, 2, 4), (3,)))
            self.assertEqual(p.charged, STRESS+TILE+TILE+TILE+TILE)
            self.assertIsNone(p.quality)

    def test_fence_on_rejoin(self):
        jobs = (HARD, replace(PENDING, stage="draining"))
        p = family(self.r, 0, jobs)
        self.assertEqual((p.reason, p.charged), ("draining", BASE+TILE+TILE))
        p = family(self.r, 1, jobs, (MEADOW, replace(BEACH, required=(2,))))
        self.assertEqual((p.reason, p.preserve), ("fallback-required", (1, 2)))
        self.assertFalse(p.cancel or p.prepare or p.quality)

    def test_cut_keeps_device_warning(self):
        self.assertEqual(family(self.r, 0, (PENDING,), used=BASE._replace(vram_bytes=6144*MiB)).pressure, "warning")
        p = family(self.r, 1, (PENDING,), (replace(MEADOW, cut=True), BEACH))
        self.assertEqual(p.reason, "cut")
        # The first trusted sample after a gap is held by Replay.
        used = BASE._replace(vram_bytes=6000*MiB)
        self.assertEqual(family(self.r, 2, (PENDING, OTHER), SPLIT, used).reason, "gap")
        p = family(self.r, 3, (PENDING, OTHER), SPLIT, used)
        self.assertEqual(p.pressure, "warning")
        self.assertFalse(p.prepare)

    def test_first_warning_and_pending_reservation_at_cut(self):
        cut = (replace(MEADOW, cut=True), BEACH)
        used = BASE._replace(vram_bytes=6144*MiB)
        p = family(self.r, 0, (PENDING,), cut, used)
        self.assertEqual((p.reason, p.pressure, p.cancel), ("cut", "warning", ()))
        stale = self.r.observe(.1, Window(7, 0, 16, BASE, CAP, True), (), BOTH,
                               mode="opt-in", resolved=(2,))
        self.assertEqual(stale.reason, "stale")
        self.assertEqual(family(self.r, .2, ()).reason, "ownership-unconfirmed")
        self.assertEqual(family(self.r, .3, (PENDING,)).pressure, "warning")

    def test_camera_swap_restarts_dwell_even_with_unchanged_scene_union(self):
        for t in range(2):
            self.assertIsNone(family(self.r, t, (), BOTH, STRESS).quality)
        swapped = (replace(BEACH, role=1), replace(MEADOW, role=2))
        p = family(self.r, 2, (), swapped, STRESS)
        self.assertEqual((p.reason, p.quality), ("view-change", None))
        self.assertEqual(family(self.r, 3, (), swapped[:1], STRESS).reason, "roster")
        self.assertEqual(family(self.r, 4, (), swapped, STRESS).reason, "gap")
        decisions = [(t, p.quality.control) for t in range(5, 13)
                     if (p := family(self.r, t, (), swapped, STRESS)).quality]
        self.assertEqual(decisions, [(7, "cloud_shadows"), (12, "cloud_shadows")])

    def test_missing_drain_cannot_reopen_capacity(self):
        draining = replace(PENDING, stage="draining")
        family(self.r, 0, (draining,))
        for i, jobs in enumerate(((), (PENDING,), (replace(draining, cost=TILE._replace(slots=0)),)), 1):
            p = family(self.r, i/10, jobs)
            self.assertEqual((p.reason, p.preserve), ("ownership-unconfirmed", (2,)))
            self.assertFalse(p.prepare or p.cancel or p.quality)
        for i, tokens in enumerate(((2, 2), (9,)), 4):
            self.assertEqual(family(self.r, i/10, (), resolved=tokens).reason, "invalid-resolution")
        self.assertEqual(family(self.r, .6, (draining,), resolved=(2,)).reason, "invalid-resolution")
        p = family(self.r, .7, (OTHER,), (MEADOW, SPLIT[1]), resolved=(2,))
        self.assertEqual((p.reason, p.prepare), ("hold", ()))
        family(self.r, 1.5, (OTHER,), (MEADOW, SPLIT[1]))
        self.assertEqual(family(self.r, 2, (OTHER,), (MEADOW, SPLIT[1])).prepare, (3,))

    def test_stale_and_unissued_coverage(self):
        p = family(self.r, 0, (PREDICT,), (MEADOW, replace(BEACH, required=(2,))))
        self.assertEqual(p.reason, "fallback-required")
        family(self.r, 1, (PENDING,))
        stale = Window(7, 1, 16, BASE, CAP, True)
        self.assertEqual(self.r.observe(2, stale, (), BOTH, mode="opt-in", resolved=(2,)).reason, "stale")
        self.assertEqual(family(self.r, 3, ()).reason, "ownership-unconfirmed")

    def test_lock_overlap_and_opt_in(self):
        for peer in (replace(BEACH, quality=False), replace(BEACH, controls={}),
                     replace(BEACH, controls=CONTROLS | {"cloud_shadows": Tier(1, 2, 3)}),
                     replace(BEACH, controls=CONTROLS | {"cloud_shadows": Tier(2, 2, 3, False)}),
                     replace(BEACH, controls=CONTROLS | {"cloud_shadows": Tier(1, 3, 3, False)})):
            r = SharedReplay([1, 2], 7, 60)
            for t in range(5):
                self.assertIsNone(family(r, t, (), (MEADOW, peer), STRESS).quality)
            self.assertEqual(family(r, 5, (PREDICT,), (SPLIT[0], peer)).prepare, (2,))

    def test_invalid_family_and_stale_claims(self):
        for i, v in enumerate((MEADOW, replace(BEACH, epoch=9), replace(BEACH, trusted=False),
                              replace(BEACH, required=(99,)), replace(BEACH, contexts=frozenset()))):
            p = family(self.r, i, (PENDING,), (MEADOW, v), BASE._replace(slots=8))
            self.assertFalse(p.cancel or p.prepare or p.quality)
            self.assertIn(2, p.preserve)
        with self.assertRaises(ValueError):
            family(self.r, 6, (PREDICT, replace(PREDICT, cost=BASE)))
        for i, mode in enumerate(("fixed", "disabled", "clean"), 7):
            self.assertEqual(family(self.r, i, (PREDICT,), SPLIT, mode=mode).reason, mode)
        p = self.r.observe(10, Window(7, 10, 16, BASE, CAP, True), (PENDING,), SPLIT, mode="opt-in")
        self.assertEqual(p.reason, "unaligned")
