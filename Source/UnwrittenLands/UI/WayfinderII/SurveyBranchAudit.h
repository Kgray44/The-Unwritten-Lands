#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "SurveyForest.h"
#include "SurveyNeedleRange.h"
#include "Engine/World.h"

namespace WayfinderII::SurveyHost::BranchAudit
{
// UV1.X is signed depth in metres. The visible water mesh extends below
// dry ground. Clip this fringe away before measuring in island cm.
inline int32 Wet(const FProcMeshVertex* const (&V)[3],FVector (&Out)[4])
{
    constexpr double Minimum=.02;
    int32 Count=0;
    for (int32 I=0;I<3;++I)
    {
        const auto& A=*V[I];
        const auto& B=*V[(I+1)%3];
        const double X=A.UV1.X-Minimum,Y=B.UV1.X-Minimum;
        if (X>=0.) Out[Count++]=A.Position;
        if ((X>0. && Y<0.) || (X<0. && Y>0.))
            Out[Count++]=FMath::Lerp(A.Position,B.Position,X/(X-Y));
    }
    return Count;
}

// Only a rest-pose measurement. Never substitute the trunk, a billboard,
// a different reach or a projected wind offset for a needle endpoint.
inline bool Measure(AActor& Host,FVector Origin,const FSurveyGrove& Grove,const FSurveyGrove::FInstall& Run,
    const TArray<TWeakObjectPtr<UProceduralMeshComponent>>& Floor,UMaterialInterface* Water,
    const Terra::Province::Ground& Ground,int Fall,FVector2D Wind)
{
    const auto& Pick=Grove.Portrait;
    auto* Plant=Run.NeedleHost.Get();
    if (!Water || !Plant || Plant->GetOwner()!=&Host || !Plant->IsRegistered() || !Plant->IsVisible() ||
        !Grove.Parts.IsValidIndex(Grove.NeedleBlock) || Grove.NeedleBase<0 || Grove.NeedleHeads.IsEmpty()) return false;
    const auto& Part=Grove.Parts[Grove.NeedleBlock];
    const FVector Offset(6400.*Part.X,6400.*Part.Y,0.);
    const auto* Branch=Plant->GetProcMeshSection(0);
    if (!Branch || !Branch->bSectionVisible || Part.Binding!=0 || !Run.Wind[0].IsValid() ||
        Plant->GetMaterial(0)!=Run.Wind[0].Get() ||
        !Plant->GetComponentTransform().Equals(FTransform(Origin+Offset),.001) ||
        Branch->ProcIndexBuffer!=Part.Section.ProcIndexBuffer) return false;
    const auto& V=Branch->ProcVertexBuffer;
    // Resolve the actual needle triangles once for this section. A
    // surviving but unreferenced tip in the vertex buffer is not evidence.
    const auto& Indices=Branch->ProcIndexBuffer;
    if (Indices.Num()%3) return false;
    TBitArray<> Indexed(false,V.Num());
    for (int32 I=0;I<Indices.Num();I+=3)
    {
        const uint32 K=Indices[I+1];
        if (K>=2 && V.IsValidIndex(K) && Indices[I]==K-2 && Indices[I+2]==K-1) Indexed[K]=true;
    }
    TArray<FVector> Tips;
    FBox Box(ForceInit);
    for (const int32 J:Grove.NeedleHeads)
    {
        const int32 K=Grove.NeedleBase+J;
        if (J<2 || !V.IsValidIndex(K) || !Part.Section.ProcVertexBuffer.IsValidIndex(K) ||
            V[K].UV0!=FVector2D(10.5,1.) || V[K-1].UV0!=FVector2D(11.,0.) || V[K-2].UV0!=FVector2D(10.,0.) ||
            !V[K].Position.Equals(Part.Section.ProcVertexBuffer[K].Position,.001) ||
            !Indexed[K]) return false;
        Box+=Tips.Add_GetRef(V[K].Position+Offset);
    }
    const bool TestRange=FParse::Param(FCommandLine::Get(),TEXT("ProvinceTipRange")) && Pick.Reach==Fall;
    FNeedleRange Range(Wind);
    const FBox Search=Box.ExpandBy(1600.);
    double Best=1600.*1600.;
    int32 Winner=INDEX_NONE,Patch=INDEX_NONE,Face=INDEX_NONE;
    FVector Target=FVector::ZeroVector;
    for (int32 Index=0;Index<Floor.Num();++Index)
    {
        auto* Tile=Floor[Index].Get();
        if (!Tile || !Tile->IsRegistered() || Tile->GetOwner()!=&Host) return false;
        const auto* S=Tile->GetProcMeshSection(1);
        if (!S || S->ProcIndexBuffer.IsEmpty() || !Search.Intersect(S->SectionLocalBox)) continue;
        if (!S->bSectionVisible || !Tile->IsVisible() || Tile->GetMaterial(1)!=Water ||
            !Tile->GetComponentTransform().Equals(FTransform(Origin),.001) || S->ProcIndexBuffer.Num()%3) return false;
        for (int32 I=0;I<S->ProcIndexBuffer.Num();I+=3)
        {
            const FProcMeshVertex* Corners[3];
            FBox Bounds(ForceInit);
            for (int32 J=0;J<3;++J)
            {
                const auto K=S->ProcIndexBuffer[I+J];
                if (!S->ProcVertexBuffer.IsValidIndex(K)) return false;
                Corners[J]=&S->ProcVertexBuffer[K];
                Bounds+=Corners[J]->Position;
            }
            if (!Search.Intersect(Bounds)) continue;
            FVector Poly[4];
            const int32 Count=Wet(Corners,Poly);
            for (int32 L=2;L<Count;++L)
            {
                if (FVector::CrossProduct(Poly[L-1]-Poly[0],Poly[L]-Poly[0]).SizeSquared()<1.e-8) continue;
                if (TestRange && Range.Carry>0. && Bounds.Min.Z<Box.Max.Z)
                    Range.Check(Ground,Pick.Reach,Tips,Poly[0],Poly[L-1],Poly[L],Index,I/3);
                for (int32 J=0;J<Tips.Num();++J)
                {
                    if (Bounds.ComputeSquaredDistanceToPoint(Tips[J])>=Best) continue;
                    const auto Q=FMath::ClosestPointOnTriangleToPoint(Tips[J],Poly[0],Poly[L-1],Poly[L]);
                    const double D=FVector::DistSquared(Tips[J],Q);
                    if (D>=Best) continue;
                    const auto Site=Ground.Sample(Q.X*.01,Q.Y*.01);
                    if (!Site || Site->Reach!=Pick.Reach) continue;
                    Target=Q;
                    Winner=J;
                    Patch=Index;
                    Face=I/3;
                    Best=D;
                }
            }
        }
    }
    if (Winner==INDEX_NONE) return false;
    if (TestRange)
    {
        const bool Found=Range.First!=INDEX_NONE;
        const FVector Start=Found ? Tips[Range.First] : FVector::ZeroVector;
        const auto& End=Range.Candidate;
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_TIP_RANGE seed=%u id=%llu reach=%d wind=%.8f,%.8f heads=%d tested=%d possible=%d local=%d patch=%d face=%d tip_cm=%.6f,%.6f,%.6f wet_cm=%.6f,%.6f,%.6f"),
            unsigned(Ground.Seed()),Pick.Id,Pick.Reach,Wind.X,Wind.Y,Tips.Num(),Range.Tested,Range.Possible,
            Found ? Grove.NeedleHeads[Range.First] : INDEX_NONE,Range.Patch,Range.Face,
            Start.X,Start.Y,Start.Z,End.X,End.Y,End.Z);
    }
    const FVector P=Tips[Winner];
    FHitResult Hit;
    const bool Blocked=Host.GetWorld()->LineTraceSingleByChannel(Hit,Origin+P,Origin+Target,ECC_Pawn);
    UE_LOG(LogTemp,Display,TEXT("PROVINCE_NEEDLE seed=%u id=%llu model=%016llx reach=%d fall=%d heads=%d block=%d vertex=%d local=%d tip_cm=%.4f,%.4f,%.4f patch=%d face=%d wet_cm=%.4f,%.4f,%.4f gap_cm=%.4f blocked=%d"),
        unsigned(Ground.Seed()),Pick.Id,Pick.Model,Pick.Reach,Fall,Tips.Num(),Grove.NeedleBlock,
        Grove.NeedleBase+Grove.NeedleHeads[Winner],Grove.NeedleHeads[Winner],P.X,P.Y,P.Z,
        Patch,Face,Target.X,Target.Y,Target.Z,FMath::Sqrt(Best),int(Blocked));
    return true;
}
}
#endif
