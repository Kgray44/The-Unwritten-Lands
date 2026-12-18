#include "FieldCamera.h"
#include "FieldPortrait.h"
#include "../Horizon.h"
#include "../Character/ExplorerWardrobe.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"

double UFieldCamera::PortraitEye(AHorizonController& PC,ACharacter& Person,const FVector& Origin,
    const FVector& Direction,double Limit) const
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
    return Pick==0 ? A.Depth : B.Depth;
}
