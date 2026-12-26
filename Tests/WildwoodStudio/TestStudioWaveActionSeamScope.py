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
 def test_pre_wind_boundary_roster(self):
  q=(R.parent/'UI/WayfinderStudioCoverageReview.cpp').read_text()
  a=q.index('for(int32 Face=0;Face<4;++Face)for(int32 Along=0;Along<5;++Along)')
  b=q.index('STUDIO_MAPPED_WAVE_ENABLE',a)
  s=q[a:b]
  self.assertIn('for(double OffM:{-4.5,-2.,-.5,0.,.5,2.,4.5})',s)
  self.assertIn('ActualWet=Site->StudioGround',s)
  self.assertIn('ProjectWorldLocationToScreen',s)
  self.assertIn('STUDIO_MAPPED_WAVE_SEAM_SAMPLE',s)
  self.assertIn('actual_camera=1 material_seam=%d release=0',s)
  self.assertLess(s.index('STUDIO_MAPPED_WAVE_SEAM_SAMPLE'),s.index('WMapped::State.Enabled=true'))
if __name__=='__main__':unittest.main()
