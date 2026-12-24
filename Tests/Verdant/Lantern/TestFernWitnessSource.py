"""Source-only guards: diagnostic geometry and thresholds, no gameplay edits."""
import pathlib
import unittest
root=pathlib.Path(__file__).resolve().parents[3]
native=(root/"Source/UnwrittenLands/UI/WayfinderLanternProbe.cpp").read_text(encoding="utf8")
geometry=(root/"Source/UnwrittenLands/Verdant/Zephyr/FernWitnessGeometry.h").read_text(encoding="utf8")
parser=(root/"Tests/Verdant/Lantern/FernFrondWitness.py").read_text(encoding="utf8")
living=(root/"Tests/Verdant/Lantern/LivingGroundWitness.py").read_text(encoding="utf8")
class Guards(unittest.TestCase):
    def test_actual_native_surface_and_floor(self):
        for token in ("LODResources[0]","Lod.IndexBuffer.GetArrayView()","Positions.VertexPosition(Indices[I+J])","FernWitness::Basal","FernWitness::Frond","FMath::Abs(Contact.Z-Soil)>3.","SegmentTriangleIntersection","VisualBlocked(Chosen.Eye,World","ProjectWorldLocationToScreen(Frond","LANTERN_WIND_FERN_PROJECTION"):
            self.assertIn(token,native)
        self.assertIn("minimum+.04*height",geometry)
        self.assertIn("Barycentric(tri",geometry)
        self.assertIn("Barycentric(t,w[0],w[1],w[2])",geometry)
        self.assertIn("FernBasalPatches>=4",native)
        self.assertIn("if(!Full)return false",native)
    def test_strict_real_patch_policy(self):
        for token in ("W.patch_motion","W.summarize","supported(ma","supported(mb","<=14","breeze>=1.2","breeze>=2*calm+.4","root<=max(1.,.45*breeze)","root_valid=all","frond_valid=all"):
            self.assertIn(token,parser)
        self.assertIn("Fern.projection(text,asset,contacts.get(asset)",living)
        self.assertIn('not bounds[i]["blocked"]',living)
        self.assertIn("Fern.projection(isolated_text",living)
if __name__=="__main__":unittest.main()
