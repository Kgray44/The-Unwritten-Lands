from pathlib import Path
import unittest
B=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
class Contract(unittest.TestCase):
 def test_no_pawn_lease_cleared_before_return(self):
  s=(B/'WildwoodStudio/StudioWorld.cpp').read_text().split('void AIsland::AdvanceStudio(float Delta)',1)[1];self.assertLess(s.index('AdvanceVendorInteraction(*this)'),s.index('if(!Walker)return'));self.assertIn('VendorGrassTrial.AdvanceInteraction()', (B/'WildwoodStudio/StudioBermudaTrialNative.h').read_text());self.assertNotIn('InteractionLease.Advance()', (B/'WildwoodStudio/StudioVendorGrassTrialNative.cpp').read_text())
 def test_private_route_before_required_character(self):
  s=(B/'UI/WayfinderStudioCoverageReview.cpp').read_text();x=s.index('StudioClovirenLifecycleWitness"');self.assertLess(x,s.index('auto* Walker=PC->GetCharacter()'));self.assertIn('WayfinderTest-Studio-Coverage-Bermuda-VendorGrassDense-Interaction-',s);self.assertIn('StudioVendorGrassPlayerInteraction',s);self.assertIn('ReviewedV2Requested()',s[x:x+1600]);self.assertIn('Witness.Step(*Session->Island()',s)
 def test_native_box_valid_byte(self):
  s=(B/'WildwoodStudio/StudioVendorGrassTrialNative.cpp').read_text();self.assertIn('return Out.Bounds.IsValid!=0;',s);self.assertNotIn('return Out.Bounds.IsValid;',s)
 def test_native_pointer_and_name(self):
  s=(B/'UI/StudioClovirenLifecycleWitness.h').read_text();self.assertIn('PC.PlayerCameraManager.Get()',s);self.assertIn('const FVector SeatDirection=',s);self.assertNotIn('const FVector Direction=Site.GetActorTransform()',s)
 def test_real_not_injected(self):
  s=(B/'UI/StudioClovirenLifecycleWitness.h').read_text();self.assertIn('PC.UnPossess()',s);self.assertIn('PC.Possess(C)',s);self.assertIn('StudioCoverageSeat',s);self.assertIn('IsMovingOnGround()',s);self.assertIn('actual_shared_wind_not_held',s);self.assertIn('P.Actual.Equals(Patch.Actual,.001)',s);self.assertIn('ProjectWorldLocationToScreen',s);self.assertNotIn('SetVectorParameterValue',s);self.assertNotIn('SetScalarParameterValue',s);self.assertIn('original_player_restored',s)
if __name__=='__main__':unittest.main()
