from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2];D=ROOT/"Source/UnwrittenLands/WildwoodStudio"
class TestV5(unittest.TestCase):
 def test_scope(self):
  m=(D/"HanamiMappedBiome.h").read_text(encoding="utf8");r=(D/"StudioRoute.h").read_text(encoding="utf8");w=(D/"StudioWorld.cpp").read_text(encoding="utf8");p=(D/"StudioBiomePopulation.h").read_text(encoding="utf8")
  self.assertIn('AuthorRosewaterRootedSignature(Terrain,A,L,Surface)',m);self.assertIn('Base->Name="rosewater-hollow-v5"',m)
  self.assertIn('StudioHanamiMappedV5=',r);self.assertIn('HanamiMappedV5Requested()&&(HanamiMappedV2Requested()||HanamiMappedV3Requested()||HanamiMappedV4Requested())',r)
  self.assertIn('YoshinoRootedMicrocells=WildwoodStudio::HanamiMappedV5Requested()',w);self.assertIn('MapSeedKey=*Id',p)
 def test_canonical_reservation(self):
  s=(D/"ForestArt.h").read_text(encoding="utf8")
  for v in ("Cell=7.,Sub=3.5,Spacing=7.5","!metrics->YoshinoRootedMicrocells","CherrySeat(X,Y,H)","if(!Accept(P))continue","for(unsigned Colour=0;Colour<4","Cell*Cell/(canopyStep*canopyStep)","if(Options.empty())continue","PhysicalConflict(P,Q)","YoshinoLandmark&&metrics->Yoshino"):
   self.assertIn(v,s)
 def test_fixture(self):
  f=(ROOT/"Tests/WildwoodStudio/HanamiRosewaterRootedMicrocellV5.cpp").read_text(encoding="utf8")
  for v in ("DistrictFraction>=.30","DistrictFraction<=.45","TotalCherry>=120","CoreDistricts>=3","LargeGroves>=3","Island.Cherry>=1","Landmark&&Unique>=500&&Conflict==0&&MinCherry>=7.5","Previous.Seed(T.Seed)==Population.Seed(T.Seed)","CorrectSeat(P.X,P.Y,S)"):
   self.assertIn(v,f)
if __name__=="__main__":unittest.main()
