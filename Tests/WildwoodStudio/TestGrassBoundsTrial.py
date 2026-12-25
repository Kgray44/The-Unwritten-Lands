"""Source and synthetic evidence tests; native GPU admission is separate."""
import math,re,unittest
from GrassBoundsEvidence import inspect
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]
CPP=(ROOT/"Source/UnwrittenLands/WildwoodStudio/ForestArtNative.cpp").read_text()
HEADER=(ROOT/"Source/UnwrittenLands/WildwoodStudio/GrassBoundsTrial.h").read_text()

class Tests(unittest.TestCase):
    def test_math(self):
        self.assertLess(36.*math.sqrt(1.+.46**2+.26**2),41.)
        self.assertLess(41.,45.)
        self.assertIn("I.EffectiveWPOCm>AnalyticUpperCm",HEADER)
        self.assertIn("std::abs(I.EffectiveWPOCm-AuthoredWPOCm)<.01",HEADER)
    def test_default_and_scope(self):
        self.assertIn("I.Request&&Eligible(I)?TightScale:ExistingScale",HEADER)
        self.assertIn("if(!GrassBoundsScope(World)||Kind!=Role::Grass)return;",CPP)
        self.assertIn("if(Admitted&&Admission.Request)Batch.SetBoundsScale(DesiredScale);",CPP)
        self.assertIn('Batch->SetBoundsScale(1.55f)',CPP)
        self.assertIn('Batch->SetBoundsScale(1.35f)',CPP)
        self.assertIn("World->GetNetMode()==NM_Standalone",CPP)
        for flag in ("StudioGrassBoundsWitness","StudioTemporal1600","WildwoodStudioCoverage",
                     "StudioMaterialMatched","StudioLightingReadback","RenderOffscreen","SaveToUserDir"):
            self.assertIn(f'TEXT("{flag}")',CPP)
    def test_evidence_fails_closed(self):
        def fixture(request,tight,padding,invalid):
            scale=1. if request else 1.55
            return (f"STUDIO_GRASS_BOUNDS_ADMISSION request={request} eligible=1 variant=1 source=grass material=/Game/Foundry/RuntimeFoliage/LivingGround/MI_LivingGrass.MI_LivingGrass exact_grass=1 exact_mat=1 material_wpo=1 component_wpo=1 max_wpo_cm=45.000 dynamic_shadow=1 auto_invalidation=1 scale={scale}\n"
                f"STUDIO_GRASS_BOUNDS_STAGE stage=CoverageForest request={request} batches=2 instances=16 eligible=1 tight={tight} fallback=1 missing_proxy=0 invalid={invalid} min_padding_cm={padding} proxy_volume_cm3=20000\n"
                "STUDIO_TEMPORAL_1600 COMPLETE\n")
        self.assertFalse(inspect(fixture(0,0,45,0),0)["release_eligible"])
        self.assertFalse(inspect(fixture(1,1,45,0),1)["release_eligible"])
        for bad in (fixture(1,0,45,0),fixture(1,1,40,0),fixture(1,1,45,1)):
            with self.assertRaises(ValueError):inspect(bad,1)
    def test_exact_grass_render_state(self):
        for field in ("ExactRootedGrass","ExactMaterial","MaterialWPO","ComponentWPO","DynamicShadow","AutoInvalidation"):
            self.assertIn("I."+field,HEADER)
        self.assertIn("How==Contact::Rooted",CPP)
        self.assertIn("Mesh.GetStaticMaterials().Num()==1&&Batch.GetNumMaterials()==1",CPP)
        self.assertIn("MI_LivingGrass.MI_LivingGrass",CPP)
        self.assertIn("Mat->GetMaxWorldPositionOffsetDisplacement()",CPP)
        self.assertIn("Row.Proxy->GetMaxWorldPositionOffsetExtent()",CPP)
        self.assertIn("Pad<44.9",CPP)
        self.assertIn("Row.StartCull!=4240||Row.EndCull!=5300",CPP)
        self.assertIn("missing_proxy=%d invalid=%d",CPP)

if __name__=="__main__":unittest.main()
