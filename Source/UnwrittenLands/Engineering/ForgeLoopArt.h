#pragma once

#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "ForgeArt.h"

namespace Ingenuity::Forge
{
// Two mesh sections per route. The sweep never changes while driving.
// Only the small pin faces, roller crowns or belt tabs travel with the input.
struct FLoopArt
{
    void Build(USceneComponent* Root,UMaterialInterface* Finish,const Track& T,double X,bool IsChain)
    {
        Clear();
        if (!IsValid(Root) || !IsValid(Root->GetOwner()) || !IsValid(Finish) ||
            !FlexibleDetail::Finite(X) || !Usable(T) || IsChain!=(T.Links>0)) return;
        Plane=X;
        Length=T.Length;
        Links=T.Links;
        Direction=T.Direction;
        Wheels=T.Count;
        Markers=IsChain ? Links : FMath::Clamp(FMath::RoundToInt32(Length/70.),3,8);

        Millwright::FJoinery Body,Details;
        Sweep(Body,T);
        Place(T,&Details);
        Band=Body.FinishOn(Root,Finish);
        Moving=Details.FinishOn(Root,Finish);
        if (!Band.IsValid() || !Band->IsRegistered() || !Moving.IsValid() || !Moving->IsRegistered())
        {
            Clear();
            return;
        }
        Points=MoveTemp(Details.Points);
        Normals=MoveTemp(Details.Normals);
    }

    // Input is the first wheel's absolute spin. Motion wraps that angle
    // at +/- pi. Unwrap adjacent samples before applying signed travel so
    // the marked master link can follow the full loop over many turns.
    void Update(const Track& T,double InputRadians)
    {
        if (!T.Engaged || !Usable(T) || T.Count!=Wheels || T.Length!=Length ||
            T.Links!=Links || T.Direction!=Direction || !Moving.IsValid() || !Band.IsValid() ||
            !FlexibleDetail::Finite(InputRadians)) return;
        const double Delta=Sampled ? std::remainder(InputRadians-Previous,Tau) : InputRadians;
        const double Next=std::remainder(Distance+T.Travel(Delta),Length);
        if (!FlexibleDetail::Finite(Next)) return;
        Previous=InputRadians;
        Sampled=true;
        if (Next==Distance) return;
        Distance=Next;
        Place(T,nullptr);
        // Leave the indices, vertex colours, UVs and tangents in place.
        Moving->UpdateMeshSection(0,Points,Normals,{},{},{});
    }

    void Clear()
    {
        if (auto* Mesh=Moving.Get()) Mesh->DestroyComponent();
        if (auto* Mesh=Band.Get()) Mesh->DestroyComponent();
        Moving.Reset();
        Band.Reset();
        Points.Empty();
        Normals.Empty();
        Length=Distance=Previous=0.;
        Markers=Links=Direction=Wheels=0;
        Sampled=false;
    }

private:
    TWeakObjectPtr<UProceduralMeshComponent> Band,Moving;
    TArray<FVector> Points,Normals;
    double Plane=0.,Length=0.,Distance=0.,Previous=0.;
    int Markers=0,Links=0,Direction=0,Wheels=0;
    bool Sampled=false;

    static bool Usable(const Track& T)
    {
        return T.Valid && T.Count>=2 && T.Count<=int(T.Wrap.size()) &&
            (T.Direction==1 || T.Direction==-1) && T.Links>=0 && T.Links<=4096 &&
            FlexibleDetail::Finite(T.Length) && T.Length>0. && T.Length<=200000. &&
            (!T.Links || (FlexibleDetail::Finite(T.Rest) && T.Rest>0.));
    }

    struct FStation
    {
        FVector Centre,Outward;
        FVector At(double Axial,double Height) const
        {
            return Centre+FVector(Axial,0.,0.)+Outward*Height;
        }
    };

    FStation Sample(const Track& T,double Along) const
    {
        const auto P=T.At(Along),D=T.At(Along+.18)-T.At(Along-.18);
        // Outward is independent of clockwise/counterclockwise selection.
        return {FVector(Plane,P.Y,P.Z),FVector(0.,D.Z,-D.Y).GetSafeNormal()*double(Direction)};
    }

