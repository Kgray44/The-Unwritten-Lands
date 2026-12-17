"""Synthetic B14 logs and O10 coverage contracts. No engine or file writes."""
import unittest
from unittest.mock import patch

from Tools.Performance.Experience import WayfinderProfile as audit


def fixture():
    lines = [
        "LogInit: Command Line: -game -RenderOffscreen -unattended -WaymarkTest "
        "-WayfinderReview -WayfinderProfile -UserDir=private",
        "LogCore: Display: Requested channels: 'frame,log,screenshot,region'",
        "LogLoad: Game class is 'HorizonMode'",
    ]
    for i in range(6):
        lines.extend([
            f"WAYFINDER transition={i} ms={i}.000",
            f"WAYFINDER profile={i} menu={1-i%2} paused=0 n=180 fps=60.00 "
            f"p50={10 + i}.000 p95=20.000 p99=30.000 slow=0 physicalMiB=1234.5",
        ])
    return "\n".join([*lines, "LogExit: Exiting.", "Log file closed, test"])


def meter():
    lines = fixture().replace("-WayfinderProfile", "-WayfinderProfile -WayfinderMeterCost").splitlines()
    rows = lines[:3]
    for i, c in enumerate((0, 1, 2, 1, 2, 0, 2, 0, 1)):
        rows += [f"WAYFINDER condition={c}", f"WAYFINDER transition={i} ms=0.010",
                 f"WAYFINDER profile={i} menu=0 paused=0 n=180 fps=60.00 "
                 f"p50={10+c+i//3}.000 p95=20.000 p99=30.000 slow=0 physicalMiB=1234.5"]
    return "\n".join(rows + lines[-2:])


def submitted():
    log = meter().replace("-WayfinderMeterCost", "-WayfinderMeterCost -WayfinderMeterAudit")
    for i, condition in enumerate((0, 1, 2, 1, 2, 0, 2, 0, 1)):
        key = f"WAYFINDER profile={i}"
        log = log.replace(key, f"GENESIS_METER window={i} condition={condition} first={100+225*i} "
                          f"last={280+225*i} checked=181 submitted={181 if condition == 2 else 0} "
                          f"faults=0 wall_us=3000000\n"+key)
    return log


