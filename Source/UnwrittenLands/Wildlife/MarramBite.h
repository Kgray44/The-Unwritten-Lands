#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"

// Local muzzle aim only. Never feeds back into habitat, appetite or movement.
struct FMarramBite
{
    TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> Patch;
    TWeakObjectPtr<UStaticMesh> Asset;
    int32 Item=INDEX_NONE,Blade=INDEX_NONE;
    FTransform Grass=FTransform::Identity;
    double Yaw=0.,Gap=2.;
    FVector BaseCm=FVector::ZeroVector;
    FVector TipsCm[3]{};

    double WorstGap(const FVector& Point) const
    {
        double Worst=0.;
        for (const FVector& Tip:TipsCm)
            Worst=FMath::Max(Worst,FVector::Dist(Point,FMath::ClosestPointOnSegment(Point,BaseCm,Tip)));
        return Worst;
    }

    bool Current(const AActor& Owner) const
    {
        auto* Batch=Patch.Get();
        FTransform Pose;
        return !Owner.IsHidden() && Batch && Batch->GetOwner()==&Owner && Batch->IsRegistered() &&
            Batch->IsVisible() && !Batch->bHiddenInGame && Asset.IsValid() &&
            Batch->GetStaticMesh()==Asset.Get() && Batch->GetInstanceTransform(Item,Pose,true) &&
            Pose.Equals(Grass,.0001);
    }
};

