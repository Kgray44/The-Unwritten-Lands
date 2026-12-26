from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]/"Source/UnwrittenLands/WildwoodStudio"
C=(R/"StudioHanamiDetachedPetalsNative.cpp").read_text()
W=(R/"StudioWorld.cpp").read_text()
S=(R/"StudioHanamiPreview02Native.cpp").read_text()
class DetachedPetalSource(unittest.TestCase):
 def test_explicit_visual_only(self):
  for t in ("DetachedPetals!=DetachedCandidate","detached_petal_exact_disposable_scope","DetachedPetals-control-r01","DetachedPetals-candidate-r01","source_branch_release=0"):
   self.assertIn(t,S)
  self.assertIn("!Approved.Active||Approved.Failed",C)
  self.assertIn("Approved.Palette[V].Get()",C)
  self.assertNotIn("LoadObject",C)
 def test_native_header_and_grid_type(self):
  h=(R/"StudioHanamiDetachedPetalsNative.h").read_text()
  self.assertLess(h.index("struct TerrainSample;"),h.index("TFunctionRef<TerrainSample"))
  for axis in ("V.X/8.","V.Y/8.","V.Z/4."):
   self.assertIn("FMath::FloorToInt32("+axis+")",C)
 def test_actual_location_weather_and_retirement(self):
  for t in ("GetInstanceTransform(I.SkinId,Actual,true)","Owner.SampleAtmosphere(World,Here)","Air.TerrainAvailable","Sample(Item.Position.X,Item.Position.Y)","IndividualPetalScale","P::Step","BatchUpdateInstancesTransforms(0,Current,Previous","SetHasPerInstancePrevTransforms(true)","source_branch_release=0","ground_stock_mutation=0"):
   self.assertIn(t,C)
  self.assertNotIn("GetCamera",C)
  self.assertIn("StudioRun->DetachedPetals.End(*this)",W)
if __name__=="__main__":unittest.main()
