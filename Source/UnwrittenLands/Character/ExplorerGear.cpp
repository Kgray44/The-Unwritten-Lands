#include "ExplorerGear.h"

#include "ExplorerDynamics.h"
#include "ExplorerWardrobe.h"
#include "../Horizon.h"
#include "../Atmosphere/LivingField.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"

UExplorerGear::UExplorerGear()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bAllowTickOnDedicatedServer = false;
    PrimaryComponentTick.TickInterval = .1f;
}

void UExplorerGear::BeginPlay()
{
    Super::BeginPlay();
    ACharacter* Walker = Cast<ACharacter>(GetOwner());
    auto* Body = Walker ? Walker->GetMesh() : nullptr;
    if (!Body || GetNetMode() == NM_DedicatedServer || !Body->GetSkeletalMeshAsset())
    {
        SetComponentTickEnabled(false);
        return;
    }

    if (LayerMaterial)
    {
        Layers = UMaterialInstanceDynamic::Create(LayerMaterial, this);
        if (Layers)
        {
            PreviousHiddenShadow=Body->bCastHiddenShadow;
            Body->SetCastHiddenShadow(true);
            for (int32 Slot = 0; Slot < Body->GetNumMaterials(); ++Slot)
            {
                PreviousMaterials.Add(Body->GetMaterial(Slot));
                Body->SetMaterial(Slot, Layers);
            }
        }
    }
    // Preserve the opt-in editor fitting and authored attachment.
    if (!PackMesh || !MountTrailPack(PackMesh, PackCentre))
        SetComponentTickEnabled(IsValid(Layers));
}

bool UExplorerGear::MountTrailPack(UStaticMesh* Item, const FVector& Centre)
{
    auto* Walker = Cast<ACharacter>(GetOwner());
    auto* Body = IsValid(Walker) ? Walker->GetMesh() : nullptr;
    if (!IsValid(Item) || !IsValid(Body) || !Body->GetSkeletalMeshAsset() ||
        !Body->IsRegistered() || Body->GetBoneIndex(Attachment)==INDEX_NONE ||
        Centre.ContainsNaN() || IsValid(Pack)) return false;

    // Fit against the bind pose. Equipping while seated, turning or
    // already in first person uses the same placement as at spawn.
    const FTransform Bone(Body->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(Attachment));
    const FTransform Bind(Walker->GetBaseRotationOffset(), Walker->GetBaseTranslationOffset(), Body->GetRelativeScale3D());
    const FTransform Fit=FTransform(Centre).GetRelativeTransform(Bone*Bind);
    if (!Fit.IsValid()) return false;
    auto* Mounted=NewObject<UStaticMeshComponent>(Walker, NAME_None, RF_Transient);
    Mounted->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mounted->SetGenerateOverlapEvents(false);
    Mounted->SetCanEverAffectNavigation(false);
    Mounted->SetCullDistance(6000.f);
    Mounted->SetupAttachment(Body, Attachment);
    Mounted->SetRelativeTransform(Fit);
    Mounted->SetCastHiddenShadow(true);
    Mounted->SetOwnerNoSee(Body->bOwnerNoSee);
    Mounted->SetStaticMesh(Item);
    Mounted->RegisterComponent();
    auto* Canvas=Mounted->IsRegistered() && Mounted->GetStaticMesh()==Item ?
        Mounted->CreateDynamicMaterialInstance(0) : nullptr;
    if (!IsValid(Canvas))
    {
        Mounted->DestroyComponent();
        return false;
    }
    Canvas->SetScalarParameterValue(TEXT("FabricWetness"),FabricWetness);
    Canvas->SetVectorParameterValue(TEXT("StrapOffset"),FLinearColor(StrapOffset.X,StrapOffset.Y,0.f));
    Pack=Mounted;
    Cloth=Canvas;
    if (Wardrobe.IsValid()) Wardrobe->RefreshTrailPack();
    return true;
}

