"""Synthetic sprint pairs. No filesystem evidence, renderer or native scheduling."""
from copy import deepcopy
import json
import unittest

from . import TurnCompare as C
from .TestTurnReceipt import DONE, REV, log, run_mock
from .TestTurnClock import stamped
from .TestTurnWork import native


def new_window(text):
    other = DONE | dict(pid=DONE["pid"]+17, child=DONE["child"]+19, started=60.,
                        finished=93., heartbeat=93.2, expires=243.2)
    a = C.R.released(DONE,REV)
    b = C.R.released(other,REV)
    return text.replace(a,b),other


class Comparison(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        events = run_mock(lens_mode=True,track=True)
        cls.base = ("track",log(events,lens_mode=True,track=True),DONE)
        cls.work = ("work",*new_window(stamped(native(),range(5120,6561,360))))

    def test_paired_evidence_and_privacy(self):
        report = C.pair(self.base,self.work,REV)
        self.assertTrue(report["observations_match"])
        self.assertEqual(report["path"]["different_inventory_ticks"],0)
        self.assertIsNone(report["native"])
        self.assertIsNone(report["reference_clock"])
        self.assertEqual(report["candidate_clock"]["route_anchors"],5)
        self.assertFalse(report["timing_qualified"])
        self.assertIsNone(report["visual_equivalence"])
        self.assertIsNone(report["cross_run_transform_equality"])
        public = json.dumps(report)
        for private in (REV, "TurnSurvey.py", "lease", "5101", "5000", "wall_us", "child"):
            self.assertNotIn(private,public)

    def test_window_and_role(self):
        _,text,record = self.work
        for window in (record | dict(started=50.), record | dict(child=DONE["child"]),
                       record | dict(owner="core"), record | dict(contended=True),
                       record | dict(revision="f"*40)):
            with self.assertRaises(ValueError):
                C.pair(self.base,("work",text,window),REV)
        with self.assertRaises(ValueError):
            C.pair(self.base,self.base,REV)
        with self.assertRaises(ValueError):
            C.pair(self.base,("work",text.replace("-TurnWork","-TurnWork -stdout"),record),REV)

    def test_drift_and_same_final_state(self):
        left = [[i,1.,2.,-180.,[]] for i in range(1441)]
        left[0][4] = [1,2]
        right = deepcopy(left)
        right[0][3] = 180.
        right[1][4],right[4][4] = [-1], [1]
        right[5][4],right[6][4] = [3], [-3]
        right[42][1] += .01
        result = C.path_drift(left,right)
        self.assertEqual(result["pose_mismatches"],1)
        self.assertEqual(result["first_pose_tick"],42)
        self.assertEqual(result["different_inventory_ticks"],4)
        self.assertEqual(result["transition_mismatches"],4)
        self.assertEqual(result["longest_inventory_difference_ticks"],3)
        self.assertEqual(result["reference_only_key_ticks"],3)
        self.assertEqual(result["candidate_only_key_ticks"],1)
        self.assertTrue(result["same_final_inventory"])

    def test_overlapping_visits_only(self):
        def samples(entries):
            return [[t,0,0,0,entries.get(t,[])] for t in range(1441)]
        left = samples({0:[1,3],1:[2,4],2:[-4],3:[-1],4:[-2],5:[1],6:[-3]})
        right = samples({0:[1],1:[3],2:[-1,2],3:[4],5:[-2,-4],6:[1]})
        drift = C.interval_drift(left,right)
        self.assertEqual(drift["unpaired_keys"],1)
        self.assertEqual(drift["opening_mismatches"],1)
        self.assertEqual(drift["closing_mismatches"],1)
        self.assertEqual(drift["arrivals"]["later"],2)
        self.assertEqual(drift["review_windows"],[[1,2],[5,6]])
        self.assertEqual(drift["retirements"]["earlier"],1)
        self.assertEqual(drift["retirements"]["later"],1)
        self.assertEqual(C.interval_drift(right,left)["arrivals"]["earlier"],2)

    def test_actual_order_and_no_proof_from_timing(self):
        run = C.acquire(*self.work,REV)
        changed = deepcopy(run)
        changed["native"][0]["added"].reverse()
        report = C.compare(run,changed,"core")
        self.assertTrue(report["integration_only"])
        self.assertFalse(report["observations_match"])
        self.assertTrue(report["native"]["same_population_sequence"])
        self.assertFalse(report["native"]["same_opening_work"])
        self.assertTrue(report["native"]["same_measured_work"])
        self.assertEqual(report["schedule_drift"]["order_only_ticks"],1)
        self.assertEqual(report["schedule_drift"]["first_difference_tick"],-114)
        changed["native"][0]["added"].reverse()
        changed["native"][0]["update"] += 100
        self.assertTrue(C.compare(run,changed,"optimization")["observations_match"])
        changed["report"]["lens"]["width"] += 1
        with self.assertRaises(ValueError):
            C.compare(run,changed,"optimization")

    def test_different_arm_controls(self):
        run = C.acquire(*self.work,REV)
        changed = deepcopy(run)
        changed["arm"] = "proof"
        changed["report"]["legs"][2]["fov"] += 1
        self.assertFalse(C.compare(run,changed,"optimization")["observations_match"])
        run["arm"] = "demand"
        comparison = C.compare(run,changed,"optimization")
        self.assertEqual(comparison["changed_switches"],2)
        self.assertFalse(comparison["isolated_switch"])
        self.assertFalse(comparison["timing_qualified"])
        run["arm"] = "track"
        with self.assertRaises(ValueError):
            C.compare(run,changed,"optimization")

    def test_missing_scan_and_changed_population(self):
        left = [(1,1,[7,8],[[1,1]]),(7,0,[],[]),(13,1,[],[[2,2]])]
        right = [(1,1,[8,7],[[1,1]]),(8,0,[],[]),(13,1,[],[[2,1]])]
        self.assertEqual(C.schedule_drift(left,right),
                         dict(first_difference_tick=1,different_ticks=4,order_only_ticks=1,
                              opening_difference_ticks=0,measured_difference_ticks=4,
                              first_measured_difference_tick=1,measured_order_only_ticks=1,
                              measured_retirement_order_only_ticks=1,
                              missing_update_ticks=1,extra_update_ticks=1))


if __name__ == "__main__":
    unittest.main()
