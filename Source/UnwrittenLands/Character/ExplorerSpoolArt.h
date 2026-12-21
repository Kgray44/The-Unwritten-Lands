#pragma once

#include "ExplorerSpoolTurns.h"
#include "ProceduralMeshComponent.h"

namespace ExplorerSpool
{
// Axle +X, hand above the drum, cable leaving the +Y side downwards.
// FieldFinish takes linear colour and roughness in the vertex alpha.
struct FSurface
{
    TArray<FVector> P,N;
    TArray<int32> Tri;
    TArray<FLinearColor> Colour;
    static constexpr int Sides=8;
    void Reset() { P.Reset(); N.Reset(); Tri.Reset(); Colour.Reset(); }
    void Submit(UProceduralMeshComponent& Mesh,int32 Section) const
    {
        if (Mesh.GetNumSections()<=Section)
            Mesh.CreateMeshSection_LinearColor(Section,P,Tri,N,{},{},{},{},Colour,{},false,false);
        else
            Mesh.UpdateMeshSection_LinearColor(Section,P,N,{},Colour,{},false);
    }
    void Vertex(FVector V,FVector Normal,FLinearColor Finish)
    {
        P.Add(V); N.Add(Normal); Colour.Add(Finish);
    }
    // Transport a ring on an orthogonal frame. The eight samples are shared
    // along the length so the braid is smooth with no per-segment seam.
    void Ring(FVector At,FVector Y,FVector Z,double R,FLinearColor Finish,bool Join,bool Build=true)
    {
        constexpr double D=.7071067811865475;
        constexpr double C[]={1.,D,0.,-D,-1.,-D,0.,D};
        const int32 K=P.Num();
        for (int J=0;J<Sides;++J)
        {
            const FVector Out=Y*C[J]+Z*C[(J+6)%Sides];
            Vertex(At+R*Out,Out,Finish);
            if (Join && Build)
            {
                const int32 A=K+J,B=K+(J+1)%Sides;
                Tri.Append({A-Sides,A,B-Sides,B-Sides,A,B});
            }
        }
    }
    void Rod(FVector A,FVector B,double R,FLinearColor Finish)
    {
        const FVector Axis=(B-A).GetSafeNormal();
        FVector Y,Z;
        Axis.FindBestAxisVectors(Y,Z);
        Z=Axis^Y;
        const int32 K=P.Num();
        Ring(A,Y,Z,R,Finish,false);
        Ring(B,Y,Z,R,Finish,true);
        for (int S=0;S<2;++S)
        {
            const int32 Base=P.Num();
            for (int J=0;J<Sides;++J)
            {
                const FVector Point=P[K+S*Sides+J];
                Vertex(Point,S ? Axis : -Axis,Finish);
            }
            for (int J=1;J<Sides-1;++J)
                if (S) Tri.Append({Base,Base+J+1,Base+J});
                else Tri.Append({Base,Base+J,Base+J+1});
        }
    }
    static FVector Ray(double A) {return FVector(0.,std::cos(A),std::sin(A));}
    void Hoop(double X,double R,double Bead,FLinearColor Finish)
    {
        for (int J=0;J<=48;++J)
        {
            const FVector Radial=Ray(J*FWinding::Tau/48.);
            Ring(FVector(X,0.,0.)+Radial*R,FVector::ForwardVector,Radial,Bead,Finish,J>0);
        }
    }
    static double Drop(const FWinding& W) {return W.Rim+5.8;}
    void Hardware(UProceduralMeshComponent& Handle,UProceduralMeshComponent& Drum,const FWinding& W)
    {
        const FLinearColor Oak(.24f,.095f,.032f,.60f),Hide(.086f,.026f,.012f,.74f);
        const FLinearColor Iron(.065f,.092f,.097f,.44f),Brass(.52f,.241f,.052f,.32f);
        const FVector Axis=FVector::ForwardVector;
        const double Arm=W.HalfWidth+1.75;
        const FVector Top(0.,0.,Drop(W));
        Reset();
        Rod(Top-Arm*Axis,Top+Arm*Axis,.54,Iron);
        Rod(Top-5.*Axis,Top+5.*Axis,1.22,Oak);
        for (int J=-4;J<=4;++J) Rod(Top+(J-.46)*Axis,Top+(J+.46)*Axis,1.32,Hide);
        for (double S:{-1.,1.})
        {
            const FVector A=Axis*S*Arm;
            Rod(A,A+Top,.53,Iron);
            Rod(A-.9*Axis,A+.9*Axis,.87,Brass);
            Rod(Top+Axis*(4.62*S),Top+Axis*(5.15*S),1.35,Brass);
        }
        Submit(Handle,0);
        Reset();
        Rod(-Axis*(Arm-.75),Axis*(Arm-.75),W.Core,Oak);
        for (double S:{-1.,1.})
        {
            const double X=S*W.HalfWidth;
            const FVector Hub=X*Axis;
            Hoop(X,W.Rim,.52,Iron);
            Hoop(X+.33*S,W.Rim-.38,.16,Brass);
            Hoop(X,W.Core,.5,Brass);
            // One indexed spoke and a brass rivet make real rotation visible
            // even edge-on and when only one turn remains.
            for (int J=0;J<6;++J)
            {
                const FVector Out=Ray(FWinding::Tau*J/6.);
                Rod(Hub+Out*(W.Core-.38),Hub+Out*W.Rim,.49,J==0 ? Brass : Oak);
                const FVector Stud=Hub+Out*(W.Rim-.82);
                Rod(Stud,Stud+Axis*(.61*S),.27,J==0 ? Hide : Brass);
            }
        }
        Submit(Drum,0);
    }
    void Wrap(UProceduralMeshComponent& Drum,const FWinding& W,int I,double Stop,FLinearColor Dye)
    {
        const bool Build=Drum.GetNumSections()<=I+1;
        const int Last=W.Passes*FWinding::Samples+FWinding::Half;
        Reset();
        // Fixed buffer. Unwound rings coincide at the departing cross-section,
        // so take-up restores every sample without recreating the mesh.
        for (int J=0;J<=Last;++J)
        {
            const double T=FMath::Min(double(J)/FWinding::Samples,Stop);
            const auto Payout=W.At(I,T);
            const double Angle=-FWinding::Tau*Payout.Turns;
            const FVector Out=Ray(Angle);
            const double U=FMath::Max(0.,T-W.Passes);
            const double Rate=.5*W.Pitch*(FWinding::Tau-(FWinding::Tau-2.)*std::cos(2.*FWinding::Tau*U));
            const double S=FWinding::Bend(U);
            const FVector Tgt=(FVector::ForwardVector*((I&1 ? -1. : 1.)*Rate*std::cos(S))+
                Out*(Rate*std::sin(S))-(FVector::ForwardVector^Out)*(FWinding::Tau*Payout.R)).GetSafeNormal();
            const FVector Z=(Tgt^Out).GetSafeNormal();
            Ring(FVector(Payout.X,0.,0.)+Out*Payout.R,Z^Tgt,Z,W.Radius,Dye,J>0,Build);
        }
        Submit(Drum,I+1);
    }
};
}
