#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "ExplorerTunic.h"

// Approximate Ridge/Hill on cooked builds without readable garment buffers.
// The caller clears and finishes the surface. The points here are a separate
// pattern with hand-set articulation, not samples of the garment's skinning.
namespace ExplorerTunicPattern
{
inline bool Fit(ExplorerDrape::Tunic& Surface, USkeletalMeshComponent& Body, const FTransform& Frame)
{
    const auto* Asset=Body.GetSkeletalMeshAsset();
    if (!Asset || Frame.ContainsNaN()) return false;
    const auto& Inverse=Asset->GetRefBasesInvMatrix();
    const auto& Pose=Body.GetComponentSpaceTransforms();
    enum EJoint
    {
        Pelvis, Spine1, Spine2, Spine3, Spine4, Neck, CollarL, CollarR,
        ArmL, ArmR, ThighL, ThighR, JointCount
    };
    static const FName Names[JointCount]={
        TEXT("pelvis"),TEXT("spine_01"),TEXT("spine_02"),TEXT("spine_03"),TEXT("spine_04"),
        TEXT("neck_01"),TEXT("clavicle_l"),TEXT("clavicle_r"),TEXT("upperarm_l"),
        TEXT("upperarm_r"),TEXT("thigh_l"),TEXT("thigh_r")
    };
    // Map a reference-pattern point directly into the neck's yaw frame.
    // Resolve all joints first so a missing rig never leaves a partial fit.
    const FMatrix Local=Body.GetComponentTransform().GetRelativeTransform(Frame).ToMatrixWithScale();
    FMatrix Skin[JointCount];
    for (int32 I=0; I<JointCount; ++I)
    {
        const int32 Bone=Body.GetBoneIndex(Names[I]);
        if (!Inverse.IsValidIndex(Bone) || !Pose.IsValidIndex(Bone)) return false;
        Skin[I]=FMatrix(Inverse[Bone])*Pose[Bone].ToMatrixWithScale()*Local;
        if (Skin[I].ContainsNaN()) return false;
    }
    auto At=[&](EJoint Joint,const FVector& Point)
    {
        return FVector(Skin[Joint].TransformPosition(Point));
    };
    auto Add=[&](const FVector& Point,bool Upper)
    {
        Surface.Include(float(Point.X),float(Point.Y),float(Point.Z),Upper);
    };

    // Cross sections of the original travel coat, cm. Bind X points left,
    // Y forward and Z up. Include the front only where the mantle wraps
    // around the shoulders. The skirt drops another 2 cm at the back.
    struct FBand
    {
        double Z, Width, Depth, CenterY;
        EJoint Low, High;
        double Blend, Sleeve;
    };
    static constexpr FBand Bands[]={
        {76,  24.6,18.5, 1.0, Pelvis,Pelvis,0.,0.},
        {80,  24.3,18.2, 1.0, Pelvis,Pelvis,0.,0.},
        {84,  23.7,17.7, 1.0, Pelvis,Pelvis,0.,0.},
        {88,  22.6,16.8, 1.0, Pelvis,Pelvis,0.,0.},
        {92,  21.3,15.5, 1.0, Pelvis,Pelvis,0.,0.},
        {96,  19.6,13.5, 1.2, Pelvis,Spine1,.1,0.},
        {100, 17.4,12.4, 1.5, Pelvis,Spine1,.4,0.},
        {104, 16.7,12.3, 2.0, Spine1,Spine2,.2,0.},
        {108, 16.6,13.0, 2.4, Spine1,Spine2,.7,0.},
        {112, 16.6,13.1, 2.5, Spine2,Spine3,.4,0.},
        {116, 16.9,13.3, 2.4, Spine2,Spine3,.8,0.},
        {120, 17.8,13.7, 2.2, Spine3,Spine4,.4,0.},
        {124, 18.8,14.4, 2.1, Spine3,Spine4,.7,0.},
        {127, 19.2,14.4, 2.0, Spine3,Spine4,.9,0.},
        {130, 19.7,14.4, 1.7, Spine4,Neck,0.,0.},
        {134, 20.0,13.6, 1.0, Spine4,Neck,.06,.18},
        {138, 20.2,12.3, 0.1, Spine4,Neck,.14,.52},
        {142, 19.7,10.6,-1.0, Spine4,Neck,.28,.82},
        {145, 18.1, 9.3,-1.4, Spine4,Neck,.42,.86},
        {147, 15.4, 9.0,-1.4, Spine4,Neck,.54,.72},
        {149, 11.6, 8.7,-1.4, Spine4,Neck,.62,.30},
        {151,  9.0, 8.2,-1.4, Spine4,Neck,.78,0.},
        {153,  8.3, 7.9,-1.4, Spine4,Neck,.92,0.}
    };
    // The short outer sleeve follows the raised arm back toward the
    // clavicle. The existing moving arm segments guard the forearms.
    struct FCap
    {
        double X, Y, Z, Width, Depth, Reach;
    };
    static constexpr FCap Caps[]={
        {32.,-1.6,122.,6.8,6.6,1.},
        {29.,-1.9,126.,7.9,7.7,1.},
        {26.,-2.0,130.,8.3,8.1,1.},
        {23.,-2.1,134.,8.7,8.4,.98},
        {20.,-2.3,138.,8.8,8.5,.92},
        {16.7,-2.5,142.,8.8,8.4,.78},
        {14.6,-2.4,145.,7.6,7.3,.53},
        {11.5,-2.0,148.,4.7,4.7,.20}
    };
    // Quarter ellipse at 7.5 degree intervals. At the widest hem the
    // spacing is under 3.3 cm, within the dilated support bins.
    static constexpr double Arc[][2]={
        {0.,1.},{.13053,.99144},{.25882,.96593},{.38268,.92388},
        {.50000,.86603},{.60876,.79335},{.70711,.70711},{.79335,.60876},
        {.86603,.50000},{.92388,.38268},{.96593,.25882},{.99144,.13053},{1.,0.}
    };
    for (int32 Side : {-1,1})
    {
        const EJoint Thigh=Side>0 ? ThighL : ThighR;
        const EJoint Collar=Side>0 ? CollarL : CollarR;
        const EJoint Arm=Side>0 ? ArmL : ArmR;
        for (const auto& Band:Bands)
        {
            const bool Upper=Band.Z>=130.;
            const double Skirt=FMath::Clamp((96.-Band.Z)/20.,0.,1.);
            for (int32 J=0; J<=(Upper ? 24 : 12); ++J)
            {
                if (Side<0 && (J==0 || J==24)) continue;
                const auto& Unit=Arc[J<=12 ? J : 24-J];
                const double Back=J<=12 ? Unit[1] : -Unit[1];
                const double Across=Band.Width*Unit[0];
                const FVector P(Side*Across,Band.CenterY-Band.Depth*Back,Band.Z-2.*Skirt*Back);
                FVector V=At(Band.Low,P);
                if (Band.Blend>0.) V=FMath::Lerp(V,At(Band.High,P),Band.Blend);
                if (Skirt>0.)
                {
                    // Share the central rear fold with the pelvis so
                    // alternating thigh motion does not split the back.
                    const double Pull=Skirt*(.28+.64*FMath::Min(Across/12.,1.));
                    const double Left=FMath::Clamp(.5+P.X/20.,0.,1.);
                    const FVector Leg=Across>=10. ? At(Thigh,P) :
                        FMath::Lerp(At(ThighR,P),At(ThighL,P),Left);
                    V=FMath::Lerp(V,Leg,Pull);
                }
                else if (Band.Sleeve>0. && Across>7.)
                {
                    const double Pull=Band.Sleeve*FMath::Clamp((Across-7.)/9.,0.,1.);
                    const FVector Shoulder=FMath::Lerp(At(Collar,P),At(Arm,P),.60);
                    V=FMath::Lerp(V,Shoulder,Pull);
                }
                Add(V,Upper);
            }
        }
        for (const auto& Cap:Caps)
        {
            // The arm slopes down and out in bind space. Span its
            // normal plane so a rising elbow lifts the lower sleeve rim.
            for (int32 J=0; J<48; J+=2)
            {
                const int32 K=J%24;
                const auto& Unit=Arc[K<=12 ? K : 24-K];
                const double Across=Cap.Width*Unit[0]*(J<24 ? 1. : -1.);
                const double Back=Cap.Depth*Unit[1]*(K<12 ? 1. : -1.);
                const FVector P(Side*(Cap.X+.8*Across),Cap.Y-Back,Cap.Z+.6*Across);
                Add(FMath::Lerp(At(Collar,P),At(Arm,P),Cap.Reach),true);
            }
        }
    }
    return true;
}
}
