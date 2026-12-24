import copy,unittest
import InstancedMaterialAdmission as A
class MaterialUsagePolicy(unittest.TestCase):
    def setUp(self):
        signature=dict(parent='source_master',scalar_parameter_values='unchanged',vector_parameter_values='unchanged',texture_parameter_values='unchanged',other_usage={f'usage{i}':[True,False] for i in range(10)})
        rows=[dict(package=p,old_sha256=h,new_sha256='b'*64,before_usage=False,before_override=False,after_usage=True,after_override=True,before=copy.deepcopy(signature),after=copy.deepcopy(signature)) for p,h in A.PRIOR_MATERIALS.items()]
        self.files=[dict(package=r['package'],sha256=r['new_sha256']) for r in rows]+[dict(package=f'Content/Other/a{i}.uasset',sha256='d'*64) for i in range(496)]
        witness=dict(before_receipt_sha256=A.PRIOR,author_sha256='c'*64,fresh_verified=True,fresh_usage_and_parameter_signatures=True,usage='InstancedSkinnedMesh')
        self.raw=dict(native_instanced_material_trial=witness);self.pins=dict(witness=copy.deepcopy(witness),receipt_sha256='e'*64,rows=rows)
    def test_exact_usage_only(self):
        self.assertTrue(A.validate(self.raw,self.files,'e'*64,pins=self.pins))
        self.assertFalse(A.validate({},self.files,'e'*64,pins=self.pins))
    def test_actual_editor_use_true_without_override_still_needs_explicit_flag(self):
        p=self.pins['rows'][0];p['before_usage']=True
        self.assertTrue(A.validate(self.raw,self.files,'e'*64,pins=self.pins))
        p['after_override']=False
        with self.assertRaises(AssertionError):A.validate(self.raw,self.files,'e'*64,pins=self.pins)
    def test_reject_bad_identity_or_changed_art(self):
        with self.assertRaises(AssertionError):A.validate(self.raw,self.files,'f'*64,pins=self.pins)
        for change in ('new_sha256','after_usage','old_sha256','after'):
            bad=copy.deepcopy(self.pins);bad['rows'][0][change]=None
            with self.assertRaises(AssertionError):A.validate(self.raw,self.files,'e'*64,pins=bad)
if __name__=='__main__':unittest.main()
