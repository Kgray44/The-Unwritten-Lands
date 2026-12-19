// Optional editor walk instrument, included inside FWindwardStand.
// Read actual shader inputs, with no discovery ID or world positions.
// Sample only the first grounded leg per class and the closest registered
// recipient of that MID. Leave disabled in timing and publication runs.
bool TraceBrush=Verdant::Wildwood::ReviewLayer(TEXT("UnderbrushWitness")) &&
    FParse::Param(FCommandLine::Get(),TEXT("BookRoute"));
int TraceSteps=0;
void WitnessBrush(float Wet)
{
    if (!TraceBrush || !Wild || Phase!=Complete || TraceSteps>=360) return;
    ++TraceSteps;
    for (int I=0;I<3;++I)
    {
        auto* Mid=Stems[I].Get();
        if (!Mid) continue;
        const int Legs=int(Mid->K2_GetScalarParameterValue(TEXT("GrassLegCount")));
        const int Marks=int(Mid->K2_GetScalarParameterValue(TEXT("GrassPrintCount")));
        const int Stem=int(Mid->K2_GetScalarParameterValue(TEXT("StemClass")));
        if (Legs<1 || Legs>8 || Marks<0 || Marks>8 || Stem!=I+1) continue;
        const auto Point=Mid->K2_GetVectorParameterValue(TEXT("GrassLeg0"));
        const auto Axis=Mid->K2_GetVectorParameterValue(TEXT("GrassLegDir0"));
        if (Point.B<=.001f) continue;
        const FVector Foot(Point.R,Point.G,Axis.B);
        double Best=138.*138.;
        Living::Batch* Found=nullptr;
        FTransform Pose;
        for (const auto& Weak:Batches)
        {
            auto* B=Weak.Get();
            if (!B || B->GetMaterial(0)!=Mid || !B->IsRegistered() || !B->IsVisible() ||
                B->IsAsyncBuilding() || !B->IsTreeFullyBuilt()) continue;
            for (int Index:B->GetInstancesOverlappingSphere(Foot,150.f,true))
            {
                FTransform T;
                if (!B->GetInstanceTransform(Index,T,true) || !T.IsValid()) continue;
                const double D=FVector::DistSquared(Foot,T.GetLocation());
                if (D>=Best) continue;
                Best=D;
                Found=B;
                Pose=T;
            }
        }
        if (!Found) continue;
        const auto* Art=Found->GetStaticMesh().Get();
        FBox Box=Art->GetBoundingBox();
        Box.Min+=Art->GetNegativeBoundsExtension();
        Box.Max-=Art->GetPositiveBoundsExtension();
        const FVector Half=Box.GetExtent(),C=Box.GetCenter();
        const auto& Data=Found->GetCustomPrimitiveData().Data;
        const float Expected[]={float(Half.X),float(Half.Y),float(Box.Max.Z),0.f,
            float(C.X),float(C.Y),float(.35*Box.Max.Z),0.f};
        bool Match=Data.Num()>=8;
        for (int K=0;K<8 && Match;++K) Match=FMath::IsNearlyEqual(Data[K],Expected[K],.001f);
        const auto Delta=Foot-Pose.GetLocation();
        const auto X=Pose.GetScaledAxis(EAxis::X),Y=Pose.GetScaledAxis(EAxis::Y),Z=Pose.GetScaledAxis(EAxis::Z);
        const auto Wind=Mid->K2_GetVectorParameterValue(TEXT("Wind"));
        const bool Live=Brush.Active.IsValid() && Mid->Parent==Brush.Active.Get();
        const auto Grid=Live ? Mid->K2_GetVectorParameterValue(TEXT("BrushGrid")).B : 0.f;
        const auto Bias=Live ? Mid->K2_GetVectorParameterValue(TEXT("BrushYield")) : FLinearColor::White;
        UE_LOG(LogTemp,Display,TEXT("UNDERBRUSH_STEP n=%d live=%d shape=%d class=%d mesh=%s legs=%d marks=%d grid=%.4f wet=%.4f wind=%.4f,%.4f response=%.4f bias=%.6f,%.6f,%.6f foot=%.4f,%.4f,%.4f,%.5f,%.6f,%.6f form=%.4f,%.4f,%.4f,%.4f,%.4f frame=%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f,%.7f"),
            TraceSteps,int(Live),int(Match),Stem,*Art->GetName(),Legs,Marks,Grid,Wet,Wind.R,Wind.G,
            Mid->K2_GetScalarParameterValue(TEXT("Response")),Bias.R,Bias.G,Bias.B,Delta.X,Delta.Y,Delta.Z,Point.B,Axis.R,Axis.G,
            Half.X,Half.Y,Box.Max.Z,C.X,C.Y,X.X,X.Y,X.Z,Y.X,Y.Y,Y.Z,Z.X,Z.Y,Z.Z);
    }
}
