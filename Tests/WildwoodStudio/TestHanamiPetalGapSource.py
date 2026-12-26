from pathlib import Path
import unittest
class PetalGapSource(unittest.TestCase):
 def test_exact_opt_in_and_shared_owner(self):
  root=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
  p=(root/"HanamiBloomPockets.h").read_text();n=(root/"StudioHanamiPetalGroundNative.h").read_text();a=(root/"StudioHanamiPreview02Native.cpp").read_text()
  self.assertIn("MinSeparationM=.018,Pitch=.022",p)
  self.assertIn("GapPitch=.0195",p)
  self.assertIn("InitialSeasonReserve",p)
  self.assertIn("if(cover&&cover->Hidden(x,y))",p)
  self.assertIn("CoverField::MaxSnapshotRects",n)
  self.assertIn("Actual->GetInstanceTransform(Item.StaticIndex,Pose,true)",n)
  self.assertIn("actual_cover_bounds",n)
  self.assertIn("PetalGap!=PetalGapCandidateNamed",a)
  self.assertIn("wet_deposit=0 optical=0",n)
  self.assertIn("SeatLocal(Surface,Query,Pending->Key",n)
if __name__=="__main__":unittest.main()
