#if WITH_DEV_AUTOMATION_TESTS
#include "ShaftPort.h"
#include "HullV1.h"
#include "../Expedition/Geography.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FExpeditionWater,"Genesis.Confluence.Expedition",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FExpeditionWater::RunTest(const FString&)
{
    using namespace Confluence;
    using namespace PortV1;
    const FGuid World(1,2,3,4), Other(4,3,2,1);
    const auto Id=Expedition::GeographyId(World,Expedition::EFeature::Channel,0);
    const auto Mouth=Expedition::GeographyId(World,Expedition::EFeature::Outlet,0);
    TestTrue(TEXT("Revisit"),Id.IsValid() && Id==Expedition::GeographyId(World,Expedition::EFeature::Channel,0));
    TestTrue(TEXT("Identity scope"),Mouth!=Id && Id!=Expedition::GeographyId(Other,Expedition::EFeature::Channel,0));
    TestFalse(TEXT("No provisional key"),Expedition::GeographyId({},Expedition::EFeature::Channel,0).IsValid());

    FIslandSample S;
    S.bValid=true;
    S.FloorZ=-25.;
    S.Water.Valid=true;
    S.Water.SurfaceZ=25.;
    S.Water.ParticleVelocity=FVector(-30.,20.,0.);
    HullV1::FContact Hit;
    const HullV1::FColumn Column{FVector(10.,20.,-50.),1.};
    TestTrue(TEXT("Clipped at bed and surface"),HullV1::Clip(Column,FromEnvironment(World,S),Hit)
        && Hit.ClearanceM==-.25 && Hit.ImmersedM==.5 && Hit.CentreZMetres.Get(1.)==0.
        && !Hit.Water.DepthMeanEstimateMps.IsSet());
    TestTrue(TEXT("Partial displacement"),HullV1::Clip({FVector::ZeroVector,.5},FromEnvironment(World,S),Hit)
        && Hit.ImmersedM==.25 && Hit.CentreZMetres.Get(0.)==.125);
    S.Water.Valid=false;
    TestTrue(TEXT("Dry bed"),HullV1::Clip(Column,FromEnvironment(World,S),Hit) &&
        !Hit.CentreZMetres.IsSet() && Hit.ImmersedM==0.);
    TestFalse(TEXT("Outside"),HullV1::Clip(Column,{},Hit));

    constexpr int64 Unit=1000000000;
    FStore A{World,Id,0,Unit,2*Unit,0.,1.};
    FStore B{World,Mouth,0,0,2*Unit,0.,1.};
    FRequest R{World,A.Id,B.Id,0,0,.5,4.,4.,0.,.8};
    {
        auto Left=A,Right=B;
        FShaftPort Shaft(Left,Right);
        const auto Stroke=Shaft.Advance(1,Left,Right,R);
        TestTrue(TEXT("One funded stroke"),Stroke.IsSet() && Stroke->SignedUL==Unit/2 &&
            FMath::IsNearlyEqual(Shaft.RemainingJ(1),1961.33,1.e-8));
        TestFalse(TEXT("No second stroke"),Shaft.Advance(1,Left,Right,R).IsSet());
        TestTrue(TEXT("Paired loads share one debit"),Shaft.TakeJ(1,10,Left,Right,1000.) &&
            !Shaft.TakeJ(1,10,Left,Right,1.) && !Shaft.TakeJ(1,20,Left,Right,962.) &&
            Shaft.TakeJ(1,20,Left,Right,Shaft.RemainingJ(1)) && !Shaft.TakeJ(1,30,Left,Right,.01));
        auto NextRequest=R;
        NextRequest.RevisionA=Left.Revision;
        NextRequest.RevisionB=Right.Revision;
        const auto Still=Shaft.Advance(2,Left,Right,NextRequest);
        TestTrue(TEXT("No free power after balance"),Still.IsSet() && !Still->SignedUL &&
            !Shaft.TakeJ(2,10,Left,Right,.01) && Left.VolumeUL+Right.VolumeUL==Unit);
    }
    auto P=Commit(A,B,R);
    TestTrue(TEXT("Equilibrium and head integral"),P.IsSet() && P->SignedUL==Unit/2 &&
        P->SignedM3s==1. && P->NetHeadM==.5 && FMath::IsNearlyEqual(P->AvailableJ,1961.33,1.e-8));
    TestFalse(TEXT("Replay rejected"),Commit(A,B,R).IsSet());
    R.RevisionA=R.RevisionB=1;
    P=Commit(A,B,R);
    TestTrue(TEXT("No flow at balance"),P.IsSet() && !P->SignedUL && !P->AvailableJ && A.Revision==1);
    B.FloorM=1.;
    A.CapacityUL=A.VolumeUL+Unit/8;
    R.SignedM3s=-1.;
    P=Commit(A,B,R);
    TestTrue(TEXT("Reverse storage limited"),P.IsSet() && P->SignedUL==-Unit/8 &&
        A.VolumeUL==A.CapacityUL && A.VolumeUL+B.VolumeUL==Unit && P->AvailableJ>0.);
    R.RevisionA=R.RevisionB=2;
    R.World=Other;
    TestFalse(TEXT("Wrong world"),Commit(A,B,R).IsSet());
    R.World=World;
    R.Efficiency=1.01;
    TestFalse(TEXT("Bad efficiency"),Commit(A,B,R).IsSet());
    TestTrue(TEXT("Rejected requests leave both stores intact"),A.Revision==2 && B.Revision==2 &&
        A.VolumeUL+B.VolumeUL==Unit);
    FStore Last{World,Id,MAX_uint64-2,Unit,2*Unit,0.,1.};
    FStore Peer{World,Mouth,0,0,2*Unit,0.,1.};
    FRequest Edge{World,Id,Mouth,Last.Revision,0,.1,1.,1.,0.,1.};
    const auto Final=Commit(Last,Peer,Edge);
    TestTrue(TEXT("Last readable revision"),Final.IsSet() && Valid(Last) && Last.Revision==MAX_uint64-1);
    Edge.RevisionA=Last.Revision;
    Edge.RevisionB=Peer.Revision;
    const int64 Kept=Last.VolumeUL;
    TestTrue(TEXT("Do not enter the reserved revision"),!Commit(Last,Peer,Edge).IsSet() &&
        Last.VolumeUL==Kept && Last.Revision==Edge.RevisionA && Peer.Revision==Edge.RevisionB &&
        Last.VolumeUL+Peer.VolumeUL==Unit);
    return true;
}
#endif
