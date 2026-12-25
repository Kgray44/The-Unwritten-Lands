"""Binary16 loss is proven numerically on the real Offtrail coordinate range.
No claim that this CPU simulation is a native optical test.
"""
import unittest
from pathlib import Path
import numpy as np
ROOT=Path(__file__).resolve().parents[2]
class TestUVRebase(unittest.TestCase):
 def test_actual_offtrail_world_uv_grid(self):
    for v in (-184.937,-178.837,-175.094,-183.108,-188.993,-187.05,-183.091,111.017,123.034):
      u=(v-.6+np.arange(41)*.03)*.5
      old=u.astype(np.float16).astype(float)
      origin=np.float32(v*.5)
      rebased=(u-v*.5).astype(np.float16).astype(float)+float(origin)
      self.assertGreater(np.count_nonzero(np.diff(old)==0),0)
      self.assertGreater(np.max(abs(old-u)),.01)
      self.assertLessEqual(np.max(abs(rebased-u)),.00015)
      self.assertEqual(len(np.unique(rebased)),41)
 def test_narrow_actual_source(self):
    n=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioPhotographicHeightReliefNative.h").read_text()
    a=(ROOT/"Tools/Verdant/Studio/AuthorStudioPhotoReliefUV.py").read_text()
    for k in ("V.U-Origin.X","FFloat16(float(LocalUV.X))","MaxHalfUVError>.00015","ReliefUVOrigin","SamePBR(Ground,*Derivative)","TStrongObjectPtr","StudioPhotographicReliefUVRebase"):
      self.assertIn(k,n)
    for k in ("ea.duplicate_asset(OLD,NEW)",'connect_material_expressions(add,"",custom,"UV0")',"original_inputs_unchanged=True",'custom.get_editor_property("code")==HLSL',"sha(physical(OLD))==OLD_SHA"):
      self.assertIn(k,a)
    self.assertNotIn("set_material_instance_parent",a)
if __name__=="__main__":unittest.main()
