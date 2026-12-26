from pathlib import Path
import runpy,unittest
R=Path(__file__).resolve().parents[2]
S=R/"Source/UnwrittenLands/WildwoodStudio"
class Source(unittest.TestCase):
 def read(self,n):return (S/n).read_text(encoding="utf8")
 def test_exact_original_author_source_triangles(self):
  a=runpy.run_path(str(R/"Tools/Verdant/Arbor/Litter.py"));p=self.read("HanamiDenseLitter.h")
  for n,c in a["HABITS"].items():
   if c==406:continue
   self.assertIn("{%d,%d,"%(c,len(a["model"](n,0).faces)),p)
 def test_opt_in_and_shared_owner(self):
  r=self.read("StudioRoute.h");w=self.read("StudioWorld.cpp");g=self.read("StudioGroundLifeNative.h")
  for q in ("StudioHanamiDenseLitter=","-DenseLitter-","StudioHanamiAsyncStreamPacing","StudioGroundLifeWitness","StudioHanamiCanonicalEye"):
   self.assertIn(q,r)
  self.assertIn("Run.GroundLife.Dense.Advance",w);self.assertIn("[State=&Run]",w);self.assertIn("GroundLife.Dense.Ready(*Stage,Log)",w)
  self.assertIn("Dense.ContactSeat",g);self.assertIn("Dense.AddContactGroups",g);self.assertIn("Dense.RememberSettled",g)
 def test_native_bounded_actual_seats(self):
  p=self.read("StudioHanamiDenseLitterNative.h");a=self.read("ForestArtNative.cpp")
  for q in ("Async(EAsyncExecution::ThreadPool","SeatPerSlice=12","ResidentCap","GetNumTriangles(0)","GetNumLODs()!=4","LineTraceComponent","GetInstanceTransform","SetCollisionEnabled(ECollisionEnabled::NoCollision)","SetCullDistances(base?1000:550","SetVisibility(false)","SetVisibility(true)","contact.ReleaseGroups","Wait()","actual_mature_root_adjacency=1"):
   self.assertIn(q,p)
  self.assertIn("CompleteDenseSeats",a);self.assertIn("Dense litter complete native seat halo roster mismatch",a)
 def test_no_uniform_or_unseated_stock(self):
  p=self.read("HanamiDenseLitter.h")
  for q in ("GroundLife::DriftHabitat","nearest>=8.","hanami<.25","TriangleCap","!Clear(c.X,c.Y,radius,blocked)","!Clear(c.X,c.Y,radius,accepted)","form->ReliefM*scale+.002","ProjectedM2","BaseCap"):
   self.assertIn(q,p)
 def test_union_scope_and_actual_collision_provenance(self):
  r=self.read("StudioRoute.h");p=self.read("StudioHanamiDenseLitterNative.h")
  scope=r[r.index("if(DenseLitterScope)"):r.index("FString WholeFloorValue;")]
  self.assertIn('TEXT("StudioHanamiYoshinoBCTrial")',scope);self.assertIn('TEXT("StudioOpenFieldOnly")',scope)
  self.assertIn('!seat.Component.IsValid()||!seat.Component->IsRegistered()',p)
  for token in ('IsRegistered()','IsQueryCollisionEnabled()','GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block','FCollisionQueryParams::DefaultQueryParam','center.GetComponent()!=&surface','hit.GetComponent()!=&surface','center.ImpactPoint.Z-world.Z)>1.5','center.ImpactNormal.Z<.90','hit.ImpactNormal.Z<.90','form->ReliefM*q.Scale+.002','k<8','DirectBlocking+=unsigned(hit.bBlockingHit)','STUDIO_HANAMI_DENSE_LITTER_SEAT_DIAGNOSTIC'):
   self.assertIn(token,p)
  self.assertNotIn('!center.bBlockingHit',p);self.assertNotIn('!hit.bBlockingHit',p)
  trace=p[p.index('static bool TracePose'):p.index('void Drop(')]
  self.assertIn('world+FVector(0,0,12),world-FVector(0,0,12)',trace)
  self.assertIn('probe+FVector(0,0,5),probe-FVector(0,0,5)',trace)
  self.assertEqual(trace.count('LineTraceComponent('),2)
  self.assertIn('TracePose(surface,item,pos,&w.Diagnostics)',p)
  self.assertIn('Surface->SetCollisionProfileName(TEXT("BlockAll"))',self.read('StudioWorld.cpp'))
if __name__=="__main__":unittest.main()
