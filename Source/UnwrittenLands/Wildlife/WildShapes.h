#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "WildEcology.h"

namespace Wilds
{
struct Pose
{
    FVector Position=FVector::ZeroVector;
    FRotator Facing=FRotator::ZeroRotator;
    double Beat=0.,Effort=0.,Look=0.,Glow=0.,Head=0.,Rest=0.,Listen=0.;
    FQuat Ground=FQuat::Identity;
    bool Valid=true;
};

inline FColor Pigment(uint32 Hex)
{
    return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex),0)).ToFColor(false);
}

// One persistent section per local group. Centimetres, +X nose, +Y right.
// Reuse indices and vertex allocations through the entire animation.
struct Skin
{
    TArray<FVector> P,N;
    TArray<FColor> Colors;
    TArray<int32> Tri;
    FVector Center=FVector::ZeroVector;
    FQuat Q=FQuat::Identity;
    double Scale=1.;
    bool First=true;
    void Begin()
    {
        P.Reset(); N.Reset(); Colors.Reset();
        First=Tri.IsEmpty();
    }
    void Vertex(FVector A,FVector Normal,FColor C)
    {
        P.Add(Center+Q.RotateVector(A*Scale));
        N.Add(Q.RotateVector(Normal));
        Colors.Add(C);
    }
    void Quad(int A,int B,int C,int D)
    {
        if (First) Tri.Append({A,B,C,A,C,D});
    }
    // Cross sections from rump to nose. Diffuse dorsal/ventral split and
    // a tapered snout make the profiles legible from the walking camera.
    void Oval(FVector O,FVector R,FColor Top,FColor Belly,double Tilt=0.,int Sides=8,
              double Yaw=0.,double Sweep=0.);
    void Blade(FVector Base,FVector Tip,FVector HalfWidth,FColor Root,FColor Edge);
    void Bird(bool Sea,const Pose& A);
    void Insect(bool Light,const Pose& A);
    void Fish(const Pose& A);
    void Hare(const Pose& A);
};
}