    void Sweep(Millwright::FJoinery& Out,const Track& T) const
    {
        using namespace Millwright;
        const int Segments=FMath::Clamp(FMath::CeilToInt32(Length/2.),48,800);
        const auto Start=Sample(T,0.);
        auto A=Start;
        for (int I=1;I<=Segments;++I)
        {
            const auto B=I==Segments ? Start : Sample(T,Length*I/Segments);
            const FVector N=A.Outward+B.Outward;
            auto Strip=[&](double X0,double Y0,double X1,double Y1,FLinearColor Finish)
            {
                const FVector Axis=FVector::ForwardVector*(Y0-Y1)+N*(.5*(X1-X0));
                Out.Quad(A.At(X0,Y0),B.At(X0,Y0),B.At(X1,Y1),A.At(X1,Y1),Axis,Finish);
            };
            if (Links)
            {
                // Two continuous sides straddle the 8 cm sprocket face.
                for (double C : {-4.36,4.36})
                {
                    Strip(C-.27,-.92,C-.27,.92,Gunmetal);
                    Strip(C-.27,.92,C+.27,.92,Gunmetal);
                    Strip(C+.27,.92,C+.27,-.92,Gunmetal);
                    Strip(C+.27,-.92,C-.27,-.92,Gunmetal);
                }
            }
            else
            {
                // The belt sits in the pulley groove, 0.84 cm below pitch.
                Strip(-2.,-.84,-2.,.32,Heart);
                Strip(-2.,.32,-1.75,.57,Oak);
                Strip(-1.75,.57,1.75,.57,Heart);
                Strip(1.75,.57,2.,.32,Oak);
                Strip(2.,.32,2.,-.84,Heart);
                Strip(2.,-.84,-2.,-.84,Enamel);
            }
            A=B;
        }
    }

    void Place(const Track& T,Millwright::FJoinery* First)
    {
        using namespace Millwright;
        const FVector Axis=FVector::ForwardVector;
        int32 Cursor=0;
        // The same winding is used at every station. On subsequent calls
        // only write the existing arrays, with no per-link objects or meshes.
        auto Face=[&](FVector A,FVector B,FVector C,FVector D,FVector Normal,FLinearColor Finish)
        {
            if (First)
            {
                First->Quad(A,B,C,D,Normal,Finish);
                return;
            }
            Points[Cursor]=A;
            Points[Cursor+1]=B;
            Points[Cursor+2]=C;
            Points[Cursor+3]=D;
            for (int I=0;I<4;++I) Normals[Cursor++]=Normal;
        };
        const double Spacing=Length/Markers;
        for (int I=0;I<Markers;++I)
        {
            const auto S=Sample(T,Distance+I*Spacing);
            const FVector N=S.Outward,U=Axis^N;
            const auto Accent=!T.Engaged ? Gunmetal : I==0 ? Vermilion : Bronze;
            if (Links)
            {
                const FVector P=S.At(-4.68,0.),D=U*(.435*Spacing);
                Face(P-D-N,P+D-N,P+D+N,P-D+N,-Axis,I%2 ? Gunmetal : Enamel);
                const FVector Q=S.At(-4.76,0.);
                Face(Q-U*.69,Q-N*.69,Q+U*.69,Q+N*.69,-Axis,Accent);
            }
            else
            {
                const FVector P=S.At(-2.06,-.16),D=U*1.06;
                Face(P-D-N*.65,P+D-N*.65,P+D+N*.65,P-D+N*.65,-Axis,Accent);
            }
            const FVector Top=S.At(0.,Links ? 1.08 : .67);
            const FVector Across=Axis*(Links ? 4.48 : 2.06);
            const FVector Along=U*(Links ? .56 : 1.06);
            Face(Top-Across-Along,Top-Across+Along,Top+Across+Along,Top+Across-Along,N,
                 Links && I ? Gunmetal : Accent);
        }
    }
};
}
