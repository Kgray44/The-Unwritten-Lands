from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
class DirectKeyStudy(unittest.TestCase):
 def test_only_existing_direct_key_intensity_changes(self):
  s=(ROOT/'WildwoodStudio/StudioLightingStudy.cpp').read_text();f=s.split('if(FParse::Param(FCommandLine::Get(),TEXT("StudioDirectKeyWitness"))',1)[1].split('if(!FParse::Param(FCommandLine::Get(),TEXT("StudioReferenceKey")))return true;',1)[0]
  for value in ('!Diagnostic||LocalPlayable','StudioMaterialMatched','StudioGroundWeightsA','StudioGroundWeightsB','StudioHighlightContrastWitness','StudioReferenceKey','StudioFixedEV=','-4.614979f','B.Intensity,8.f','B.SkyIntensity,1.f','B.Kelvin,4900.f','Sky->IsRealTimeCaptureEnabled()','B.Intensity=6.f;Sun->SetIntensity(B.Intensity)','captured_sky_unlocked=1'):
   self.assertIn(value,f)
  for bad in ('Sky->SetIntensity','Sun->SetTemperature','Sun->SetWorldRotation','SetVolumetricFog','AutoExposureBias=','ColorSaturation','SetColor','SetCastShadow'):
   self.assertNotIn(bad,f)
  end=s.split('void FStudioReferenceKey::End',1)[1];self.assertIn('B.Intensity=DirectKeyOriginalBase',end);self.assertIn('Sun->SetIntensity(DirectKeyOriginalActual)',end);self.assertIn('B.Intensity,6.f',end)
  self.assertIn('STUDIO_DIRECT_KEY_STAGE',s)
 def test_shaft_view_uses_existing_unique_key_and_restores(self):
  t=(ROOT/'UI/WayfinderStudioCoverageReview.cpp').read_text();f=t.split('case 210:',1)[1].split('case 100:',1)[0]
  for token in ('TActorIterator<ADirectionalLight>','IsUsedAsAtmosphereSunLight()','if(KeyLight)return Fail','bCastVolumetricShadow','(-KeyLight->GetForwardVector()).Rotation()','PC->SetControlRotation(DirectShaftAim)','IsCaptureReady(TEXT("Shaft"))','Shot(TEXT("Shaft"))','PC->SetControlRotation(FRotator(-4,Anchor.LookYaw,0))'):
   self.assertIn(token,f)
  self.assertNotIn('SpawnActor',f);self.assertNotIn('TeleportTo',f)
  route=(ROOT/'WildwoodStudio/StudioRoute.h').read_text();self.assertIn('TEXT("StudioDirectKeyWitness"),TEXT("StudioDirectKeyTrial")',route)
if __name__=='__main__':unittest.main()
