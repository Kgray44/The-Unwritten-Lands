from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class CrownFallSource(unittest.TestCase):
 def test_exact_registered_native_crown_source(self):
  s=(R/'StudioHanamiPetalGroundNative.h').read_text()
  for t in ('HanamiPreview02CrownFallUndercoat()', 'C->GetInstanceTransform(Item.SkinId,CrownPose,true)', 'Mesh->GetBounds()', 'LocalPose.TransformPosition(Bounds.Origin)', 'CrownFootprints.push_back', 'CrownFall::Build(K.X,K.Y,Accepted'):
   self.assertIn(t,s)
  s=(R/'HanamiCrownFallFloor.h').read_text()
  for t in ('DepositUndercoat::Build(tx,ty,nativeAccepted', '!c.ActualNative', 'Bloom::Dry(h)', 'cover.Hidden', '!Corner(x+1,y+1)', 'std::max(out->Pixels[i],q)', 'CrownOpportunity(px,py,crowns)', 'PatchM=3.2'):
   self.assertIn(t,s)
  self.assertIn('crown_weighted_m2=%.6f', (R/'StudioHanamiPetalDepositMaskNative.h').read_text())
if __name__=='__main__':unittest.main()
