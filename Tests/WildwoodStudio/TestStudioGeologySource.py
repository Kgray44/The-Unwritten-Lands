from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class StudioGeology(unittest.TestCase):
    def test_measured_source_and_collision_roles(self):
        p=(R/"ForestArt.h").read_text(encoding="utf8")
        n=(R/"ForestArtNative.cpp").read_text(encoding="utf8")
        for x in ("FitEmbeddedRock(sample,h","metrics.Scan(role,variant)","fit.ExposedM>.12","Assembly::Bedrock","Assembly::Scree","available-acceptedCC0.size()-acceptedMass.size()","p.Group==Assembly::Scree?7u"):
            self.assertIn(x,p)
        for x in ("Measured.GeologicalLayers=true","if(Solid&&!AuthoredSolid)","P.Group==Assembly::Bedrock?FVector(.55,.55,.65)","STUDIO_BEDROCK_PROXY","GeologicalRock(Group.Kind)?17200"):
            self.assertIn(x,n)
    def test_native_owner_and_no_floating_support_pretence(self):
        w=(R/"StudioWorld.cpp").read_text(encoding="utf8")
        e=(R/"ForestEcology.h").read_text(encoding="utf8")
        self.assertIn("FarLayer(P)!=Canopy",w)
        self.assertIn("STUDIO_GEOLOGY_TILE",w)
        self.assertIn("BuildTile(Owner,Parent,Plan,*Tile",w)
        for x in ("c.NormalZ<minCenterNormal","h.Wet||h.Channel||h.WaterDepthM<0.||h.WaterDepthM>.001","drop=std::max(drop,c.HeightM+dz-h.HeightM)","embed>vertical*maxBurial","vertical-embed+drop"):
            self.assertIn(x,e)
if __name__=="__main__":unittest.main()
