from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class DepositNative(unittest.TestCase):
 def test_actual_accepted_only(self):
  c=(R/'StudioHanamiSpringCarpetNative.h').read_text()
  self.assertIn('if(CaptureDepositSeats)W.Accepted.push_back(G)',c)
  self.assertIn('W.Accepted.size()!=W.Actual',c)
  s=(R/'StudioHanamiPetalGroundNative.h').read_text()
  self.assertIn('Pending->CarpetWork.Accepted',s);self.assertIn('Pending->CarpetWork.Actual',s)
  self.assertIn('DepositMask.Submit(MoveTemp(*Mask)',s)
  self.assertIn('Pending->CarpetComplete&&!Pending->DepositSubmitted',s)
  self.assertIn('job.DepositObstacles=MoveTemp(Obstacles)',s)
  self.assertIn('if(DepositPlanning.IsValid())DepositDiscarded=true',s)
  self.assertIn('if(DepositPlanning.IsValid()&&!DepositPlanning.IsReady())return',s)
  self.assertIn('if(!ReviewedNativeDerivative||!Active||!Carpet.Active',s)
 def test_bounded_upload_owner(self):
  s=(R/'StudioHanamiPetalDepositMaskNative.h').read_text()
  for token in ('Side=4096','PF_G8','TileBytes=TilePixels*TilePixels','UpdateTextureRegions(0,1','[Upload](uint8*','!Fence.IsFenceComplete()','QueueLimit=2*ResidentCap+2','NativeCount!=Actual.AcceptedGroups','Region((K.X+HalfTiles)*TilePixels','if(Pending.IsSet())Fence.Wait(); // teardown only','StudioPetalDepositActive'),:
   self.assertTrue(all(x in s for x in token))
  self.assertIn('DefaultMask.Get()',s)
if __name__=='__main__':unittest.main()
