import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
W=R/'WildwoodStudio'
def text(p):return p.read_text(encoding='utf8')
class NamedWater(unittest.TestCase):
 def test_group_only(self):
  n=text(W/'StudioHanamiPreview02Native.cpp');c=text(W/'StudioHanamiPreview02Contract.h')
  self.assertIn('GroupMode!=TEXT("transformation")||TransformationMenu',n)
  self.assertIn('Contains(TEXT("-NamedWater-"),ESearchCase::CaseSensitive)',n)
  self.assertIn('r.Requested==Composed&&r.ActualReviewed',c)
  self.assertIn('NamedWater&&Features==Transformation?',c)
 def test_real_source_and_contact(self):
  s=text(W/'StudioWorld.cpp');p=text(W/'HanamiNamedWaterSightline.h')
  self.assertIn('Layout.LakeCenter,Layout.FallsTop,Layout.FallsFoot,Layout.OutletSill',s)
  self.assertIn('View.WaterM.X,View.WaterM.Y',s)
  self.assertIn('!ActualWater.Valid',s)
  self.assertIn('FMath::Abs(ActualWater.MeanDepth-Wet.DepthM*100.)>1.5',s)
  self.assertIn('LineTraceSingleByChannel(Hit,EyeWorld,TargetWorld+FVector(0,0,3.)',s)
  self.assertIn('target.DepthM<=.025',p)
  self.assertIn('floor.HeightM+1.60',p)
 def test_actual_approach_and_raster(self):
  s=text(R/'UI/WayfinderStudioCoverageReview.cpp')
  s=s[s.index('if(PreviewGroupPhase==WildwoodStudio::HanamiPreview02::GroupPhase::NamedWater)'):]
  end=s.index('return Fail(TEXT("unexpected grouped terminal stage tick"))')
  s=s[:end]
  self.assertEqual(s.count('Walker->TeleportTo('),1)
  self.assertLess(s.index('Walker->TeleportTo('),s.index('GameKey(EKeys::W,true)'))
  self.assertIn('DryCorridor(NamedStart,NamedDirection,.20',s)
  self.assertIn('actual_along_cm=%.6f post_commit_relocations=0',s)
  self.assertIn('Along<100.||Along>250.',s)
  self.assertIn('NamedViewport->GetCurrentBufferVisualizationMode()==FName(TEXT("ShadingModel"))',s)
  self.assertIn('StudioHanamiNamedWater-%s-%s.png',s)
  self.assertIn('GFrameCounter<=NamedRequest',s)
  self.assertIn('optical_mask_review_pending=1',s)
if __name__=='__main__':unittest.main()
