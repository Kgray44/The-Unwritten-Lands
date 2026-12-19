#if WITH_DEV_AUTOMATION_TESTS
#include "../GazeInteraction.h"
#include "Math/InverseRotationMatrix.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFreeGazeInteractionTest,"Genesis.FreeGaze.InteractionCentre",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFreeGazeInteractionTest::RunTest(const FString&)
{
    using GazeInteraction::Detail::CentreDirection;
    FSceneViewProjectionData View;
    FVector Unit=FVector::RightVector;
    TestTrue(TEXT("No stale direction on missing view"),!CentreDirection(View,Unit) && Unit.IsZero());
    View.SetViewRectangle(FIntRect(0,0,1920,1200));
    View.SetConstrainedViewRectangle(FIntRect(103,81,1704,1082));
    TestFalse(TEXT("Orthographic view"),CentreDirection(View,Unit));

    const FMatrix Axes(FPlane(0.,0.,1.,0.),FPlane(1.,0.,0.,0.),
        FPlane(0.,1.,0.,0.),FPlane(0.,0.,0.,1.));
    for (const auto& Look : {FRotator::ZeroRotator,FRotator(43.,-119.,3.),FRotator(-71.,175.,-2.)})
    {
        View.ViewRotationMatrix=FInverseRotationMatrix(Look)*Axes;
        for (double Side : {-60.,-22.,0.,22.,60.})
        {
            View.ViewOrigin=FVector(102399.,-97123.,12123.)+Look.RotateVector(FVector(-325.,Side,38.));
            for (double Scale : {1.,2.41421356237})
            for (double Offset : {0.,.18})
            {
                View.ProjectionMatrix=FMatrix(FPlane(Scale,0.,0.,0.),FPlane(0.,1.6*Scale,0.,0.),
                    FPlane(Offset,-.5*Offset,0.,1.),FPlane(0.,0.,4.,0.));
                if (!TestTrue(TEXT("Valid perspective"),CentreDirection(View,Unit))) return false;
                if (Offset==0.) TestTrue(TEXT("Centred lens follows final gaze"),Unit.Equals(Look.Vector(),1.e-8));
                for (double Range : {12.,350.,965.})
                {
                    const FVector P=View.ViewOrigin+Range*Unit;
                    const auto Projected=View.ComputeViewProjectionMatrix().TransformFVector4(FVector4(P,1.));
                    TestTrue(TEXT("Visible point reprojects to exact continuous centre"),
                        Projected.W>0. && FMath::Abs(Projected.X)<1.e-6 && FMath::Abs(Projected.Y)<1.e-6);
                }
            }
        }
    }
    View.ProjectionMatrix.M[3][2]=0.;
    TestFalse(TEXT("Missing near plane"),CentreDirection(View,Unit));
    View.ProjectionMatrix.M[3][2]=4.;
    View.ProjectionMatrix.M[0][0]=0.;
    View.ProjectionMatrix.M[2][0]=0.;
    TestTrue(TEXT("Degenerate lens"),!CentreDirection(View,Unit) && Unit.IsZero());
    return true;
}
#endif
