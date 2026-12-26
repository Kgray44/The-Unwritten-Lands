from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class Source(unittest.TestCase):
 def read(self,n):return (R/n).read_text(encoding="utf8")
 def test_real_owner(self):
  a=self.read("StudioAdaptiveField.h");w=self.read("StudioWorld.cpp");m=self.read("StudioHanamiPhysicalGroundRelief.h")
  self.assertIn("PhysicalMeso::Prepare(New,*Meso,Classify",a)
  self.assertLess(a.index("PhysicalMeso::Prepare"),a.index("New.ClassifyHabitat(Classify)"))
  self.assertIn("target[k]+=(*meso)[k]",m);self.assertIn("mesh.ApplyDryRockRelief",m)
  self.assertLess(w.index("ReadPhysicalMeso(*ForestSoil"),w.index("CreateMeshSection_LinearColor(0,Pos,Triangles"))
  self.assertIn("physical_shared_collision=1 fixed_world_mesh=1 role_prior_not_gpu_weight=1",w)
 def test_private_scope(self):
  r=self.read("StudioRoute.h");n=self.read("StudioHanamiWholeFloorNative.h")
  self.assertIn('!WholeFloor||WholeFloorValue!=TEXT("control")',r)
  self.assertIn("!Private::Approved||base.GetPathName()!=HanamiSpringFloorMaster",n)
  self.assertIn("ExactFile(raw,Private::FieldSHA1)",n);self.assertIn("Private::BaseSHA1",n)
 def test_geometry_safety(self):
  m=self.read("HanamiPhysicalMeso.h")
  for q in ("MaxM=.04,MaxGrade=.10","Pitch{{.25,.50,1.}}","locked[k]","q.DrainageM<10.f","footprint[k]>.5","role<weights.size()","std::min(MaxM,fade*add)"):
   self.assertIn(q,m)
if __name__=="__main__":unittest.main()
