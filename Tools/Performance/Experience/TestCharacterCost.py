"""Scope boundaries, route separation and same-frame accounting."""
import unittest

from . import CharacterCost as c
from ..Atmosphere import Opening
from ..Qualification import Capture, Pair, ReachEvidence
from ..Qualification.TestWren import installations


def data(classic=False):
    h = ["FrameTime", *c.COUNTS, *c.CONTEXT]
    d = ["20", "4", "4", "4" if classic else "13", "4", "1", "1", "1", "120"]
    if not classic:
        h.extend([*c.WREN_TICKS, *(c.PREFIX+k for k in (*c.DIRECT, "Display", "Soles"))])
        d.extend(["4", "4", "2", ".5", ".1", ".4", ".2", ".3", ".1"])
    return h, [d[:] for _ in range(40)], [(i, 0) for i in (0, 10, 19, 30, 39)]


class Character(unittest.TestCase):
    def test_non_overlapping_scopes_and_trimming(self):
        h, rows, marks = data()
        for i in (4, 35):
            rows[i][h.index(c.PREFIX+"Cloth")] = "50"
        rows[19][h.index(c.PREFIX+"Cloth")] = "4"
        rows[19][h.index(c.PREFIX+"Display")] = "3.9"
        rows[21][0] = "40"
        out = c.measure(h, rows, marks, classic=False)
        full = out["retained"]["named_gt"]
        self.assertAlmostEqual(full["selected_ms"]["median"], 3.2)
        self.assertAlmostEqual(full["selected_ms"]["maximum"], 5.2)
        self.assertEqual(full["selected_peak_raw"], 19)
        self.assertAlmostEqual(full["selected_on_worst_frame_ms"], 3.2)
        self.assertAlmostEqual(full["cloth_outside_display_ms"]["maximum"], 1.7)
        self.assertEqual(out["phases"]["wind_change"]["begin_raw"], 19)
        self.assertIsNone(out["character_gpu_ms"])

    def test_conditional_sole_is_absent_or_nested(self):
        h, rows, marks = data()
        for r in rows:
            r.pop()
            r[h.index(c.PREFIX+"Shade")] = "0"
        h.pop()
        m = c.measure(h, rows, marks, classic=False)["retained"]["named_gt"]
        self.assertNotIn("Soles", m["scopes_ms"])
        self.assertIsNone(m["scopes_ms"]["Shade"]["positive"])
        self.assertEqual(m["scopes_ms"]["Shade"]["zero"], 30)
        self.assertAlmostEqual(m["selected_ms"]["median"], 2.8)

    def test_no_zeros_invented_for_classic(self):
        report = c.measure(*data(True), classic=True)
        self.assertIsNone(report["retained"]["named_gt"])
        for classic in (True, False):
            with self.assertRaises(ValueError):
                c.measure(*data(not classic), classic=classic)

    def test_ambiguous_or_inconsistent_columns(self):
        for name, value in (("Soles", ".6"), ("Display", "2.01"), ("Hair", "-1"), ("Pose", "NaN"),
                            ("Exposure", ""), ("Shade", "inf")):
            h, rows, marks = data()
            rows[12][h.index(c.PREFIX+name)] = value
            with self.subTest(name=name), self.assertRaises(ValueError):
                c.measure(h, rows, marks, classic=False)
        for key in (c.PREFIX+"Unexpected", c.PREFIX+"Cloth", c.COUNTS[1]):
            h, rows, marks = data()
            with self.assertRaises(ValueError):
                c.measure(h+[key], [r+["1"] for r in rows], marks, classic=False)
        h, rows, marks = data()
        rows[11][h.index(c.COUNTS[0])] = "3.5"
        with self.assertRaises(ValueError):
            c.measure(h, rows, marks, classic=False)

    def test_classic_keeps_all_presence_and_no_outfit(self):
        wren = installations()
        old = "\n".join(x for x in wren.splitlines() if "OUTFIT" not in x)
        self.assertEqual(Pair.outfit(old, False, True)["local_roles"], [3, 1, 3, 2])
        for bad in (wren, old.replace("role=1", "role=3"), old+"GENESIS_OUTFIT incomplete"):
            with self.assertRaises(ValueError):
                Pair.outfit(bad, False, True)
        with self.assertRaises(ValueError):
            Pair.outfit(old, True, True)
        with self.assertRaises(ValueError):
            Pair.outfit(old, True)

    def test_selectors_cannot_leak(self):
        flags = Opening.WREN_FLAGS.replace("PORT", "123").replace("-PairAudit", "-ClassicWalker -PairAudit")
        Opening.wren_control(flags, True)
        ReachEvidence.control(flags, "audit", drift_probe=True, classic=True)
        with self.assertRaises(ValueError):
            Capture.exclude_staging(flags, creek_lens=True)
        with self.assertRaises(ValueError):
            Opening.wren_control(flags)
        for suffix in (" -ClassicWalker", " -HideStepSpray", " -StepBurst", " -Embodiment"):
            with self.assertRaises(ValueError):
                Opening.wren_control(flags+suffix, True)
