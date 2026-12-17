import json
import unittest

if __package__:
    from .ShadowAudit import ROUTES, audit, compare_views
else:
    from ShadowAudit import ROUTES, audit, compare_views


def line(t, message):
    return f"[2026.12.17-01.{t//60:02}.{t%60:02}:000][  0]{message}"


def fixture(route="windward032", orientation=179):
    digest, count, times, flags = ROUTES[route]
    yield "LogInit: Command Line: -ShadowWalk -unattended -ShadowSample -private " + " ".join(sorted(flags))
    yield line(0, "LogTemp: Display: GENESIS_GROVE SM_Fir count=7992")
    yield line(0, "LogTemp: Display: GENESIS_ISLAND digest=329c796b vertices=66049 sample_ms=2 collision_ms=3 total_ms=7")
    yield line(1, "LogTemp: Display: GENESIS_FLEX layer=1 material=MI_NaniteNeedles wpo=1")
    yield line(1, f"LogTemp: Display: GENESIS_GROVE SM_FirNanite count={count} placement_ms=0 register_ms=70.1")
    yield line(1, f"LogTemp: Display: GENESIS_ISLAND digest={digest} vertices=66049 sample_ms=21 collision_ms=57 total_ms=198")
    yield line(3, 'r.Shadow.Virtual.ResolutionLodBiasDirectional = "0" LastSetBy: Scalability')
    yield line(3, 'r.Shadow.Virtual.ResolutionLodBiasDirectionalMoving = "0" LastSetBy: Scalability')
    yield line(3, 'r.Shadow.Virtual.AllowScreenOverflowMessages = "1" LastSetBy: Constructor')
    for t in times:
        yield line(t+3, f"LogPython: GENESIS_CANOPY {t} {t+.9} 0 0 0 -10 {orientation} 1 2 .5 .4")
        yield line(t+3, f"LogPython: GENESIS_SHADOW t={t}.0 p=private yaw=0")
    yield line(times[-1]+3, "LogPython: GENESIS_SHADOW PASS")
    yield line(times[-1]+6, "Log file closed, ...")


class TestCanopy(unittest.TestCase):
    def test_all_routes_and_preview_exclusion(self):
        for route in ROUTES:
            r = audit(fixture(route), route)
            self.assertEqual(r["findings"], {})
            self.assertIsNone(r["max_reported_pages"])
            self.assertEqual(len(r["builds"]), 1)
            self.assertEqual(r["builds"][0]["placement_ms"], 0)
            self.assertNotIn("private", json.dumps(r))

    def test_v3_digest_alone_is_insufficient(self):
        self.assertIn("unexpected_grove", audit(fixture("windward031"), "windward032")["findings"])

    def test_before_readback_and_after_pass(self):
        lines = list(fixture())
        lines.insert(6, line(2, "LogRenderer: Warning: [VSM] Non-Nanite Marking Job Queue overflow."))
        lines.insert(-1, line(42, "LogRenderer: Warning: Virtual Shadow Map Page Pool overflow"))
        r = audit(lines, "windward032")
        self.assertEqual(r["findings"], {"marking_queue": 1, "page_pool": 1})
        self.assertTrue(r["script_pass"] and r["overflow_before_bias_readback"])
        self.assertEqual(r["first_overflow_s_after_build"], 1)

    def test_overlap_is_diagnostic(self):
        lines = list(fixture())
        for pages, label in ((180, "HierarchicalInstancedStaticMeshComponent_44"), (32, "CharacterMesh0")):
            lines.insert(9, line(4, f"LogRenderer: Warning: Non-Nanite VSM page overlap performance Warning, {pages}, private.{label}"))
        r = audit(lines, "windward032")
        self.assertEqual(r["max_reported_pages"], 180)
        self.assertEqual(r["overlaps_by_component"], {"hism": 1, "character": 1})
        self.assertNotIn("private", json.dumps(r))
        self.assertFalse(r["findings"])

    def test_wrong_identity_missing_markers_and_hidden_warnings(self):
        cases = [("wpo=1", "wpo=0"), ("-ShadowWalk", "-ShadowWalk -DisableAllScreenMessages"),
                 ('Messages = "1"', 'Messages = "0"'), ("-ShadowWindward", "-FiveFaces"),
                 ("Log file closed", "cut"), ("t=31.", "t=32."), ("PASS", "FAIL"),
                 ('Moving = "0"', 'Moving = "-1.5"'), ("GENESIS_CANOPY 38", "GENESIS_OTHER 38")]
        for a, b in cases:
            with self.subTest(a=a):
                self.assertTrue(audit((s.replace(a, b) for s in fixture()), "windward032")["findings"])

    def test_yield_does_not_pass(self):
        r = audit((s.replace("PASS", "DEFER player") for s in fixture()), "windward032")
        self.assertTrue(r["deferred"])
        self.assertFalse(r["script_pass"])

    def test_material_and_reload(self):
        r = audit(["LogMaterial: Warning: private missing usage flag Nanite!",
                   "GENESIS_NANITE asset=SM_FirNanite source_triangles=21108 fallback=((21108, 1), (10554, 1), (5277, 1))"])
        self.assertEqual(r["findings"], {"material_failure": 1})
        self.assertEqual(r["fallback"]["lod_triangles"], [21108, 10554, 5277])

    def test_sampled_drift_wraps_at_180(self):
        before = audit(fixture(), "windward032")
        after = audit(fixture(orientation=-179), "windward032")
        after["context"][0][2:4] = [3, 4]
        delta = compare_views(before, after)
        self.assertEqual(delta["yaw_deg"], 2)
        self.assertEqual(delta["camera_cm"], 5)
        self.assertEqual(delta["wind_mps"], 0)
        with self.assertRaises(ValueError):
            compare_views(before, audit(fixture("windward031"), "windward031"))

    def test_malformed_samples(self):
        with self.assertRaises(ValueError):
            audit((s.replace(" .5 .4", " NaN .4") for s in fixture()), "windward032")


if __name__ == "__main__":
    unittest.main()
