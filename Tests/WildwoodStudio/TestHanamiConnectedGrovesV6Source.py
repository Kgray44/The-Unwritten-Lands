from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2];D=ROOT/"Source/UnwrittenLands/WildwoodStudio"
class TestV6(unittest.TestCase):
 def test_same_geography_distinct_scope(self):
  m=(D/"HanamiMappedBiome.h").read_text(encoding="utf8");r=(D/"StudioRoute.h").read_text(encoding="utf8");w=(D/"StudioWorld.cpp").read_text(encoding="utf8")
  self.assertIn('AuthorRosewaterRootedMicrocells(Terrain,A,L,Surface)',m);self.assertIn('Base->Name="rosewater-hollow-v6"',m)
  self.assertIn('HanamiMappedV6Requested()&&(HanamiMappedV2Requested()||HanamiMappedV3Requested()||HanamiMappedV4Requested()||HanamiMappedV5Requested())',r);self.assertIn('StudioHanamiMappedV6=',r)
  self.assertIn('YoshinoConnectedGroves=WildwoodStudio::HanamiMappedV6Requested()',w)
 def test_real_support_and_spacing(self):
  s=(D/"ForestArt.h").read_text(encoding="utf8")
  for v in ('Cell=7.,Sub=3.5,Spacing=7.5','CherrySeat(X,Y,H)','CherrySeat(X+DX,Y+DY,Q)','if(Neighbors>=2)','!Safe(Q,.60,1.9)','if(!Accept(P))continue','PhysicalConflict(P,Q)','YoshinoLandmark&&metrics->Yoshino'):
   self.assertIn(v,s)
  f=(ROOT/"Tests/WildwoodStudio/HanamiRosewaterConnectedGrovesV6.cpp").read_text(encoding="utf8")
  for v in ('DistrictFraction>=.30','DistrictFraction<=.45','TotalCherry>=120','CoreDistricts>=3','LargeGroves>=3','Island.Cherry>=1','Landmark&&Unique>=500&&Conflict==0&&MinCherry>=7.5','Previous.Seed(T.Seed)==Population.Seed(T.Seed)','CorrectSeat(P.X,P.Y,S)'):
   self.assertIn(v,f)
if __name__=="__main__":unittest.main()