void UExplorerGear::RemoveTrailPack()
{
    if (IsValid(Pack)) Pack->DestroyComponent();
    Pack=nullptr;
    Cloth=nullptr;
    StrapOffset=FVector::ZeroVector;
    if (Wardrobe.IsValid()) Wardrobe->RefreshTrailPack();
}

bool UExplorerGear::SetTrailPack(bool bEquipped)
{
    if (!IsInGameThread() || !HasBegunPlay() || !IsRegistered() ||
        !IsValid(GetOwner()) || GetOwner()->IsActorBeingDestroyed() ||
        GetNetMode()==NM_DedicatedServer) return false;
    if (!bEquipped)
    {
        RemoveTrailPack();
        if (!IsValid(Layers)) SetComponentTickEnabled(false);
        return true;
    }
    if (IsValid(Pack) && Pack->IsRegistered() && IsValid(Cloth))
    {
        if (Wardrobe.IsValid()) Wardrobe->RefreshTrailPack();
        return true;
    }
    RemoveTrailPack();
    // Reject invalid mount requests before any possible asset load.
    auto* Walker=Cast<ACharacter>(GetOwner());
    auto* Body=Walker ? Walker->GetMesh() : nullptr;
    if (!IsValid(Body) || !Body->IsRegistered() || !Body->GetSkeletalMeshAsset() ||
        Body->GetBoneIndex(Attachment)==INDEX_NONE) return false;
    // The normal island does not create or load this optional prop at spawn.
    // Use only the original trail pack or the gear's authored override.
    UStaticMesh* Item=PackMesh.Get();
    if (!Item)
        Item=LoadObject<UStaticMesh>(nullptr,
            TEXT("/Game/UnwrittenLands/Characters/SM_TrailPack.SM_TrailPack"));
    const FVector& Centre=!PackMesh && Wardrobe.IsValid() ? ClothedPackCentre : PackCentre;
    if (!MountTrailPack(Item,Centre)) return false;
    SetComponentTickEnabled(true);
    return true;
}

void UExplorerGear::RecordPlant(bool bLeft, const FHitResult& Sole)
{
    LastFooting = {};
    LastFooting.bLeft = bLeft;
    LastFooting.PhysicalSurface = uint8(UGameplayStatics::GetSurfaceType(Sole));
    // The normal exposure tick resolves the island. No extra search or
    // per-frame query, no contact carried across a world change.
    if (!bHasSample || !Island.IsValid() || !Island->Ready || Island->WorldId != SampleWorld) return;
    const FIslandSample AtFoot = Island->SampleEnvironment(Sole.ImpactPoint);
    if (!AtFoot.bValid || !FMath::IsFinite(AtFoot.Wetness)) return;
    LastFooting.bHasEnvironment = true;
    LastFooting.ServerSeconds = AtFoot.ServerSeconds;
    LastFooting.GroundWetness = FMath::Clamp(AtFoot.Wetness, 0.f, 1.f);
    LastFooting.WaterDepthCm = float(ExplorerDynamics::SoleDepth(
        AtFoot.Water.Valid, AtFoot.Water.SurfaceZ, Sole.ImpactPoint.Z));
    LastFooting.bCreek = LastFooting.WaterDepthCm > 0.f && AtFoot.Water.IsCreek;
    PendingBoot.Record(bLeft,LastFooting.WaterDepthCm);
}

