"""Static source-only conditions; C++/native optical not implied."""
import unittest
from pathlib import Path
S=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class OrganicBeds(unittest.TestCase):
 def test_private_opt_in(self):
  n=(S/"StudioBermudaTrialNative.cpp").read_text()
  self.assertIn("if(OrganicBeds&&!MicroPacking)return false",n)
  self.assertIn("WayfinderTest-Studio-Coverage-Bermuda-Micro-Organic-",n)
  self.assertIn("StudioBermudaOrganicBeds",(S/"StudioRoute.h").read_text())
  self.assertIn("MicroData,true,Sample,Light,Patch,ClearPatch,ClearRoot",n)
  self.assertIn("STUDIO_BERMUDA_ORGANIC_BLOCK_ROLE",n)
 def test_mutual_private_scope_union(self):
  for path in ("StudioGroundNative.cpp","StudioShrubOpticalNative.cpp","StudioSSSTrial.h"):
   self.assertIn('TEXT("StudioBermudaOrganicBeds")',(S/path).read_text())
  self.assertNotIn('TEXT("StudioBermudaOrganicBeds")',(S/"StudioReviewedPreviewNative.cpp").read_text())
 def test_independent_shrub_selectors_excluded(self):
  for name in ("StudioBermudaTrialNative.cpp","StudioGroundNative.cpp","StudioSSSTrial.h"):
   source=(S/name).read_text()
   for flag in ("StudioShrubMotionBuffer","StudioShrubStemBearing","StudioShrubPrecisionFov"):
    self.assertIn('TEXT("'+flag+'=")',source)
    self.assertIn('TEXT("'+flag+'")',source)
 def test_root_geometry_and_budget(self):
  s=(S/"BermudaOrganicBeds.h").read_text()
  for token in ("PitchM=.25","MinRootSeparationM=.008","SourceCoreMaskedFraction=.402997","R.Local","A.BottomX","A.BottomY","Roots.Clears(Points)","Roots.Add(Points)","{TileUnits,TileTriangles,TileRoots}","FitAt(Part"):
   self.assertIn(token,s)
  self.assertIn("Probe(R.Local.X,R.Local.Y,true)",(S/"BermudaMicroPatch.h").read_text())
  self.assertIn("Probe(R.Local.BottomX,R.Local.BottomY,true)",(S/"BermudaMicroPatch.h").read_text())
 def test_habitat_field_not_random_draw(self):
  s=(S/"BermudaOrganicBeds.h").read_text()
  self.assertIn("BermudaSeat::Habitat(H,Light(X,Y,H),Patch(X,Y))",s)
  self.assertIn("if(!InBed(Weight,Field))",s)
  self.assertNotIn("Unit(Key^3ull)>Weight",s)
  self.assertIn("HardHabitatRejected",s)
  self.assertIn("BedFieldRejected",s)
if __name__=="__main__":unittest.main()
