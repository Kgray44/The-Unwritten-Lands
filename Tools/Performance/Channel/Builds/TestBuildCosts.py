"""Synthetic in-memory fixtures for the paired Windward build reader."""
import json
import unittest

from . import BuildCosts


def build(frame, total):
    prefix = f"[fixture][{frame:3d}]LogTemp: Display: "
    lines = [
        "GENESIS_SHINGLE count=25",
        "GENESIS_CREEK length_m=125.00 vertices=8080 tris=6000 reverse=44 ms=38.00",
        "GENESIS_SEA vertices=1200 triangles=1500 depth_m=5.00 build_ms=10.00",
        "GENESIS_GROVE SM_FirNanite count=128 placement_ms=3.00 register_ms=7.00",
        "GENESIS_GROVE SM_BoulderFit count=67 placement_ms=2.00 register_ms=8.00",
        "GENESIS_ISLAND digest=87654321 vertices=66049 sample_ms=40.00 collision_ms=5.00 "
        f"total_ms={total:.2f}",
    ]
    return "\n".join(prefix + line for line in lines)


FIXTURE = f"""LogInit: Command Line: -ExecCmds="py Companion.py" {" ".join(BuildCosts.FLAGS)}
Cmd: MAP LOAD FILE="private/L_Windward.umap"
{build(0, 76)}
LogWorld: Bringing World /Game/UEDPIE_0_L_Windward.L_Windward up for play (fixture)
IpNetDriver listening on port 12345
{build(1, 95)}
LogWorld: Bringing World /Game/UEDPIE_1_L_Windward.L_Windward up for play (fixture)
LogNet: Join succeeded: private
{build(4, 86)}
GENESIS_PAIR_BALANCED settings=[2, 2, 2, 2, 2]
GENESIS_SWASH_PAIR PASS wet=20 dry=28
GENESIS_CREEK_PAIR PASS nodes=58 midpoints=40
GENESIS_PAIR joined host=2 peer=2 local=True remote=True elapsed_s=2.123 terrain=IslandGround grove=[('SM_BoulderFit', 25), ('SM_BoulderFit', 67), ('SM_FirNanite', 128)]
Capture started. CSV ID: {"a"*32}
GENESIS_RUNOFF_PAIR PASS depth_cm=11.5
GENESIS_PAIR PASS local listen server and remote client
GENESIS_PAIR_RESTORE original=[3, 3, 3, 3, 3] restored=[3, 3, 3, 3, 3]
Capture Ended. Writing CSV to file : private
LogExit: Exiting.
Log file closed, fixture
"""


class BuildCostsTests(unittest.TestCase):
    def reject(self, part, replacement=""):
        self.assertIn(part, FIXTURE)
        with self.subTest(part=part), self.assertRaises(ValueError):
            BuildCosts.parse(FIXTURE.replace(part, replacement, 1))

    def test_separate_inclusive_totals_and_no_identifiers(self):
        result = BuildCosts.parse(FIXTURE)
        self.assertEqual([result[k]["build_ms"] for k in ("preview", "host", "peer")], [76, 95, 86])
        self.assertEqual(result["host"]["sample_ms"], 40)
        self.assertEqual(result["host"]["creek_inside_sample_ms"], 38)
        self.assertEqual(result["host"]["rock"]["count"], 67)
        self.assertEqual(result["common_geometry"]["shingle"], 25)
        for secret in ("private", "fixture", "87654321", "a"*32, "SM_FirNanite"):
            self.assertNotIn(secret, json.dumps(result))

    def test_lifecycle_and_parallel_occurrences(self):
        for marker in ("IpNetDriver listening", "LogNet: Join succeeded", "GENESIS_SHINGLE",
                       "GENESIS_GROVE", "GENESIS_PAIR PASS", "LogExit: Exiting.", "Log file closed,"):
            self.reject(marker)
        self.reject("UEDPIE_1", "UEDPIE_0")
        self.reject("[  1]LogTemp", "[  0]LogTemp")
        self.reject(build(1, 95), build(1, 95)+"\n"+build(2, 85))
        self.reject("GENESIS_SEA", "GENESIS_GROVE")
        with self.assertRaises(ValueError):
            BuildCosts.parse(FIXTURE+"extra session")

    def test_drift_and_nested_costs(self):
        for part, replacement in (("87654321", "00000000"), ("count=25", "count=27"),
                                  ("vertices=8080", "vertices=9000"), ("ms=38.00", "ms=41.00"),
                                  ("ms=10.00", "ms=nan"), ("76.00", "73.00"),
                                  ("register_ms=7.00", "register_ms=-7.00"),
                                  ("'SM_BoulderFit', 25", "'SM_BoulderFit', 67")):
            self.reject(part, replacement)

    def test_failed_incomplete_or_contaminated_capture(self):
        for fault in ("GENESIS_REVIEW YIELD", "GENESIS_PAIR FAIL", "LogPython: Error: fixture",
                      "Tracing Screenshot", "Ensure condition failed", "GENESIS_PAIR DEFER player"):
            self.reject("LogExit:", fault+"\nLogExit:")
        self.reject("-creekpair", "-creekpairExtra")
        self.reject("restored=[3", "restored=[2")
        self.reject("Capture Ended")
        with self.assertRaises(ValueError):
            BuildCosts.parse("x"*(BuildCosts.LIMIT+1))


if __name__ == "__main__":
    unittest.main()
