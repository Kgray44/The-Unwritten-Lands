"""Portable source admission and fail-closed review tests; no engine or disk staging."""
from pathlib import Path
import ast, copy, json, unittest
import Prepare
class Plan(unittest.TestCase):
    def setUp(self):
        self.audit=json.loads((Prepare.AUDIT/"Saved"/"HornbeamNativeAudit.json").read_bytes())
        self.input=json.loads((Prepare.AUDIT/"Saved"/"HornbeamInput.json").read_bytes())
    def test_actual_pinned_receipt(self):
        specimens,files=Prepare.verified_audit()
        self.assertEqual(len(specimens),8)
        self.assertEqual(len(files),156)
        self.assertEqual(sum(r["bytes"] for r in files),5940096590)
        self.assertTrue(all(not s["eligible_29m"] and not s["eligible_33m"] for s in specimens))
    def test_refuse_unsupported_or_unverified(self):
        for corruption in ("giant","duplicate","missing_pp","missing_mpc","escape"):
            a,m=copy.deepcopy(self.audit),copy.deepcopy(self.input)
            if corruption=="giant":a["results"][0]["eligible_29m"]=True
            elif corruption=="duplicate":m["files"].append(m["files"][0])
            elif corruption=="missing_pp":a["results"][0]["pp_textures"].pop()
            elif corruption=="missing_mpc":a["results"][0]["closure"].remove(Prepare.MPC)
            else:a["results"][0]["closure"].append("Content/EuropeanHornbeam/../Other.uasset")
            with self.assertRaises(ValueError,msg=corruption):Prepare.plan(a,m)
    def test_source_uses_actual_owner_and_no_promotion(self):
        base=Path(__file__).parent
        for name in ("Prepare.py","Capture.py","Evaluate.py"):
            source=(base/name).read_text();ast.parse(source)
        capture=(base/"Capture.py").read_text()
        self.assertIn("get_material_instance_texture_parameter_value",capture)
        self.assertIn("get_material_instance_static_switch_parameter_value",capture)
        self.assertIn('assert max(abs(r.pitch),abs(r.yaw),abs(r.roll))<.0001',capture)
        self.assertIn("capture_scene()",capture)
        self.assertIn("export_render_target",capture)
        self.assertNotIn("save_asset(",capture)
        self.assertNotIn("set_material(",capture)
        review=(base/"Evaluate.py").read_text()
        self.assertIn('("breeze","gust")',review)
        self.assertIn("rigid.verdict",review)
        self.assertIn('"giant_eligible":False',review)
if __name__=="__main__":unittest.main()
