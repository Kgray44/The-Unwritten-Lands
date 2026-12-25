import pathlib,unittest
ROOT=pathlib.Path(__file__).resolve().parents[2]
D=ROOT/"Source/UnwrittenLands/WildwoodStudio"
class TestV4(unittest.TestCase):
 def test_scope_and_v4_only(self):
  w=(D/"StudioWorld.cpp").read_text(encoding="utf8");r=(D/"StudioRoute.h").read_text(encoding="utf8");f=(D/"StudioBiomePopulation.h").read_text(encoding="utf8")
  self.assertIn('HanamiMappedV4Requested()',r);self.assertIn('HanamiMappedV4Requested()&&(HanamiMappedV2Requested()||HanamiMappedV3Requested())',r);self.assertIn('StudioHanamiMappedV4=',r)
  self.assertIn('AuthorRosewaterRootedSignature(Spec,Anchors,Layout,Sample)',w)
  self.assertIn('HanamiNative&&(WildwoodStudio::HanamiMappedV4Requested()||WildwoodStudio::HanamiMappedV5Requested()||WildwoodStudio::HanamiMappedV6Requested()||WildwoodStudio::HanamiMappedV7Requested())',w)
  self.assertIn('ExplicitRootedCompetition&&(In.Name!="rosewater-hollow-v4"',f)
  self.assertIn('Admitted/double(C.Hardwood)',f)
 def test_physical_root_admission(self):
  m=(D/"ForestArt.h").read_text(encoding="utf8")
  self.assertIn('Safe(H,.26,3.)',m);self.assertIn('std::abs(N.HeightM-H.HeightM)>.11',m);self.assertIn('std::max(cherryBase,s.Biome.Hardwood*core)',m)
  self.assertIn('YoshinoLandmark=false',m);self.assertIn('!Accept(P)',m);self.assertIn('PhysicalConflict(P,Landmark)',m)
  self.assertIn('std::hypot(P.X-Landmark.X,P.Y-Landmark.Y)<7.5',m)
 def test_same_strict_fixture_gates(self):
  f=(ROOT/"Tests/WildwoodStudio/HanamiRosewaterRootedSignatureV4.cpp").read_text(encoding="utf8")
  for s in ("DistrictFraction>=.30","DistrictFraction<=.45","TotalCherry>=120","CoreDistricts>=3","LargeGroves>=3","Island.Cherry>=1","Landmark&&","CorrectSeat(P.X,P.Y,S)","native=0 optical=0"):
   self.assertIn(s,f)
if __name__=="__main__":unittest.main()
