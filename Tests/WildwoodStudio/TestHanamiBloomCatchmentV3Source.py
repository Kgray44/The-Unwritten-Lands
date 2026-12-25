from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
class BloomV3(unittest.TestCase):
 def test_v3_explicitly_distinct_from_v1_v2_and_ordinary(self):
  s=ROOT/'Source/UnwrittenLands/WildwoodStudio'
  n=(s/'HanamiMappedBiome.h').read_text();r=(s/'StudioRoute.h').read_text();w=(s/'StudioWorld.cpp').read_text()
  for x in ('AuthorRosewaterWholeMap(Terrain,A,Layout,Surface)','R.Name="rosewater-hollow-v3"','southern-flowering-riparian-groves','northern-flowering-groves','D.Accent={YoshinoLineage,.97','Meadow->InnerM=9.','F::Meadow','F::Marsh'):self.assertIn(x,n)
  self.assertIn('HanamiMappedV2Requested()&&HanamiMappedV3Requested()',r)
  self.assertIn('StudioHanamiMappedV3=',r)
  self.assertIn('Bloom?Unwritten::Hanami::AuthorRosewaterBloomCatchment',w)
 def test_exact_shared_physical_population_and_prominence_gates(self):
  t=(ROOT/'Tests/WildwoodStudio/HanamiRosewaterBloomCatchmentV3.cpp').read_text()
  for x in ('A::PlanTile(Population.Seed(T.Seed)','A::Owns(P,X,Y)','A::Safe(S,.60,1.9)','CorrectSeat(P.X,P.Y,S)','Clear(P)','TotalCherry>=120','DistrictFraction>=.30&&DistrictFraction<=.45','CoreShare>.60','CoreDistricts>=3','LargeGroves>=3','Open.size()>=20','DryLink(Sites[Open[At]],Sites[J])','Island.Cherry>=1','C.Spruce+C.Aspen>0','Grove.first>0&&Bank.first>0','actual_native_registered=0 optical_coverage=0'):self.assertIn(x,t)
if __name__=='__main__':unittest.main()
