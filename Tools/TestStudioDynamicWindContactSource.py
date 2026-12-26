from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]/"Source/UnwrittenLands/WildwoodStudio"
C=(R/"StudioDynamicWindContactStudyNative.h").read_text()
class ContactSource(unittest.TestCase):
 def test_native_real_capsule_only(self):
  for token in ('IsMovingOnGround()','GetScaledCapsuleRadius()','GetScaledCapsuleHalfHeight()','RegisterPushCapsule(P)','UpdatePushCapsule(Handle,P)','ReleasePushCapsule(Handle)','Handle.Generation','C0->GetSkinnedAsset()!=E.Key'):
   self.assertIn(token,C)
  self.assertNotIn('SetActorLocation',C)
  self.assertNotIn('SetWithCurrentPriority',C)
 def test_force_pool_explicit(self):
  for token in ('CV(TEXT("DynamicWind.Mode"))!=1','IsForceSimulationEnabled()','bOverrideMaxActiveInstances','bOverrideMinActiveInstances','GetUniqueAnimationCount(&Mesh)','ActualComponents.Num()!=Sources.Num()'):
   self.assertIn(token,C)
  self.assertNotIn('RegisterExternalVolume',C)
if __name__=="__main__":unittest.main()
