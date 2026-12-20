#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "SurveyNeedleRange.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurveyNeedleRangeTest,"Genesis.Survey.NeedleRange",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSurveyNeedleRangeTest::RunTest(const FString&)
{
    using WayfinderII::SurveyHost::BranchAudit::FNeedleRange;
    const FNeedleRange Air(FVector2D(6.,0.));
    FVector P;
    const FVector Top(0.,0.,300.);
    // The point nearest the parent and all three corners fail individually.
    // A long thin wet wedge passes through the interior downstream.
    const FVector A(-80.,-100.,0.),B(100.,130.,0.),C(110.,150.,0.);
    TestTrue(TEXT("Interior only"),Air.Intersects(Top,A,B,C,P));
    TestTrue(TEXT("Inside envelope"),P.X>=0. && P.X<=300.*Air.Carry &&
        FMath::Abs(P.Y)<=300.*Air.Swing && FMath::Abs(P.Z)<.001);
    TestTrue(TEXT("Reversed winding"),Air.Intersects(Top,A,C,B,P));
    TestFalse(TEXT("Overhead"),Air.Intersects(-Top,A,B,C,P));
    TestFalse(TEXT("Too far across"),Air.Intersects(Top,A-FVector(0.,300.,0.),
        B-FVector(0.,300.,0.),C-FVector(0.,300.,0.),P));
    const FVector X(80.,0.,0.),Y(95.,20.,0.),Z(95.,-20.,0.);
    TestTrue(TEXT("With flow"),Air.Intersects(Top,X,Y,Z,P));
    TestFalse(TEXT("Reverse"),FNeedleRange(FVector2D(-6.,0.)).Intersects(Top,X,Y,Z,P));
    TestFalse(TEXT("No wind direction"),FNeedleRange(FVector2D::ZeroVector).Intersects(Top,X,Y,Z,P));
    return true;
}
#endif
