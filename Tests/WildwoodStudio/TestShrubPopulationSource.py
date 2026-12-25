import unittest
from pathlib import Path
from ShrubPopulationEvidence import inspect
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
class TestShrubPopulationSource(unittest.TestCase):
 def test_scope_and_exact_asset_provenance(self):
  s=(R/'WildwoodStudio/StudioShrubPopulationNative.cpp').read_text()
  for x in ('StudioShrubPopulationPrivate.h','Variant!=0','NativeReceiptSHA1','OpticalReviewSHA1','PopulationReceiptSHA1','VerifyPrivateAssets(Owner)','Admission.Mask()==1','WayfinderTest-Studio-Coverage-ShrubPopulation-','LocalPreviewRequested()','Allowed.ContainsByPredicate'):self.assertIn(x,s)
  self.assertIn('StudioShrubPopulationTrial',(R/'WildwoodStudio/StudioRoute.h').read_text())
 def test_actual_batched_rooted_seat_and_retirement(self):
  s=(R/'WildwoodStudio/StudioShrubPopulationNative.cpp').read_text()
  for x in ('UHierarchicalInstancedStaticMeshComponent','SetCollisionEnabled(ECollisionEnabled::NoCollision)','SetCollisionResponseToAllChannels(ECR_Ignore)','SetGenerateOverlapEvents(false)','SetCanEverAffectNavigation(false)','SetSimulatePhysics(false)','SetCustomPrimitiveDataFloat(20+I','GetInstanceTransform(Index,Actual,true)','OverlapMultiByObjectType','query_equal=1','OrdinaryCount+unsigned(Seats.Num())>320','Seats.Num()>int32(PerTile)','FrozenSeats.FindOrAdd(Key)=Seats','RemoveInstanceComponent'):self.assertIn(x,s)
  w=(R/'WildwoodStudio/StudioWorld.cpp').read_text()
  for x in ('Run.ShrubPopulation.Begin','StudioRun->ShrubPopulation.End','StudioShrubRootSeat(XY,0,Walker,Root)','Population.FrozenSeats.Find(K)','frozen reentry root changed','Run.ShrubPopulation.Tiles.Find(N)','Population.Native,Spare,HabitatSample,Clear,true','RadiusFromFocus(Pair.Key)>1','STUDIO_SHRUB_POPULATION_MISSING','Run.NearTiles.Contains(H)&&Run.CanopyTiles.Contains(H)'):self.assertIn(x,w)
  self.assertIn('ShrubPopulation::Scope(Owner,ShrubDir)',(R/'WildwoodStudio/ForestArtNative.cpp').read_text())
 def test_strict_synthetic_parser_accounting(self):
  # Synthetic accounting only: deliberately not an actual native render.
  from ShrubPopulationEvidence import SCENES
  head='STUDIO_SHRUB_POPULATION_ADMITTED mask=1 variant=0 actual_graph=1 default=0 release=0 native_sha256=n optical_sha256=o'
  instance='STUDIO_SHRUB_POPULATION_INSTANCE tile=0,0 id=abcd variant=0 root_m=0.5,0.5 seated_root_cm=50,50,30 source=/Game/X/SM_shrub_03_a.SM_shrub_03_a material=/Game/X/M_shrub_03_RootWind.M_shrub_03_RootWind cpd=-0.18257150,40.27838144,-0.16823190,-0.00429280 root_error_cm=0 basal_support=6 ring_support=8 query_equal=1 collision=0 nav=0 wpo=1 scale=1 yaw=0'
  def tile(x,y):
   inhabited=(x,y)==(0,0)
   return f'STUDIO_SHRUB_POPULATION_TILE tile={x},{y} count={int(inhabited)} ids={"abcd" if inhabited else "0"} canonical_near=40 budget=320 edge=0 actual_registered=1 component_registered={int(inhabited)} visual_only=1 release=0'
  habitat='STUDIO_SHRUB_POPULATION_HABITAT tile=0,0 id=abcd root_m=0.5,0.5 valid=1 wet=0 channel=0 depth_m=0 slope=.1 moisture=.62 exposure=.55 canopy=.48 rock=.1 drainage=8 arrival_distance=40'
  resident='STUDIO_SHRUB_POPULATION_RESIDENT focus=0,0 xy_m=0,0 tiles=9 instances=1'
  retire='STUDIO_SHRUB_POPULATION_RETIRE tile=0,0 count=1 ids=abcd'
  lines=[head,habitat,instance,tile(0,0)]+[tile(x,y) for y in range(-1,2) for x in range(-1,2) if (x,y)!=(0,0)]+[retire,habitat,instance,tile(0,0),resident]+[f'STUDIO_COVERAGE_SEAT_RESIDENCY scene={s} actual_seat_m=0,0' for s in SCENES]
  good='\n'.join(lines);self.assertEqual(inspect(good,'n','o')['unique_registered'],1)
  for bad in (good.replace('variant=0 root_m','variant=1 root_m'),good.replace('query_equal=1','query_equal=0'),good.replace('canonical_near=40','canonical_near=320'),good.replace(retire,''),good.replace('scene=PondOutlet','scene=Other'),good.replace('ids=abcd','ids=bad',1)):
   with self.assertRaises(ValueError):inspect(bad,'n','o')
 def test_population_private_scope_union(self):
  for name in ("StudioRoute.h","StudioBermudaTrialNative.cpp","StudioGroundNative.cpp","StudioSSSTrial.h","StudioShrubOpticalNative.cpp"):
   self.assertIn('TEXT("StudioShrubPopulationTrial")',(R/"WildwoodStudio"/name).read_text())
  self.assertNotIn('TEXT("StudioShrubPopulationTrial")',(R/"WildwoodStudio/StudioReviewedPreviewNative.cpp").read_text())
 def test_failure_not_admission(self):
  for raw in ('','STUDIO_SHRUB_POPULATION_FAIL reason=seat','STUDIO_SHRUB_POPULATION_ADMITTED mask=2 variant=1 actual_graph=1 default=0 release=0 native_sha256=n optical_sha256=o'):
   with self.assertRaises(ValueError):inspect(raw,'n','o')
if __name__=='__main__':unittest.main()
