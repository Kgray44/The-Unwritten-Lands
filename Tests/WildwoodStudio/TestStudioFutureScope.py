"""Cross-workstream source admission; no claim of native qualification."""
from pathlib import Path
import re,unittest
R=Path(__file__).resolve().parents[2]
S=R/"Source/UnwrittenLands/WildwoodStudio"
class IntegratedScope(unittest.TestCase):
    def test_disjoint_private_owners(self):
        route=(S/"StudioRoute.h").read_text(encoding="utf8")
        biome=(S/"StudioWorld.cpp").read_text(encoding="utf8")
        leaf=(S/"StudioLeafTintEndpoint.h").read_text(encoding="utf8")
        owner=(S/"StudioReviewedPreviewNative.cpp").read_text(encoding="utf8")
        self.assertIn('TEXT("StudioBiomePopulationTrial")',route)
        self.assertIn('TEXT("StudioLeafTintWitness")',route)
        self.assertIn('TEXT("StudioLeafTintEndpoint=")',route)
        self.assertIn('TEXT("StudioLeafTintWitness")',biome)
        self.assertIn('TEXT("StudioLeafTintEndpoint=")',biome)
        self.assertIn('TEXT("StudioBiomePopulationTrial")',leaf)
        allowed=owner.split("const TArray<FString> Allowed=",1)[1].split("TSet<FString> SeenKeys;",1)[0]
        for flag in ("StudioLocalPreviewV1","StudioBiomePopulationTrial","StudioMossColonies","StudioLeafTintWitness","StudioLeafTintEndpoint","StudioCanopyTransect"):
            self.assertNotIn(flag,allowed)
        self.assertIn("Supported=Bit(Feature::MossColonies)",owner)
        self.assertIn("ReviewedPreview::PublicDefault",owner)
        self.assertIn("StudioPlayerProfileV2",owner)
        self.assertIn("StudioPlayerProfile",route)
    def test_water_surface_isolated_from_leaf_biome_and_unrelated_scopes(self):
        ui=(R/"Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp").read_text(encoding="utf8")
        self.assertIn('WayfinderTest-Studio-Coverage-WaterAB-SurfaceReadback-',ui)
        self.assertIn('LocalSpectrum!=LocalAirWitness',ui)
        self.assertIn('FString LeafEndpoint;if(FParse::Param(Args,TEXT("StudioLeafTintWitness"))',ui)
        self.assertIn('for(const TCHAR* Flag:{TEXT("StudioBiomePopulationTrial"),TEXT("StudioGroundEcologyV2")',ui)
        self.assertIn('MaterialBuffer==TEXT("Specular")',ui)
        self.assertIn('MaterialBuffer==TEXT("ShadingModel")',ui)
    def test_actual_movement_witness_scope_and_cleanup(self):
        h=(S/"StudioTransectMovementWitness.h").read_text(encoding="utf8")
        cpp=(S/"StudioTransectMovementWitness.cpp").read_text(encoding="utf8")
        ui=(R/"Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp").read_text(encoding="utf8")
        includes=re.findall(r'^#include\s+"([^"]+)"',h,re.M)
        self.assertEqual(includes[-1],"StudioTransectMovementWitness.generated.h")
        self.assertIn("UCLASS()",h);self.assertIn("GENERATED_BODY()",h)
        self.assertIn("UFUNCTION() void Observe(float DeltaSeconds,FVector OldLocation,FVector OldVelocity)",h)
        self.assertIn("OnCharacterMovementUpdated.AddDynamic",cpp)
        self.assertIn("OnCharacterMovementUpdated.RemoveDynamic",cpp)
        self.assertIn("TStrongObjectPtr<UStudioTransectMovementWitness>",ui)
        self.assertIn("MotionOwner->End();MotionOwner.Reset()",ui)
        self.assertIn("#if WITH_EDITOR && UE_BUILD_DEVELOPMENT",ui)
if __name__=="__main__":unittest.main()
