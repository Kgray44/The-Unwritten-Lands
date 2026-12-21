#pragma once
#include "TreeGrip.h"
#include "../Engineering/Millwright.h"
#include "Materials/MaterialInterface.h"

namespace Tether::TreeGrip
{
// The same dimensions are used by the physical opening and pad queries.
// Local +X is the inbound nose axis. No material, mesh or map asset writes.
class FView
{
    using Mesh=UProceduralMeshComponent;
    using Part=Ingenuity::Millwright::FJoinery;
    TWeakObjectPtr<Mesh> Pieces[21];
public:
    bool Visible(bool ShowHead)
    {
        for (int I=0;I<21;++I)
        {
            auto* PartMesh=Pieces[I].Get();
            if (!PartMesh || !PartMesh->IsRegistered()) return false;
            if (ShowHead && I>=15) continue; // Show sets the flag and liners.
            if (PartMesh->IsVisible()!=ShowHead) PartMesh->SetVisibility(ShowHead);
        }
        return true;
    }
    void Clear()
    {
        for (auto& P:Pieces)
        {
            if (P.IsValid()) P->DestroyComponent();
            P.Reset();
        }
    }
    bool Build(Mesh* Nose,UMaterialInterface* Finish)
    {
        if (!IsValid(Nose) || !IsValid(Finish)) return false;
        const FLinearColor Oxide(.06f,.24f,.22f,.52f),Brass(.73f,.37f,.1f,.7f);
        const FLinearColor Rubber(.06f,.055f,.042f,.2f),Amber(.91f,.55f,.13f,.6f);
        Part Bridge,Column,Slide,Boot,Piston,Flag,Wrap,Seal;
        Bridge.Rail({0.,-.5,0.},{0.,.5,0.},1.4,1.35,Oxide);
        Column.Rail({0.,0.,-.5},{0.,0.,.5},1.15,1.1,Brass);
        Slide.Rail({-.5,0.,0.},{.5,0.,0.},1.1,1.05,Oxide);
        Piston.Rail({0.,-.5,0.},{0.,.5,0.},.55,.55,Amber);
        Flag.Rim({},1.14,1.35,.4,Ingenuity::Millwright::Vermilion,16);
        // Dark compliant shoe surrounds, with two stitched straps around
        // each backing. The underlying shoe centre is still the swept one.
        Wrap.Rail({0.,-.5,0.},{0.,.5,0.},2.45,3.45,Rubber);
        for (double Z:{-1.17,1.17})
            Wrap.Rail({0.,-.48,Z},{0.,.48,Z},2.58,.27,Oxide);
        Seal.Rail({-.5,0.,0.},{.5,0.,0.},2.15,2.15,Rubber);
        // Four round shoes. Their outer radius equals the sphere sweep.
        auto Vertex=[](int I,int J)
        {
            const double A=I*UE_DOUBLE_PI/6.,B=J*UE_DOUBLE_PI/6.-UE_DOUBLE_PI*.5;
            return FVector(FMath::Cos(A)*FMath::Cos(B),FMath::Sin(B),
                           FMath::Sin(A)*FMath::Cos(B))*PadRadius;
        };
        // Share ring vertices and give each pole a single triangle fan.
        // A quad across a pole would have one collapsed edge and zero normal.
        for (int J=0;J<=6;++J)
            for (int I=0;I<((J==0 || J==6) ? 1 : 12);++I)
            {
                const auto V=Vertex(I,J);
                Boot.Points.Add(V);
                Boot.Normals.Add(V/PadRadius);
                Boot.Colors.Add(J>=2 && J<=4 ? Brass : Rubber);
            }
        auto Index=[](int I,int J){return J==0 ? 0 : J==6 ? 61 : 1+12*(J-1)+I%12;};
        for (int J=0;J<6;++J)
            for (int I=0;I<12;++I)
            {
                const int A=Index(I,J),C=Index(I+1,J+1);
                if (J>0) Boot.Faces.Append({A,Index(I+1,J),C});
                if (J<5) Boot.Faces.Append({A,C,Index(I,J+1)});
            }
        for (int I=0;I<21;++I)
        {
            auto& P=I==0 ? Bridge : I<3 ? Column : I<7 ? Slide : I<11 ? Piston : I<15 ? Boot :
                I==15 ? Flag : I<20 ? Wrap : Seal;
            Pieces[I]=P.FinishOn(Nose,Finish);
            if (!Pieces[I].IsValid() || !Pieces[I]->IsRegistered()) {Clear();return false;}
        }
        return Show({},false);
    }
    bool Show(Pose P,bool Refused,const Sleeve& Belt={})
    {
        for (auto& M:Pieces) if (!M.IsValid() || !M->IsRegistered()) return false;
        auto Place=[&](int Index,FVector Origin,FVector Size)
        {
            Pieces[Index]->SetRelativeTransform(FTransform(FQuat::Identity,Origin,Size));
        };
        const double Y=FMath::Max(1.,P.Reach),Z=FMath::Max(.6,P.Rise);
        Place(15,{-5.35,0.,0.},FVector::OneVector);
        Pieces[15]->SetVisibility(Refused);
        const auto PadFit=Skirt(P,Belt);
        const double Deployed=FMath::Clamp(P.Stroke,0.,1.);
        const bool Wrap=Belt.Fits() && Deployed>0.;
        Pieces[20]->SetVisibility(Wrap);
        if (Wrap) Place(20,{.5*(PadFit.Seal-1.),0.,0.},{1.+PadFit.Seal,Deployed,Deployed});
        Place(0,{-Back,0.,0.},{1.,2.*Y,1.});
        for (int I=0;I<2;++I) Place(1+I,{-Back,Side(I)*Y,0.},{1.,1.,2.*Z});
        for (int I=0;I<4;++I)
        {
            const double S=Side(I),H=Level(I)*Z,X=P.Depth-Back;
            const double Stroke=FMath::Max(0.,P.Stroke-PadRadius);
            Place(3+I,{-Back+P.Depth*.5,S*Y,H},{FMath::Max(.1,P.Depth),1.,1.});
            Place(7+I,{X,S*(Y+(.5*(P.Compression-Stroke))),H},
                {1.,FMath::Max(.1,Stroke+P.Compression),1.});
            Place(11+I,{X,S*(Y-Stroke),H},FVector::OneVector);
            Pieces[16+I]->SetVisibility(Wrap);
            if (Wrap) Place(16+I,{X,S*(PadFit.Inner+PadFit.Outer)*.5,H},
                {Deployed,PadFit.Outer-PadFit.Inner,Deployed});
        }
        return true;
    }
};
}
