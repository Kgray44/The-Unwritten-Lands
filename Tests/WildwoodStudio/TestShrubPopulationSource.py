import unittest
from pathlib import Path
from ShrubPopulationEvidence import inspect_accounting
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
  for x in ('Run.ShrubPopulation.Begin','StudioRun->ShrubPopulation.End','StudioShrubRootSeat(XY,0,Walker,Root)','Population.FrozenSeats.Find(K)','frozen reentry root changed','Run.ShrubPopulation.Tiles.Find(N)','Population.Native,Spare,HabitatSample,Clear,true,&Opportunities','RadiusFromFocus(Pair.Key)>1','STUDIO_SHRUB_POPULATION_MISSING','Run.NearTiles.Contains(H)&&Run.CanopyTiles.Contains(H)'):self.assertIn(x,w)
  self.assertIn('ShrubPopulation::Scope(Owner,ShrubDir)',(R/'WildwoodStudio/ForestArtNative.cpp').read_text())
 def test_strict_synthetic_parser_accounting(self):
  # Synthetic accounting only: deliberately not an actual native render.
  from ShrubPopulationEvidence import SCENES
  head='STUDIO_SHRUB_POPULATION_ADMITTED mask=1 variant=0 actual_graph=1 default=0 release=0 native_sha256=n optical_sha256=o'
  instance='STUDIO_SHRUB_POPULATION_INSTANCE tile=0,0 id=abcd variant=0 root_m=0.5,0.5 seated_root_cm=50,50,30 source=/Game/X/SM_shrub_03_a.SM_shrub_03_a material=/Game/X/M_shrub_03_RootWind.M_shrub_03_RootWind cpd=-0.18257150,40.27838144,-0.16823190,-0.00429280 root_error_cm=0 basal_support=6 ring_support=8 query_equal=1 collision=0 nav=0 wpo=1 scale=1 yaw=0'
  def opportunity(x,y,reentry=False):
   a=int((x,y)==(0,0));return f'STUDIO_SHRUB_POPULATION_OPPORTUNITY tile={x},{y} sampled=64 habitat={a} variant_rejected=0 patch_rejected=0 fit_rejected=0 ranked={a} desired={a} support_rejected=0 physical_attempted={a} physical_rejected=0 accepted={a} untried=0 spare=280 edge=0 reentry={int(reentry)}'
  def tile(x,y):
   inhabited=(x,y)==(0,0)
   return f'STUDIO_SHRUB_POPULATION_TILE tile={x},{y} count={int(inhabited)} ids={"abcd" if inhabited else "0"} canonical_near=40 budget=320 edge=0 actual_registered=1 component_registered={int(inhabited)} visual_only=1 release=0'
  habitat='STUDIO_SHRUB_POPULATION_HABITAT tile=0,0 id=abcd root_m=0.5,0.5 valid=1 wet=0 channel=0 depth_m=0 slope=.1 moisture=.62 exposure=.55 canopy=.48 rock=.1 drainage=8 arrival_distance=40'
  resident='STUDIO_SHRUB_POPULATION_RESIDENT focus=0,0 xy_m=0,0 tiles=9 instances=1'
  retire='STUDIO_SHRUB_POPULATION_RETIRE tile=0,0 count=1 ids=abcd'
  lines=[head,opportunity(0,0),habitat,instance,tile(0,0)]+[row for y in range(-1,2) for x in range(-1,2) if (x,y)!=(0,0) for row in (opportunity(x,y),tile(x,y))]+[retire,opportunity(0,0,True),habitat,instance,tile(0,0),resident]+[f'STUDIO_COVERAGE_SEAT_RESIDENCY scene={s} actual_seat_m=0,0' for s in SCENES]
  good='\n'.join(lines);self.assertEqual(inspect_accounting(good,'n','o')['unique_registered'],1)
  for bad in (good.replace('variant=0 root_m','variant=1 root_m'),good.replace('query_equal=1','query_equal=0'),good.replace('canonical_near=40','canonical_near=320'),good.replace('physical_attempted=1','physical_attempted=25',1),good.replace(retire,''),good.replace('scene=PondOutlet','scene=Other'),good.replace('ids=abcd','ids=bad',1)):
   with self.assertRaises(ValueError):inspect_accounting(bad,'n','o')
 def test_population_private_scope_union(self):
  for name in ("StudioRoute.h","StudioBermudaTrialNative.cpp","StudioGroundNative.cpp","StudioSSSTrial.h","StudioShrubOpticalNative.cpp"):
   self.assertIn('TEXT("StudioShrubPopulationTrial")',(R/"WildwoodStudio"/name).read_text())
  self.assertNotIn('TEXT("StudioShrubPopulationTrial")',(R/"WildwoodStudio/StudioReviewedPreviewNative.cpp").read_text())
 def test_known_habitat_is_additional_actual_close(self):
  w=(R/'WildwoodStudio/StudioWorld.cpp').read_text();self.assertIn('AnchorM=FVector2D(88.,-100.)',w)
  for x in ('StudioShrubPopulationReadTarget','STUDIO_SHRUB_POPULATION_OPPORTUNITY','STUDIO_SHRUB_POPULATION_HABITAT_ANCHOR','StudioCoverageSeat(AnchorM,Ignore,Seat)'):self.assertIn(x,w)
  ui=(R/'UI/WayfinderStudioCoverageReview.cpp').read_text()
  for x in ('StudioShrubPopulationHabitat','StudioShrubPopulationTarget','STUDIO_SHRUB_POPULATION_HABITAT_CAPTURE','STUDIO_SHRUB_POPULATION_HABITAT_PASS','STUDIO_SHRUB_POPULATION_FRAMING_REJECT','StudioMacroClearView(Camera->GetCameraLocation(),W,ShrubPopId)','ShrubPopTriedSeats.Num()>=16'):self.assertIn(x,ui)
 def test_failure_not_admission(self):
  for raw in ('','STUDIO_SHRUB_POPULATION_FAIL reason=seat','STUDIO_SHRUB_POPULATION_ADMITTED mask=2 variant=1 actual_graph=1 default=0 release=0 native_sha256=n optical_sha256=o'):
   with self.assertRaises(ValueError):inspect_accounting(raw,'n','o')
if __name__=='__main__':unittest.main()
