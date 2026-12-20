#pragma once
#include "ProceduralMeshComponent.h"
#include "../../Verdant/Aesthetica/FallRock.h"
#include "../../Verdant/Terra/ProvinceSurveyGrid.h"

namespace WayfinderII::SurveyHost
{
// Split only rendering corners across sharp changes of slope. A group
// can span both material slots or the edge of a 128 m render section.
// Keep all positions, face ordinals and the original collision mesh.
struct FSurveyJoints
{
    TMap<int32,FVector> Corners;
    int32 Nodes=0;

    template<class Keep>
    bool Prepare(const Terra::Province::Survey::Grid& Grid,const FProcMeshSection& Source,
        const TArray<uint8>& Flooded,const Keep& Current)
    {
        if (!Grid.Fall) return true;
        const auto& P=Source.ProcVertexBuffer;
        const auto& Indices=Source.ProcIndexBuffer;
        const auto& Wall=Grid.Fall->Wall;
        const auto Bare=[&](int32 K){
            const auto& V=P[K];
            return Verdant::Aesthetica::FallRock::Bare(Flooded[K]!=0,V.Color.A,V.Position.Z,V.Color.G,V.Color.B);
        };
        const int32 CX=FMath::RoundToInt(Wall.X),CY=FMath::RoundToInt(Wall.Y);
        for (int32 Y=CY-18;Y<=CY+18;++Y)
        {
            if (!Current()) return false;
            for (int32 X=CX-18;X<=CX+18;++X)
            {
                if (FMath::Square(X-CX)+FMath::Square(Y-CY)>18*18) continue;
                // Six incident triangles, east through north and back.
                const int32 Base[]={Grid.Offset(X,Y,1),Grid.Offset(X,Y+1,-1),Grid.Offset(X-1,Y,1),
                    Grid.Offset(X,Y,-1),Grid.Offset(X,Y-1,1),Grid.Offset(X+1,Y,-1)};
                FVector N[6];
                bool Dry=true,Steep=false;
                for (int32 I=0;I<6;++I)
                {
                    const int32 F=Base[I];
                    if (F<0 || !Indices.IsValidIndex(F+2)) return false;
                    const auto& At=P[Indices[F+I%3]].Position;
                    if (At.X!=100.*X || At.Y!=100.*Y) return false;
                    const int32 A=Indices[F],B=Indices[F+1],C=Indices[F+2];
                    if (!Bare(A) || !Bare(B) || !Bare(C)) { Dry=false; break; }
                    N[I]=FVector::CrossProduct(P[C].Position-P[A].Position,P[B].Position-P[A].Position).GetSafeNormal();
                    if (!(N[I].Z>0.)) return false;
                    Steep|=N[I].Z<.55;
                }
                if (!Dry || !Steep) continue;
                int32 Cuts=0,Start=0;
                bool Split[6];
                for (int32 I=0;I<6;++I)
                {
                    Split[I]=FVector::DotProduct(N[(I+5)%6],N[I])<.8660254037844386;
                    if (Split[I]) { Start=I; ++Cuts; }
                }
                if (Cuts<2) continue;
                // Average within each continuous patch. Reject a group
                // that curls so far that a member would shade backwards.
                FVector Result[6];
                bool Good=true;
                for (int32 Begin=Start,End;Begin<Start+6;Begin=End)
                {
                    FVector Sum=N[Begin%6];
                    for (End=Begin+1;!Split[End%6];++End) Sum+=N[End%6];
                    Sum.Normalize();
                    for (int32 J=Begin;J<End;++J)
                    {
                        Good&=FVector::DotProduct(N[J%6],Sum)>.70;
                        Result[J%6]=Sum;
                    }
                }
                if (!Good) continue;
                for (int32 I=0;I<6;++I) Corners.Add(Base[I]+I%3,Result[I]);
                ++Nodes;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_JOINTS nodes=%d corners=%d"),Nodes,Corners.Num());
        return Corners.Num()==6*Nodes && Current();
    }
};
}