// Reference-space underside of each boot, transformed by the same ankle
// that drives the fitted garment. Use the existing movement and distance
// gates. A hanging heel or a failed heel trace cannot erase a valid toe.
double UExplorerGear::SampleHeel(ACharacter& Walker, USkeletalMeshComponent& Body,
                                 int32 Side, double Now, bool Probe, bool& Dynamic)
{
    auto* Garment=Wardrobe->Boots.Get();
    if (!bSampleBootHeels || !Garment->GetSkeletalMeshAsset()) return -1.;
    if (!Probe && !HeelMoving[Side]) return HeelDepthCm[Side];
    if (Probe)
    {
        HeelMoving[Side]=false;
        static const FName Ankles[]={TEXT("foot_l"),TEXT("foot_r")};
        const FName Bone=Ankles[Side];
        auto* Asset=Garment->GetSkeletalMeshAsset();
        if (Asset->GetRefSkeleton().FindBoneIndex(Bone)==INDEX_NONE || !Body.DoesSocketExist(Bone))
            return -1.;
        const FTransform Ref(Asset->GetComposedRefPoseMatrix(Bone));
        FVector Rest=LeftHeelCm;
        if (Side) Rest.X *= -1.;
        const FVector Heel=Body.GetSocketTransform(Bone).TransformPosition(Ref.InverseTransformPosition(Rest));
        if (Heel.ContainsNaN() || FVector::DistSquared2D(Heel,StandingSupports[Side])>40.*40. ||
            FMath::Abs(Heel.Z-StandingSupports[Side].Z)>22.) return -1.;
        StandingHeels[Side]=Heel;
    }
    const FVector Point=StandingHeels[Side];
    const auto Water=Island->WaterAt(Point,Now);
    if (Probe)
    {
        // No collision work for dry inland heels. A dry beach can still
        // receive a wave before the next standing pose update.
        if (!Water.Valid && !Water.HasSwell && !Water.IsCreek) return 0.;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(ExplorerHeel), false, &Walker);
        FHitResult Hit;
        ++HeelSupportChecks;
        if (!GetWorld()->LineTraceSingleByChannel(Hit,Point+FVector(0,0,6),Point-FVector(0,0,6),
            ECC_Visibility,Query) || !Walker.GetCharacterMovement()->IsWalkable(Hit)) return -1.;
        HeelFloorZ[Side]=Hit.ImpactPoint.Z;
        HeelMoving[Side]=Water.HasSwell || Water.IsCreek;
        Dynamic|=HeelMoving[Side];
    }
    return ExplorerDynamics::HeelDepth(true,Water.Valid,Water.SurfaceZ,HeelFloorZ[Side],Point.Z);
}

void UExplorerGear::SampleStandingBoots(ACharacter& Walker, USkeletalMeshComponent& Body,
                                        double Now, double Depth, double Feet)
{
    const auto* Move = Walker.GetCharacterMovement();
    const bool Near = Walker.IsLocallyControlled() && Body.bOwnerNoSee;
    const auto* Display = Near ? NearBody.Get() : &Body;
    const bool Eligible = bWetBootsOnPlant && bResolveBootStance && Wardrobe.IsValid() &&
        IsValid(Wardrobe->Boots) && Wardrobe->Boots->IsVisible() && Move && Move->IsMovingOnGround() &&
        Move->CurrentFloor.IsWalkableFloor() && Walker.GetVelocity().SizeSquared2D() <= 25. &&
        Body.GetPredictedLODLevel() <= 1 && Body.GetAnimInstance() && IsValid(Display) &&
        Display->IsRegistered() && Display->IsVisible() &&
        (Near ? PoseSource.Get() == &Body : Display->WasRecentlyRendered(.5f));
    const FVector Here = Walker.GetActorLocation();
    const double Yaw = Walker.GetActorRotation().Yaw;
    // Test actor orientation, never camera motion. During an idle turn
    // a boot can move across a bank while the capsule stays put.
    const bool Changed = Stance.Left >= 0. && (FVector::DistSquared(Here, ProbeOrigin) > 4.*4. ||
        FMath::Abs(FMath::FindDeltaAngleDegrees(ProbeYaw, Yaw)) > 8.);
    const bool Trace = Stance.BeginProbe(Now, Depth, Eligible, Changed);
    if (Trace || Stance.Left<0. || !bSampleBootHeels) HeelDepthCm=FVector2D(-1.,-1.);
    auto SampleWater = [&]()
    {
        // WaterAt also reports HasSwell while a run-up point is dry.
        const auto Left = Island->WaterAt(StandingSupports[0],Now);
        const auto Right = Island->WaterAt(StandingSupports[1],Now);
        ++BootWaterSamples;
        bool Dynamic=Left.HasSwell || Right.HasSwell || Left.IsCreek || Right.IsCreek;
        if (bSampleBootHeels)
        {
            HeelDepthCm.X=SampleHeel(Walker,Body,0,Now,Trace,Dynamic);
            HeelDepthCm.Y=SampleHeel(Walker,Body,1,Now,Trace,Dynamic);
        }
        const double L=FMath::Max(HeelDepthCm.X,
            ExplorerDynamics::SoleDepth(Left.Valid,Left.SurfaceZ,StandingSupports[0].Z));
        const double R=FMath::Max(HeelDepthCm.Y,
            ExplorerDynamics::SoleDepth(Right.Valid,Right.SurfaceZ,StandingSupports[1].Z));
        if (Trace)
            Stance.Record(Now,Depth,L,R,Dynamic);
        else
            Stance.UpdateWater(L,R);
    };
    if (!Trace)
    {
        if (bFollowBootWater && Stance.NeedsWater()) SampleWater();
        return;
    }
    ProbeOrigin = Here;
    ProbeYaw = Yaw;
    ++BootSupportChecks;

    // Confirm both supports before requesting any water samples. Reuse
    // the walking trace limits without firing footsteps or changing IK.
    static const FName Toes[] = {TEXT("ball_l"), TEXT("ball_r")};
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ExplorerBootStance), false, &Walker);
    for (int32 I = 0; I < 2; ++I)
    {
        if (!Body.DoesSocketExist(Toes[I])) return;
        const FVector Toe = Body.GetSocketLocation(Toes[I]);
        if (Toe.ContainsNaN() || FVector::DistSquared2D(Toe, Here) > 60.*60. ||
            FMath::Abs(Toe.Z - Feet) > 24.) return;
        FHitResult Hit;
        if (!GetWorld()->LineTraceSingleByChannel(Hit, Toe + FVector(0,0,6), Toe - FVector(0,0,10),
                                                   ECC_Visibility, Query) || !Move->IsWalkable(Hit)) return;
        StandingSupports[I] = Hit.ImpactPoint;
    }
    SampleWater();
}

