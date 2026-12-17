"""Synthetic, in-memory O11.11 checks. No engine, player, logs or files required."""
import json
import unittest

from Tools.Performance.Qualification import Compare, Routes
from . import Qualification as Q


def scenario(key):
    case = next(v for v in Q.cases() if v["id"] == key)
    forecast = dict(horizon_ms=250, needed=8, ready_by_deadline=7, speculative=5, useful=2)
    return dict(key=key, checks=dict.fromkeys(case["check"], True),
                observed=dict.fromkeys(case["counters"], 0) | case["minimum"],
                stationary=case["stationary"],
                forecasts={level: forecast.copy() for level in case["prediction_levels"]})


def series(key="P02"):
    # Deliberately allow same-commit opt-in arms with different captures.
    base = Q.timing_template(key)
    base.update(dict.fromkeys(Compare.CONTROLS + Compare.PER_RUN, "fixture"))
    base.update(route=key, version=Routes.VERSION, mode="editor_game", observer="hidden",
                display_mode="offscreen", trace="UE CsvProfile", seed=1166, recipe=4,
                radius_m=512, relief_m=84, target_hz=60, trim=5, boundaries=[], warmup_s=60,
                trace_overhead_ms=0.1, asset_digest="a"*64, path_digest="b"*64, scene_digest="c"*64,
                sha="d"*40, viewport=[1280, 800], internal=[1280, 800], output=[1280, 800],
                quality={"shadow": 3}, dynamic_resolution=False, vsync=False, frame_generation=False,
                cap_hz=0, adaptation=False, admission="PASS", outcome="PASS", fidelity="PASS",
                contaminated=False, screenshot=False)
    return [base | dict(arm=("native", "candidate")[i % 2], csv_sha256=str(i)*64,
                        captured_utc=f"2026-12-17T00:0{i}:00Z", csv=f"{i}.csv")
            for i in range(6)]


