from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class NamedPopulation(unittest.TestCase):
    def test_owner_scope_and_fingerprint(self):
        w=(R/"StudioWorld.cpp").read_text(encoding="utf8")
        r=(R/"StudioRoute.h").read_text(encoding="utf8")
        self.assertIn('TEXT("StudioBiomePopulationTrial")',r)
        self.assertIn('WayfinderTest-Studio-Coverage-Biome-',w)
        for flag in ("WildwoodStudioCoverage","WaymarkTest","RenderOffscreen"):
            self.assertIn(f'TEXT("{flag}")',w)
        self.assertIn('Run.Biome.Begin(*Data,Spec)',w)
        self.assertLess(w.index("BeginBiomePopulation(Run,GetWorld(),Spec)"),w.index("RankStudioArrival(Run.PopulationSeed"))
        self.assertIn("Spec.Seed=StudioSeed",w)
        self.assertIn("PlanTile(Run.PopulationSeed,Key.X,Key.Y",w)
        self.assertIn("Run.Biome.Active())",w)
        self.assertIn("Tile->IdDigest",w)
    def test_no_invented_assets_or_surface(self):
        h=(R/"StudioBiomePopulation.h").read_text(encoding="utf8")
        f=(R/"ForestArt.h").read_text(encoding="utf8")
        self.assertIn("ForestArt::FromTerrain(Physical)",h)
        self.assertIn("if(!Active())return Out;",h)
        self.assertNotIn("LoadObject",h)
        self.assertIn("s.Biome.Conifer+s.Biome.Pioneer",f)
        self.assertIn("clear(P)&&(!mapped||BiomeAdmits",f)
        self.assertIn("if(!S.Biome.Active)return false;",f)
        self.assertIn("UnboundMatureShare",h)
if __name__=="__main__":unittest.main()
