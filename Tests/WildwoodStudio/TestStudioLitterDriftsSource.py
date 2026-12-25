from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class Source(unittest.TestCase):
 def test_exact_source_scope(self):
    h=(ROOT/"StudioGroundLife.h").read_text()
    for term in ("DriftTileCap=30","DriftClusterCap=6","DriftConcavity","parent.Id","items.size()>=TileCap","form->ReliefM","prior.Id==id","DriftHabitat"):
      self.assertIn(term,h)
    self.assertIn("TileCap=96",h)
 def test_real_native_owner_and_optin(self):
    n=(ROOT/"StudioGroundLifeNative.h").read_text();w=(ROOT/"StudioWorld.cpp").read_text()
    self.assertIn('Drifts=Audit&&FParse::Param(Line,TEXT("StudioLitterDrifts"))',n)
    self.assertIn("Surface.LineTraceComponent(Footprint",n)
    self.assertIn("GroundContactLitter",n);self.assertIn("STUDIO_LITTER_DRIFT_INSTANCE",n);self.assertIn("STUDIO_LITTER_DRIFT_TILE",n)
    self.assertIn("DriftShelters.push_back({P.Id",w)
    self.assertIn("Run.GroundLife.BuildTile(Owner,*Physical,Key,Run.PopulationSeed,Sample,ClearLitter,DriftShelters,ClearDuff)",w)
    self.assertIn('TEXT("StudioLitterDrifts")',(ROOT/"StudioRoute.h").read_text())
if __name__=="__main__":unittest.main()
