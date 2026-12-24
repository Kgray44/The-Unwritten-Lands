import unittest
from pathlib import Path
BASE=Path(__file__).resolve().parents[3]/"Source/UnwrittenLands/WildwoodStudio"
class AdaptiveSourceTest(unittest.TestCase):
    def test_one_physical_surface_no_overlay(self):
        s=(BASE/"StudioWorld.cpp").read_text()
        self.assertEqual(s.count("Surface->CreateMeshSection_LinearColor"),1)
        self.assertIn("Run.Mesh.Query(X,Y)",s)
        self.assertIn("MeshVertices[std::size_t(K)]",s)
        self.assertIn("ValidateAdaptiveCollision(Run,Plan,*Surface)",s)
        self.assertIn("Tile->MaxSeatDeltaCm>1.5",s)
        self.assertNotIn("Run.Heights",s)
        self.assertNotIn("Run.WaterLevels",s)
    def test_bounded_plan_and_real_relief_contract(self):
        mesh=(BASE/"StudioAdaptiveMesh.h").read_text()
        terrain=(BASE/"StudioTerrain.h").read_text()
        field=(BASE/"StudioAdaptiveField.h").read_text()
        self.assertIn("StudioAdaptiveTriangleBudget=1'500'000",field)
        self.assertIn("M.I.size()!=Plan.Triangles*3",mesh)
        self.assertIn("AdaptiveSegments",mesh)
        self.assertIn("Start[Cell+1]",mesh)
        self.assertIn("R.FineReliefM*fine*scale",terrain)
        self.assertIn("FineReliefM=0.",terrain)
        self.assertIn("FineReliefM>.08",terrain)
if __name__=="__main__":unittest.main()
