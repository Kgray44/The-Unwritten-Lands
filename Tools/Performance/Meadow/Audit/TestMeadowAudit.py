"""Small marker fixtures for both diagnostic modes and pre-instrumentation logs."""
from pathlib import Path
import re
import unittest

from Tools.Performance.Meadow.MeadowPatch import generate

from Tools.Performance.Meadow.Audit.MeadowAudit import audit


END = "LogExit: Exiting.\nLog file closed, 12/17/26 01:32:17"
SETTLED = "GENESIS_MEADOW eye=-325/0 tiles=48 batches=45 patches=3709 lod_scale=0.70"
PAIR = "GENESIS_PAIR_MEADOW host=48 peer=55 shared=39"
PASS = "GENESIS_PAIR PASS local listen server and remote client"


def work(tick, trial=1, added=0, retired=0, queue=(0, 0), scan=0, add=0, retire=0, maxima=(0, 0)):
    return (f"GENESIS_MEADOW_WORK tick={tick} budgeted={trial} added={added} retired={retired} "
            f"queued_add={queue[0]} queued_retire={queue[1]} tiles=4 scan_us={scan:.3f} "
            f"retire_us={retire:.3f} add_us={add:.3f} max_add_us={maxima[0]:.3f} "
            f"max_retire_us={maxima[1]:.3f} total_us={scan+add+retire:.3f} ")


