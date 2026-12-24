import re
import unittest
from pathlib import Path

SOURCE=Path(__file__).resolve().parents[3]/"Source/CanopyReview/Private/LanternOpacityReadback.cpp"
class OpacityGateDiagnosticsTest(unittest.TestCase):
    def test_every_rejection_is_explicit(self):
        code=SOURCE.read_text()
        reasons=re.findall(r'return Reject\(TEXT\("([^"]+)"\)\);',code)
        self.assertEqual(len(reasons),17)
        self.assertEqual(len(set(reasons)),17)
        self.assertNotIn("return {};",code)
        self.assertIn("LANTERN_OPACITY_REJECT",code)
        self.assertIn("return FString();",code)
    def test_original_graph_bake_and_geometry_predicates(self):
        code=SOURCE.read_text()
        for unchanged in ("Resolution != 512 && Resolution != 1024","Mesh->GetStaticMaterials().Num() != 2",
            "Foliage->GetBlendMode() != BLEND_Masked","Analysis.bRequiresVertexData || Analysis.bRequiresWorldPosition",
            "!Analysis.TextureCoordinates.IsValidIndex(0) || !Analysis.TextureCoordinates[0]",
            "Analysis.TextureCoordinates[I]","Clip <= 0.f || Clip >= 1.f","Bakes.Num() != 1",
            "!Pixels || !Size || !Linear || !*Linear","Pixels->Num() != Resolution * Resolution",
            "Pixel.R != Pixel.G || Pixel.G != Pixel.B","Opaque == 0 || Opaque == Mask.Num()",
            "UVs.GetNumChannels() < 1","FoliageSlot == BarkSlot","Slot != FoliageSlot",
            "Instances.Num() != 3","UV.X < 0.f || UV.X > 1.f || UV.Y < 0.f || UV.Y > 1.f",
            "FoliageCount != 113911 || BarkCount != 130071 || Samples.Num() < 500",
            "FJsonSerializer::Serialize(Out, Writer)"):
            self.assertIn(unchanged,code)
    def test_successful_output_contract_unchanged(self):
        code=SOURCE.read_text()
        for key in ("asset","material","resolution","clip","opaque_pixels","foliage_triangles",
                    "exact_bark_triangles","mask_u8_base64","triangles_uv0_xyz"):
            self.assertIn('TEXT("'+key+'")',code)
        self.assertIn('stage=accepted',code)
        self.assertIn('return Json;',code)

if __name__=="__main__":unittest.main()
