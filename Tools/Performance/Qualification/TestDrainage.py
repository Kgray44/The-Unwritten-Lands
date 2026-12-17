"""Synthetic log contracts. No engine, profile files or screenshots needed."""
from hashlib import sha256
import json
import unittest
from unittest.mock import patch

from . import Drainage as d, Pair


def section(key):
    layout, creek, trace, capacity, digest = d.SHAPES[key]
    patches, nodes, fans, indices, scratch = layout
    length, tris, reverse = creek
    version, raw, reaches, candidates = trace
    return [
        f"GENESIS_BED_LAYOUT planned=1 patches={patches} nodes={nodes} fans={fans} indices={indices} scratch_bytes={scratch}",
        f"GENESIS_CREEK length_m={length} vertices={nodes} tris={tris} reverse={reverse} ms=41.23",
        f"GENESIS_DRAINAGE version={version} raw_m={raw} trace_ms=0.0100 fit_ms=0.4400 reaches={reaches} candidates={candidates}",
        f"GENESIS_REACH prepared=1 verify=0 mismatches=0 vertices={nodes} bytes={capacity} walk_ms=32.0152",
        f"GENESIS_ISLAND digest={digest} vertices=66049 sample_ms=78.50 collision_ms=360.00 total_ms=571.00"]


def fixture(seed=1166, route="ford"):
    def line(body, tick=1):
        return f"[2026.12.17-00.00.00:123][{tick:3}]LogTemp: Display: {body}"

    uid = "AB"*16
    rows = ["Session CrashGUID >   UECC-Windows-"+uid,
            "LogInit: Command Line: "+d.FLAGS.replace("PORT", "1234").replace("ROUTE", d.ROUTES[seed, route])]
    reverse, bed, channel = d.RECIPE[seed]
    rows += [line(s) for s in (*section("preview"), *section(seed),
                               f"GENESIS_RILL recipe ({seed}, 512.0, 84.0, 5)",
                               "GENESIS_RILL reverse="+reverse, "GENESIS_BED digest="+bed,
                               "GENESIS_CHANNEL digest="+channel)]
    views = []
    if route == "slope":
        rows.append(line("GENESIS_PHOTO clean=1"))
    for i in range(6 if route == "slope" else 12):
        if route == "slope":
            view = f"GENESIS_DRAINAGE view={i%3} high={int(i<3)} eye=private aim=private"
            rows.append(line(view, 63+84*i))
            views.append(view)
        rows.append(line(f'Tracing Screenshot "ScreenShot{i}" taken with size: 1628 x 1062', (132+84*i)%1000))
    if route == "slope":
        rows.append(line("GENESIS_DRAINAGE PASS transition", 567))
    else:
        rows += [line("GENESIS_OUTLET PASS"), line("GENESIS_RILL PASS banks wet_save first third runoff")]
    rows += [line("LogExit: Exiting."), line("Log file closed, private")]
    return "\n".join(rows), sha256("\n".join(views).encode()).hexdigest()


