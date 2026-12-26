"""Source contract: actual native rooted skeletal fern must not be mistaken for absent HISM."""
from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
class TestPetalGapSkinBounds(unittest.TestCase):
 def test_exact_two_primitive_readbacks(self):
  s=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioHanamiPetalGroundNative.h').read_text()
  self.assertIn('Static->GetInstanceTransform(Item.StaticIndex,Pose,true)',s)
  self.assertIn('Skin->GetInstanceTransform(Item.SkinId,Pose,true)',s)
  self.assertIn('SourceBounds=Asset->GetBounds().GetBox()',s)
  self.assertIn('FVector::Dist(Pose.TransformPosition(Item.SourceHeel),Item.InitialHeelWorld)<=.20',s)
  self.assertIn('SourceBounds.TransformBy(Pose.GetRelativeTransform(Frame))',s)
  self.assertIn('STUDIO_HANAMI_PETAL_GAP_SOURCE_HOLD',s)
  self.assertIn('actual_static_read=%u actual_skin_read=%u',s)
  self.assertIn('if(!SnapshotOK){UE_LOG',s)
  self.assertIn('Bloom::CoverField::MaxSnapshotRects',s)
if __name__=='__main__':unittest.main()