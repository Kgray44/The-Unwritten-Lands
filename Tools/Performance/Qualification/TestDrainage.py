"""Synthetic log contracts. No engine, profile files or screenshots needed."""
from hashlib import sha256
import json
import unittest
from unittest.mock import patch

from . import Drainage as d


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
