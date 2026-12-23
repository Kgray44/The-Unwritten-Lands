#include "FieldPortrait.h"
#include "FieldCamera.h"
#include "../Horizon.h"
#include "../Character/ExplorerWardrobe.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#if WITH_EDITOR
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#endif
#include "GameFramework/Character.h"

double UFieldCamera::PortraitEye(AHorizonController& PC,ACharacter& Person,const FVector& Origin,
    const FVector& Direction,double Limit,int32& SelectedEye) const
{
    using Plane=FieldKit::PortraitPlane;
    const auto* Outfit=Person.FindComponentByClass<UExplorerWardrobe>();
    auto* Face=Outfit ? Outfit->Portrait.Get() : nullptr;
    if (!IsValid(Face) || !Face->IsRegistered() || !Face->IsVisible() || Face->bHiddenInGame || Face->bOnlyOwnerSee ||
        PC.HiddenPrimitiveComponents.Contains(TWeakObjectPtr<UPrimitiveComponent>(Face)) ||
        !Face->GetStaticMesh()) return Limit;
    const FName Model=Face->GetStaticMesh()->GetFName();
    if (Model!=TEXT("SM_WrenFace") && Model!=TEXT("SM_LarkFace") && Model!=TEXT("SM_FinchFace")) return Limit;
    const auto& HeadSpace=Face->GetComponentTransform();
    const FVector Pivots[]={
        HeadSpace.TransformPosition(FVector(Plane::Front,-Plane::Side,Plane::Height)),
        HeadSpace.TransformPosition(FVector(Plane::Front, Plane::Side,Plane::Height))
    };
    const auto Project=[&](const FVector& Point)
    {
        const FVector Relative=Point-Origin;
        const double Depth=FVector::DotProduct(Relative,Direction);
        return Plane::Eye{Depth,(Relative-Direction*Depth).SizeSquared()};
    };
    const double FacingCamera=FVector::DotProduct(HeadSpace.GetUnitAxis(EAxis::X),-Direction);
    const auto A=Project(Pivots[0]),B=Project(Pivots[1]);
    const int Pick=Plane::Select(A,B,FacingCamera,Lens.Mm,Limit);
    if (Pick<0 || GetWorld()->LineTraceTestByChannel(Origin,Pivots[Pick],ECC_Visibility,
        FCollisionQueryParams(SCENE_QUERY_STAT(FieldPortraitEye),true,GetOwner()))) return Limit;
    SelectedEye=Pick;
    return Pick==0 ? A.Depth : B.Depth;
}

#if WITH_EDITOR
// Measure the actual shutter view independently of the AF sample. The
// paired proof has exactly one other player. Expose no identity or location.
void UFieldCamera::TracePortraitEye(AHorizonController& PC) const
{
    if (EyeChoice==INDEX_NONE || ManualFocus || !FParse::Param(FCommandLine::Get(),TEXT("FieldEyes")) ||
        GetWorld()->WorldType!=EWorldType::PIE || !FParse::Param(FCommandLine::Get(),TEXT("unattended"))) return;
    const auto* State=GetWorld()->GetGameState();
    if (!State || State->PlayerArray.Num()!=2) return;
    const auto& View=PC.PlayerCameraManager->GetCameraCacheView();
    const auto Axis=View.Rotation.Vector();
    for (const auto& Player : State->PlayerArray)
    {
        auto* Person=IsValid(Player.Get()) ? Cast<ACharacter>(Player->GetPawn()) : nullptr;
        if (!IsValid(Person) || Person==GetOwner() || !Person->GetMesh()) continue;
        const auto* Outfit=Person->FindComponentByClass<UExplorerWardrobe>();
        if (!Outfit || !IsValid(Outfit->Portrait.Get())) return;
        const auto& Head=Outfit->Portrait->GetComponentTransform();
        const auto Measure=[&](double Y)
        {
            const FVector V=Head.TransformPosition(FVector(7.84,Y,4.119))-View.Location;
            const double Along=FVector::DotProduct(V,Axis);
            return FVector2D(Along,(V-Axis*Along).Size());
        };
        const auto A=Measure(-3.046),B=Measure(3.046);
        const double Bone=FVector::DotProduct(Person->GetMesh()->GetSocketLocation(TEXT("head"))-View.Location,Axis);
        UE_LOG(LogTemp,Display,TEXT("FIELD_IRIS pick=%d a=%.4f,%.4f b=%.4f,%.4f head=%.4f applied=%d focus=%.4f"),
            EyeChoice,A.X,A.Y,B.X,B.Y,Bone,int(View.PostProcessSettings.bOverride_DepthOfFieldFocalDistance &&
            View.PostProcessBlendWeight==1.f),double(View.PostProcessSettings.DepthOfFieldFocalDistance));
    }
}
#endif