class ExperienceTests(unittest.TestCase):
    def test_meter_requires_drawing_on_both_ends_of_each_wall_interval(self):
        r = audit.profile(submitted().splitlines(), require_audit=True)
        self.assertEqual((r["chart_submission"], r["presentation"], r["timing"]), ("PASS", "NOT RUN", "wall"))
        self.assertEqual(sum(w["audit"]["submitted"] for w in r["windows"]), 543)
        self.assertEqual(audit.profile(meter().splitlines())["chart_submission"], "NOT RUN")
        for old in (meter(), fixture()):
            with self.assertRaises(ValueError):
                audit.profile(old.splitlines(), require_audit=True)

    def test_reject_partial_or_mismatched_submission(self):
        log = submitted()
        event = next(s for s in log.splitlines() if "window=2" in s)
        for before, after in [
            (event, ""), (event, event+"\n"+event), ("submitted=181", "submitted=180"),
            ("submitted=0", "submitted=1"), ("checked=181", "checked=180"), ("faults=0", "faults=1"),
            ("window=2", "window=3"), ("window=2 condition=2", "window=2 condition=1"),
            ("first=550 last=730", "first=551 last=731"), ("last=730", "last=729"),
            ("wall_us=3000000", "wall_us=2900000"), ("-WayfinderMeterCost", ""),
            ("-WayfinderMeterAudit", ""), ("-WayfinderMeterAudit", "-WayfinderMeterAudit=1"),
            ("-game", "-game -WayfinderMeterAudit"), ("-game", "-game -FPS=60"),
            ("-game", "-game -deterministic"), ("-game", "-game -benchmark"),
        ]:
            with self.subTest(before=before, after=after), self.assertRaises(ValueError):
                audit.profile(log.replace(before, after, 1).splitlines())
        with self.assertRaises(ValueError):
            audit.profile(fixture().replace("-game", "-game -WayfinderMeterAudit").splitlines())

    def test_meter_compares_within_each_triplet(self):
        r = audit.profile(meter().splitlines())
        self.assertEqual(r["conditions"].count("off"), 3)
        self.assertEqual([w["condition"] for w in r["windows"]], r["conditions"])
        m = r["paired_differences"]
        self.assertEqual(m["hidden_minus_off"]["p50_ms"]["deltas"], [1., 1., 1.])
        self.assertEqual(m["chart_minus_off"]["p50_ms"]["deltas"], [2., 2., 2.])
        self.assertEqual(m["chart_minus_hidden"]["p50_ms"]["median"], 1.)
        self.assertAlmostEqual(r["windows"][2]["mean_ms_approx"], 1000./60.)
        self.assertNotIn("private", str(r))
        self.assertNotIn("menu_minus_field_p50_ms", r)

    def test_keep_warnings_without_private_text(self):
        f = "LogEditorDataStorageUI: Warning: private\n" + meter()
        f = f.replace("WAYFINDER transition=4", "SecretName: Warning: private\nWAYFINDER transition=4")
        r = audit.profile(f.splitlines())
        self.assertEqual(r["warnings"], {"LogEditorDataStorageUI": 1, "other": 1})
        self.assertEqual(r["warnings_during_windows"], 1)
        self.assertNotIn("SecretName", str(r))
        self.assertNotIn("private", str(r))
        with self.assertRaises(ValueError):
            audit.profile(f.replace(": Warning:", ": Error:").splitlines())

    def test_mixed_mode_or_partial_meter_never_qualifies(self):
        for before, after in [
            ("-WayfinderMeterCost", ""), ("-game", "-game -ObservatoryReview"),
            ("condition=2", "condition=1"), ("condition=2", "condition=2\nWAYFINDER condition=2"),
            ("menu=0", "menu=1"), ("profile=8", "profile=6"), ("Log file closed, test", ""),
            ("-game", "-game -WayfinderMeter"), ("profile=8", "unavailable=8"),
        ]:
            with self.subTest(before=before, after=after), self.assertRaises(ValueError):
                audit.profile(meter().replace(before, after).splitlines())

    def test_separate_mode_no_first_open_or_path(self):
        for mode in ("HorizonMode", "WayfinderMode"):
            r = audit.profile(fixture().replace("HorizonMode", mode).splitlines())
            self.assertEqual(r["mode"], mode)
            self.assertEqual(r["reopen_ms"], [2, 4])
            self.assertEqual(r["close_ms"], [1, 3, 5])
            self.assertEqual(r["menu_minus_field_p50_ms"], [-1, -1, -1])
            self.assertNotIn("private", str(r))

    def test_reject_incomplete_or_contaminated(self):
        for before, after in [
            ("LogExit: Exiting.", ""), ("-game", "-game -FaceShots"),
            ("-WayfinderProfile", ""), ("transition=0", "transition=1"),
            ("profile=3", "profile=1"), ("menu=1", "menu=0"), ("n=180", "n=18"),
            ("paused=0", "paused=1"), ("fps=60.00", "fps=NaN"),
            ("p99=30.000", "p99=1.000"), ("slow=0", "slow=181"),
        ]:
            with self.subTest(after=after), self.assertRaises(ValueError):
                audit.profile(fixture().replace(before, after).splitlines())
        for extra in ("GENESIS_REVIEW YIELD", "Ensure condition failed", "Tracing Screenshot",
                      "WAYFINDER FAIL", "Fatal error", "LogExit: Exiting."):
            with self.subTest(extra=extra), self.assertRaises(ValueError):
                audit.profile([*fixture().splitlines(), extra])

    def test_pair_requires_separate_route_and_preserves_missing(self):
        counters = {k: {"present": False, "stats": None} for k in audit.PAIR}
        source = dict(raw_frames=23, trim=5, flags=[], counters=counters)
        with patch.object(audit.Capture, "audit", return_value=source):
            with self.assertRaises(ValueError):
                audit.pair_scopes("fixture")
            source["flags"] = ["PairAudit"]
            result = audit.pair_scopes("fixture")
            self.assertEqual(result["retained"], 13)
            self.assertIsNone(result["scopes"]["GPU/SlateUI"]["stats"])


if __name__ == "__main__":
    unittest.main()
