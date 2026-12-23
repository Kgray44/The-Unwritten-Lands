import ast,unittest
from pathlib import Path
from GrassDurable import FIELDS,base_snapshot,unrelated
class LiveStruct:
    def __init__(self,values):
        self.values=values.copy();self.writes=0
    def get_editor_property(self,name):return self.values[name]
    def set_editor_property(self,name,value):self.writes+=1;self.values[name]=value
class Material:
    def __init__(self,struct):self.struct=struct
    def get_editor_property(self,name):
        assert name=='base_property_overrides'
        return self.struct
class DurableTests(unittest.TestCase):
    def test_live_struct_snapshot_does_not_revert_real_override(self):
        values={k:False for k in FIELDS}
        values.update(blend_mode='OPAQUE',override_blend_mode=True,
          displacement_scaling=LiveStruct({'magnitude':4,'center':.5}),
          displacement_fade_range=LiveStruct({'start_size_pixels':4,'end_size_pixels':1}))
        wrapper=LiveStruct(values);snapshot=base_snapshot(Material(wrapper))
        self.assertTrue(snapshot['override_blend_mode'])
        self.assertEqual(snapshot['blend_mode'],'OPAQUE')
        self.assertEqual(set(snapshot),set(FIELDS))
        self.assertEqual(len(snapshot),32)
        changed={**snapshot,'blend_mode':'TRANSLUCENT','override_blend_mode':False}
        self.assertEqual(unrelated(snapshot),unrelated(changed))
        self.assertEqual(wrapper.writes,0)
        self.assertTrue(wrapper.values['override_blend_mode'])
        self.assertEqual(wrapper.values['blend_mode'],'OPAQUE')
        del wrapper.values['usage_flags']
        with self.assertRaises(AssertionError):base_snapshot(Material(wrapper))
    def test_source_script_syntax_and_no_mutating_comparison(self):
        root=Path(__file__).resolve().parent
        for name in ('GrassDurable.py','RuntimeGrassOpaque.py','RepairGrassOpaque.py','VerifyGrassOpaqueRepair.py','VerifyGrassOpaqueFresh.py'):
            text=(root/name).read_text(encoding='utf-8-sig')
            ast.parse(text,filename=name)
            self.assertNotIn('restored.set_editor_property',text)
if __name__=='__main__':unittest.main()
