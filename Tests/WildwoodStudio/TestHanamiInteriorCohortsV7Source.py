from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2];D=ROOT/"Source/UnwrittenLands/WildwoodStudio"
class V7(unittest.TestCase):
 def test_same_map_core_only(self):
  m=(D/"HanamiMappedBiome.h").read_text(encoding="utf8");p=(D/"StudioBiomePopulation.h").read_text(encoding="utf8");r=(D/"StudioRoute.h").read_text(encoding="utf8");f=(D/"ForestArt.h").read_text(encoding="utf8")
  self.assertIn('AuthorRosewaterConnectedGroves(Terrain,A,L,Surface)',m);self.assertIn('Base->Name="rosewater-hollow-v7"',m)
  self.assertIn('Intent-.67',p);self.assertIn('YoshinoInteriorCohorts&&B.SignatureDistrictInterior>.67',f)
  self.assertIn('if(Neighbors>=2)',f);self.assertIn('CherrySeat(X+DX,Y+DY,Q)',f);self.assertIn('Spacing=7.5',f);self.assertIn('StudioHanamiMappedV7=',r)
  s=(ROOT/"Tests/WildwoodStudio/HanamiRosewaterInteriorCohortsV7.cpp").read_text(encoding="utf8")
  for v in ('Unique>=(Seed32?723u:726u)','TotalCherry>=(Seed32?296u:305u)','Background.Spruce+Background.Aspen>=(Seed32?232u:273u)','CoreDistricts>=3','LargeGroves>=3','MinCherry>=7.5','Conflict==0','Landmark&&','Previous.Seed(T.Seed)==Population.Seed(T.Seed)'):
   self.assertIn(v,s)
if __name__=="__main__":unittest.main()
