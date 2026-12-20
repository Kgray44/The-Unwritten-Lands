import math
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools" / "Radiance"))
import Motion


def encode(px, size):
    ndc = px * 2 / size
    return round(32767 + math.copysign(math.sqrt(abs(ndc)*2), ndc) * .2495 * 65535)


def sample(frame, key=2, tag="Lead_14", gen=7, depth=590, cut=0, pair=1, clear=False,
           measured=(3., -2.), width=1280, dynamic=1):
    a, b = (0, 0) if clear else (encode(measured[0], width), encode(measured[1], -720))
    patch = ["32767,32767,590"]*9
    patch[4] = f"{a},{b},{depth}"
    return [
        f"LogTemp: Display: RAD_VIEW f={frame} key={key} time={frame*.015} primary=0,0,{width},720 "
        f"secondary=1280,720 output=0,0,1280,720 target=1280,720 dynamic={dynamic} crop=1 overscan=1 "
        f"aa=4 historyPct=200 blur=.12 blurShow=1 blurQuality=4 focus=0 dofShow=1 dofQuality=2 "
        f"hdr=0 hdrTarget=0 mode=2 dpi=1 cut={cut}",
        f"RAD_BUFFER f={frame} size=1280,720",
        f"RAD_POINT f={frame} key={key} tag={tag} gen={gen} vertex=48 pair={pair} xy=30,60 "
        "raster=30.2,59.9 z=590 diameter=1.3 full=3,-2 rigid=1,0",
        f"RAD_GPU f={frame} key={key} tag={tag} patch={'|'.join(patch)}"]


def rows(lines):
    return list(Motion.observations(*Motion.parse(lines)[:3]))


def payload(frame, **values):
    data = sample(frame)
    fields = dict(uvRequest=1, uvBound=1, uvReset=0, uvViewGap=0, uvSourceGap=0,
                  uvScreenAdvance=1, uvFinite=1, uvMaxCm=2., uvRefCm=2., uvErrCm=0., uvWorst=7)
    fields.update(values)
    data[2] += " " + " ".join(f"{k}={v}" for k, v in fields.items())
    return data


