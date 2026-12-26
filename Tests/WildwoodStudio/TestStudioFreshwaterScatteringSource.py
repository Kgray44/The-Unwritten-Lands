from pathlib import Path
import unittest
class Freshwater(unittest.TestCase):
 def test_exact_scope_and_invariant(self):
  r=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
  h=(r/'StudioHanamiArtWater.h').read_text();w=(r/'StudioWorld.cpp').read_text();p=(r/'StudioFreshwaterScattering.h').read_text()
  for s in ('StudioHanamiPreview02FreshwaterScattering','-FreshwaterScattering-','LowScattering&&!DielectricRequested()','Scatter.Equals(Color(Reference.ScatteringPerCm)','Scatter.Equals(Color(ScatteringExpected)','SetVectorParameterValue(TEXT("ScatterPerCm"),Color(ScatteringExpected))','absorption_unchanged=1','actual_chemistry=0','FMath::IsNearlyEqual(Phase,.12f','FMath::IsNearlyEqual(Bed,1.f'):
   self.assertIn(s,h)
  self.assertIn('FreshwaterScatteringRequested()&&(!ArtWater||!WildwoodStudio::HanamiArtWater::DielectricRequested())',w)
  self.assertIn('MolecularPerM={.00071,.0015,.0035}',p)
  self.assertIn('LowParticle550PerM=.005',p)
if __name__=='__main__':unittest.main()