namespace Wilds::Browse
{
// Source centimetres. BrowseGrass.py verifies every lower centreline
// against all three authored details. Dry straw is excluded.
struct FStem { int32 Blade; double X,Y,U,V,Z; };
inline constexpr FStem Stems[]={
    {0, 0.190896, 0.045227, 10.640848, 2.521046, 40.242283},
    {1, -1.345596, 0.452887, -12.208431, 4.108992, 41.981448},
    {2, -0.104020, -2.137413, -1.265157, -25.996462, 37.486380},
    {3, -4.280279, 12.702273, 6.301479, 27.018204, 24.982379},
    {4, -7.697778, 8.089108, -23.344588, 7.333527, 32.218205},
    {5, -6.379999, 6.537185, 0.964607, -2.166832, 31.193136},
    {6, 1.415642, -20.669629, -1.601419, -0.320722, 17.399583},
    {7, -0.722826, -22.478063, -14.258648, -32.669004, 24.362691},
    {8, 3.949209, -19.608766, 12.047534, -15.605484, 29.273692},
    {9, 8.573770, 24.398515, 1.823935, 27.263467, 24.918196},
    {10, 14.625586, 19.833042, 17.671258, 11.543165, 39.741517},
    {11, 15.308460, 26.400124, 18.230638, 34.310560, 27.478473},
    {12, -32.979014, -5.851781, -48.533179, -11.300880, 19.922697},
    {13, -28.040076, -6.122335, -12.602544, -16.440563, 24.106397},
    {14, -31.020921, -3.177338, -34.645330, 2.640915, 14.190555},
    {18, -14.050474, 35.846012, -14.226159, 27.761651, 24.282185},
    {19, -11.281545, 39.689926, 3.523154, 53.178491, 26.654475},
    {20, -17.764464, 34.488334, -25.880234, 28.622551, 22.589753},
    {24, 58.444202, 9.886869, 72.408307, 10.301451, 20.717808},
    {25, 52.997141, 9.869550, 33.900280, 12.255827, 19.549376},
    {26, 56.245177, 4.848240, 60.714838, -4.624197, 34.784749},
    {27, -46.912945, 17.914739, -37.078180, 31.147033, 37.048341},
    {28, -49.737579, 14.333734, -58.919189, 2.801118, 26.766784},
    {29, -43.929353, 15.931791, -30.553423, 10.010402, 36.118034},
    {30, 18.538070, -56.103868, 14.847193, -50.228067, 19.050902},
    {31, 18.647612, -61.274115, 11.559173, -74.397555, 15.521339},
    {32, 25.042382, -56.127292, 38.010464, -49.672738, 21.376846},
    {33, 6.317037, 52.362959, -8.066355, 49.031623, 25.786272},
    {34, 11.659840, 48.218186, 15.938224, 39.576441, 25.822482},
    {35, 10.102686, 56.146919, 15.580317, 76.523791, 25.547917},
    {42, -34.270689, 34.532256, -26.913759, 27.058870, 24.357340},
    {43, -36.475950, 40.797283, -32.592822, 50.878776, 22.545412},
    {44, -39.576947, 36.249660, -57.014948, 21.725967, 26.492403},
    {45, -3.708711, -69.070251, 4.142809, -71.173032, 24.775152},
    {46, -7.474464, -67.139735, -18.149660, -61.555932, 25.632080},
    {47, -1.306342, -73.132467, 7.932250, -87.963993, 21.164412},
    {48, 61.192272, 41.214874, 69.030147, 45.129359, 14.669593},
    {49, 55.927347, 38.705872, 33.894410, 30.919429, 14.246895},
    {50, 58.002215, 38.673135, 77.699460, 33.562974, 15.422358},
    {51, -65.167522, 22.240910, -62.712599, 38.011958, 14.027801},
    {52, -68.614546, 14.786365, -85.969344, 2.004197, 12.200252},
    {53, -64.523333, 17.140954, -51.405627, 21.074523, 16.322613},
    {54, 64.595555, -41.167159, 59.390267, -37.727797, 18.079598},
    {55, 68.563651, -47.592896, 76.393492, -67.752563, 15.477534},
    {56, 67.218324, -40.934721, 70.905978, -32.083251, 14.587071},
};

inline FVector Jaw() { return FVector(13.464,0.,2.746); }

inline void Try(FMarramBite& Best,const FTransform& Rabbit,
    UHierarchicalInstancedStaticMeshComponent& Batch,int32 Index,const FTransform& Plant)
{
    const FVector Mouth=Jaw();
    const FVector Pivot(6.417,0.,Mouth.Z);
    for (const auto& Stem:Stems)
    {
        const FVector Root(Stem.X,Stem.Y,-6.);
        const FVector End(Stem.U,Stem.V,Stem.Z);
        const auto Local=[&](FVector P){ return Rabbit.InverseTransformPosition(Plant.TransformPosition(P)); };
        const FVector Base=Local(Root);
        const auto Next=[&](double T)
        {
            return Local(Root+T*(End-Root)+FVector(0.,0.,20.*T*(1.-T)));
        };
        const FVector Near=Next(.46);
        const FVector D=Near-Base;
        if (!(D.Z>0. && Base.Z<Mouth.Z && Near.Z>Mouth.Z)) continue;
        const FVector At=Base+D*((Mouth.Z-Base.Z)/D.Z);
        const double Yaw=FMath::Clamp(FMath::Atan2(At.Y,At.X-Pivot.X),-.34,.34);
        const FVector Aim=Pivot+FQuat(FVector::UpVector,Yaw).RotateVector(Mouth-Pivot);
        // Require the lower blade at jaw height through both LOD changes.
        double Gap=FVector::Dist(At,Aim);
        if (!(Gap<Best.Gap)) continue;
        for (const FVector& Tip:{Next(.53),Local(End)})
        {
            if (!(Tip.Z>Mouth.Z)) {Gap=Best.Gap; break;}
            const FVector Point=Base+(Tip-Base)*((Mouth.Z-Base.Z)/(Tip.Z-Base.Z));
            Gap=FMath::Max(Gap,FVector::Dist(Point,Aim));
        }
        if (Gap<Best.Gap)
        {
            Best.Patch=&Batch;
            Best.Asset=Batch.GetStaticMesh();
            Best.Grass=Plant;
            Best.Item=Index;
            Best.Blade=Stem.Blade;
            Best.Yaw=Yaw;
            Best.Gap=Gap;
            Best.BaseCm=Base;
            Best.TipsCm[0]=Near;
            Best.TipsCm[1]=Next(.53);
            Best.TipsCm[2]=Local(End);
        }
    }
}
}
