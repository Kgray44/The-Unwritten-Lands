from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2];S=R/"Source/UnwrittenLands/WildwoodStudio"
class Hummocks(unittest.TestCase):
 def test_source_physical_kernel_not_global_noise(self):
  p=(S/"HanamiForestHummocks.h").read_text(encoding="utf8")
  for q in ("MakeFeature","mesh.Query","ClassifySurface","MaxRise=.42,MaxCut=.24","Kernel","f.HX","CanopyPotential","RockPotential","Moisture","Dry(mesh.Query","FaceGrade","SignedVolumeM3","ApplyDryRockRelief"):
   self.assertIn(q,p)
  self.assertNotIn("Noise(",p)
 def test_shared_mesh_and_opt_in(self):
  a=(S/"StudioAdaptiveField.h").read_text(encoding="utf8");m=(S/"StudioAdaptiveMesh.h").read_text(encoding="utf8");w=(S/"StudioWorld.cpp").read_text(encoding="utf8");r=(S/"StudioRoute.h").read_text(encoding="utf8")
  self.assertLess(a.index("PhysicalGroundRelief::Apply("),a.index("ForestHummocks::Apply("));self.assertLess(a.index("ForestHummocks::Apply("),a.index("New.ClassifyHabitat("))
  self.assertIn("SignedForestReliefApplied",m);self.assertIn("ValidateAdaptiveCollision(Run,Plan,*Surface)",w);self.assertIn("STUDIO_HANAMI_FOREST_HUMMOCKS",w)
  for q in ("StudioHanamiForestHummocks=","-ForestHummocks-","StudioHanamiPhysicalGroundRelief","StudioHanamiAsyncStreamPacing","DenseLitterScope||WholeFloor"):
   self.assertIn(q,r)
 def test_actual_two_seed_fixture(self):
  p=(R/"Tests/WildwoodStudio/HanamiForestHummocks.cpp").read_text(encoding="utf8")
  for q in ("0x48414e414d493031","0x48414e414d493032","BuildWaterMesh","actual clipped water geometry unchanged","nearMeaningful>=2","ten>=1000","five>=1000","worstAdded","walk.Found"):
   self.assertIn(q,p)
if __name__=="__main__":unittest.main()
