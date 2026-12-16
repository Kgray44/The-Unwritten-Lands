"""Run with python -B Tools/TestVisitTiming.py."""

import unittest

from VisitTiming import island_builds, visits


def lines(records):
    for i, record in enumerate(records):
        yield f"[2026.12.16-17.16.34:{i:03}][  1]LogTemp: Display: {record}"


TREE = "GENESIS_GROVE Spruce count=2 placement_ms=0.94 register_ms=24.60"
HIT = "GENESIS_OBSTACLE Spruce hit=1 item=0"
BUILD = "GENESIS_ISLAND digest=88bb00aa vertices=66049 sample_ms=15.84 collision_ms=43.68 total_ms=162.72"
PASS = "GENESIS_WAYMARK PASS save, new, earlier, continue"


def waymarks():
    return [
        TREE, BUILD, "WAYMARK_STEP 0", "WAYMARK_STEP 1",
        "WAYMARK_STEP 2", "GENESIS_NOTICE saved",
        "WAYMARK_STEP 3", HIT, TREE, BUILD, "GENESIS_NOTICE new",
        "WAYMARK_STEP 4", "WAYMARK_STEP 5", HIT, TREE.replace("24.60", "12.53"),
        BUILD, "GENESIS_NOTICE earlier",
        "WAYMARK_STEP 6", "GENESIS_NOTICE continue", "WAYMARK_STEP 7", PASS,
    ]


class VisitTiming(unittest.TestCase):
    def test_builds_separate_preview_and_live_obstacle_data(self):
        preview, live = island_builds(lines([
            TREE, BUILD, HIT, TREE, "GENESIS_GROVE Grass count=11 placement_ms=1 register_ms=2", BUILD,
        ]))
        self.assertNotIn("probe", preview["batches"][0])
        self.assertEqual(live["instances"], 13)
        self.assertEqual(live["batches"][0], {
            "mesh": "Spruce", "count": 2, "placement_ms": 0.94, "register_ms": 24.60,
            "probe": {"hit": 1, "item": 0},
        })
        self.assertNotIn("probe", live["batches"][1])
        self.assertEqual(live["ground_mesh_ms"], 43.68)

    def test_legacy_count_only_is_not_zero_ms(self):
        build, = island_builds(lines(["GENESIS_GROVE Grass count=11", BUILD]))
        self.assertIsNone(build["batches"][0]["placement_ms"])
        self.assertIsNone(build["batches"][0]["register_ms"])

    def test_time_changes_do_not_trigger_density_warning(self):
        report = visits(lines(waymarks()))
        self.assertFalse(report["warnings"])
        save, new, earlier, latest = report["visits"]
        self.assertEqual(save["builds"], [])
        self.assertEqual(new["builds"][0]["batches"][0]["register_ms"], 24.60)
        self.assertEqual(earlier["builds"][0]["batches"][0]["register_ms"], 12.53)
        self.assertEqual(earlier["notice_ms"], 5)
        self.assertEqual(latest["builds"], [])

    def test_density_mismatch_warns(self):
        data = waymarks()
        data[0] = TREE.replace("count=2", "count=3")
        self.assertTrue(visits(lines(data))["warnings"])

    def test_reject_incomplete_or_invalid_records(self):
        for records in ([], [TREE], [HIT, BUILD], [HIT, TREE.replace("Spruce", "Other"), BUILD],
                        [TREE.replace("0.94", "nan"), BUILD], [TREE.replace("24.60", "-1"), BUILD]):
            with self.subTest(records=records), self.assertRaises(ValueError):
                island_builds(lines(records))
        for records in (waymarks()[:-1], waymarks() + waymarks(),
                        waymarks()[:-1] + ["GENESIS_WAYMARK FAIL"]):
            with self.subTest(records=records), self.assertRaises(ValueError):
                visits(lines(records))


if __name__ == "__main__":
    unittest.main()
