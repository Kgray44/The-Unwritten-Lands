from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class Source(unittest.TestCase):
    def test_fixture_only(self):
        p=(R/"StudioHanamiPreview02Contract.h").read_text()
        n=(R/"StudioHanamiPreview02Native.cpp").read_text()
        self.assertIn("MeadowGeographySurvey=512u,WideMeadowTerrain=1024u",p)
        self.assertIn("r.Profile==Owner&&!r.Unattended&&r.Requested==Composed",p)
        self.assertIn('MeadowSurvey!=TEXT("field")',n)
        self.assertIn('TEXT("-WideMeadow-")',n)
        self.assertIn('FPaths::ProjectSavedDir()/TEXT("SaveGames")',n)
    def test_existing_physical_owner(self):
        t=(R/"StudioWorld.cpp").read_text()
        self.assertIn("WM::Select(Spec",t)
        self.assertIn("Layout.WideMeadow?Unwritten::Hanami::AuthorRosewaterWideMeadow",t)
        self.assertIn("WideMeadowFixture&&(PreviewHummocks||PhysicalGroundReliefTrial||PhysicalMesoTrial||RockShelfTrial)",t)
        self.assertIn("Run.Mesh.Query(MeadowProbe.X,MeadowProbe.Y)",t)
        self.assertIn("MeadowCoreCells*4<2000||MeadowMaximumGrade>.35",t)
        self.assertIn("Run.Crowns.HanamiBroadFieldX=Run.OpenMeadowRoute[2].X",t)
        self.assertIn("HanamiBroadField::RootCap",t)
        self.assertIn("native_contact_pending=1",t)
        self.assertIn("actual_walk_collision=1",t)
    def test_shared_ecology(self):
        self.assertIn('name=="rosewater-wide-meadow-v1"',(R/"HanamiSpringFloor.h").read_text())
        a=(R/"StudioAdaptiveField.h").read_text()
        self.assertIn("Intent=StudioAdaptiveIntents(BaselineField,Width)",a)
        self.assertIn("Field.GetRecipe().Version!=RosewaterTerrainVersion",a)
if __name__=="__main__":unittest.main()
