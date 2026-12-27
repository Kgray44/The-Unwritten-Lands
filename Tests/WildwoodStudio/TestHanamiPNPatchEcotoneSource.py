import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]
def read(p):return (R/p).read_text()
class MixedPatchSource(unittest.TestCase):
 def test_no_legacy_default_change(self):
  p=read('Source/UnwrittenLands/WildwoodStudio/StudioWildGrassNative.cpp')
  self.assertIn('const bool ShadePriority=Broad&&Plan.OpenAreaEligibleCells<=12;',p)
  self.assertIn('MixedPatch=PatchEcotone&&!ShadePriority',p)
  self.assertIn('StudioHanamiPNPatchEcotone',p)
  self.assertIn('EndsWith(TEXT("-PatchEcotone-r01")',p)
  self.assertIn('FineEcotone&&!ShadePriority',p)
 def test_local_shade_and_caps(self):
  p=read('Source/UnwrittenLands/WildwoodStudio/HanamiPNBroadRosettePlan.h')
  for k in ('bool PatchEcotone=false','OpenAreaCellGoals[unsigned(R*16+C)]<=0.','LocalShadeCell(Plan,PX,PY','LocalShadeCell(Plan,X,Y','LocalShadeCell(Plan,RX,RY','LocalShadeCell(Plan,EX,EY','Keep*2','Keep*63','MaxRootPairs','MaxTriangles','Habitat(Q,Sun(RX,RY,Q))','!Occupied.Clears(Roots)'):self.assertIn(k,p)
  self.assertIn('W::Spend(Next,SharedLimit,S)',p)
 def test_actual_marker_not_optical(self):
  p=read('Source/UnwrittenLands/WildwoodStudio/StudioWildGrassNative.cpp')
  self.assertIn('STUDIO_PN_PATCH_ECOTONE_TILE',p);self.assertIn('primary_unchanged=1 shared_budget=1 original_habitat=1 camera_spawn=0 optical=0',p)
if __name__=='__main__':unittest.main()
