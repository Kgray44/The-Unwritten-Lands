"""Structural source-only regression for the separate explicit visual cohort."""
from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
W=ROOT/'Source/UnwrittenLands/WildwoodStudio'
class CoherentShoreScope(unittest.TestCase):
 def test_central(self):
  x=(W/'StudioHanamiPreview02Native.cpp').read_text()
  for token in ('StudioHanamiPreview02BankCutbanks','StudioHanamiPreview02ArtCoherentOpenSubstrate','StudioHanamiShoreDepositBands'):
   self.assertIn('TEXT("'+token+'")',x)
   self.assertIn('Seen.Contains(TEXT("'+token.lower()+'"))!=CoherentShoreNamed',x)
  self.assertIn('GeomorphNamed=BaseGeomorphNamed||CoherentShoreNamed',x)
  self.assertIn('||BaseGeomorphNamed;',x)
  self.assertIn('||Small008Named||CoherentShoreNamed;',x)
 def test_actual_mesh_bind(self):
  x=(W/'StudioWorld.cpp').read_text()
  self.assertLess(x.index('HanamiBankCutbanksNative::Prepare'),x.index('HanamiGroundMicroGeometry::Apply'))
  self.assertLess(x.index('ValidateAdaptiveCollision(Run,Plan,*Surface)'),x.index('HanamiBankCutbanksNative::Validate'))
  y=(W/'StudioHanamiBankCutbanksNative.cpp').read_text()
  self.assertIn('Hit.GetComponent()!=&Surface',y)
  self.assertIn('actual_shared_collision=1',y)
  self.assertIn('W.Transects.size()!=99',y)
 def test_water_and_shore(self):
  x=(W/'StudioHanamiArtWater.h').read_text()
  self.assertIn('OpenSubstrate-ShoreBands-r01',x)
  self.assertIn('StudioHanamiPreview02BankCutbanks',x)
  self.assertIn('StudioHanamiShoreDepositBands',x)
  y=(W/'StudioRiverDryNative.cpp').read_text()
  self.assertIn('Contains(TEXT("-ShoreBands-")',y)
if __name__=='__main__':unittest.main()