class PerceptionQualification(unittest.TestCase):
    def test_non_mutating_matrix(self):
        old = list(Routes.cases())
        extended = list(Q.matrix())
        self.assertEqual(list(Routes.ROUTES), [f"B{i:02}" for i in range(1, 17)])
        self.assertEqual(old, extended[:61])
        self.assertEqual([r["id"] for r in extended[61:]], [f"P{i:02}" for i in range(1, 17)])
        self.assertEqual(len(set(Q.STATIONARY)), 25)
        self.assertTrue(all(c in Routes.CAMERAS and w in Routes.FACES for c, w in Q.STATIONARY))
        json.dumps(extended, allow_nan=False)

    def test_every_recipe_has_positive_and_missing_cases(self):
        for key in Q.ROUTES:
            with self.subTest(key=key):
                self.assertEqual(Q.assess(**scenario(key))["scenario"], "PASS")
                self.assertEqual(Q.assess(key, {}, {})["scenario"], "NOT RUN")

    def test_partial_stationary_matrix(self):
        s = scenario("P01")
        s["stationary"] = Q.STATIONARY[1:] + (Q.STATIONARY[1],)
        self.assertIn("stationary_matrix", Q.assess(**s)["missing"])

    def test_matrix_requirements_are_enforced_individually(self):
        for case in Q.cases():
            for field in case["required"]:
                s = scenario(case["id"])
                s["observed"].pop(field)
                result = Q.assess(**s)
                self.assertEqual(result["scenario"], "NOT RUN", (case["id"], field))
                self.assertIn(field, result["unavailable"])

    def test_safety_violation_dominates_missing_evidence(self):
        for name in Q.PHYSICAL + Q.VISUAL:
            r = Q.assess("P03", {}, {name: 1})
            self.assertEqual((r["scenario"], r["failed"]), ("FAIL", [name]))
        self.assertEqual(Q.assess("P11", {"independent_clients": False}, {})["scenario"], "FAIL")

    def test_submitted_does_not_predict_visibility(self):
        r = Q.assess("P08", {}, dict(candidates=10, culled=2, submitted=6, actual_visible=None))
        self.assertIn("actual_visible", r["unavailable"])
        self.assertNotIn("actual_visible", r["measured"])
        self.assertEqual(Q.assess("P08", {}, dict(actual_visible=0))["measured"]["actual_visible"], 0)

    def test_invalid_values_or_unrecognized_receipts(self):
        for bad in (-1, False, 0.5, float("nan"), float("inf"), "0"):
            with self.assertRaises(ValueError):
                Q.assess("P03", {}, dict(unsafe_collision=bad))
        for checks, data in (({"same_contacts": "PASS"}, {}), ({}, {"private": 0})):
            with self.assertRaises(ValueError):
                Q.assess("P03", checks, data)

    def test_prediction_eligible_denominators(self):
        r = Q.prediction(200, 4, 3, 8, 1)
        self.assertEqual((r["recall"], r["precision"]), (0.75, 0.125))
        self.assertEqual(Q.prediction(200, 8, 0, 1, 0)["recall"], 0)
        self.assertIsNone(Q.prediction(200, 0, 0, 1, 0)["recall"])
        self.assertIsNone(Q.prediction(200, 4, 3, None, None)["precision"])
        for bad in ((0, 1, 0, 0, 0), (200, 1, 2, 0, 0), (200, 1, 0, 0, 1), (200, 1, True, 1, 1)):
            with self.assertRaises(ValueError):
                Q.prediction(*bad)

    def test_detail_needs_separate_evidence(self):
        s = scenario("P04")
        s["forecasts"]["detail"].update(needed=0, ready_by_deadline=0)
        r = Q.assess(**s)
        self.assertEqual((r["scenario"], r["missing"]), ("NOT RUN", ["detail"]))
        self.assertEqual(r["prediction"]["coarse"]["recall"], 7/8)

    def test_insufficient_exercise(self):
        for key, counter, value in (("P02", "turns_360", 1), ("P03", "backward", 0),
                                    ("P06", "offscreen_trees", 0), ("P09", "legacy_visits", 0),
                                    ("P10", "distinct_views", 1), ("P11", "traffic_bytes", None),
                                    ("P15", "travel_turn_s", 1799.999), ("P15", "extent_small", 2),
                                    ("P16", "hidden_ms", None)):
            s = scenario(key)
            s["observed"][counter] = value
            self.assertEqual(Q.assess(**s)["scenario"], "NOT RUN", counter)

    def test_authority_requires_zero_views(self):
        self.assertNotIn("rendered_frames", Q.counters("P12"))
        s = scenario("P12")
        s["observed"]["render_views"] = 1
        self.assertEqual(Q.assess(**s)["scenario"], "FAIL")
        with self.assertRaises(ValueError):
            Q.timing_template("P12")

    def test_first_frame_retained_without_render_inference(self):
        r = Q.pacing([90] + [10]*10, 60)
        self.assertEqual((r["first_ms"], r["full"]["maximum"], r["trimmed"]["maximum"]), (90, 90, 10))
        self.assertIn("engine_hz", r["full"])
        self.assertNotIn("rendered_hz", r["full"])
        self.assertEqual(Q.pacing([16], 60, 0)["trimmed"]["n"], 1)
        for invalid in ([10]*10, [0] + [10]*10, [True]*11):
            with self.assertRaises(ValueError):
                Q.pacing(invalid, 60)

    def test_matched_alternating_controls(self):
        Q.timing_controls(series())
        with self.assertRaises(ValueError):
            Q.timing_controls(series()[:4])
        for field, value in (("arm", "native"), ("observer", "visible"), ("display_mode", "onscreen"),
                             ("recipe", 2), ("path_digest", "e"*64), ("weather", "different"),
                             ("internal", None), ("output", [1, 1]), ("adaptation", True),
                             ("screenshot", True), ("fidelity", "NOT RUN"), ("contaminated", True),
                             ("csv_sha256", "0"*64), ("sha", "c"*40), ("cap_hz", 30),
                             ("captured_utc", "2026-12-17T00:00:00Z")):
            runs = series()
            runs[3][field] = value
            with self.subTest(field=field), self.assertRaises(ValueError):
                Q.timing_controls(runs)

    def test_matching_but_unsuitable_controls(self):
        for changes in (dict(mode="paired_pie", endpoint="host"), dict(internal=[0, 0]),
                        dict(vsync=True), dict(frame_generation=True), dict(dynamic_resolution=True)):
            runs = [r | dict(endpoint="host") | changes for r in series("P11")]
            with self.assertRaises(ValueError):
                Q.timing_controls(runs)


if __name__ == "__main__":
    unittest.main()
