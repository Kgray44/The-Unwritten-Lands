import hashlib,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'Tools/Verdant/Studio'))
from StudioSlopeLayerDiagnosticMaterial import HLSL,MODES,PARAMS
from StudioGroundMaterial import HLSL as V1,coverage
class Diagnostic(unittest.TestCase):
    def test_actual_baseline_anchor_and_exact_source(self):
        self.assertEqual(coverage(.052,.095,.905,.880),(0.,0.,0.,0.,1.))
        self.assertEqual(HLSL.split('// Diagnostic BaseColor only;')[0].strip(),V1.rsplit('return saturate(base*wetDiffuse);',1)[0].strip())
        self.assertEqual(HLSL.count('.SampleGrad('),19)
        self.assertEqual(len(MODES),13)
        self.assertEqual(PARAMS['StudioSlopeDiagnosticMode'],0.)
    def test_gpu_distinct_observations(self):
        for x in ('float2 errorM=2.*(UV0-worldUV)','major/minor','if(mode==5)return RockB','if(mode==6)return RockBase.SampleGrad','if(mode==7)','if(mode==8)return .5+.5*gn','if(mode==9)return SoilB','if(mode==10)return LeafB','if(mode==11)return NeedleB','if(mode==12)return MossB'):self.assertIn(x,HLSL)
        self.assertIn('WorldCm/550.',HLSL)
    def test_native_receipt_schema_and_hash_function(self):
        import ast,hashlib
        tools=ROOT/'Tools/Verdant/Studio'
        expected={"source_plan_sha256","shader_sha256","sha256","plan_sha256"}
        for name in ("AuthorStudioSlopeLayerDiagnostic.py","VerifyStudioSlopeLayerDiagnostic.py"):
            text=(tools/name).read_text();tree=ast.parse(text)
            strings={n.value for n in ast.walk(tree) if isinstance(n,ast.Constant) and isinstance(n.value,str)}
            self.assertTrue(expected<=strings)
            self.assertNotIn("sha266",text)
            calls={n.func.attr for n in ast.walk(tree) if isinstance(n,ast.Call) and isinstance(n.func,ast.Attribute) and isinstance(n.func.value,ast.Name) and n.func.value.id=="hashlib"}
            self.assertEqual(calls,{"sha256"})
            self.assertIn('WildwoodStudioSlopeLayerDiagnosticAuthorRetry1',text)
        self.assertEqual(len(hashlib.sha256(HLSL.encode()).hexdigest()),64)
    def test_private_native_material_scope(self):
        native=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioGroundNative.cpp').read_text()
        ui=(ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
        world=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
        self.assertIn('WayfinderTest-Studio-Coverage-SteepSlope-Diagnostic-',native)
        self.assertIn('MaterialBuffer!=TEXT("BaseColor")',native)
        self.assertIn('SlopeMode<0||SlopeMode>12',native)
        self.assertIn('private_slope_layer_diagnostic',native)
        self.assertIn('SlopeDiagnostic||SlopeScope',ui)
        self.assertIn('STUDIO_SLOPE_DIAGNOSTIC_ACTUAL',world)
        self.assertIn('ActualSlopeMode!=float(SlopeMode)',world)
if __name__=="__main__":unittest.main()
