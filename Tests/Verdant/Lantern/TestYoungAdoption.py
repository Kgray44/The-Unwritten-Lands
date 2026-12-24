import unittest,json
from YoungAdoption import inspect,residual_roster,ASPEN
GOOD="""WILDWOOD_YOUNG code=414 form=Nursery_SpruceSeedling total=3 class=3
LANTERN_YOUNG_ADOPT code=414 carrier=/Game/UnwrittenLands/Nursery.Spruce source=/Game/BlackAlder/Geometry/Source.Source count=3 roots=0123456789abcdef visible=1 registered=1
LANTERN_FINAL_READINESS PASS frames=1 wall=0.1 young_pairs=1 young_count=3
"""
class NativeYoungAdoption(unittest.TestCase):
    def test_real_receipt_required(self):self.assertEqual(inspect(GOOD)[0]["count"],3)
    def test_distinct_groups_can_share_roles(self):
        additional=GOOD.split("LANTERN_FINAL_READINESS")[0].replace("total=3","total=5").replace("count=3","count=5").replace("0123456789abcdef","abcdef0123456789")
        native=GOOD.replace("LANTERN_FINAL_READINESS",additional+"LANTERN_FINAL_READINESS").replace("young_pairs=1 young_count=3","young_pairs=2 young_count=8")
        self.assertEqual([r["count"] for r in inspect(native)],[3,5])
        with self.assertRaises(AssertionError):inspect(native.replace("abcdef0123456789","0123456789abcdef"))
    def test_unknown_hidden_or_missing_source_not_pass(self):
        for log in ("",GOOD.replace("registered=1","registered=0"),GOOD+"LANDSCAPE stock fallback phase=8 item=49",GOOD+"LANTERN_YOUNG_REJECT code=414"):
            with self.assertRaises(AssertionError):inspect(log)
    def test_count_identity_and_final_agreement(self):
        for log in (GOOD.replace("count=3 roots","count=4 roots"),GOOD.replace("0123456789abcdef","0000000000000000"),GOOD.replace("young_pairs=1","young_pairs=2"),GOOD.replace("/Game/BlackAlder/","/Game/Stock/")):
            with self.assertRaises(AssertionError):inspect(log)
    def test_exact_retained_static_and_skeletal_population(self):
        native=GOOD.replace("/Game/BlackAlder/Geometry/Source.Source",ASPEN+"Tree_European_Aspen_01_D")
        native+="WILDWOOD_YOUNG code=412 form=Nursery_MapleSeedling total=2 class=1\nLANTERN_UNDERWOOD_LIVE code=412 mesh=/Game/BlackAlder/Geometry/SimpleWind/SM_BlackAlder_Seedling_02.SM_BlackAlder_Seedling_02 count=2 visible=1 registered=1\n"
        actual=residual_roster(native,aspen_trial=True)
        self.assertEqual((actual["static_count"],actual["skeletal_count"],actual["residual_motion_required"]),(2,3,True))
        self.assertEqual(actual["canonical"],{"412":2,"414":3})
        self.assertEqual(actual,json.loads(json.dumps(actual)))
        changed=json.loads(json.dumps(actual));changed["canonical"]["412"]=3
        self.assertNotEqual(actual,changed)
        changed=json.loads(json.dumps(actual));changed["static"][0]["asset"]="/Game/Other"
        self.assertNotEqual(actual,changed)
        for bad in (native.replace("count=2 visible=1","count=1 visible=1"),native.replace("registered=1\n","registered=0\n"),native.replace("SM_BlackAlder_Seedling_02","SM_BlackAlder_Forest_01")):
            with self.assertRaises(AssertionError):residual_roster(bad,aspen_trial=True)
        with self.assertRaises(AssertionError):residual_roster(native,aspen_trial=False)
if __name__=="__main__":unittest.main()
