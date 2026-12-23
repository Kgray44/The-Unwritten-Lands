import unittest
from ResidualYoungWind import commands,bounded_metrics,roster_names
class ResidualMotion(unittest.TestCase):
    def test_actual_roster_selects_all_and_only_retained(self):
        r={"static":[{"asset":"/Game/A.SM_BlackAlder_Seedling_02"},{"asset":"/Game/B.SM_BlackAlder_Sapling_04"},{"asset":"/Game/A.SM_BlackAlder_Seedling_02"}]}
        self.assertEqual(roster_names(r),["SM_BlackAlder_Sapling_04","SM_BlackAlder_Seedling_02"])
        self.assertEqual(sum(x.endswith(":Shot") for x in commands(r).split(",")),12)
        self.assertIsNone(commands({"static":[]}))
    def test_limits_and_observability(self):
        project=("asset","state","100,600","100,100")
        def m(px):return {"status":"MEASURED","total_motion_p90_px":{"crown_left":px,"crown_right":px}}
        self.assertTrue(bounded_metrics([m(50)],project))
        self.assertFalse(bounded_metrics([m(101)],project))
        self.assertFalse(bounded_metrics([{"status":"INSUFFICIENT_TEXTURE"}],project))
if __name__=="__main__":unittest.main()
