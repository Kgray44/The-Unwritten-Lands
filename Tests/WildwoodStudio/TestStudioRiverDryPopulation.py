import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class DryPopulation(unittest.TestCase):
 def test_private_fail_closed(self):
  a=(R/'StudioRiverRockApproval.h').read_text(encoding='utf-8-sig')
  n=(R/'StudioRiverDryNative.cpp').read_text(encoding='utf-8-sig')
  self.assertIn('Enabled=false',a);self.assertIn('QualifiedModels=0',a);self.assertIn('OpenSheetOpticalEnabled=false',a)
  for x in ('!RiverRockApproval::Enabled','MatchFile(Receipt','MatchFile(Columns','ACTUAL_SOLID_COLUMNS_OPTICALLY_REVIEWED_DRY','ACTUAL_OPEN_SHEET_OPTICALLY_REVIEWED_DRY','StudioRiverRockOpenNativeOptical.json','C.Upper-C.Lower<=.0001','Difference>.01000001','Interior<24','MakeFromXY','DesiredPose','GetMeshDescription(0)','Mesh->GetNumTriangles(0)!=RenderTriangles','Surface.LineTraceComponent','NoCollision','SetCanEverAffectNavigation(false)','SamePlan','Owner.RemoveInstanceComponent'):
   self.assertIn(x,n)
 def test_real_owner_and_safe_scope(self):
  n=(R/'StudioWorld.cpp').read_text(encoding='utf-8-sig')
  for x in ('Run.RiverDry.Begin','Run.RiverDry.Remember','Run.RiverDry.Forget','Run.RiverDry.Advance','StudioRun->RiverDry.End'):self.assertIn(x,n)
  p=(R/'StudioRiverDryPopulation.h').read_text(encoding='utf-8-sig')
  for x in ('DryTileCap=2','DryResidentTileCap=9','Q.Wet||Q.Channel','Crest>.10','Radius>3.8','P.Radius','Seed^','OpticalReview','FullNativeGeometry','DrySupportReview','OpenSheetReview','SeatOpenGravel','Id<=3'):self.assertIn(x,p)
  scope=(R/'StudioRoute.h').read_text(encoding='utf-8-sig');self.assertIn('RiverRockDryCommandScope()',scope);self.assertIn('WayfinderTest-Studio-Coverage-RiverRockDry-',scope)
if __name__=='__main__':unittest.main()
