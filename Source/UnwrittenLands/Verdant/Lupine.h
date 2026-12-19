#pragma once
#include "ProceduralMeshComponent.h"
#include "../CoastField.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Zephyr/Zephyr.h"
#include "WoodlandDisplay.h"
#endif

namespace Verdant::Wildwood
{
// Each raceme has its own curved axis, palmate leaves and a spiral of
// flowers. Plant-local height controls bend at every shared attachment.
struct FLupines
{
    TArray<FVector> Points,Normals;
    TArray<int32> Indices;
    TArray<FProcMeshTangent> Tangents;
    TArray<FLinearColor> Colors;
    TArray<FVector2D> UV;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && defined(VERDANT_ZEPHYR_BLOOM) && VERDANT_ZEPHYR_BLOOM
    // First edge of the folded middle petal of each spike. The buffer is
    // discarded with the patch immediately after component registration.
    TArray<int32> PetalEdges;
    static bool TrialBlooms()
    {
        static const bool Enabled=ReviewLayer(TEXT("ZephyrBlooms")) && !ReviewLayer(TEXT("ZephyrOff"));
        return Enabled;
    }
#endif

    void Grow(unsigned Seed,int I,int J,const FVector& Base,double Scale)
    {
        auto R=[&](int K){return Coast::Unit(Seed,I,J,16400+K);};
        auto Radial=[](double T){return FVector(std::cos(T),std::sin(T),0.);};
        const FVector Z=FVector::UpVector;
        const double Length=(54.+25.*R(0))*Scale;
        const FVector Lean=Radial(6.283*R(1))*(Length*(.05+.19*R(2)));
        auto Axis=[&](double H)
        {
            const double A=std::floor(8.*H)/8.;
            return Base+Z*(H*Length)+Lean*(A*A+(H-A)*(2.*A+.125));
        };
        const FLinearColor Stem(.054f,.14f,.019f),Leaf(.055f,.202f,.054f);
        const auto Bloom=FMath::Lerp(FLinearColor(.079f,.04f,.37f),FLinearColor(.49f,.13f,.42f),float(R(3)));
        auto Blade=[&](FVector A,FVector B,FVector Half,FLinearColor Tint,double Tip)
        {
            const int32 Start=Points.Num();
            const FVector T=Half.GetSafeNormal(),N=(T^(B-A)).GetSafeNormal();
            auto Put=[&](FVector P,double U,double V)
            {
                Points.Add(P);
                Normals.Add(N);
                Tangents.Emplace(T,false);
                auto Color=Tint*(.65f+.35f*float(V));
                Color.A=FMath::Clamp(float((P.Z-Base.Z)/Length),0.f,1.f);
                Colors.Add(Color);
                UV.Emplace(U,V);
            };
            Put(A-Half,.12,0.); Put(A+Half,.88,0.);
            Put(B-Half*Tip,.47,1.); Put(B+Half*Tip,.53,1.);
            for (int K:{0,2,1,1,2,3}) Indices.Add(Start+K);
        };
        for (int K=0;K<8;++K)
        {
            const FVector A=Axis(K ? K/8. : -.14),B=Axis((K+1)/8.);
            for (int N=0;N<2;++N) Blade(A,B,Radial(N*1.5708)*(.29*Scale),Stem,.96);
        }
        for (int K=0;K<5;++K)
        {
            const FVector A=Axis(.11+.087*K);
            const double Angle=K*2.39996+R(4)*6.283;
            const FVector B=A+(Radial(Angle)*(17.-K*1.8)+Z*(6.+4.*R(5+K)))*Scale;
            Blade(A,B,Radial(Angle+1.57)*(.18*Scale),Stem,.7);
            const int Fingers=6+int(4.*R(12+K));
            for (int M=0;M<Fingers;++M)
            {
                const double T=Angle+4.6*(M/double(Fingers-1)-.5);
                const auto D=Radial(T)*((7.+4.*R(20+10*K+M))*Scale);
                const auto W=Radial(T+1.5708)*(.82*Scale);
                const auto Ridge=B+D*.6+Z*(1.9*Scale);
                Blade(B,Ridge,.12*W,Leaf,8.);
                Blade(Ridge,B+D+Z*Scale,.96*W,Leaf,.04);
            }
        }
        const int Buds=27+int(16.*R(75));
        for (int K=0;K<Buds;++K)
        {
            const double T=K/double(Buds-1),H=.60+.4*T,Angle=K*2.39996+R(76)*6.283;
            const double Size=Scale*(1.-.66*T*T);
            const auto A=Axis(H),D=Radial(Angle)*Size,W=Radial(Angle+1.5708)*Size;
            const auto B=A+2.25*D+.66*Size*Z;
            Blade(A,B,.39*W,Bloom,2.2);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && defined(VERDANT_ZEPHYR_BLOOM) && VERDANT_ZEPHYR_BLOOM
            if (K==Buds/2 && PetalEdges.Num()<64 && TrialBlooms()) PetalEdges.Add(Points.Num());
#endif
            Blade(B,B+1.6*Size*Z-.54*D,.91*W,FMath::Lerp(Bloom,FLinearColor(.9f,.72f,.89f),float(.22+.42*T)),.43);
            Blade(B,B+.85*D-.5*Size*Z,.79*W,Bloom,.33);
        }
    }
};
}
