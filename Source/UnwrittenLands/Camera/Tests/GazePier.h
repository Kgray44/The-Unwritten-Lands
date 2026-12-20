#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../GazeInteraction.h"
#include "../../Equipment/GrapplePier.h"
#include "GameFramework/SpringArmComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Read only after Super::UpdateCameraManager. No player commands, collision
// requests, projection modifications, Tick registration or screenshots.
namespace GazePier
{
inline void Sample(AHorizonController& PC,const FGrapplePier& Pier)
{
    static const bool Selected=FParse::Param(FCommandLine::Get(),TEXT("ReelEdge")) &&
        FParse::Param(FCommandLine::Get(),TEXT("TetherReview")) &&
        FParse::Param(FCommandLine::Get(),TEXT("unattended"));
    if (!Selected || !IsInGameThread() || !PC.IsLocalController() || PC.GetNetMode()!=NM_Standalone) return;

    const auto Reject=[](const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("GAZE_PIER frame=%llu ok=0 why=%s"),GFrameCounter,Why);
    };
    ACharacter* Walker=PC.GetCharacter();
    if (!IsValid(Walker) || Walker->GetController()!=&PC || PC.GetViewTarget()!=Walker ||
        !Pier.Current(*Walker) || Pier.Pieces.Num()!=18 || Pier.Base.ContainsNaN())
        return Reject(TEXT("site"));
    const auto* Rig=UFreeGazeCamera::Find(&PC);
    const auto* Arm=Walker->FindComponentByClass<USpringArmComponent>();
    FGazeIntent Intent;
    FSceneViewProjectionData View;
    FVector Dir;
    if (!IsValid(Rig) || Rig->IsDisabled() || !IsValid(Arm) || !Rig->ReadIntent(Intent,View) ||
        Intent.bEquipment || Intent.Current.Frame!=GFrameCounter ||
        !GazeInteraction::Detail::CentreDirection(View,Dir))
        return Reject(TEXT("cache"));

    // Undo the relative transform at the four continuous viewport edges.
    // Reverse Z puts the near plane at clip Z/W = 1. No global near or
    // assumed symmetric FOV. The centre ray comes from this same matrix.
    const FMatrix Clip=View.ViewRotationMatrix*View.ProjectionMatrix;
    if (!(FMath::Abs(Clip.Determinant())>1.e-12)) return Reject(TEXT("singular"));
    const FMatrix Inv=Clip.Inverse();
    if (Inv.ContainsNaN()) return Reject(TEXT("inverse"));
    FVector P[5];
    P[0]=View.ViewOrigin;
    for (int32 I=0; I<4; ++I)
    {
        const double X=(I&1) ? 1. : -1., Y=(I&2) ? -1. : 1.;
        const FVector4 H=Inv.TransformFVector4(FVector4(X,Y,1.,1.));
        if (!(H.W>1.e-10) || !FMath::IsFinite(H.W)) return Reject(TEXT("near"));
        const FVector D(H.X/H.W,H.Y/H.W,H.Z/H.W);
        const FVector4 Q=Clip.TransformFVector4(FVector4(D,1.));
        if (D.ContainsNaN() || !(Q.W>0.) || !(FMath::Abs(Q.X/Q.W-X)<1.e-6) ||
            !(FMath::Abs(Q.Y/Q.W-Y)<1.e-6) || !(FMath::Abs(Q.Z/Q.W-1.)<1.e-6))
            return Reject(TEXT("roundtrip"));
        P[I+1]=P[0]+D;
    }

    // Compare the five samples with actual component geometry. Current()
    // checked the live transforms and cube identities against this Pier.
    const FBox Unit=Pier.Shape->GetBoundingBox();
    double Gap[5]={1.e20,1.e20,1.e20,1.e20,1.e20};
    for (const auto& Piece:Pier.Pieces)
    {
        const FBox Box=Unit.TransformBy(Piece.Value);
        for (int32 J=0; J<5; ++J)
            Gap[J]=FMath::Min(Gap[J],Box.ComputeSquaredDistanceToPoint(P[J]));
    }
    const auto XYZ=[](const FVector& V)
    {
        return FString::Printf(TEXT("%.6f,%.6f,%.6f"),V.X,V.Y,V.Z);
    };
    const auto& Rect=View.GetConstrainedViewRect();
    const FVector Start=Arm->GetComponentLocation()+Arm->TargetOffset;
    UE_LOG(LogTemp,Display,TEXT("GAZE_PIER frame=%llu ok=1 first=%d rect=%dx%d cut=%d blocked=%d probe=%.3f home=%.3f pawn=%s start=%s eye=%s ray=%s tl=%s tr=%s bl=%s br=%s gap=%.5f,%.5f,%.5f,%.5f,%.5f"),
        GFrameCounter,int32(PC.FirstPersonWalk()),Rect.Width(),Rect.Height(),int32(Intent.bCut),
        int32(Intent.Current.bObstructed),FMath::Clamp(Arm->ProbeSize,12.f,24.f),Rig->ShoulderCm,
        *XYZ(Walker->GetActorLocation()-Pier.Base),*XYZ(Start-Pier.Base),*XYZ(P[0]-Pier.Base),
        *XYZ(Dir),*XYZ(P[1]-Pier.Base),*XYZ(P[2]-Pier.Base),*XYZ(P[3]-Pier.Base),*XYZ(P[4]-Pier.Base),
        FMath::Sqrt(Gap[0]),FMath::Sqrt(Gap[1]),FMath::Sqrt(Gap[2]),FMath::Sqrt(Gap[3]),FMath::Sqrt(Gap[4]));
}
}
#endif
