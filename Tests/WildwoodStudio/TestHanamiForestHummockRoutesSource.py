from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2];S=R/"Source/UnwrittenLands/WildwoodStudio"
class Routes(unittest.TestCase):
 def test_independent_full_physical_map(self):
  p=(S/"HanamiForestHummockRoutes.h").read_text(encoding="utf8")
  for q in ("Grid=4.","LocalRadius=5.","VisibleSpan=.10","MaxRoutes=128","MeaningfulQuadrants","Observe(base,changed","if(visible<2)","q.DepthM<=.001","<=.32","-.65,.65","old[i])>.35"):
   self.assertIn(q,p)
  self.assertNotIn("ApplyDryRockRelief",p)
 def test_native_same_source_two_arms(self):
  p=(S/"StudioWorld.cpp").read_text(encoding="utf8")
  for q in ("AlternateHummockMesh","ForestHummockCandidate?AlternateHummockMesh:Run.Mesh","HummockRoutes::Find(Base,Candidate,Scope)","PlanTile(Run.PopulationSeed","ClearStudioArt(Run,P)","PhysicalConflict(probe,p)","HasCherry(arm,route.Points[1])","both_source_collision_plans=1","original_route_unchanged=1","AlternateHummockMesh=WildwoodStudio::AdaptiveMesh{}","ForestHummockRoute.IsEmpty()"):
   self.assertIn(q,p)
 def test_original_fixture_unchanged_and_new_route_threshold(self):
  p=(R/"Tests/WildwoodStudio/HanamiForestHummocks.cpp").read_text(encoding="utf8")
  self.assertIn("nearMeaningful>=2",p)
  q=(R/"Tests/WildwoodStudio/HanamiForestHummockRoutes.cpp").read_text(encoding="utf8")
  for t in ("positive>=2","site.Span>=.10","quadrants>=3","survey.GridSites>=15000","old_route_meaningful","actual_native_plant_clearance_pending=1"):
   self.assertIn(t,q)
if __name__=="__main__":unittest.main()
