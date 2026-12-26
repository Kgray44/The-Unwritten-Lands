import unittest
from pathlib import Path
class PreparedGround(unittest.TestCase):
 def test_only_immutable_plan_moved(self):
  r=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
  w=(r/'StudioWorld.cpp').read_text(); g=(r/'StudioGroundLifeNative.h').read_text()
  h=w[w.index('PrepareStudioNearLitter(const'):w.index('bool BuildArt(')]
  self.assertNotIn('LineTrace',h);self.assertNotIn('RegisterComponent',h);self.assertNotIn('!Canopy',h)
  self.assertIn('WholePlan.Items',h);self.assertIn('ForestArt::FarLayer(P)',h)
  self.assertIn('PrepareStudioNearLitter(*State,Key,Result.Plan)',w)
  self.assertIn('!Prepared->GroundLitter.IsSet()',w)
  self.assertIn('Prepared?MoveTemp(*Prepared):PrepareLitter',g)
  self.assertIn('Surface.LineTraceComponent(Hit',g)
  self.assertIn('Batch->RegisterComponent()',g)
  self.assertIn('!Canopy&&WildwoodStudio::HanamiPreview02RichVisual()',w)
if __name__=='__main__':unittest.main()
