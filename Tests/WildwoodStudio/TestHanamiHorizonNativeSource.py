import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
def src(name): return (ROOT/name).read_text(encoding="utf-8")
class HorizonNativeSource(unittest.TestCase):
    def test_closed_scope(self):
        adm=src("StudioHanamiPreview02Native.cpp")
        self.assertIn('horizon_fixture_scope',adm)
        self.assertIn('horizon_matching_valley_scope',adm)
        self.assertIn('Landscape!=HanamiPreview02::LandscapeArm::Candidate',adm)
        self.assertIn('"-Horizon-"',adm)
        self.assertIn('HanamiPreview02LandscapeArm()!=HanamiPreview02::LandscapeArm::Candidate',src("StudioHanamiPreview02Native.h"))
    def test_single_structural_owner(self):
        world=src("StudioWorld.cpp")
        art=src("ForestArt.h")
        life=src("StudioGroundLifeNative.h")
        self.assertIn("Extra.HorizonRoot=true",world)
        self.assertIn("p.HorizonRoot||Mature",art)
        self.assertIn("Structural->Find(Key)",life)
        self.assertIn("Run.GroundLife.ReleaseArt(*It.Value())",world)
        self.assertIn("NearIds.Contains(S.Id)",world)
        self.assertIn("no_actual_duplicate=1",world)
        self.assertIn("HorizonCanonicalNear!=Plan.HorizonCanonicalNear",world)
    def test_actual_geometry_and_budget(self):
        native=src("ForestArtNative.cpp")
        world=src("StudioWorld.cpp")
        self.assertIn("HanamiHorizonEcology::NativeSource",native)
        self.assertIn("StartCull!=9000||EndCull!=11200",native)
        self.assertIn("Horizon actual eight-point terrain support mismatch",native)
        self.assertIn("Out.HorizonRoots!=Plan.HorizonRoots",native)
        self.assertIn("H::Residual(BroadRoots,BroadTall)",world)
        self.assertIn("Residual.Triangles/(Count*H::SourceTriangleCeiling)",world)
        self.assertIn("!PhysicalRouteOnly&&!ShadeArea",world)
        self.assertIn("HorizonCount!=Plan.HorizonRoots",world)
    def test_native_seed_patch_and_actual_root_clearance(self):
        model=src("HanamiHorizonEcology.h")
        self.assertIn("CoherentPatches",model)
        self.assertIn("Center.Total()<=0.",model)
        self.assertIn("if(O.Total()<=0.)continue",model)
        self.assertIn("std::abs(Q.HeightM-Z)<=.035",model)
        self.assertIn("if(Conflict(P,Q))",model)
if __name__=="__main__":unittest.main()
