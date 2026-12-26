"""Structural source-only regression for the separate explicit visual cohort."""
from pathlib import Path
import unittest,subprocess
ROOT=Path(__file__).resolve().parents[2]
W=ROOT/'Source/UnwrittenLands/WildwoodStudio'
def read_source(name):
 p=W/name
 return p.read_text() if p.is_file() else subprocess.check_output(['git','-C',str(ROOT),'show','HEAD:'+p.relative_to(ROOT).as_posix()],text=True)
class CoherentShoreScope(unittest.TestCase):
 def test_central(self):
  x=read_source('StudioHanamiPreview02Native.cpp')
  for token in ('StudioHanamiPreview02BankCutbanks','StudioHanamiPreview02ArtCoherentOpenSubstrate','StudioHanamiShoreDepositBands','StudioHanamiWildGrassLowSward'):
   self.assertIn('TEXT("'+token+'")',x)
   self.assertIn('Seen.Contains(TEXT("'+token.lower()+'"))!=CoherentShoreNamed',x)
  self.assertIn('GeomorphNamed=BaseGeomorphNamed||CoherentShoreNamed',x)
  self.assertIn('||BaseGeomorphNamed;',x)
  self.assertIn('||Small008Named||CoherentShoreNamed;',x)
 def test_actual_mesh_bind(self):
  x=read_source('StudioWorld.cpp')
  self.assertLess(x.index('HanamiBankCutbanksNative::Prepare'),x.index('HanamiGroundMicroGeometry::Apply'))
  self.assertLess(x.index('ValidateAdaptiveCollision(Run,Plan,*Surface)'),x.index('HanamiBankCutbanksNative::Validate'))
  y=read_source('StudioHanamiBankCutbanksNative.cpp')
  self.assertIn('Hit.GetComponent()!=&Surface',y)
  self.assertIn('actual_shared_collision=1',y)
  self.assertIn('W.Transects.size()!=99',y)
 def test_water_and_shore(self):
  x=read_source('StudioHanamiArtWater.h')
  self.assertIn('OpenSoil-ShoreBands-LowSward-r01',x)
  self.assertIn('StudioHanamiPreview02BankCutbanks',x)
  self.assertIn('StudioHanamiShoreDepositBands',x)
  y=read_source('StudioRiverDryNative.cpp')
  self.assertIn('Contains(TEXT("-ShoreBands-")',y)
if __name__=='__main__':unittest.main()
