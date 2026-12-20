#if WITH_DEV_AUTOMATION_TESTS
#include "SurveyRebound.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurveyMistTest,"Genesis.Survey.ReturnToFalls",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSurveyMistTest::RunTest(const FString&)
{
    using namespace WayfinderII::SurveyHost;
    FSurveyPlunge Jet;
    Jet.Lip.Z=900.;
    Jet.X0=Jet.Y0=-Jet.Radius;
    Jet.Levels.Init(0.,Jet.SideCount*Jet.SideCount);
    Jet.FloorZ.Init(-120.,Jet.Levels.Num());
    Jet.PoolFaces.Init(3,(Jet.SideCount-1)*(Jet.SideCount-1));
    double Depth=0.;
    const int32 Cell=Jet.Radius*Jet.SideCount;
    Jet.PoolFaces[Cell]=1;
    Jet.Receiving(FVector(22.,22.,0.),&Depth);
    TestTrue(TEXT("Present lower triangle"),FMath::Abs(Depth-120.)<.001);
    Jet.Receiving(FVector(70.,70.,0.),&Depth);
    TestTrue(TEXT("Missing upper triangle"),Depth==0.);
    Jet.PoolFaces[Cell]=3;
    for (double Period:{.750,.862,1.030})
    for (double Offset:{-.001,0.,.001})
    {
        FSurveyRebound Group;
        Group.Columns.SetNum(1);
        int32 Calls=0;
        const auto Sample=[&](int32,double Born){++Calls;return FVector(Born*16.,0.,0.);};
        FVector P,H,W;
        double Density=0.;
        const auto Draw=[&](double Born,double Age,double West)
        {
            Group.Begin(Born+Age,.04,FVector2D(0.,West),.5,1.);
            const FVector Start=Group.Release(0,Group.MistIndex,Age,Jet,Sample);
            Group.Puff(0,Jet,Start,Age,.41,P,H,W,Density);
        };
        for (int32 I=0;I<=5;++I) Draw(0.,I*.04,7.);
        auto& Lane=Group.Columns[0].Mist;
        TestTrue(TEXT("One positive release"),Calls==1 && Density>0. && Lane.Active && Lane.Cycle==1);
        // A hidden interval elapses. A different packet has nearly the
        // age the previous one would have on the next ordinary tick.
        Draw(Period,.24+Offset,-7.);
        TestTrue(TEXT("No old wind or velocity"),Calls==2 && !Lane.Active && Density==0. && Lane.Cycle==1);
        Draw(Period*2.,.02,-7.);
        Draw(Period*2.,.06,-7.);
        TestTrue(TEXT("New gust starts at a real crossing"),Calls==3 && Lane.Active && Lane.Cycle==2 &&
            Lane.Velocity.Y<0. && Density>0.);
        Jet.PoolFaces.Init(0,Jet.PoolFaces.Num());
        Draw(Period*2.,.10,-7.);
        TestTrue(TEXT("Water loss withdraws mist"),!Lane.Active && Density==0.);
        Draw(Period*3.,.01,-7.);
        Jet.PoolFaces.Init(3,Jet.PoolFaces.Num());
        Draw(Period*3.,.05,-7.);
        TestTrue(TEXT("No delayed birth on a neighbouring face"),
            Calls==4 && !Group.Supported(0,Group.MistIndex) && !Lane.Active && Density==0.);
    }
    return true;
}
#endif