void UExplorerGear::Cover(UExplorerWardrobe* Outfit)
{
    if (bSampleBootHeels)
    {
        Stance={};
        HeelDepthCm=FVector2D(-1.,-1.);
    }
    Wardrobe = Outfit;
    for (auto* Base : {Layers.Get(), NearLayers.Get()})
    {
        if (!Base) continue;
        Base->SetScalarParameterValue(TEXT("TunicOn"), Outfit && Outfit->Tunic && Outfit->Tunic->IsVisible() ? 1.f : 0.f);
        Base->SetScalarParameterValue(TEXT("BootsOn"), Outfit && Outfit->Boots && Outfit->Boots->IsVisible() ? 1.f : 0.f);
        Base->SetScalarParameterValue(TEXT("HeadOn"), Outfit && Outfit->Portrait ? 1.f : 0.f);
        Base->SetScalarParameterValue(TEXT("NearView"), Base == NearLayers ? 1.f : 0.f);
    }
}

void UExplorerGear::ReleaseNearBody()
{
    if (IsValid(NearBody)) NearBody->DestroyComponent();
    if (PoseSource.IsValid() && PoseSource->VisibilityBasedAnimTickOption ==
        EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones)
        PoseSource->VisibilityBasedAnimTickOption = PreviousEvaluation;
    NearBody = nullptr;
    NearLayers = nullptr;
    NearOwner.Reset();
    if (Wardrobe.IsValid()) Wardrobe->View(PoseSource.IsValid() && PoseSource->bOwnerNoSee, false);
    PoseSource.Reset();
}