class DrainageTest(unittest.TestCase):
    def test_outlet_metadata_separate_from_earlier_v5_bed(self):
        from . import LensEvidence
        messages = ["GENESIS_DISCHARGE rate_m3_s=0.23207 sections=685 fit_ms=3.1000",
                    "GENESIS_SEA vertices=81192 triangles=161358 depth_m=5.00 build_ms=11.20",
                    "GENESIS_SHINGLE count=1784", "GENESIS_GROVE SM_FirNanite count=7357 placement_ms=10",
                    "GENESIS_STONES count=3128 vertices=74 tiles=1887 radius_cm=490.1", *section("outlet")]
        data = "\n".join("[2026.12.17-00.00.00:123][  1]LogTemp: Display: "+m for m in messages*3)
        data += ("\nGENESIS_BANK_PAIR PASS wet=1836 reverse=16 dry=2916\nGENESIS_PAIR joined "
                 "grove=[('SM_BoulderFit', 1784), ('SM_BoulderFit', 3128), ('SM_FirNanite', 7357)]\n")
        self.assertEqual(Pair.paired_recipe(data, outlet_saved=True), 5)
        with self.assertRaises(ValueError):
            Pair.paired_recipe(data)
        self.assertEqual(d.paired(data)["builds"][2]["discharge_ms"], 3.1)
        self.assertEqual(d.paired(data)["sea"]["vertices"], 81192)
        fine = data.replace("81192 triangles=161358", "83339 triangles=165652")
        self.assertEqual(d.paired(fine)["sea"]["vertices"], 83339)
        with self.assertRaises(ValueError):
            d.paired(fine.replace("83339 triangles=165652", "81192 triangles=161358", 1))
        # The isolated fir route lacks the reach observer but still emits
        # the ordinary three bed, creek and island receipts under PairAudit.
        plain = "\n".join(line for line in data.splitlines()
                          if not any("GENESIS_"+k in line for k in ("DISCHARGE", "REACH", "DRAINAGE", "BANK_PAIR")))
        self.assertEqual(Pair.paired_recipe(plain, fir_trial=True), 5)
        d.paired(plain, fir_only=True)
        with self.assertRaises(ValueError):
            d.paired(data, fir_only=True)
        with self.assertRaises(ValueError):
            d.paired(plain.replace("80321", "71009"), fir_only=True)
        for before, after in (("80321", "71009"), ("3.1000", "10.0000"), ("verify=0", "verify=1"),
                              ("count=1784", "count=17840"), ("685 fit", "686 fit"),
                              ("reaches=166", "reaches=150"), ("7357", "7342"), ("GENESIS_REACH", "other")):
            with self.subTest(before=before), self.assertRaises(ValueError):
                d.paired(data.replace(before, after, 1))
        command = "-CreekLensPair -OutletSaved"
        LensEvidence.control(command, True, outlet_saved=True)
        for bad in ("-CreekLensPair", command+" -FacetSaved", command+" -OutletSaved",
                    command.replace("-OutletSaved", "-Other=-OutletSaved")):
            with self.assertRaises(ValueError):
                LensEvidence.control(bad, True, outlet_saved=True)
        with self.assertRaises(ValueError):
            LensEvidence.control(command, True, facet_saved=True)

    def test_missing_passes_are_distinct_from_zero(self):
        from ..Atmosphere.Opening import scope_coverage
        header = ["GPU/Private", "GPU/More", "GPUTime", "RenderThreadTime", "Exclusive/RenderThread/RDG"]
        rows = [[]]*5+[["0", "", "15", ".001", ".8"], ["1", "2", ".4", "", "8"]]+[[]]*5
        report = scope_coverage(header, rows)
        self.assertEqual(report["most_zero_passes"], dict(raw=5, zeros=1, missing=1, gpu_ms=15))
        self.assertEqual(report["lowest_gpu"], dict(raw=6, ms=.4))
        self.assertEqual(report["rdg_larger_than_render"], 1)
        self.assertNotIn("Private", json.dumps(report))
        self.assertTrue(scope_coverage(header+["GPU/Private"], rows)["ambiguous"])
        rows[5][0] = "nan"
        with self.assertRaises(ValueError):
            scope_coverage(header, rows)

    def test_two_recipes_and_no_private_export(self):
        data, _ = fixture()
        seen = set()
        result = d.parse(data, seen)
        self.assertEqual(result["preview"]["recipe"], 4)
        self.assertEqual(result["pie"]["recipe"], 5)
        self.assertEqual(result["pie"]["vertices"], 71009)
        self.assertFalse(result["gameplay_timing"])
        self.assertFalse(result["pie"]["verified_projections"])
        for private in ("private", "AB"*16, d.RECIPE[1166][1], "1628 x 1062", "1234"):
            self.assertNotIn(private, json.dumps(result))
        with self.assertRaises(ValueError):
            d.parse(data.replace("total_ms=571.00", "total_ms=600.00"), seen)

    def test_incomplete_contaminated_or_mixed(self):
        data, _ = fixture()
        for old, new in (("GENESIS_REACH", "LogPython: Error: bad\nGENESIS_REACH"),
                         ("GENESIS_BED ", "GENESIS_RILL DEFER\nGENESIS_BED "),
                         ("version=5", "version=4"), ("-BankVersion=5", "-BankVersion=4"),
                         ("84252641", "6670f321"), ("71009", "68465"), ("verify=0", "verify=1"),
                         ("32.0152", "41.1000"), ("360.00", "500.00"), ("78.50", "41.00"),
                         ("Log file closed,", "open"), ("ScreenShot0", "ScreenShot1"),
                         ("GENESIS_OUTLET PASS", "GENESIS_OUTLET"), ("-FacetSaved", "-FacetTrial"),
                         ("-ReachAudit", "-ReachAudit -CreekRainProfile")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                d.parse(data.replace(old, new, 1), set())
        for invalid in (data[:data.index("GENESIS_RILL")],
                        data+"\nextra", data+data):
            with self.assertRaises(ValueError):
                d.parse(invalid, set())

    def test_six_views_and_seed_identity(self):
        for seed, nodes in ((1166, 71009), (109, 49777)):
            data, view_hash = fixture(seed, "slope")
            with self.assertRaises(ValueError):
                d.parse(data, set())
            with patch.dict(d.VIEWS, {seed: view_hash}):
                result = d.parse(data, set())
                self.assertEqual(result["shots"], 6)
                self.assertEqual(result["pie"]["vertices"], nodes)
                self.assertEqual(result["preview"]["vertices"], 68465)
                for old, new in (("high=0", "high=1"), ("aim=private", "aim=moved"), ("1628 x", "1600 x"),
                                 ("[132]", "[133]"), ("[147]", "[149]"), ("[567]", "[566]"),
                                 (f"recipe ({seed},", "recipe (31,"), ("PASS transition", "PASS")):
                    with self.subTest(old=old), self.assertRaises(ValueError):
                        d.parse(data.replace(old, new, 1), set())


def meadow_sample():
    return "\n".join([
        "GENESIS_ISLAND preview", "GENESIS_PAIR_CONTROL grass=M_FieldGrass",
        "GENESIS_ISLAND first", "GENESIS_ISLAND second", "Capture started. CSV ID: fixture",
        "GENESIS_MEADOW eye=-325/0 tiles=48 batches=48 patches=3829 lod_scale=0.70",
        "GENESIS_PAIR_MEADOW host=48 peer=55 shared=39", "Capture Ended. Writing CSV"])


class MeadowControl(unittest.TestCase):
    def test_exact_grass_switch(self):
        flag = "-FieldGrassControl"
        Pair.require_grass(flag, True)
        Pair.require_grass("-MeadowAudit", False)
        for malformed in ("", flag.lower(), flag+" "+flag, "-Other="+flag, flag+"=1", flag+" -StoneAudit"):
            with self.assertRaises(ValueError):
                Pair.require_grass(malformed, True)
        for hidden in (flag, "-x="+flag.lower(), "-MeadowChance", "-MeadowNativeLOD"):
            with self.assertRaises(ValueError):
                Pair.require_grass(hidden, False)

    def test_opening_and_assignment(self):
        data = meadow_sample()
        obs = Pair.outlet_meadow(data, True)
        self.assertEqual((obs["opening_patches"], obs["editor_assignment"]), (3829, "M_FieldGrass"))
        self.assertIsNone(obs["resolved_material"])
        marker = "GENESIS_PAIR_CONTROL grass=M_FieldGrass\n"
        default = data.replace(marker, "")
        self.assertIsNone(Pair.outlet_meadow(default, False)["editor_assignment"])
        with self.assertRaises(ValueError):
            Pair.outlet_meadow(data, False)
        for bad in (default, marker+default, data+marker, data.replace("M_FieldGrass", "M_StoneGrass"),
                    data.replace("shared=39", "shared=49"), data.replace("eye=-325", "eye=325"),
                    data.replace("tiles=48", "tiles=47"), data.replace("patches=3829", "patches=0")):
            with self.assertRaises(ValueError):
                Pair.outlet_meadow(bad, True)