class MeadowAuditTests(unittest.TestCase):
    def test_actual_review_patch_format_and_tick_limit(self):
        source = generate(Path(__file__).resolve().parents[4], "Meadow.cpp")
        fmt, = re.findall(r'TEXT\("(GENESIS_MEADOW_WORK tick=[^"]+)"\)', source)
        sample = fmt % (1, 1, 4, 0, 42, 0, 4, 10., 0., 410., 140., 0., 420.)
        result = audit([sample, *END.splitlines()], expected=1)
        self.assertEqual(result["work"]["total_us"]["maximum"], 420.)
        self.assertEqual(result["work"]["add"]["last_queued"], 42)
        self.assertIn("GENESIS_MEADOW_WORK_LIMIT", source)
        with self.assertRaises(ValueError):
            audit([work(1201), *END.splitlines()], expected=1)

    def test_historical_snapshots_have_no_actor_or_timing(self):
        result = audit(["LogTextureGraph: Warning: serialize Var v-1: NOT FOUND for None",
                        SETTLED, PAIR, PASS, *END.splitlines()])
        self.assertEqual(result["pair_batches"], dict(host=48, peer=55, shared=39))
        self.assertEqual(result["unassigned_settled"], [
            dict(tiles=48, batches=45, patches=3709, lod_scale=.7)])
        self.assertEqual(result["warnings"], {"LogTextureGraph": 1})
        self.assertFalse(result["issues"])
        self.assertIsNone(result["work"])
        self.assertIn("incomplete pair", audit([SETTLED, PAIR, *END.splitlines()])["issues"])
        with self.assertRaises(ValueError):
            audit([PAIR.replace("shared=39", "shared=60"), PASS, *END.splitlines()])

    def test_budget_and_phase_peaks_are_different(self):
        raw = [work(1, added=4, queue=(42, 0), scan=10, add=410, maxima=(140, 0)),
               work(2, added=2, retired=2, scan=10, add=690, retire=800, maxima=(350, 405)),
               work(3, added=1, retired=1, queue=(0, 8), add=1500.001, retire=1, maxima=(1500.001, 1)),
               work(4, added=1, retired=1, queue=(0, 3), add=10, retire=1900, maxima=(10, 1900)),
               work(5, scan=2), *END.splitlines()]
        stats = audit(raw, expected=5)["work"]
        self.assertEqual(stats["total_overruns"], 2)
        self.assertEqual(stats["overruns_with_retirements"], 2)
        self.assertEqual(stats["worst_excess_us"], 410)
        self.assertEqual(stats["settled_updates"], 2)
        self.assertEqual(stats["first_observed_settled_tick"], 2)
        self.assertTrue(stats["settled_at_last_observation"])
        self.assertEqual(stats["retire"]["backlog_updates"], 2)
        self.assertEqual(stats["retire"]["longest_backlog_updates"], 2)
        self.assertEqual(stats["retire"]["peak_queued"], 8)
        self.assertEqual(stats["retire"]["operations"], 4)
        self.assertEqual(stats["retire"]["max_per_active_update_us"]["n"], 3)
        self.assertEqual(stats["retire"]["updates_with_single_overrun"], 1)
        self.assertEqual(stats["add"]["updates_with_single_overrun"], 1)

    def test_busy_update_without_single_expensive_job(self):
        data = [work(1, added=2, retired=0, queue=(8, 0), add=1499, scan=10, maxima=(850, 0)), *END.splitlines()]
        result = audit(data, expected=1)["work"]
        self.assertEqual(result["overruns_without_single_overrun"], 1)
        self.assertEqual(result["overruns_with_retirements"], 0)
        self.assertIsNone(result["first_observed_settled_tick"])
        self.assertFalse(result["settled_at_last_observation"])
        self.assertEqual(result["add"]["last_queued"], 8)
        self.assertEqual(audit(data, expected=2)["missing"], 1)

    def test_600_ticks_validate_before_trim(self):
        for mode in (0, 1):
            samples = [work(i, mode, scan=1501 if i == 1 else 0) for i in range(1, 601)]
            result = audit([*samples, *END.splitlines()], expected=600, trim=5)
            self.assertEqual(result["budgeted"], mode)
            self.assertEqual(result["raw_overruns"], 1)
            self.assertEqual(result["work"]["count"], 590)
            self.assertEqual(result["work"]["total_overruns"], 0)
            self.assertEqual(result["work"]["scan_us"]["n"], 590)
            self.assertIsNone(result["work"]["add"]["max_per_active_update_us"])
            missing = audit([*samples[1:], *END.splitlines()], expected=600, trim=5)
            self.assertEqual(missing["missing"], 1)
            self.assertIsNone(missing["work"])

    def test_contamination_even_outside_measurement(self):
        for marker in ("GENESIS_REVIEW YIELD", "GENESIS_MEADOW_WORK_LIMIT", "Tracing Screenshot",
                       "LogTemp: Warning: unexpected", "Fatal error", "Non-Nanite Marking Job Queue overflow"):
            result = audit([work(1), marker, *END.splitlines()], expected=1)
            self.assertTrue(result["issues"])
            self.assertIsNone(result["work"])
        self.assertIn("incomplete exit", audit([work(1)], expected=1)["issues"])
        self.assertIn("missing work", audit([*END.splitlines()], expected=1)["issues"])

    def test_limits_accounting_and_real_closure(self):
        for bad in (work(2, retired=5), work(2, added=1),
                    work(2, added=5).replace("tiles=4", "tiles=9"),
                    work(2, add=1), work(2, added=1, add=8, maxima=(7, 0)),
                    work(2).replace("tiles=4", "tiles=177")):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                audit([work(1), bad, *END.splitlines()], expected=2)
        with self.assertRaises(ValueError):
            audit([work(1, trial=0, queue=(0, 3)), *END.splitlines()], expected=1)
        with self.assertRaises(ValueError):
            audit([work(1), *END.splitlines(), "more"], expected=1)
        self.assertIn("incomplete exit", audit([work(1), END.splitlines()[0]], expected=1)["issues"])
        self.assertFalse(audit([work(1), *END.splitlines()], expected=1)["issues"])
        self.assertFalse(audit([work(1, trial=0, retired=26), *END.splitlines()], expected=1)["issues"])

    def test_malformed_or_ambiguous_samples(self):
        for sample in (work(2, 0), work(1), PAIR, work(2, trial=2), work(2, scan=-1),
                       work(2, add=float("nan")), work(2, retire=10, maxima=(0, 9)),
                       work(2).replace("total_us=0", "total_us=1")):
            with self.subTest(sample=sample), self.assertRaises(ValueError):
                audit([work(1), sample, *END.splitlines()], expected=2)
        with self.assertRaises(ValueError):
            audit([work(1), *END.splitlines()])
        with self.assertRaises(ValueError):
            audit([work(1), *END.splitlines()], expected=2, trim=1)
        with self.assertRaises(ValueError):
            audit(["GENESIS_ISLAND digest=a", "GENESIS_ISLAND digest=b", work(1), *END.splitlines()], expected=1)


if __name__ == "__main__":
    unittest.main()
