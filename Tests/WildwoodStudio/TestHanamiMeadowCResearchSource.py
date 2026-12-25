import pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[2];W=R/'Source/UnwrittenLands/WildwoodStudio'
class CResearch(unittest.TestCase):
 def test_actual_source_and_contact(self):
  f=(W/'ForestArtNative.cpp').read_text(encoding='utf8')
  for x in ('HanamiCResearchPrivate::ApprovedResearch','UE_ARRAY_COUNT(HanamiThe8FloorPrivate::Paths)!=42','StudioHanamiThe8CResearchReceipt.json','GetBoundingBox().Min.Equals(S->Min','S->SupportCount!=66','C research actual 66-point root support failed','Island->WindAt(Now)','continual_direction_not_qualified=1','world_motion_qualified=0'):
   self.assertIn(x,f)
  self.assertIn('amplitude_si_calibrated=0',f)
 def test_only_private_existing_v9_supplementary_root(self):
  s=(W/'ForestArt.h').read_text(encoding='utf8')
  for x in ('Metrics.HanamiThe8CResearch&&Accepted.size()>=12','auto P=Old.Item','P.The8CResearch=true','Reduced.push_back({P','C::Fits(H,P.X,P.Y,P.Yaw,sample)','Plan.HanamiV9CResearch'):
   self.assertIn(x,s)
  r=(W/'StudioRoute.h').read_text(encoding='utf8')
  self.assertIn('HanamiThe8CResearchScope',r);self.assertIn('-CResearch-',r)
if __name__=='__main__':unittest.main()
