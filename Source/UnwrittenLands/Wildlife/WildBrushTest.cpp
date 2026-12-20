#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && WITH_DEV_AUTOMATION_TESTS
#include "WildBrush.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWildBrushTailTest,"Genesis.Wilds.BrushTail",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWildBrushTailTest::RunTest(const FString&)
{
    Wilds::Skin Shape;
    TArray<int32> Indices;
    for (int State=0;State<4;++State)
    for (int Look=-1;Look<=1;++Look)
    for (int Phase=0;Phase<8;++Phase)
    for (double Time:{0.,.4,1.2})
    {
        Wilds::Pose A;
        A.Rest=State==0?1.:0.;
        A.Effort=State<2?0.:State==2?.5:1.;
        A.Look=Look;
        A.Beat=Phase*UE_DOUBLE_PI*.25;
        Wilds::Brush::Frame Rig[Wilds::Brush::Bones+1];
        Wilds::Brush::Bend(Rig,A,Time);
        for (int I=1;I<=Wilds::Brush::Bones;++I)
        {
            const double Length=FVector::Distance(Rig[I].Center,Rig[I-1].Center);
            if (!FMath::IsNearlyEqual(Length,1.30,1.e-7) ||
                !Rig[I].Right.IsNormalized() || !Rig[I].Across.IsNormalized())
            {
                AddError(TEXT("Tail length or frame failed"));
                return false;
            }
        }
        Shape.Begin();
        // Sentinel before the tail exercises nonzero offsets in a shared section.
        Shape.Vertex(FVector::ZeroVector,FVector::UpVector,FColor::Black);
        Wilds::Brush::Coat(Shape,A,Time);
        if (Shape.First) Indices=Shape.Tri;
        if (Shape.P.Num()!=339 || Shape.Tri.Num()!=1116 || Shape.N.Num()!=339 ||
            Shape.Colors.Num()!=339 || Shape.Tri!=Indices)
        {
            AddError(TEXT("Tail count or cached topology changed"));
            return false;
        }
        const double Out=6.4+.58*A.Effort*FMath::Sin(A.Beat)-.65*A.Rest;
        for (int K=1;K<Shape.P.Num();++K)
        {
            if (Shape.P[K].ContainsNaN() || !Shape.N[K].IsNormalized() || Shape.P[K].Z+Out<=0.)
            {
                AddError(TEXT("Invalid surface or crossing through ideal trunk tangent"));
                return false;
            }
        }
        for (int Index:Indices)
            if (Index<=0 || !Shape.P.IsValidIndex(Index))
            {
                AddError(TEXT("Tail index outside the brush"));
                return false;
            }
        for (int K=0;K<Indices.Num();K+=3)
        {
            const int J=Indices[K],B=Indices[K+1],C=Indices[K+2];
            const FVector Face=(Shape.P[C]-Shape.P[J])^(Shape.P[B]-Shape.P[J]);
            if (Face.Size()<.001 || (Face|Shape.N[J])<=0.)
            {
                AddError(TEXT("Degenerate or inward-facing tail surface"));
                return false;
            }
        }
    }
    return true;
}
#endif
