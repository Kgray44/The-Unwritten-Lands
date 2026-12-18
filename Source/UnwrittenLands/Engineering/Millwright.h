#pragma once

#include "ProceduralMeshComponent.h"

namespace Ingenuity::Millwright
{
// Each rigid assembly shares one section. RGB is reflectance, alpha is the
// roughness channel of the project's existing Field Finish material.
inline const FLinearColor Oak(.31f,.13f,.047f,.74f), Heart(.16f,.057f,.021f,.83f),
    Gunmetal(.12f,.16f,.18f,.39f), Bronze(.79f,.41f,.125f,.34f),
    Copper(.71f,.226f,.083f,.37f), Enamel(.018f,.15f,.166f,.62f),
    Cream(.85f,.71f,.44f,.78f), Vermilion(.59f,.061f,.023f,.67f);

inline FLinearColor Grain(FLinearColor C,double T)
{
    const float Shade=float(.92+.095*FMath::Sin(T*1.783)+.047*FMath::Cos(T*3.89));
    return {C.R*Shade,C.G*Shade,C.B*Shade,C.A};
}

struct FJoinery
{
    TArray<FVector> Points,Normals;
    TArray<int32> Faces;
    TArray<FLinearColor> Colors;
    void Quad(FVector A,FVector B,FVector C,FVector D,FVector Out,FLinearColor Color)
    {
        FVector N=FVector::CrossProduct(B-A,C-A).GetSafeNormal();
        if (FVector::DotProduct(N,Out)<0.) { Swap(B,D); N=-N; }
        const int I=Points.Num();
        Points.Append({A,B,C,D});
        Faces.Append({I,I+2,I+1,I,I+3,I+2});
        for (int K=0;K<4;++K)
        {
            Normals.Add(N);
            Colors.Add(Grain(Color,I*.03+K*.32));
        }
    }

    // Chamfered rail with rectangular cross-section. Long axis is local Z.
    void Rail(FVector A,FVector B,double Width,double Depth,FLinearColor Finish,FVector Across=FVector::ForwardVector)
    {
        const auto Z=(B-A).GetSafeNormal();
        if (FMath::Abs(Z|Across)>.98) Across=FVector::RightVector;
        const auto Y=(Z^Across).GetSafeNormal();
        const auto X=Y^Z;
        const double W=Width*.5,H=Depth*.5,E=FMath::Min(1.2,FMath::Min(W,H)*.32);
        const double U[]={W-E,W,W,W-E,E-W,-W,-W,E-W};
        const double V[]={-H,E-H,H-E,H,H,H-E,E-H,-H};
        FVector P[8];
        for (int I=0;I<8;++I) P[I]=U[I]*X+V[I]*Y;
        for (int I=0;I<8;++I)
        {
            const int J=(I+1)%8;
            Quad(A+P[I],B+P[I],B+P[J],A+P[J],P[I]+P[J],Finish);
            if (I%2==0)
            {
                const int K=(I+2)%8;
                Quad(A,A+P[I],A+P[J],A+P[K],-Z,Finish);
                Quad(B,B+P[I],B+P[J],B+P[K],Z,Finish);
            }
        }
    }
    // Axial section of a turned ring, with an actual open centre.
    void Rim(FVector C,double Inner,double Outer,double Width,FLinearColor Finish,int Count=48,
             FVector Axis=FVector::ForwardVector)
    {
        const FVector X=Axis*Width*.5;
        const FVector U=FVector::RightVector,V=Axis^U;
        auto R=[&](int I)
        {
            const double T=I*2.*UE_DOUBLE_PI/Count;
            return U*FMath::Cos(T)+V*FMath::Sin(T);
        };
        for (int I=0;I<Count;++I)
        {
            const FVector A=R(I),B=R(I+1);
            const FLinearColor F=Grain(Finish,I);
            for (double S : {-1.,1.})
            {
                const FVector D=C+X*S;
                Quad(D+A*Inner,D+B*Inner,D+B*Outer,D+A*Outer,X*S,F);
                const double T=S>0. ? Outer : Inner;
                Quad(C+A*T-X,C+B*T-X,C+B*T+X,C+A*T+X,S*(A+B),F);
            }
        }
    }
    void Cog(int Teeth,double Radius,FLinearColor Metal)
    {
        const int Arms=Teeth==8 ? 4 : 8;
        Rim({},Radius*.74,Radius-2.8,7.8,Metal,Teeth*4);
        Rim({-4.,0.,0.},Radius-5.,Radius-3.7,1.2,Bronze,Teeth*4);
        Rim({},4.,9.,12.,Gunmetal,24);
        Rim({-6.5,0.,0.},1.,7.,2.,Bronze,24);
        for (int I=0;I<Teeth;++I)
        {
            const auto Q=FRotator(0,0,(I+.5)*360./Teeth);
            const auto Radial=Q.RotateVector(FVector::UpVector);
            Rail(Radial*(Radius-3.5),Radial*(Radius+2.6),7.6,6.4,Metal);
        }
        for (int I=0;I<Arms;++I)
        {
            const auto Q=FRotator(0,0,I*360./Arms);
            const auto D=Q.RotateVector(FVector::UpVector);
            Rail(6.*D,(Radius*.75)*D,6.,5.5,Metal);
            if (Teeth>8)
            {
                Rail(FVector(-3.1,0,0)+10.*D,FVector(-3.1,0,0)+44.*D,.7,1.6,Bronze);
                Rim(FVector(-4.,0,0)+D*49.,.2,1.7,2.,Bronze,8);
            }
        }
    }
    void Runner()
    {
        for (double Side : {-17.,17.})
        {
            Rim({Side,0.,0.},34.,43.,4.,Heart);
            Rim({Side+(Side<0. ? -2. : 2.),0.,0.},39.,41.,1.3,Bronze);
            for (int I=0;I<8;++I)
            {
                const auto D=FRotator(0,0,I*45.).RotateVector(FVector::UpVector);
                Rail(FVector(Side,0,0)+D*6.,FVector(Side,0,0)+D*36.,4.,6.,Oak);
                Rim(FVector(Side-2.,0,0)+D*37.,.15,1.45,2.,Bronze,8);
            }
        }
        for (int I=0;I<12;++I)
        {
            const auto Q=FRotator(0,0,I*30.);
            Rail(Q.RotateVector({-19.,0.,44.}),Q.RotateVector({19.,0.,44.}),
                 15.,5.,I==0 ? Vermilion : Grain(Oak,I),Q.RotateVector(FVector::RightVector));
        }
        Rim({},6.,11.,44.,Bronze,32);
    }
    UProceduralMeshComponent* FinishOn(USceneComponent* Parent,UMaterialInterface* Material)
    {
        auto* Mesh=NewObject<UProceduralMeshComponent>(Parent->GetOwner());
        Mesh->SetupAttachment(Parent);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetMaterial(0,Material);
        Mesh->CreateMeshSection_LinearColor(0,Points,Faces,Normals,{},{},{},{},Colors,{},false,false);
        Mesh->RegisterComponent();
        return Mesh;
    }
};
}
