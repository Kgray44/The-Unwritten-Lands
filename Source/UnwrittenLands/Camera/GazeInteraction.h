#pragma once

#include "FreeGazeCamera.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "SceneView.h"

namespace GazeInteraction
{
namespace Detail
{
// UE uses row vectors. At the exact centre of the constrained rectangle,
// clip X and Y both vanish. Their two planes intersect along the sightline.
// Work relative to the eye to retain precision on distant terrain and avoid
// truncating a half-pixel centre or assuming a symmetric lens.
inline bool CentreDirection(const FSceneViewProjectionData& View, FVector& Direction)
{
    Direction=FVector::ZeroVector;
    if (!View.IsValidViewRectangle() || !View.IsPerspectiveProjection() || View.ViewOrigin.ContainsNaN() ||
        View.ViewRotationMatrix.ContainsNaN() || View.ProjectionMatrix.ContainsNaN()) return false;
    const FMatrix Clip=View.ViewRotationMatrix*View.ProjectionMatrix;
    if (Clip.ContainsNaN() || Clip.M[3][0]!=0. || Clip.M[3][1]!=0. ||
        Clip.M[3][3]!=0. || !(Clip.M[3][2]>0.)) return false;
    FVector Ray=FVector::CrossProduct(Clip.GetColumn(0),Clip.GetColumn(1));
    if (!Ray.Normalize()) return false;
    const double W=FVector::DotProduct(Ray,Clip.GetColumn(3));
    if (!FMath::IsFinite(W) || FMath::Abs(W)<1.e-8) return false;
    if (W<0.) Ray=-Ray;
    if (!Ray.IsNormalized() || FVector::DotProduct(Ray,Clip.GetColumn(3)-Clip.GetColumn(2))<=0.) return false;
    Direction=Ray;
    return true;
}
}

// Game thread, after this local player's camera update. Sample afresh for
// each action. The caller owns focus, tool authority, reach and obstruction.
// Start the visibility test at Eye in world centimetres, including the
// segment between a third-person camera and the player.
inline bool Centre(APlayerController& PC, FVector& Eye, FVector& UnitDirection)
{
    Eye=UnitDirection=FVector::ZeroVector;
    if (!IsInGameThread() || !IsValid(&PC) || !PC.IsLocalController() || !PC.GetLocalPlayer() ||
        PC.IsPaused() || !IsValid(PC.PlayerCameraManager.Get())) return false;
    const auto* Pawn=PC.GetCharacter();
    if (!IsValid(Pawn) || Pawn->GetController()!=&PC || PC.GetViewTarget()!=Pawn) return false;
    const auto* Rig=UFreeGazeCamera::Find(&PC);
    FGazeIntent Intent;
    FSceneViewProjectionData View;
    if (!IsValid(Rig) || Rig->IsDisabled() || !Rig->ReadIntent(Intent,View) || Intent.bCut ||
        Intent.bEquipment || Intent.Current.Frame!=GFrameCounter || !Detail::CentreDirection(View,UnitDirection))
        return false;
    Eye=View.ViewOrigin;
    return true;
}
}