bool UExplorerGear::ShowNearBody(bool bFirstPerson)
{
    auto* Walker = Cast<ACharacter>(GetOwner());
    auto* PC = Walker ? Cast<APlayerController>(Walker->GetController()) : nullptr;
    auto* Body = Walker ? Walker->GetMesh() : nullptr;
    if (IsValid(Pack) && Body && Pack->bOwnerNoSee != Body->bOwnerNoSee)
        Pack->SetOwnerNoSee(Body->bOwnerNoSee);
    if (!PC || !PC->IsLocalController() || !Body || !Body->GetSkeletalMeshAsset() ||
        !NearMaterial || !Layers || !bFirstPerson || !Body->bOwnerNoSee)
    {
        if (NearBody) ReleaseNearBody();
        return false;
    }
    if (IsValid(NearBody) && NearOwner.Get() == PC &&
        NearBody->GetSkeletalMeshAsset() == Body->GetSkeletalMeshAsset()) return true;
    ReleaseNearBody();
    NearLayers = UMaterialInstanceDynamic::Create(NearMaterial, this);
    if (!NearLayers) return false;
    NearOwner = PC;
    NearLayers->SetScalarParameterValue(TEXT("FabricWetness"), FabricWetness);
    NearLayers->SetScalarParameterValue(TEXT("BootWetness"), BootWetness);
    NearBody = NewObject<USkeletalMeshComponent>(Walker, NAME_None, RF_Transient);
    NearBody->SetSkeletalMeshAsset(Body->GetSkeletalMeshAsset());
    NearBody->SetupAttachment(Body);
    NearBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    NearBody->SetGenerateOverlapEvents(false);
    NearBody->SetCanEverAffectNavigation(false);
    NearBody->SetOnlyOwnerSee(true);
    NearBody->SetCastShadow(false);
    NearBody->SetHiddenInSceneCapture(true);
    NearBody->SetVisibleInRayTracing(false);
    // The leader is hidden from its owner. Without this scoped override
    // Unreal can keep the pose ticking but stop publishing the bone matrices.
    PoseSource = Body;
    PreviousEvaluation = Body->VisibilityBasedAnimTickOption;
    Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    NearBody->SetLeaderPoseComponent(Body);
    for (int32 Slot = 0; Slot < NearBody->GetNumMaterials(); ++Slot)
        NearBody->SetMaterial(Slot, NearLayers);
    NearBody->RegisterComponent();
    if (Wardrobe.IsValid())
    {
        Cover(Wardrobe.Get());
        Wardrobe->View(true, true);
    }
    return true;
}

void UExplorerGear::EndPlay(const EEndPlayReason::Type Reason)
{
    ReleaseNearBody();
    if (auto* Walker = Cast<ACharacter>(GetOwner()); Walker && Walker->GetMesh() && Layers)
    {
        auto* Body = Walker->GetMesh();
        Body->SetCastHiddenShadow(PreviousHiddenShadow);
        for (int32 Index = 0; Index < PreviousMaterials.Num() && Index < Body->GetNumMaterials(); ++Index)
            if (Body->GetMaterial(Index) == Layers) Body->SetMaterial(Index, PreviousMaterials[Index]);
    }
    RemoveTrailPack();
    Super::EndPlay(Reason);
}