class MotionTest(unittest.TestCase):
    def test_visibility_clock_never_restores_a_pair(self):
        def reset(clock):
            data = payload(2,uvReset=1,uvSourceGap=1,uvScreenAdvance=-1,
                           uvMaxCm=0,uvRefCm=-1,uvErrCm=-1,uvWorst=-1,uvResetClock=clock)
            data[2] = data[2].replace("pair=1","pair=0").replace("gen=7","gen=8")
            return payload(1)+data
        for raw,state in (("10.125,10.125","unchanged"),("10,10.1","advanced"),
                          ("-1,10","unavailable"),("10,9.9","backwards")):
            entry=rows(reset(raw))[1]
            self.assertEqual(entry["status"],"reset_or_gap")
            self.assertEqual(entry["submission"]["state"],"interrupted")
            self.assertEqual(entry["submission"]["reset_clock"],state)
            self.assertEqual(entry["submission"]["screen_advance"],-1)
        for data in (reset("nan,1"),reset("2"),payload(2,uvResetClock="1,2")):
            with self.assertRaises(ValueError):
                rows(data)

    def test_screen_stamp_break_is_not_a_physical_edit(self):
        event = "MOTION_LEAD f=2 id=14 from=11.1 to=12.0 reset=0 awake=1 trackReset=1 screenGap=1"
        gap = payload(2,uvReset=1,uvSourceGap=1,uvScreenAdvance=-1,
                      uvMaxCm=0,uvRefCm=-1,uvErrCm=-1,uvWorst=-1)
        gap[2] = gap[2].replace("pair=1","pair=0").replace("gen=7","gen=8")
        data = payload(1) + gap + [event]
        r = rows(data)[1]
        self.assertEqual(r["submission"]["state"],"interrupted")
        self.assertEqual(r["status"],"reset_or_gap")
        self.assertEqual(r["lead_event"]["reset"],0)
        summary = Motion.summarize(Motion.parse(data))["tracks"]["2/Lead_14"]
        self.assertEqual(summary["lead_events"],dict(observed=1,physical=0,track=1,screen_gap=1,track_only=1))
        for fault in ("uvReset=1","uvSourceGap=1","pair=0"):
            broken = gap.copy()
            broken[2] = broken[2].replace(fault,fault[:-1]+("0" if fault[-1]=="1" else "1"))
            with self.assertRaises(ValueError):
                rows(broken+[event])

    def test_lead_reset_schema_and_sparse_rows(self):
        old = "MOTION_LEAD f=2 id=14 from=11.1 to=12.0 reset=0 awake=0"
        new = old+" trackReset=0 screenGap=0"
        data = payload(1)+payload(2)
        self.assertNotIn("lead_event",rows(data+[old])[1])
        self.assertNotIn("lead_event",rows(data+[new])[0])
        self.assertNotIn("lead_event",rows(data+[new.replace("id=14","id=15")])[1])
        self.assertEqual(rows(data+[new])[1]["lead_event"]["trackReset"],0)
        for problem in ([old,new],[new,new],[new+" screenGap=0"],[old+" trackReset=1"],
                        [old+" screenGap=0"],[new.replace("screenGap=0","screenGap=1")],
                        [new.replace("reset=0","reset=1")],[new.replace("awake=0","awake=2")]):
            with self.assertRaises(ValueError):
                rows(data+problem)

    def test_hem_triangle_offsets(self):
        def triangle(frame, **override):
            fields = dict(uvTriangle="419,439,440", uvWorst=2)
            fields.update(override)
            return [line.replace("Lead_14","HemRight_7").replace("vertex=48","vertex=440")
                    for line in payload(frame,**fields)]
        data = triangle(1) + triangle(2) + triangle(3,uvBound=0)
        self.assertEqual(rows(data)[1]["submission"]["state"], "matched")
        self.assertEqual(rows(data)[2]["submission"]["state"], "material_fallback")
        self.assertEqual(rows(triangle(1)+triangle(2,uvTriangle="418,439,440"))[1]["status"],
                         "reset_or_gap")
        for bad in ("419,439", "419,439,441", "419,419,440", "419,2139,440"):
            with self.assertRaises(ValueError):
                rows(triangle(1,uvTriangle=bad))
        with self.assertRaises(ValueError):
            rows(triangle(1,uvWorst=3))
        with self.assertRaises(ValueError):
            rows(payload(1,uvTriangle="419,439,440"))

    def test_track_pair_and_submitted_shape_are_independent(self):
        data = sample(1) + payload(2) + payload(3, uvBound=0)
        data += payload(4, uvMaxCm=0., uvErrCm=2., uvScreenAdvance=0) + payload(5, uvErrCm=4.)
        matched = payload(6, uvScreenAdvance=-1)
        matched[3] = sample(6, clear=True)[3]
        report = Motion.summarize(Motion.parse(data + matched))["tracks"]["2/Lead_14"]
        self.assertEqual(report["samples"], dict(reset_or_gap=1, vector=4, clear=1))
        check = report["submission"]
        self.assertEqual(check["moving_states"], dict(unobserved=1, matched=2, material_fallback=1,
                                                     zero_for_motion=1, mismatch=1))
        self.assertEqual(check["matched_moving_samples"], dict(vector=1, clear=1))
        self.assertEqual(check["matched_moving_screen_advance"], {1: 1, -1: 1})
        self.assertEqual(check["matched_full_error_px"]["n"], 1)
        self.assertGreater(check["matched_rigid_error_px"]["p50"], 2.)

    def test_clear_stale_cut_and_unpaired_payloads(self):
        for values, expected in [
            (dict(uvRequest=0, uvBound=0), "control"),
            (dict(uvRequest=0), "unexpected_binding"),
            (dict(uvFinite=0), "invalid_uv"),
            (dict(uvRefCm=0., uvErrCm=2.), "stale_delta"),
            (dict(uvRefCm=0., uvMaxCm=0.), "stationary"),
            (dict(uvReset=1), "unpaired_nonzero"),
            (dict(uvViewGap=1, uvMaxCm=0.), "interrupted"),
        ]:
            with self.subTest(values=values):
                self.assertEqual(rows(payload(2, **values))[0]["submission"]["state"], expected)
        unpaired = payload(1, uvSourceGap=1, uvRefCm=-1., uvErrCm=-1., uvWorst=-1)
        unpaired[0] = unpaired[0].replace("cut=0", "cut=1")
        unpaired[2] = unpaired[2].replace("pair=1", "pair=0")
        shape = rows(unpaired)[0]["submission"]
        self.assertEqual(shape["breaks"], ["source_gap", "camera_cut", "unpaired"])
        self.assertEqual(shape["state"], "unpaired_nonzero")

    def test_partial_or_invalid_payload_is_not_a_match(self):
        for fields in (dict(uvWorst=8), dict(uvErrCm=-1), dict(uvMaxCm="inf"), dict(uvScreenAdvance=2)):
            with self.assertRaises(ValueError):
                rows(payload(1, **fields))
        partial = sample(1)
        partial[2] += " uvRequest=1"
        with self.assertRaises(ValueError):
            rows(partial)
        self.assertNotIn("submission", rows(sample(1, tag="Hem_1"))[0])

    def test_startup_families_are_not_gameplay(self):
        data = sample(0) + sample(0) + sample(1) + sample(2)
        self.assertEqual([r["status"] for r in rows(data)], ["reset_or_gap", "vector"])
        with self.assertRaises(ValueError):
            rows(data + sample(2))

    def test_signed_velocity(self):
        for x, y in [(0., 0.), (2., -.3), (-11.2, 4.3), (515., -120.)]:
            for w, h in [(1280, 720), (2560, 1600), (3840, 2160)]:
                d = Motion.decode(encode(x, w), encode(y, -h), w, h)
                self.assertLess(math.dist(d, (x, y)), .06)
        self.assertEqual(Motion.decode(32767, 32767, 1280, 720), (0, 0))
        self.assertIsNone(Motion.decode(0, 0, 1280, 720))
        with self.assertRaises(ValueError):
            Motion.decode(-1, 1, 1, 1)

    def test_async_pair_and_rigid_hypothesis(self):
        data = sample(1) + sample(2) + sample(3, measured=(1, 0))
        a, b, c = rows(data[::-1])
        self.assertEqual(a["status"], "reset_or_gap")
        self.assertLess(b["full_error"], .01)
        self.assertGreater(b["rigid_error"], 2.)
        self.assertLess(c["rigid_error"], .01)
        self.assertGreater(c["full_error"], 2.)

    def test_unknown_is_never_zero(self):
        data = sample(1) + sample(2, clear=True) + sample(3)[:-1] + sample(4)
        self.assertEqual([r["status"] for r in rows(data)], ["reset_or_gap", "clear", "missing", "reset_or_gap"])

    def test_boundary(self):
        for delta in [dict(pair=0), dict(cut=1), dict(width=800), dict(key=8),
                      dict(gen=9), dict(tag="Hem_3")]:
            self.assertEqual(rows(sample(1) + sample(2, **delta))[1]["status"], "reset_or_gap")
        self.assertEqual(rows(sample(1) + sample(3))[1]["status"], "reset_or_gap")

    def test_depth_gate_ignores_neighbours(self):
        data = sample(1) + sample(2, depth=593) + sample(3)
        self.assertEqual([r["status"] for r in rows(data)], ["reset_or_gap", "depth", "reset_or_gap"])

    def test_two_views(self):
        data = sample(1) + sample(2)
        data.extend(line for f in (1, 2) for line in sample(f, key=3) if "BUFFER" not in line)
        r = Motion.summarize(Motion.parse(data))
        self.assertEqual(len(r["tracks"]), 2)
        self.assertAlmostEqual(r["submission_ms"]["p50"], 15)

    def test_dimensions_and_history_are_distinct(self):
        data = sample(1) + sample(2, width=640) + sample(3, dynamic=3)
        data += [s for s in sample(4) if "BUFFER" not in s]
        cfg = Motion.summarize(Motion.parse(data))["views"]
        self.assertEqual([s["equal_pixels"] for s in cfg], [True, False, False, False])
        self.assertEqual(cfg[1]["input_pct"], [50., 100.])
        self.assertIsNone(cfg[3]["buffer"])

    def test_bad_data(self):
        for data in ([], sample(1)*2, sample(1)[:-1] + ["RAD_GPU f=1 key=2 tag=Lead_14 patch=0,0,590"]):
            with self.assertRaises(ValueError):
                rows(data)
        with self.assertRaises(ValueError):
            rows(sample(1, depth="nan"))


if __name__ == "__main__":
    unittest.main()
