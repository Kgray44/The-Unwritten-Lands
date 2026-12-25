import hashlib,sys,tempfile,unittest
from pathlib import Path
W=Path(__file__).resolve().parents[2];sys.path.insert(0,str(W/'Tools/Verdant/Studio'))
from FoliageFamilyAdmission import asset,manifest,plan,validate_slot_roles
class Test(unittest.TestCase):
    def test_actual_allowlist(self):
        self.assertEqual(asset('/Game/Real/Foliage/Tree_A.Tree_A'),'/Game/Real/Foliage/Tree_A')
        for p in ('/Game/../Other.Other','/Engine/Other.Other','/Game/Real/Tree_A.Tree_B'):
            with self.assertRaises(ValueError):asset(p)
        self.assertEqual(validate_slot_roles({'T':'bark'},[{'slot_name':'T'},{'slot_name':'F'}]),{'T':'bark','F':'unknown'})
        with self.assertRaises(ValueError):validate_slot_roles({'missing':'foliage'},[{'slot_name':'T'}])
    def test_explicit_scope(self):
        root=Path(r'D:\UnwrittenLands\StudioNewFoliageAudit-fixture');a={'project':str(root),'read_only':True,'publication_authority':False,'source_commit':'a'*40,'manifest_sha256':'b'*64,'families':[{'family':'actual inventory','mechanism':'skeletal','meshes':[{'object':'/Game/Source/Tree_A.Tree_A','class':'SkeletalMesh','roles':{}}]}]}
        self.assertEqual(plan(a,root,'b'*64),a['families'])
        with self.assertRaises(ValueError):plan(a,root,'c'*64)
        a['publication_authority']=True
        with self.assertRaises(ValueError):plan(a,root,'b'*64)
    def test_exact_staged_package(self):
        with tempfile.TemporaryDirectory(dir=W.parent) as name:
            root=Path(name);path=root/'Content/Tree.uasset';path.parent.mkdir();path.write_bytes(b'synthetic test only');row={'path':'Content/Tree.uasset','bytes':path.stat().st_size,'sha256':hashlib.sha256(path.read_bytes()).hexdigest()}
            self.assertEqual(manifest(root,[row])[row['path']],row)
            with self.assertRaises(ValueError):manifest(root,[dict(row,path='Content/../Tree.uasset')])
            with self.assertRaises(ValueError):manifest(root,[dict(row,sha256='0'*64)])
    def test_native_script_static_contract(self):
        p=(W/'Tools/Verdant/Studio/AuditStudioNewFoliageFamily.py').read_text();compile(p,'audit','exec')
        self.assertIn('staged_originals_unchanged',p);self.assertIn('actual_wind_verified',p);self.assertIn('shader_pixels_verified',p)
        for term in ('save_asset(','recompile_material(','set_editor_property(','set_scalar_parameter_value('):self.assertNotIn(term,p)
if __name__=='__main__':unittest.main()