void UExplorerGear::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Delta, Type, Tick);
    auto* Walker = CastChecked<ACharacter>(GetOwner());
    // Consume each brief contact at most once, even after missing samples.
    auto Touch = PendingBoot;
    PendingBoot = {};
    bHasSample = false;
    bWaterContact = false;
    auto* Body = Walker->GetMesh();
    if (NearBody && (!Body || !Body->bOwnerNoSee || !NearOwner.IsValid() ||
        Walker->GetController() != NearOwner.Get() || !Walker->IsLocallyControlled())) ReleaseNearBody();
    if (!Body || (!IsValid(Layers) && !IsValid(Cloth))) return;
    if (IsValid(Pack) && Pack->bOwnerNoSee != Body->bOwnerNoSee) Pack->SetOwnerNoSee(Body->bOwnerNoSee);
    if (!Walker->IsLocallyControlled() && !Body->WasRecentlyRendered(.5f))
    {
        LastSample = -1.;
        return;
    }
    if (!Island.IsValid())
    {
        TActorIterator<AIsland> It(GetWorld());
        if (It) Island = *It;
    }
    if (!Island.IsValid() || !Island->Ready) { LastSample = -1.; return; }
    const FVector Here = Walker->GetActorLocation();
    const FIslandSample Air = Island->SampleEnvironment(Here);
    if (!Air.bValid) { LastSample = -1.; return; }
    bHasSample = true;
    if (SampleWorld != Island->WorldId)
    {
        SampleWorld = Island->WorldId;
        Waterline={};
        BootWaterlineCm=FVector2D::ZeroVector;
        LastFooting = {};
        LastSample = -1.;
        FabricWetness = BootWetness = LeftBootWetness = RightBootWetness = Air.Wetness;
        StrapOffset = FVector::ZeroVector;StrapAirTarget=FVector::ZeroVector;LastStrapAirTime=-1.;
        if (Wardrobe.IsValid()) Wardrobe->ResetExposure(Air.Wetness);
    }
    if (LastSample < 0. || Air.ServerSeconds < LastSample) Stance = {};
    const double Seconds = LastSample < 0. ? 0. : FMath::Max(0., Air.ServerSeconds - LastSample);
    LastSample = Air.ServerSeconds;
    const double Feet = Here.Z - Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const double Depth = Air.Water.Valid ? Air.Water.SurfaceZ - Feet : -4.;
    bWaterContact = Depth >= -3.;
    // The authority checks mean depth. Cosmetics use the instantaneous
    // surface and never alter recovery, capsule or movement at the coast.
    const double Immersion = FMath::Clamp((Depth - 52.) / 88., 0., 1.);
    const double Supply = Uptake * Air.Rain + 1.5 * Immersion;
    const float Rate = Wardrobe.IsValid() ? Wardrobe->DryingRate(Air) : Drying;
    FabricWetness = float(ExplorerDynamics::Wetness(FabricWetness, 1., Seconds, Supply, Rate));
    SampleStandingBoots(*Walker, *Body, Air.ServerSeconds, Depth, Feet);
    BootWetness = Stance.Sample(Touch, Waterline, LeftBootWetness, RightBootWetness,
                                Depth, Air.Rain, Seconds, Uptake, Rate, bWetBootsOnPlant);
    BootWaterlineCm = FVector2D(Waterline.Left, Waterline.Right);
    if (Wardrobe.IsValid()) Wardrobe->Sample(*Island.Get(), Air, Seconds);
    if (IsValid(Layers))
    {
        Layers->SetScalarParameterValue(TEXT("FabricWetness"), FabricWetness);
        Layers->SetScalarParameterValue(TEXT("BootWetness"), BootWetness);
    }
    if (NearLayers)
    {
        NearLayers->SetScalarParameterValue(TEXT("FabricWetness"), FabricWetness);
        NearLayers->SetScalarParameterValue(TEXT("BootWetness"), BootWetness);
    }
    if (!IsValid(Cloth) || !IsValid(Pack)) return;
    // A loose end follows the delayed local gust and relaxes toward the
    // mean wind. No noise or private wave/season timer.
    if(LastStrapAirTime<0.||Air.ServerSeconds<LastStrapAirTime||Air.ServerSeconds-LastStrapAirTime>=.10){
        // Bounded cosmetic 10 Hz reader of the shared physical field. The
        // existing strap relaxation supplies lag, not another gust multiplier.
        const auto Local=Island->SampleAtmosphere(Here,Air);
        if(Local.Valid){const FVector Apparent=FVector(Local.Wind.x,Local.Wind.y,Local.Wind.z)-Walker->GetVelocity()*.01;
            StrapAirTarget=(Apparent*.12).GetClampedToMaxSize(4.);}
        else StrapAirTarget=(FVector(Air.Wind,0.)*.12).GetClampedToMaxSize(4.);
        LastStrapAirTime=Air.ServerSeconds;
    }
    StrapOffset=FMath::Lerp(StrapOffset,StrapAirTarget,1.-FMath::Exp(-Seconds/.19));
    Cloth->SetScalarParameterValue(TEXT("FabricWetness"), FabricWetness);
    Cloth->SetVectorParameterValue(TEXT("StrapOffset"), FLinearColor(StrapOffset.X, StrapOffset.Y, 0.f));
}
