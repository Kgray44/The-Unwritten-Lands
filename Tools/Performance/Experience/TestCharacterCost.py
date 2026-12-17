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
    def test_tunic_and_display_are_disjoint_children(self):
        h, rows, marks = data()
        h.append(c.PREFIX+"Tunic")
        for row in rows:
            row.append(".6")
        w = c.measure(h, rows, marks, classic=False)["retained"]["named_gt"]
        self.assertAlmostEqual(w["selected_ms"]["mean"], 3.2)
        self.assertAlmostEqual(w["scope_ms_per_recorded_s"]["ClothOutsideDisplayAndTunic"], 55.)
        rows[10][-1] = "1.8"
        with self.assertRaises(ValueError):
            c.measure(h, rows, marks, classic=False)

    def test_elapsed_scope_rate_includes_zero_rows_and_excludes_trim(self):
        h, rows, marks = data()
        rows[4][h.index(c.PREFIX+"Cloth")] = "500"
        rows[5][h.index(c.PREFIX+"Cloth")] = "0"
        rows[5][h.index(c.PREFIX+"Display")] = "0"
        rows[5][0] = "40"
        report = c.measure(h, rows, marks, classic=False)
        rates = report["retained"]["named_gt"]["scope_ms_per_recorded_s"]
        self.assertAlmostEqual(rates["Cloth"], 58/.62)
        self.assertAlmostEqual(rates["Display"], 29*.3/.62)
        self.assertAlmostEqual(rates["ClothOutsideDisplay"], 29*1.7/.62)
        sprint = report["phases"]["sprint"]["named_gt"]["scope_ms_per_recorded_s"]
        self.assertAlmostEqual(sprint["Cloth"], 8/.12)

    def test_hidden_solver_is_a_parent_and_bindings_are_complete(self):
        h, rows, marks = data()
        marker = "EMBODY_HAIR bound mesh=SM_WrenFace finish=M_ChestnutFace guides=336"
        text = installations().replace("GENESIS_OUTFIT", marker+"\nGENESIS_OUTFIT")
        h += ["WandererAdvances", c.PREFIX+"Guides", c.PREFIX+"HiddenHair"]
        for r in rows:
            r.extend(["3", ".5", ".31"])
        report = c.measure(h, rows, marks, classic=False, text=text)
        self.assertEqual(report["binding"], dict(installations=4, guides_per_binding=336))
        self.assertAlmostEqual(report["retained"]["named_gt"]["selected_ms"]["mean"], 3.51)
        for bad in (text.replace(marker, "", 1), text.replace("336", "1"), text+"\n"+marker,
                    text.replace(marker, "EMBODY_HAIR unavailable", 1), installations()):
            with self.assertRaises(ValueError):
                c.measure(h, rows, marks, classic=False, text=bad)
        for bad in (h[:-3]+h[-1:], h+h[-1:]):
            with self.assertRaises(ValueError):
                c.measure(bad, rows, marks, classic=False)
        rows[2][-2] = ".511"
        with self.assertRaises(ValueError):
            c.measure(h, rows, marks, classic=False)

    def test_guides_are_nested_and_updates_are_counts(self):
        h, rows, marks = data()
        h += ["WandererAdvances", c.PREFIX+"Guides"]
        for row in rows:
            row.extend(["2", ".2"])
        win = c.measure(h, rows, marks, classic=False)["retained"]
        self.assertEqual(win["tick_histogram"]["WandererAdvances"], {2: 30})
        self.assertAlmostEqual(win["named_gt"]["selected_ms"]["median"], 3.2)
        for count, ms in (("2", ".31"), ("4.5", ".1"), ("5", ".2")):
            rows[7][-2:] = [count, ms]
            with self.assertRaises(ValueError):
                c.measure(h, rows, marks, classic=False)
        rows[7][-2:] = ["2", ".2"]
        for partial in (h[:-1], h[:-2]+h[-1:]):
            with self.assertRaises(ValueError):
                c.measure(partial, rows, marks, classic=False)

    def test_raw_and_last_512_keep_trailing_rows(self):
        h, rows, marks = data()
        rows = rows*15
        # Make independent copies for the two boundary spikes.
        rows = [row[:] for row in rows]
        rows[0][0] = "240"
        rows[-1][0] = "60"
        out = c.measure(h, rows, marks, classic=False)
        self.assertEqual(out["raw_csv"]["slowest"][0]["raw"], 0)
        self.assertEqual(out["retained"]["frame_ms"]["maximum"], 20)
        tail = out["last_512_csv"]
        self.assertEqual([x["raw"] for x in tail["slowest"]], [599, 88, 89, 90, 91, 92])
        self.assertEqual(tail["pace"]["low_1pct_hz"], 6000/160)
        self.assertAlmostEqual(tail["slowest"][0]["named_gt_ms"], 3.2)

    def test_bank_separation_and_eye_distance(self):
        camera = "GENESIS_PAIR server_cm=1420.1 discrepancy_cm=0.0 host_gap_cm=325.1 peer_gap_cm=78.5"
        marker = "GENESIS_PAIR settled callbacks=2\n"
        initial = ("GENESIS_BANK_PAIR PASS wet=123\nGENESIS_PAIR joined host=2\n"
                   "Capture started. CSV ID: 1\n"+camera+"\nCapture Ended. Writing CSV\n")
        settled = initial.replace("Capture started", marker+"Capture started")
        self.assertEqual(Pair.walker_route(initial, False)["peer_gap_cm"], 78.5)
        self.assertEqual(Pair.walker_route(settled, True)["settled_callbacks"], 2)
        with self.assertRaises(ValueError):
            Pair.walker_route(settled, False)
        for bad in (initial, marker+initial, initial+marker, settled+marker, settled.replace("=2\nCapture", "=1\nCapture"),
                    settled+camera, settled.replace("78.5", "120.0"), settled.replace("325.1", "20.5")):
            with self.assertRaises(ValueError):
                Pair.walker_route(bad, True)

    def test_no_unlabelled_settling(self):
        flags = Opening.WREN_FLAGS.replace("PORT", "25")
        control = flags.replace("-PairAudit", "-SettlePair -PairAudit")
        Opening.wren_control(control, settled=True)
        Opening.wren_control(flags+" -SettlePair", settled=True)
        ReachEvidence.control(control, "audit", drift_probe=True, settled=True)
        for bad in (flags, control+" -SettlePair", control+" -StepBurst", flags+" -SettlePair=1"):
            with self.assertRaises(ValueError):
                Opening.wren_control(bad, settled=True)
        with self.assertRaises(ValueError):
            Capture.exclude_staging(control, creek_lens=True)
        with self.assertRaises(ValueError):
            Opening.wren_control(control)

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
