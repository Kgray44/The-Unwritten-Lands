#pragma once

#include "ProceduralMeshComponent.h"

// Two handles and two moving jaws in centimetres. +X points down the blades,
// +Y is the pivot pin. A concave seat and mating blade pass on opposite faces of
// Y=0. Animate only the hinge transforms, never regenerate a moving mesh.
namespace ExplorerCutterArt
{
struct FForge
{
    TArray<FVector> Points,Normals;
    TArray<int32> Indices;
    TArray<FLinearColor> Colour;

    // The existing FieldFinish uses vertex alpha for roughness.
    const FLinearColor Steel{.135f,.174f,.189f,.46f};
    const FLinearColor Edge{.49f,.54f,.55f,.26f};
    const FLinearColor Brass{.63f,.315f,.08f,.32f};
    const FLinearColor Patina{.058f,.084f,.079f,.52f};
    const FLinearColor Walnut{.24f,.062f,.016f,.61f};
    const FLinearColor Leather{.092f,.032f,.016f,.78f};

    void Face(FVector A,FVector B,FVector C,const FVector& Out,FLinearColor Shade)
    {
        FVector N=((B-A)^(C-A)).GetSafeNormal();
        if (N.IsNearlyZero()) return;
        if ((N|Out)<0.) {Swap(B,C); N=-N;}
        const int32 I=Points.Num();
        Points.Append({A,B,C});
        Indices.Append({I,I+2,I+1});
        for (int32 J=0;J<3;++J) { Normals.Add(N); Colour.Add(Shade); }
    }

    void Quad(FVector A,FVector B,FVector C,FVector D,FVector Out,FLinearColor Shade)
    {
        Face(A,B,C,Out,Shade);
        Face(A,C,D,Out,Shade);
    }

    void Pin(double Low,double High,double Radius,FLinearColor Shade)
    {
        auto Rim=[Radius](double Y,int32 I)
        {
            const double T=I*UE_DOUBLE_PI/10.;
            return FVector(Radius*FMath::Cos(T),Y,Radius*FMath::Sin(T));
        };
        for (int32 I=0;I<20;++I)
        {
            const FVector A=Rim(Low,I), B=Rim(Low,I+1), C=Rim(High,I+1), D=Rim(High,I);
            Quad(A,B,C,D,Rim(0.,I),Shade);
            Face(FVector(0.,Low,0.),B,A,-FVector::RightVector,Shade);
            Face(FVector(0.,High,0.),C,D,FVector::RightVector,Shade);
        }
    }

    void Handle(double S)
    {
        // Ferrules, palm swell, turned grip, two dark collars and a flared butt.
        struct FStation { double X,Y,Z,Width,Depth; FLinearColor Finish; };
        const FStation Rings[]={
            {-.55,.35,.02,.32,.66,Steel},{-1.8,.35,.18,.32,.56,Steel},
            {-3.,.26,.52,.38,.44,Steel},{-3.40,.12,.64,.45,.47,Steel},
            {-3.45,.10,.66,.59,.58,Brass},{-3.94,.08,.68,.62,.61,Brass},
            {-4.04,.07,.70,.65,.64,Patina},{-4.24,.05,.73,.66,.63,Brass},
            {-4.4,.04,.76,.73,.72,Walnut},{-4.62,.0,.78,.76,.72,Leather},
            {-5.,0.,.82,.78,.74,Walnut},{-6.,0.,.89,.82,.77,Walnut},
            {-7.55,0.,.94,.87,.82,Walnut},{-9.35,0.,1.,.84,.77,Walnut},
            {-10.65,0.,1.10,.80,.73,Walnut},{-11.,0.,1.14,.82,.74,Leather},
            {-11.45,0.,1.20,.85,.77,Walnut},{-11.60,0.,1.23,.85,.77,Brass},
            {-11.95,0.,1.29,.91,.81,Walnut},{-12.35,0.,1.38,.94,.85,Walnut},
            {-12.6,0.,1.43,.84,.76,Leather},{-12.74,0.,1.46,.62,.56,Brass}
        };
        auto Core=[S](FStation R){return FVector(R.X,S*R.Y,-S*R.Z);};
        auto Rim=[&](FStation R,int32 I)
        {
            const double Angle=I*UE_DOUBLE_PI/6.;
            return Core(R)+FVector(0.,R.Width*FMath::Cos(Angle),R.Depth*FMath::Sin(Angle));
        };
        for (int32 I=0;I<12;++I)
        {
            for (int32 J=1;J<int32(UE_ARRAY_COUNT(Rings));++J)
            {
                const auto& A=Rings[J-1];
                const auto& B=Rings[J];
                FLinearColor Shade=B.Finish;
                if (Shade==Walnut)
                {
                    const float Grain=float(.95+.09*FMath::Sin(I*4.2+.23*J));
                    Shade.R*=Grain; Shade.G*=Grain;
                }
                Quad(Rim(A,I),Rim(A,I+1),Rim(B,I+1),Rim(B,I),Rim(A,I)-Core(A),Shade);
            }
            const auto& End=Rings[UE_ARRAY_COUNT(Rings)-1];
            Face(Core(End),Rim(End,I),Rim(End,I+1),-FVector::ForwardVector,Leather);
            Face(Core(Rings[0]),Rim(Rings[0],I),Rim(Rings[0],I+1),FVector::ForwardVector,Steel);
        }
    }

