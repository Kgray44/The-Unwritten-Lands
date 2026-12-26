from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
W=R/"WildwoodStudio"
class NativeOpen(unittest.TestCase):
 def test_admission_and_selector(self):
  s=(W/"StudioHanamiArtOpenSubstrateScope.h").read_text()
  for q in ("HanamiLeafColor::Requested()","HanamiPreview02GroupedScope()","FApp::IsUnattended()","-OpenSubstrate-","HanamiArtOpenSubstratePrivate::Approved","ReceiptSHA1","ExactPaths","FSHA1"):self.assertIn(q,s)
  self.assertIn("Approved=false",(W/"StudioHanamiArtOpenSubstratePrivate.h").read_text())
  g=(W/"StudioGroundNative.cpp").read_text()
  for q in ('HanamiArtOpenSubstrateNative::VerifyPrivate()','StudioArtOpenSubstrateActive"),0.f','StudioArtOpenSubstrateActive"),1.f','HanamiArtOpenSubstrateNative::PetalMaster'):self.assertIn(q,g)
 def test_real_map_and_readback(self):
  w=(W/"StudioWorld.cpp").read_text()
  for q in ("ArtOpenSubstrate&&(!SubstrateRequested","HanamiArtOpenSubstrate::Meadow(MeadowSite)","if(ArtOpenSubstrate&&(V.NZ<.74f||V.Rock>.72f))FarUV.X=0.","STUDIO_HANAMI_ART_OPEN_SUBSTRATE scalar","OpenRead!=1.f","physical_roots_claim=0"):self.assertIn(q,w)
  self.assertIn("HanamiArtOpenSubstrateNative::Requested()&&Arm==1",(W/"StudioHanamiSpringFloorScope.h").read_text())
  u=(R/"UI/WayfinderStudioCoverageReview.cpp").read_text()
  self.assertIn("Active==1.f&&DepositReady&&OpenReady",u)
  self.assertIn("HanamiArtOpenSubstrateNative::PetalMaster",u)
if __name__=="__main__":unittest.main()
