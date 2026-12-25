"""Source-only opt-in owner scope; native fixture/optical contact separately held."""
from pathlib import Path
import unittest
W=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class Contract(unittest.TestCase):
 def test_real_local_owner_and_idle(self):
  s=(W/'StudioClovirenInteractionLease.h').read_text();self.assertIn('GetParameterCollectionInstance(Collection)',s);self.assertIn('GetLocalPlayers().Num()!=1',s);self.assertIn('NM_Standalone',s);self.assertIn('IsMovingOnGround()',s);self.assertIn('GetScaledCapsuleHalfHeight()',s);self.assertNotIn('GetCameraLocation',s);self.assertNotIn('SetScalarParameterValue',s);self.assertIn('10000000.f',s)
 def test_conflict_and_restore(self):
  s=(W/'StudioClovirenInteractionLease.h').read_text();self.assertIn('!Current.Equals(Last,.0001f)',s);self.assertIn('Current.Equals(Prior,.0001f)',s);self.assertIn('World.Reset();Instance.Reset()',s);self.assertIn('optical_contact=0',s)
 def test_explicit_trial_only(self):
  s=(W/'StudioVendorGrassTrialNative.cpp').read_text();self.assertLess(s.index('FileMatches(Dir/Receipt'),s.index('StudioVendorGrassPlayerInteraction'));self.assertIn('InteractionLease.Active()||InteractionLease.Advance()', (W/'StudioVendorGrassTrialNative.h').read_text());self.assertIn('InteractionLease.End();Meshes.Reset()',s);self.assertIn('#if WITH_EDITOR && UE_BUILD_DEVELOPMENT',s)
if __name__=='__main__':unittest.main()