    void Jaw(double S)
    {
        struct FBlade { double X,Lip,Back; };
        const FBlade Shape[]={{.35,-.36,1.02},{1.25,-.22,1.29},{2.1,-.1,1.51},
            {2.9,.08,1.84},{3.65,.35,2.07},{4.5,.55,2.18},{5.55,.66,2.16},
            {6.35,.58,1.97},{7.05,.4,1.62},{7.6,.09,1.08},{8.04,-.36,.43},{8.21,-.44,-.03}};
        auto Ring=[S](FBlade B,int32 I)
        {
            // The lower blade bypasses the inside face of the hook. Closing
            // overlaps both lips by 1.2 mm even in the deepest part of the seat.
            if (S<0.) B.Lip=FMath::Min(B.Lip,-B.Lip-.12);
            const double Width=.84-.38*B.X/8.21;
            const double T=B.Back-B.Lip;
            switch (I)
            {
            case 0: return FVector(B.X,S*.018,S*B.Lip);
            case 1: return FVector(B.X,S*Width,S*(B.Lip+T*.41));
            case 2: return FVector(B.X,S*Width,S*(B.Back-T*.16));
            case 3: return FVector(B.X,S*Width*.71,S*B.Back);
            default: return FVector(B.X,S*.018,S*B.Back);
            }
        };
        for (int32 I=0;I<5;++I)
        {
            const int32 Next=(I+1)%5;
            for (int32 J=1;J<int32(UE_ARRAY_COUNT(Shape));++J)
            {
                const auto A=Shape[J-1], B=Shape[J];
                const FVector V=Ring(A,I),W=Ring(A,Next);
                const FVector Out=(V+W-Ring(A,0)-Ring(A,4))*.5-FVector(0.,S*.20,0.);
                Quad(V,W,Ring(B,Next),Ring(B,I),Out,I==0 ? Edge : I==2 ? Brass : Steel);
            }
        }
        for (int32 I=1;I<4;++I)
        {
            const auto End=Shape[UE_ARRAY_COUNT(Shape)-1];
            Face(Ring(End,0),Ring(End,I),Ring(End,I+1),FVector::ForwardVector,Edge);
            Face(Ring(Shape[0],0),Ring(Shape[0],I),Ring(Shape[0],I+1),-FVector::ForwardVector,Steel);
        }
    }

    void Hub(double S)
    {
        // Two nested bronze bearing caps cover the compound hinge.
        Pin(FMath::Min(.01*S,.92*S),FMath::Max(.01*S,.92*S),1.33,Steel);
        Pin(FMath::Min(.92*S,1.02*S),FMath::Max(.92*S,1.02*S),.95,Patina);
        Pin(FMath::Min(1.02*S,1.19*S),FMath::Max(1.02*S,1.19*S),.71,Brass);
        Pin(FMath::Min(1.19*S,1.24*S),FMath::Max(1.19*S,1.24*S),.38,Edge);
    }

    void Build(UProceduralMeshComponent& Piece,double S,bool Cutting)
    {
        if (Cutting) Jaw(S);
        else { Handle(S); Hub(S); }
        Piece.CreateMeshSection_LinearColor(0,Points,Indices,Normals,{},{},{},{},Colour,{},false,false);
    }
};
}
