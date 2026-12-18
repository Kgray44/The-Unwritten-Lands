#if WITH_DEV_AUTOMATION_TESTS
#include "WaterQuery.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FConfluenceUnits,"Genesis.Confluence.Query",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FConfluenceUnits::RunTest(const FString&)
{
    using namespace Confluence;
    FIslandSample Sample;
    const FGuid Id(1,2,3,4);
    TestTrue(TEXT("Unavailable"),FromEnvironment(Id,Sample).Body==EBody::Outside);
    Sample.bValid=true;
    Sample.FloorZ=-25.;
    TestTrue(TEXT("Dry terrain"),FromEnvironment(Id,Sample).Body==EBody::Dry);
    Sample.Water.Valid=true;
    Sample.Water.SurfaceZ=25.;
    Sample.Water.MeanDepth=25.;
    Sample.Water.ParticleVelocity=FVector(-125.,10.,-15.);
    const auto CoastSample=FromEnvironment(Id,Sample);
    TestTrue(TEXT("Coastal crest is distinct from still depth"),CoastSample.DepthM==.5 &&
        !CoastSample.DepthMeanEstimateMps.IsSet() && !CoastSample.WaveOrbitalMps.IsSet());
    Sample.HasCoastalDrift=true;
    Sample.CoastalDriftMps=FVector2D(-.3,.4);
    const auto Mouth=FromEnvironment(Id,Sample);
    TestTrue(TEXT("Decompose the winning ocean surface"),Mouth.SurfaceDriftEstimateMps.IsSet() &&
        Mouth.WaveOrbitalMps.IsSet() && Mouth.WaveOrbitalMps->Equals(FVector(-.95,-.30,-.15),1.e-9) &&
        (*Mouth.WaveOrbitalMps+FVector(*Mouth.SurfaceDriftEstimateMps,0.)).Equals(*Mouth.CombinedParticleMps,1.e-9) &&
        !Mouth.DischargeM3s.IsSet() && !Mouth.DepthMeanEstimateMps.IsSet());
    Sample.CoastalDriftMps=FVector2D::ZeroVector;
    const auto Offshore=FromEnvironment(Id,Sample);
    TestTrue(TEXT("Offshore wave only"),Offshore.WaveOrbitalMps.IsSet() &&
        Offshore.WaveOrbitalMps==Offshore.CombinedParticleMps);
    Sample.Water.IsCreek=true;
    const auto Flow=FromEnvironment(Id,Sample,FVector2D(2.,0.));
    TestTrue(TEXT("Signed stream velocity"),Flow.AlongMps.Get(-9.)==-1.25 &&
        FMath::IsNearlyEqual(Flow.AcrossMps.Get(-9.),.1) && !Flow.DischargeM3s.IsSet());
    TestFalse(TEXT("No orbital claim when the channel wins"),Flow.WaveOrbitalMps.IsSet());
    TestFalse(TEXT("No implied axis"),FromEnvironment(Id,Sample).AlongMps.IsSet());
    Sample.Water.SurfaceZ=-26.;
    TestTrue(TEXT("Negative depth rejected"),FromEnvironment(Id,Sample).Body==EBody::Outside);
    return true;
}
#endif
