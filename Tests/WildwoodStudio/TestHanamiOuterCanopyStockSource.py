from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class Outer(unittest.TestCase):
 def test_same_owner_residual_stock(self):
  s=(R/"HanamiOuterCanopyStock.h").read_text()
  for q in ("PrimaryRadius=14","MaxOuterTiles=48","MaxOuterInstances=220","MaxOuterMature=144","OuterEndCullM-16.","!C.CompletePlan||!C.ExactNativeSources||!C.MeasuredFallback","ExistingDigest!=PlannedDigest","Change::RetainPrimary","Remaining.FallbackTriangles"):self.assertIn(q,s)
  self.assertNotIn("Camera",s)
  self.assertNotIn("BuildTile(",s)
 def test_native_single_owner_and_actual_cost(self):
  w=(R/"StudioWorld.cpp").read_text();n=(R/"ForestArtNative.cpp").read_text()
  for q in ("Run.OuterCanopyCosts","Run.OuterCanopyCommitted","Primary.FallbackTriangles/20","Primary.SourceTriangles/20","Run.PendingCanopy=Async","BuildArt(Owner,Surface,Run,K,true,&Prepared)","actual_same_source_owner=0","retained_same_owner=1 native_duplicate=0","STUDIO_HANAMI_OUTER_CANOPY_BANK_SITE"):self.assertIn(q,w)
  for q in ("Mature(Group.Kind)&&WildwoodStudio::HanamiOuterCanopyNative::Requested()","OuterCull?27000","OuterCull?35000","GetCullDistances(Begin,End)","FindObject<USkeletalMesh>(nullptr,*Path)","GetTotalFaces()","NumInputTriangles","FindObject<UStaticMesh>(nullptr,*Path)"):self.assertIn(q,n)
  self.assertNotIn("LoadObject",n[n.index("bool WildwoodStudio::HanamiOuterCanopyNative::Measure"):])
if __name__=="__main__":unittest.main()
