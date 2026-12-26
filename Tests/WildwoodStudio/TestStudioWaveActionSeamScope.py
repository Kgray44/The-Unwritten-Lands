import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class Scope(unittest.TestCase):
 def test_typed_default_and_private_pin(self):
  n=(R/'StudioHanamiPreview02Native.cpp').read_text()
  self.assertIn('WaveSeam!=WaveSeamProfile||(WaveSeam&&(!HasMappedWave||!bFixtureProfile||!FApp::IsUnattended()||!SameDLL))',n)
  self.assertIn('FixtureLeaf.Contains(TEXT("-WaveSeam-"),ESearchCase::CaseSensitive)',n)
  self.assertIn('HasMappedWave&&(!HasLandscape||HasLandscapeGeo',n)
  m=(R/'StudioWaveActionMaterialScope.h').read_text()
  self.assertIn('SeamRequested()?TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterWaveActionSeam.',m)
  self.assertIn('TEXT("/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterWaveAction.M_WildwoodStudioInlandWaterWaveAction")',m)
  g=(R/'StudioWaveActionGpuNative.h').read_text()
  self.assertIn('WaveActionGpuPrivate::MaterialSHA1',g)
  self.assertIn('if(!WaveActionMaterialScope::SeamRequested())return true',g)
  self.assertIn('if(!MappedWaveNative::Requested()||!WaveActionSeamPrivate::Approved)return false',g)
  self.assertIn('WaveActionSeamPrivate::MaterialSHA1',g)
  self.assertIn('return false; // no independently authored/fresh/reviewed seam derivative',g)
  self.assertIn('MID.GetMaterial()->GetPathName()!=WaveActionMaterialScope::MaterialPath()',g)
  w=(R/'StudioWorld.cpp').read_text()
  self.assertIn('if(WildwoodStudio::WaveActionMaterialScope::SeamRequested()&&!MappedWaveTrial)return false',w)
  self.assertEqual(w.count('WildwoodStudio::WaveActionMaterialScope::MaterialPath()'),2)
if __name__=='__main__':unittest.main()
