from pathlib import Path
import tempfile,unittest
from Reference import inspect,route

BASE="""LANTERN_ROUTE command=LanternValleys ok=1
LANTERN_ROUTE command=LanternReference ok=1
LANTERN_ROUTE command=LanternReferenceConfirm ok=1
LANTERN_REFERENCE map=L_LanternHollow grounded=1 xyz=0.000,0.000,110.000
LANTERN_REFERENCE map=L_LanternHollow grounded=1 xyz=200.000,0.000,110.000
LANTERN_ROUTE command=LanternOpen ok=1
LANTERN_ROUTE command=LanternReturn ok=1
LANTERN_ROUTE command=LanternReturn ok=1
LANTERN_REFERENCE_RETURN map=L_Windward ready=1
LANTERN_ROUTE command=LanternReferenceBackCheck ok=1
LogExit: Exiting.
Log file closed, synthetic
"""
class ReferenceTests(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.path=Path(self.tmp.name)/"native.log"
        self.path.write_text(BASE);self.save={"Saved/SaveGames/chronicle.sav":"a"*64}
    def tearDown(self):self.tmp.cleanup()
    def test_route_and_complete_native_parser_shape(self):
        self.assertIn("LanternReferenceConfirm",route())
        self.assertEqual(inspect(self.path,self.save,self.save)["grounded_walk_m"],2.)
    def test_actual_map_walk_and_return_required(self):
        for bad in (BASE.replace("L_LanternHollow","L_Windward"),BASE.replace("200.000","10.000"),
                    BASE.replace("LANTERN_REFERENCE_RETURN map=L_Windward ready=1",""),BASE.replace("LogExit: Exiting.",""),
                    BASE.replace("command=LanternReferenceConfirm ok=1","command=LanternReferenceConfirm ok=0")):
            self.path.write_text(bad)
            with self.assertRaises(ValueError):inspect(self.path,self.save,self.save)
    def test_nonempty_unchanged_disposable_save_required(self):
        for a,b in (({},{}),(self.save,{"Saved/SaveGames/chronicle.sav":"b"*64})):
            with self.assertRaises(ValueError):inspect(self.path,a,b)

if __name__=="__main__":unittest.main()
