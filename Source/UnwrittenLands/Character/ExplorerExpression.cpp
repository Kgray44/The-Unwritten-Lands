#include "ExplorerExpression.h"
#include "ExplorerCrouch.h"
#include "ExplorerBook.h"
#include "../Homestead/HomePose.h"
#include "../Equipment/FieldCamera.h"
#include "Misc/ScopeExit.h"
#include "ExplorerMotion.h"
#include "../Traverse/TravellingGesture.h"
#include "ExplorerHands.h"
#include "ExplorerWardrobe.h"
#include "ExplorerDynamics.h"
#include "ExplorerSupport.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/ShapeComponent.h"
#include "../Horizon.h"
#include "../Kestrel/KestrelPractice.h"
#if UE_BUILD_DEVELOPMENT
#include "ExplorerGear.h"
#include "ExplorerCutterRig.h"
#include "ExplorerSpoolRig.h"
#include "Camera/PlayerCameraManager.h"
#endif
#include "Components/CapsuleComponent.h"
#include "EngineUtils.h"

#include "BoneContainer.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ExplorerInteraction.h"
#include "../Driftwood/DriftwoodPose.h"

namespace ExplorerExpression
{
using Gesture = EExplorerGesture;

static double Time(const UWorld* World)
{
    const auto* State = World->GetGameState();
    return State ? State->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
}

static bool ReadyForPose(const ACharacter* Walker, bool WalkingWave)
{
    if (!IsValid(Walker) || Walker->IsActorBeingDestroyed() || ExplorerCrouch::Lowered(Walker)) return false;
    auto* Move = Walker->GetCharacterMovement();
    auto* Mesh = Walker->GetMesh();
    auto* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr;
    // On a simulated proxy UE can retain the last unit direction as an
    // animation hint even after velocity reaches zero. Only the authority
    // and the owning player have movement input that can veto a gesture.
    if (!Move || !Move->IsMovingOnGround() || Walker->IsPlayingRootMotion() ||
        !Anim || Anim->IsAnyMontagePlaying() || Mesh->IsSimulatingPhysics()) return false;
    if (WalkingWave)
    {
        if (Walker->GetAttachParentActor()) return false;
        if (Walker->GetLocalRole()==ROLE_SimulatedProxy) return true;
        const auto* Driver=Cast<AHorizonController>(Walker->GetController());
        return Driver && Traverse::WalkPace(Walker->GetVelocity().Size2D(), Driver->WalkSpeed);
    }
    return Walker->GetVelocity().SizeSquared() < 16. &&
        (Walker->GetLocalRole()==ROLE_SimulatedProxy || Move->GetCurrentAcceleration().IsNearlyZero());
}

static bool AtRest(const ACharacter* Walker)
{
    return ReadyForPose(Walker,false);
}

// Trace the physical walking shape and the visible support independently.
// A decorative shell, another pawn or a hidden blocker cannot grant a seat.
static bool SeatSupport(const ACharacter& Walker,FExplorerGestureState& Fit,FExplorerSeatWitness* Receipt=nullptr,
                        const FExplorerSeatWitness* Previous=nullptr)
{
    using namespace ExplorerSeat;
    const auto* Move=Walker.GetCharacterMovement();
    const auto* Body=Walker.GetMesh();
    const auto* Floor=Move ? &Move->CurrentFloor : nullptr;
    const auto* Capsule=Walker.GetCapsuleComponent();
    UWorld* World=Walker.GetWorld();
    if (!World || !Floor || !Floor->IsWalkableFloor() || !Slope(Floor->HitResult.ImpactNormal.Z) ||
        !Body || !Body->GetSkeletalMeshAsset() || !Body->GetAnimInstance() ||
        Body->GetAnimInstance()->GetClass()->GetFName()!=FName(TEXT("ABP_Unarmed_C")) ||
        !Capsule || !FMath::IsNearlyEqual(Capsule->GetScaledCapsuleHalfHeight(),90.f,1.f) ||
        !Walker.GetActorScale3D().Equals(FVector::OneVector,.01)) return false;
    const double Half=Capsule->GetScaledCapsuleHalfHeight(), Radius=Capsule->GetScaledCapsuleRadius();
    const FVector Origin=Walker.GetActorLocation(), Vertical=FVector::UpVector;
    const FVector Heading=Walker.GetActorForwardVector();
    TActorIterator<AIsland> Island(World);
    if (!Island || !Island->Ready || !Island->WorldId.IsValid() || Island->IsShowcase() ||
        (Previous && (Previous->World!=Island->WorldId || Previous->Hits.Num()!=Count+1))) return false;
    const double Now=Time(World);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ExplorerSeat),false,&Walker);
    Query.bReturnFaceIndex=true;
    // Retain the entire upright capsule even while seated. A stand needs
    // no relocation, uncrouch, input capture or collision override.
    if (World->OverlapBlockingTestByChannel(Origin,FQuat::Identity,Capsule->GetCollisionObjectType(),
        FCollisionShape::MakeCapsule(float(Radius-.5),float(Half-.5)),Query,
        FCollisionResponseParams(Capsule->GetCollisionResponseToChannels()))) return false;
    if (Receipt)
    {
        Receipt->World=Island->WorldId;
        Receipt->Standing=Origin;
        Receipt->Floor=Floor->HitResult.GetComponent();
        Receipt->FloorItem=Floor->HitResult.Item;
        Receipt->Hits.Reset(Count+1);
    }
    auto Contact=[&](int32 Index,const FVector& P,FHitResult& Hit)
    {
        const FVector A=P+Vertical*16., B=P-Vertical*16.;
        FHitResult Seen;
        if (!World->LineTraceSingleByChannel(Hit,A,B,ECC_Pawn,Query) || !Hit.IsValidBlockingHit() ||
            !Move->IsWalkable(Hit) || !Slope(Hit.ImpactNormal.Z) || Hit.ImpactPoint.ContainsNaN() ||
            Hit.ImpactNormal.ContainsNaN()) return false;
        UPrimitiveComponent* Part=Hit.GetComponent();
        if (!IsValid(Part) || !Part->IsRegistered() || Part->IsSimulatingPhysics(Hit.BoneName) ||
            !Part->IsVisible() || Part->bHiddenInGame || Cast<UShapeComponent>(Part) ||
            !IsValid(Part->GetOwner()) || Part->GetOwner()->IsHidden() || Cast<APawn>(Part->GetOwner()) ||
            !Part->GetComponentVelocity().IsNearlyZero(.5) ||
            !World->LineTraceSingleByChannel(Seen,A,B,ECC_Visibility,Query) || !Seen.IsValidBlockingHit() ||
            Seen.GetComponent()!=Part || Seen.Item!=Hit.Item || Seen.ImpactPoint.ContainsNaN() ||
            Seen.ImpactNormal.ContainsNaN() || FVector::DistSquared(Seen.ImpactPoint,Hit.ImpactPoint)>.25 ||
            (Seen.ImpactNormal|Hit.ImpactNormal)<.998 ||
            (Seen.FaceIndex!=INDEX_NONE && Hit.FaceIndex!=INDEX_NONE && Seen.FaceIndex!=Hit.FaceIndex)) return false;
        FTransform At=Part->GetComponentTransform();
        if (const auto* Instances=Cast<UInstancedStaticMeshComponent>(Part))
            if (Hit.Item==INDEX_NONE || !Instances->GetInstanceTransform(Hit.Item,At,true)) return false;
        if (Previous)
        {
            const auto& Old=Previous->Hits[Index];
            if (Old.Component.Get()!=Part || Old.Item!=Hit.Item || !Old.Transform.Equals(At,.001) ||
                FVector::DistSquared(Old.Point,Hit.ImpactPoint)>1. || (Old.Normal|Hit.ImpactNormal)<.999) return false;
        }
        const FCoastalWater Water=Island->WaterAt(Hit.ImpactPoint,Now);
        if (!Dry(Water.Valid,Water.SurfaceZ,Hit.ImpactPoint.Z)) return false;
        if (Receipt)
        {
            auto& Saved=Receipt->Hits.AddDefaulted_GetRef();
            Saved.Component=Part;
            Saved.Item=Hit.Item;
            Saved.Transform=At;
            Saved.Point=Hit.ImpactPoint;
            Saved.Normal=Hit.ImpactNormal;
        }
        return true;
    };
    FHitResult Centre;
    if (!Contact(0,Origin-Vertical*Half,Centre)) return false;
    const FVector Ground=Centre.ImpactPoint, Normal=Centre.ImpactNormal.GetSafeNormal();
    if (!Slope(Normal.Z) || (Floor->HitResult.ImpactNormal|Normal)<.94 ||
        FMath::Abs((Floor->HitResult.ImpactPoint-Ground)|Normal)>4. ||
        FMath::Abs(Origin.Z-Ground.Z-CapsuleHeight(Half,Radius,Normal.Z))>5.) return false;
    // A capsule may touch a neighbouring triangle at a tile seam. Never
    // transfer that tolerance to another physical instance in a rock field.
    const auto* Base=Floor->HitResult.GetComponent();
    if (!IsValid(Base) || ((Cast<UInstancedStaticMeshComponent>(Base) ||
        Cast<UInstancedStaticMeshComponent>(Centre.GetComponent())) &&
        (Base!=Centre.GetComponent() || Floor->HitResult.Item!=Centre.Item))) return false;
    const FQuat Plane=FRotationMatrix::MakeFromZX(Normal,Heading).ToQuat();
    const FVector Space=Ground+Plane.RotateVector(FVector(10.,0.,39.));
    const auto Envelope=FCollisionShape::MakeBox(FVector(62.,38.,33.));
    if (World->OverlapBlockingTestByChannel(Space,Plane,ECC_Visibility,Envelope,Query) ||
        World->OverlapBlockingTestByChannel(Space,Plane,ECC_Pawn,Envelope,Query)) return false;
    Bedding Bed;
    for (int32 I=0;I<Count;++I)
    {
        const auto& Site=Sites[I];
        const FVector P=Ground+Plane.RotateVector(FVector(Site.X,Site.Y,0.));
        FHitResult Hit;
        if (!Contact(I+1,P,Hit) || (Hit.ImpactNormal|Normal)<.94) return false;
        if (Cast<UInstancedStaticMeshComponent>(Centre.GetComponent()) &&
            (Centre.GetComponent()!=Hit.GetComponent() || Centre.Item!=Hit.Item)) return false;
        Bed.Offset[I]=(Hit.ImpactPoint-Ground)|Normal;
    }
    if (!Bed.Fit()) return false;
    Fit.FocusPoint=Ground+Normal*Bed.Offset[Hip];
    Fit.SeatUp=FVector_NetQuantizeNormal(Normal);
    Fit.SeatLift=FVector_NetQuantize10(FVector(Bed.Heel[0],Bed.Heel[1],Bed.Hand));
    Fit.SeatPitch=FVector_NetQuantize10(FVector(Bed.Pitch[0],Bed.Pitch[1],0.));
    Fit.AimYaw=float(Walker.GetActorRotation().Yaw);
    return true;
}

static UExplorerExpression* On(const ACharacter* Walker)
{
    return IsValid(Walker) ? Walker->FindComponentByClass<UExplorerExpression>() : nullptr;
}

static bool IsContact(EExplorerInvitation Kind)
{
    return Kind==EExplorerInvitation::HighFive || Kind==EExplorerInvitation::Handshake;
}

static FVector MeetingPoint(const ACharacter* Walker, const ACharacter* Partner, EExplorerInvitation Kind)
{
    return (Walker->GetActorLocation() + Partner->GetActorLocation())*.5 +
        FVector::UpVector*(Kind==EExplorerInvitation::Handshake ? ExplorerDynamics::FHandshake::Height : ExplorerDynamics::FContactMotion::FiveHeight);
}

// The reach envelope is for the current adult skeleton. Check a corridor
// across both reaches, including moving blockers. No character is moved.
static bool FaceToFace(const ACharacter* Walker, const ACharacter* Partner, EExplorerInvitation Kind, bool bTrace = true)
{
    if (!IsValid(Walker) || !IsValid(Partner) || Walker == Partner ||
        Walker->GetWorld() != Partner->GetWorld()) return false;
    const FVector Gap = Partner->GetActorLocation() - Walker->GetActorLocation();
    if (Gap.SizeSquared2D() < 94.*94. || Gap.SizeSquared2D() > 106.*106. || FMath::Abs(Gap.Z) > 7.) return false;
    const FVector Forward = Gap.GetSafeNormal2D();
    if ((Walker->GetActorForwardVector() | Forward) < .978 ||
        (Partner->GetActorForwardVector() | Forward) > -.978) return false;
    if (!bTrace) return true;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(ExplorerHighFive), false, Walker);
    Params.AddIgnoredActor(Partner);
    // A low obstruction can be clear of a high five but block the handshake.
    const bool Low = Kind == EExplorerInvitation::Handshake;
    const FVector Chest = Walker->GetActorLocation() + FVector::UpVector*(Low ? 25. : 62.5);
    return !Walker->GetWorld()->SweepTestByChannel(Chest, Chest + Gap, FQuat::Identity,
        ECC_Visibility, FCollisionShape::MakeCapsule(Low ? 14.f : 11.f, Low ? 23.f : 34.5f), Params);
}

// Trace only on offer and acceptance. Reject points outside either person's
// reach without aiming a camera or steering a controller.
static bool Sightline(const ACharacter* Walker, const ACharacter* Partner, FExplorerGestureState& State)
{
    if (State.FocusPoint.ContainsNaN()) return false;
    const FVector Eyes = Walker->GetPawnViewLocation();
    const FVector Delta = State.FocusPoint - Eyes;
    const bool Portrait = State.Invitation == EExplorerInvitation::Portrait;
    const double Near = Portrait ? 180. : 600., Far = Portrait ? 1800. : 20000.;
    if (Delta.SizeSquared() < Near*Near || Delta.SizeSquared() > Far*Far) return false;
    const FRotator Aim = Walker->GetActorQuat().UnrotateVector(Delta).Rotation();
    if (Portrait && (FMath::Abs(Aim.Yaw) > 44. || FMath::Abs(Aim.Pitch) > 24.)) return false;
    if (Aim.Yaw < -50. || Aim.Yaw > 60. || Aim.Pitch < -32. || Aim.Pitch > 40.) return false;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(ExplorerSightline), false, Walker);
    Params.AddIgnoredActor(Partner);
    // Permit a selected surface to terminate the ray.
    const FVector Stop = State.FocusPoint - Delta.GetSafeNormal()*12.;
    if (Walker->GetWorld()->LineTraceTestByChannel(Eyes, Stop, ECC_Visibility, Params)) return false;
    State.AimYaw = float(Aim.Yaw);
    State.AimPitch = float(Aim.Pitch);
    return true;
}
}

UExplorerExpression::UExplorerExpression()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    SetIsReplicatedByDefault(true);
}

UExplorerExpression* UExplorerExpression::Install(ACharacter* Walker, bool bRequests)
{
    if (!IsValid(Walker)) return nullptr;
    auto* Component = ExplorerExpression::On(Walker);
    // Dynamic replicated components are created on peers by the actor channel.
    if (!Walker->HasAuthority()) return Component;
    if (!Component)
    {
        Component = NewObject<UExplorerExpression>(Walker, NAME_None, RF_Transient);
        Component->RegisterComponent();
    }
    if (bRequests && !Walker->FindComponentByClass<UExplorerHands>())
        NewObject<UExplorerHands>(Walker, NAME_None, RF_Transient)->RegisterComponent();
    return Component;
}

void UExplorerExpression::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UExplorerExpression, Expression);
}

FVector2D UExplorerExpression::IdleGaze() const
{
    return Layer.IsValid() ? Layer->IdleEyes : FVector2D::ZeroVector;
}

void UExplorerExpression::BeginPlay()
{
    Super::BeginPlay();
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("ExplorerStockGaze")) ||
        (FParse::Param(FCommandLine::Get(),TEXT("Embodiment")) &&
         !FParse::Param(FCommandLine::Get(),TEXT("ExplorerAttention"))))
        bFollowAttention=false;
#endif
    auto* Walker = Cast<ACharacter>(GetOwner());
    if (Walker && Walker->HasAuthority())
        Walker->ReceiveControllerChangedDelegate.AddUniqueDynamic(this,&UExplorerExpression::OnDriverChange);
    auto* Body = Walker ? Walker->GetMesh() : nullptr;
    if (!Body || GetNetMode() == NM_DedicatedServer || !Body->GetAnimInstance() ||
        !Body->GetSkeletalMeshAsset() || Body->GetBoneIndex(TEXT("hand_r")) == INDEX_NONE) return;

    Body->HandleExistingParallelEvaluationTask(true, true);
    auto* Instance = NewObject<UExplorerPoseLayer>(Body, NAME_None, RF_Transient);
    Instance->Source = this;
    Instance->InitializeAnimation();
    FLinkedInstancesAdapter::AddLinkedInstance(Body, Instance);
    Layer = Instance;
}

void UExplorerExpression::OnDriverChange(APawn* Walker, AController* Before, AController* After)
{
    // A release and re-possession can happen before the next server tick.
    if (Walker==GetOwner() && Before!=After && Walker->HasAuthority())
    {
#if UE_BUILD_DEVELOPMENT
        FExplorerSpoolRig::Release(*this);
        FExplorerCutterRig::Release(*this);
#endif
        ExplorerCrouch::Cancel(Cast<ACharacter>(Walker));
        ClearPair();
    }
}

void UExplorerExpression::EndPlay(const EEndPlayReason::Type Reason)
{
#if UE_BUILD_DEVELOPMENT
    FExplorerSpoolRig::Release(*this);
    FExplorerCutterRig::Release(*this);
#endif
    if (auto* Walker=Cast<APawn>(GetOwner()); Walker && Walker->HasAuthority())
    {
        Walker->ReceiveControllerChangedDelegate.RemoveDynamic(this,&UExplorerExpression::OnDriverChange);
        ClearPair();
    }
    if (auto* Instance = Layer.Get())
    {
        Instance->Source.Reset();
        auto* Body = Instance->GetSkelMeshComponent();
        Body->HandleExistingParallelEvaluationTask(true, true);
        FLinkedInstancesAdapter::RemoveLinkedInstance(Body, Instance);
        Instance->UninitializeAnimation();
        Layer.Reset();
    }
    if (Reading) Reading->Remove();
    Reading.Reset();
    Super::EndPlay(Reason);
}

bool UExplorerExpression::OwnsWalker(const APlayerController* Requester) const
{
    const auto* Walker = Cast<ACharacter>(GetOwner());
    return IsValid(Walker) && Walker->HasAuthority() && IsValid(Requester) &&
        Walker->GetController() == Requester && Requester->GetPawn() == Walker;
}

float UExplorerExpression::SeatedAmount() const
{
    if (!Layer.IsValid() || Layer->SeatDrop<=0.) return 0.f;
    // A skipped evaluation must not leave an idle observer reporting a
    // seated character indefinitely. Respect a separate raised seat.
    if (ReleasedSeat.IsValid() && Layer->GroundTicket==ReleasedSeat && GetWorld())
    {
        const double Age=StandTime(ExplorerExpression::Time(GetWorld()))-Expression.StartSeconds;
        if (!(Age>=-.10 && Age<ExplorerSeat::Stop)) return 0.f;
    }
    return float(Layer->SeatDrop);
}

float UExplorerExpression::SeatedWeight() const
{
    if (!Layer.IsValid() || Layer->bChairRelease) return 0.f;
    return FMath::Max(SeatedAmount(),float(Layer->ChairWeight));
}

bool UExplorerExpression::OccupiedChair(FTransform& Out) const
{
    if (!Layer.IsValid() || Layer->ChairWeight<=.001 || Layer->bChairRelease) return false;
    Out=Layer->ChairSurface;
    return true;
}

bool UExplorerExpression::PresentReading(FGuid Ticket,double SeatStart,const ExplorerReading::Cue& Cue)
{
    auto* Walker=Cast<ACharacter>(GetOwner());
    if (!Walker || !Layer.IsValid() || !GetWorld()) return false;
    if (Ticket.IsValid())
    {
        if (Expression.Gesture!=EExplorerGesture::Sit || Expression.Ticket!=Ticket ||
            Expression.StartSeconds!=SeatStart) return false;
    }
    else
    {
        FHomePose Home;
        if (!ReadHomePose(*Walker,Home) || Home.Action!=1 || Home.StartSeconds!=SeatStart) return false;
    }
    const bool Same=Reading && Reading->Ticket==Ticket && Reading->SeatStart==SeatStart;
    auto Next=Cue;
    const auto Change=ExplorerReading::Refresh(Same ? &Reading->Cue : nullptr,Next);
    if (Change==ExplorerReading::Update::Ignore) return false;
    if (Change==ExplorerReading::Update::Hide)
    {
        if (Same) { Reading->Hide(); Reading->Cue.FreeLeft=false; }
        return false;
    }
    if (!Reading) Reading=MakeShared<FExplorerBook>();
    if (!Reading->Build(*Walker)) return false;
    Reading->Ticket=Ticket;
    Reading->SeatStart=SeatStart;
    Reading->Cue=Next;
    return true;
}

float UExplorerExpression::ReadingTurn() const
{
    return Reading ? Reading->Turn : -1.f;
}

double UExplorerExpression::ReadingReach() const
{
    return Reading ? Reading->Reach : 0.;
}

bool UExplorerExpression::PreviewReading(bool CancelReach)
{
#if WITH_EDITOR
    if (!FParse::Param(FCommandLine::Get(),TEXT("ExplorerReading"))) return false;
    FGuid Ticket=Expression.Ticket;
    double Start=Expression.StartSeconds;
    if (Expression.Gesture!=EExplorerGesture::Sit)
    {
        const auto* Walker=Cast<ACharacter>(GetOwner());
        FHomePose Home;
        if (!Walker || !ReadHomePose(*Walker,Home) || Home.Action!=1) return false;
        Ticket.Invalidate();
        Start=Home.StartSeconds;
    }
    ExplorerReading::Cue Cue;
    Cue.Begin=1.62;
    Cue.Turn=3.55;
    Cue.Cancel=CancelReach ? 2.04 : -1.;
    Cue.FreeLeft=Cue.FreeRight=true;
    Cue.Reduced=FParse::Param(FCommandLine::Get(),TEXT("ReadingReduced"));
    Cue.Padding=FParse::Param(FCommandLine::Get(),TEXT("ReadingLayers")) ? 3. : 0.;
    return PresentReading(Ticket,Start,Cue);
#else
    return false;
#endif
}

bool UExplorerExpression::SeatedFloor(double& OutZ) const
{
    if (SeatedAmount()<=.001f || Layer->bChairRelease) return false;
    OutZ=Layer->SeatFloorZ;
    return true;
}

uint8 UExplorerExpression::OccupiedHands() const
{
    const auto* Walker=Cast<ACharacter>(GetOwner());
    if (!Walker) return 3;
    const auto* PC=Cast<AHorizonController>(Walker->GetController());
    if (PC && (PC->GrappleInHand() || PC->IsRefittingReel())) return 3;
    const auto* Wing=Walker->FindComponentByClass<UKestrelPractice>();
    if (Wing && (Wing->Armed() || Wing->OpenFraction()>0.)) return 3;
#if UE_BUILD_DEVELOPMENT
    if (Cutter || Spool) return 3;
    const auto* Camera=Walker->FindComponentByClass<UFieldCamera>();
    if (Camera && (Camera->CameraPhase()!=0 || Camera->ConsumesInspect())) return 3;
#endif
    uint8 Busy=QueryOccupiedHands.IsBound() ? QueryOccupiedHands.Execute() : 0;
    if (const auto* Mesh=Walker->GetMesh())
        for (const USceneComponent* Child : Mesh->GetAttachChildren())
            if (IsValid(Child) && Child->IsRegistered())
            {
                const FName Socket=Child->GetAttachSocketName();
                if (Socket==TEXT("hand_l")) Busy|=1;
                if (Socket==TEXT("hand_r")) Busy|=2;
            }
    return Busy;
}

bool UExplorerExpression::CanWave(bool& OutLeft) const
{
    if (!HasBegunPlay() || Expression.Gesture!=EExplorerGesture::Idle ||
        (GetNetMode()!=NM_DedicatedServer && !Layer.IsValid()) ||
        !ExplorerExpression::ReadyForPose(Cast<ACharacter>(GetOwner()),true)) return false;
    const auto Free=Traverse::WaveHand(Traverse::Hand(OccupiedHands()));
    OutLeft=Free==Traverse::Hand::Left;
    return Free!=Traverse::Hand::None;
}

bool UExplorerExpression::CanExpress() const
{
    return HasBegunPlay() && Expression.Gesture == EExplorerGesture::Idle &&
        (GetNetMode() == NM_DedicatedServer || Layer.IsValid()) &&
        ExplorerExpression::AtRest(Cast<ACharacter>(GetOwner()));
}

void UExplorerExpression::InvalidateSeatSupport(const UPrimitiveComponent* Part,int32 Item)
{
    HintTime=-1.;
    if (!Part || !GetOwner() || !GetOwner()->HasAuthority() || Expression.Gesture!=EExplorerGesture::Sit)
        return;
    const bool Floor=Support.Floor.Get()==Part && (Item==INDEX_NONE || Support.FloorItem==Item);
    const bool Contact=Support.Hits.ContainsByPredicate([&](const FExplorerSeatContact& Hit)
    {
        return Hit.Component.Get()==Part && (Item==INDEX_NONE || Hit.Item==Item);
    });
    if (Floor || Contact) ClearPair();
}

bool UExplorerExpression::HasSeatSupport() const
{
    const auto* Walker=Cast<ACharacter>(GetOwner());
    if (!Walker || !Walker->GetCharacterMovement() || !GetWorld()) return false;
    // The gesture wheel may paint many times per probe. Cache advice
    // only. PerformGesture always repeats every check on authority.
    const auto& Floor=Walker->GetCharacterMovement()->CurrentFloor;
    if (!Floor.IsWalkableFloor()) return false;
    const double Now=GetWorld()->GetTimeSeconds();
    const FTransform At=Walker->GetActorTransform();
    if (Now>=HintTime && Now-HintTime<.10 && HintAt.Equals(At,.0001) &&
        HintFloor.IsValid() && HintFloor.Get()==Floor.HitResult.GetComponent() &&
        HintItem==Floor.HitResult.Item) return bHint;
    HintTime=Now;
    HintAt=At;
    HintFloor=Floor.HitResult.GetComponent();
    HintItem=Floor.HitResult.Item;
    FExplorerGestureState Fit;
    bHint=ExplorerExpression::SeatSupport(*Walker,Fit);
    return bHint;
}

bool UExplorerExpression::HasSharedSightline(ACharacter* Companion,EExplorerInvitation Kind,FVector Focus) const
{
    const auto* Walker=Cast<ACharacter>(GetOwner());
    FExplorerGestureState Test;
    Test.Invitation=Kind;
    Test.FocusPoint=Focus;
    return Walker && IsValid(Companion) && Walker!=Companion && Companion->GetWorld()==GetWorld() &&
        (Kind==EExplorerInvitation::SharedView || Kind==EExplorerInvitation::Portrait) &&
        ExplorerExpression::Sightline(Walker,Companion,Test) && ExplorerExpression::Sightline(Companion,Walker,Test);
}

bool UExplorerExpression::WithinReach(const UExplorerExpression* Other) const
{
    if (!IsValid(Other) || Other == this || GetWorld() != Other->GetWorld()) return false;
    const FVector Gap = GetOwner()->GetActorLocation() - Other->GetOwner()->GetActorLocation();
    const float Range = FMath::Clamp(FMath::Min(GreetingRange, Other->GreetingRange), 150.f, 600.f);
    return Gap.SizeSquared2D() >= 120.*120. && Gap.SizeSquared() <= FMath::Square(Range) && FMath::Abs(Gap.Z) <= 100.;
}

bool UExplorerExpression::CanOfferGreeting(ACharacter* Companion) const
{
    const auto* Other = ExplorerExpression::On(Companion);
    return CanExpress() && WithinReach(Other) && Other->CanExpress();
}

void UExplorerExpression::OnRep_Expression(const FExplorerGestureState& Previous)
{
    if (Reading && Reading->Ticket.IsValid() && Reading->Ticket!=Expression.Ticket)
        Reading->Hide(); // also clear the eye offset on a skipped pose
    ReleasedSeat.Invalidate();
    StandReceived=-1.;
    if (Previous.Gesture==EExplorerGesture::Sit && Expression.Gesture==EExplorerGesture::Idle &&
        Previous.Ticket.IsValid())
    {
        ReleasedSeat=Previous.Ticket;
        if (const UWorld* World=GetWorld(); World && World->GetNetMode()==NM_Client)
            StandReceived=World->GetTimeSeconds();
    }
}

double UExplorerExpression::StandTime(double ServerNow) const
{
    const UWorld* World=GetWorld();
    return StandReceived>=0. && World ? ExplorerSeat::PresentationTime(Expression.StartSeconds,
        ServerNow,StandReceived,World->GetTimeSeconds()) : ServerNow;
}

void UExplorerExpression::Commit(const FExplorerGestureState& Next)
{
    const FExplorerGestureState Previous=Expression;
    if (Next.Gesture!=EExplorerGesture::Sit) Support.Hits.Reset();
    Expression = Next;
    // Stand starts idle immediately. Date this one transition on authority
    // so replication delay cannot restart the visual rise on each client.
    if (Previous.Gesture==EExplorerGesture::Sit && Next.Gesture==EExplorerGesture::Idle && GetWorld())
        Expression.StartSeconds=ExplorerExpression::Time(GetWorld());
    OnRep_Expression(Previous);
    const bool Active = Expression.Gesture != EExplorerGesture::Idle;
    OwnerAtStart = Active ? Cast<APlayerController>(CastChecked<ACharacter>(GetOwner())->GetController()) : nullptr;
    SetComponentTickEnabled(Active);
    if (!GetOwner()->IsActorBeingDestroyed()) GetOwner()->ForceNetUpdate();
}

bool UExplorerExpression::PerformGesture(APlayerController* Requester, EExplorerGesture Gesture)
{
    bool Left=false;
    if (!OwnsWalker(Requester) || !(Gesture==EExplorerGesture::Wave ? CanWave(Left) : CanExpress())) return false;
    double Length;
    switch (Gesture)
    {
    case EExplorerGesture::Portrait: Length = 6.; break;
    case EExplorerGesture::Wave:  Length = 2.6; break;
    case EExplorerGesture::Point: Length = 3.3; break;
    case EExplorerGesture::Look:  Length = 4.; break;
    case EExplorerGesture::Rest:  Length = 9.; break;
    case EExplorerGesture::Sit: Length = ExplorerSeat::Duration; break;
    default: return false;
    }
    const FRotator Aim = (Requester->GetControlRotation() - GetOwner()->GetActorRotation()).GetNormalized();
    FExplorerGestureState Next;
    Next.Gesture = Gesture;
    Next.bWaveLeft = Left;
    Next.Ticket = FGuid::NewGuid();
    Next.StartSeconds = ExplorerExpression::Time(GetWorld());
    Next.EndSeconds = Next.StartSeconds + Length;
    Next.AimYaw = float(FMath::Clamp(Aim.Yaw, -50., 60.));
    Next.AimPitch = float(FMath::Clamp(Aim.Pitch, -32., 40.));
    // For a solo portrait, face the direction the character is standing.
    // An inspection camera can be orbiting behind the controller's yaw.
    if (Gesture == EExplorerGesture::Portrait)
        Next.AimYaw = Next.AimPitch = 0.f;
    if (Gesture == EExplorerGesture::Sit)
    {
        if (OccupiedHands() || !ExplorerExpression::SeatSupport(*CastChecked<ACharacter>(GetOwner()),Next,&Support)) return false;
        Next.AimPitch=0.f;
        NextSeatProbe=Next.StartSeconds+ExplorerSeat::ProbeInterval;
    }
    Commit(Next);
    return true;
}

bool UExplorerExpression::OfferGreeting(APlayerController* Requester, ACharacter* Companion)
{
    return Offer(Requester, Companion, EExplorerInvitation::Greeting, FVector::ZeroVector);
}

bool UExplorerExpression::OfferView(APlayerController* Requester, ACharacter* Companion, FVector FocusPoint)
{
    return Offer(Requester, Companion, EExplorerInvitation::SharedView, FocusPoint);
}

bool UExplorerExpression::OfferPortrait(APlayerController* Requester, ACharacter* Companion, FVector LensPoint)
{
    return Offer(Requester, Companion, EExplorerInvitation::Portrait, LensPoint);
}

bool UExplorerExpression::AcceptPortrait(APlayerController* Requester, FGuid Ticket)
{
    return Accept(Requester, Ticket, EExplorerInvitation::Portrait);
}

bool UExplorerExpression::CanOfferHighFive(ACharacter* Companion) const
{
    const auto* Other = ExplorerExpression::On(Companion);
    return CanExpress() && Other && Other->CanExpress() &&
        ExplorerExpression::FaceToFace(Cast<ACharacter>(GetOwner()), Companion, EExplorerInvitation::HighFive);
}

bool UExplorerExpression::OfferHighFive(APlayerController* Requester, ACharacter* Companion)
{
    return Offer(Requester, Companion, EExplorerInvitation::HighFive, FVector::ZeroVector);
}

bool UExplorerExpression::AcceptHighFive(APlayerController* Requester, FGuid Ticket)
{
    return Accept(Requester, Ticket, EExplorerInvitation::HighFive);
}

bool UExplorerExpression::CanOfferHandshake(ACharacter* Companion) const
{
    const auto* Other = ExplorerExpression::On(Companion);
    return CanExpress() && Other && Other->CanExpress() &&
        ExplorerExpression::FaceToFace(Cast<ACharacter>(GetOwner()), Companion, EExplorerInvitation::Handshake);
}

bool UExplorerExpression::OfferHandshake(APlayerController* Requester, ACharacter* Companion)
{
    return Offer(Requester, Companion, EExplorerInvitation::Handshake, FVector::ZeroVector);
}

bool UExplorerExpression::AcceptHandshake(APlayerController* Requester, FGuid Ticket)
{
    return Accept(Requester, Ticket, EExplorerInvitation::Handshake);
}

bool UExplorerExpression::Offer(APlayerController* Requester, ACharacter* Companion, EExplorerInvitation Invitation, FVector Focus)
{
    if (!OwnsWalker(Requester)) return false;
    const bool Allowed = Invitation == EExplorerInvitation::Handshake ? CanOfferHandshake(Companion) :
        Invitation == EExplorerInvitation::HighFive ? CanOfferHighFive(Companion) : CanOfferGreeting(Companion);
    if (!Allowed) return false;
    if (ExplorerExpression::IsContact(Invitation))
        Focus = ExplorerExpression::MeetingPoint(CastChecked<ACharacter>(GetOwner()), Companion, Invitation);
    auto* Other = ExplorerExpression::On(Companion);
    if (!Other->OwnsWalker(Cast<APlayerController>(Companion->GetController()))) return false;

    FExplorerGestureState Next;
    Next.Gesture = EExplorerGesture::Offered;
    Next.Invitation = Invitation;
    Next.FocusPoint = Focus;
    Next.Partner = Companion;
    Next.Ticket = FGuid::NewGuid();
    Next.StartSeconds = ExplorerExpression::Time(GetWorld());
    Next.EndSeconds = Next.StartSeconds + FMath::Clamp(InvitationSeconds, 2.f, 20.f);
    FExplorerGestureState Reply = Next;
    Reply.Gesture = EExplorerGesture::Invited;
    Reply.Partner = CastChecked<ACharacter>(GetOwner());
    if ((Invitation == EExplorerInvitation::SharedView || Invitation == EExplorerInvitation::Portrait) &&
        (!ExplorerExpression::Sightline(Reply.Partner, Companion, Next) ||
         !ExplorerExpression::Sightline(Companion, Reply.Partner, Reply))) return false;
    Commit(Next);
    Other->Commit(Reply);
    return true;
}

bool UExplorerExpression::StillValid(bool bOnTick) const
{
    const auto Current = Expression.Gesture;
    const bool Wave=Current==EExplorerGesture::Wave && Expression.Invitation==EExplorerInvitation::None;
    if (!OwnsWalker(OwnerAtStart.Get()) || !ExplorerExpression::ReadyForPose(Cast<ACharacter>(GetOwner()),Wave) ||
        ExplorerExpression::Time(GetWorld()) >= Expression.EndSeconds) return false;
    if (Wave)
    {
        const auto Locked=Expression.bWaveLeft ? Traverse::Hand::Left : Traverse::Hand::Right;
        return Traverse::WaveHand(Traverse::Hand(OccupiedHands()),Locked)==Locked;
    }
    if (Current==EExplorerGesture::Sit)
    {
        const auto* Seated=CastChecked<ACharacter>(GetOwner());
        const auto& Floor=Seated->GetCharacterMovement()->CurrentFloor;
        if (OccupiedHands() || Expression.Invitation!=EExplorerInvitation::None || !Floor.IsWalkableFloor() ||
            !Support.Floor.IsValid() || Support.Floor.Get()!=Floor.HitResult.GetComponent() ||
            Support.FloorItem!=Floor.HitResult.Item ||
            FVector::DistSquared(Seated->GetActorLocation(),Support.Standing)>2.*2. ||
            (Floor.HitResult.ImpactNormal|Expression.SeatUp)<.94 ||
            FMath::Abs(FMath::FindDeltaAngleDegrees(Seated->GetActorRotation().Yaw,double(Expression.AimYaw)))>2.)
            return false;
        const double Now=ExplorerExpression::Time(GetWorld());
        if (Now<NextSeatProbe) return true;
        NextSeatProbe=Now+ExplorerSeat::ProbeInterval;
        FExplorerGestureState Check;
        return ExplorerExpression::SeatSupport(*Seated,Check,nullptr,&Support) &&
            Check.FocusPoint.Equals(Expression.FocusPoint,1.) && (Check.SeatUp|Expression.SeatUp)>.999 &&
            Check.SeatLift.Equals(Expression.SeatLift,.8) && Check.SeatPitch.Equals(Expression.SeatPitch,2.);
    }
    if (Expression.Invitation == EExplorerInvitation::None) return true;
    const auto* Other = ExplorerExpression::On(Expression.Partner);
    const auto Expected = Current == EExplorerGesture::Invited ? EExplorerGesture::Offered :
        Current == EExplorerGesture::Offered ? EExplorerGesture::Invited :
        Current == EExplorerGesture::Handshake ? EExplorerGesture::Handshake :
        Current == EExplorerGesture::HighFive ? EExplorerGesture::HighFive :
        Current == EExplorerGesture::Portrait ? EExplorerGesture::Portrait :
        Current == EExplorerGesture::Point ? EExplorerGesture::Look :
        Current == EExplorerGesture::Look ? EExplorerGesture::Point : EExplorerGesture::Greeting;
    const auto* Walker = CastChecked<ACharacter>(GetOwner());
    const bool Contact = ExplorerExpression::IsContact(Expression.Invitation);
    // Both authority components tick. Resolve the symmetric sweep once
    // per pair, while always performing a fresh sweep before acceptance.
    const bool Trace = !bOnTick || !IsValid(Other) || !Other->IsComponentTickEnabled() ||
        GetUniqueID() < Other->GetUniqueID();
    const bool Nearby = Contact ? (ExplorerExpression::FaceToFace(Walker, Expression.Partner, Expression.Invitation, Trace) &&
        (ExplorerExpression::MeetingPoint(Walker, Expression.Partner, Expression.Invitation) - Expression.FocusPoint).SizeSquared() < 4.) :
        WithinReach(Other);
    return Nearby && IsValid(Other) && Other->Expression.Partner == GetOwner() &&
        Other->Expression.Invitation == Expression.Invitation &&
        Other->Expression.Gesture == Expected && Other->Expression.Ticket == Expression.Ticket &&
        Other->OwnsWalker(Other->OwnerAtStart.Get()) && ExplorerExpression::AtRest(Expression.Partner);
}

bool UExplorerExpression::AcceptGreeting(APlayerController* Requester, FGuid Ticket)
{
    return Accept(Requester, Ticket, EExplorerInvitation::Greeting);
}

bool UExplorerExpression::AcceptView(APlayerController* Requester, FGuid Ticket)
{
    return Accept(Requester, Ticket, EExplorerInvitation::SharedView);
}

bool UExplorerExpression::Accept(APlayerController* Requester, FGuid Ticket, EExplorerInvitation Invitation)
{
    if (!OwnsWalker(Requester) || Invitation != Expression.Invitation || Expression.Gesture != EExplorerGesture::Invited ||
        Ticket != Expression.Ticket || !StillValid()) return false;
    auto* Other = ExplorerExpression::On(Expression.Partner);
    FExplorerGestureState Next = Expression;
    const bool SharedView = Invitation == EExplorerInvitation::SharedView;
    const bool Portrait = Invitation == EExplorerInvitation::Portrait;
    const bool Shake = Invitation == EExplorerInvitation::Handshake;
    const bool Five = Invitation == EExplorerInvitation::HighFive;
    Next.Gesture = Shake ? EExplorerGesture::Handshake : Five ? EExplorerGesture::HighFive : Portrait ? EExplorerGesture::Portrait :
        SharedView ? EExplorerGesture::Look : EExplorerGesture::Greeting;
    Next.StartSeconds = ExplorerExpression::Time(GetWorld()) + .22;
    Next.EndSeconds = Next.StartSeconds + (Shake ? ExplorerDynamics::FHandshake::Duration :
        Five ? ExplorerDynamics::FContactMotion::FiveDuration : Portrait ? 6. : SharedView ? 4.4 : 3.1);
    FExplorerGestureState Lead = Next;
    Lead.Partner = CastChecked<ACharacter>(GetOwner());
    Lead.Gesture = SharedView ? EExplorerGesture::Point : Next.Gesture;
    Lead.bContactLead=Shake || Five;
    if ((SharedView || Portrait) &&
        (!ExplorerExpression::Sightline(Lead.Partner, Next.Partner, Next) ||
         !ExplorerExpression::Sightline(Next.Partner, Lead.Partner, Lead))) return false;
    Commit(Next);
    Other->Commit(Lead);
    return true;
}

void UExplorerExpression::ClearPair()
{
    if (!Expression.Ticket.IsValid()) return;
    auto* Other = ExplorerExpression::On(Expression.Partner);
    if (Other && Other->Expression.Partner == GetOwner() && Other->Expression.Ticket == Expression.Ticket)
        Other->Commit({});
    Commit({});
}

bool UExplorerExpression::CancelExpression(APlayerController* Requester, FGuid Ticket)
{
    if (!OwnsWalker(Requester) || !Ticket.IsValid() || Ticket != Expression.Ticket) return false;
    ClearPair();
    return true;
}

void UExplorerExpression::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Delta, Type, Tick);
    if (GetOwner()->HasAuthority() && !StillValid(true)) ClearPair();
}

namespace ExplorerExpression
{
static double Ease(double Phase)
{
    const double T = FMath::Clamp(Phase, 0., 1.);
    return T*T*(3. - 2.*T);
}

// Component-space rotations preserve the evaluated limb lengths. Apply the
// same rigid transform to each evaluated descendant, including twist bones.
// Skip digits removed by a skeletal LOD rather than reading stale transforms.
struct FPose
{
    TArray<FTransform>& Bones;
    const FReferenceSkeleton& Skeleton;
    const FBoneContainer& Required;
    const FQuat ActorToMesh;
    const double Weight;

    int32 Find(FName Name) const
    {
        const int32 Index = Skeleton.FindBoneIndex(Name);
        return Bones.IsValidIndex(Index) && Required.Contains(FBoneIndexType(Index)) ? Index : INDEX_NONE;
    }

    void Rotate(int32 Root, const FQuat& Delta)
    {
        if (Root == INDEX_NONE) return;
        const FVector Pivot = Bones[Root].GetLocation();
        const FQuat Swing = FQuat::Slerp(FQuat::Identity, Delta, Weight);
        for (FBoneIndexType Index : Required.GetBoneIndicesArray())
        {
            if (Index != Root && !Skeleton.BoneIsChildOf(Index, Root)) continue;
            FTransform& Joint = Bones[Index];
            Joint.SetLocation(Pivot + Swing.RotateVector(Joint.GetLocation() - Pivot));
            Joint.SetRotation((Swing * Joint.GetRotation()).GetNormalized());
        }
    }

    void Turn(FName Name, double Pitch, double Yaw, double Roll = 0.)
    {
        Rotate(Find(Name), ActorToMesh * FRotator(Pitch, Yaw, Roll).Quaternion() * ActorToMesh.Inverse());
    }

    void Align(int32 Parent, int32 Child, const FVector& InMesh)
    {
        if (Parent == INDEX_NONE || Child == INDEX_NONE || InMesh.IsNearlyZero()) return;
        const FVector Current = (Bones[Child].GetLocation() - Bones[Parent].GetLocation()).GetSafeNormal();
        if (!Current.IsNearlyZero())
            Rotate(Parent, FQuat::FindBetweenNormals(Current, InMesh.GetSafeNormal()));
    }

    struct FBootTarget
    {
        int32 Hip=INDEX_NONE, Knee=INDEX_NONE, Foot=INDEX_NONE;
        FVector Shift=FVector::ZeroVector;
        FQuat Turn=FQuat::Identity;
    };

    // Sample both soles from the *authored* pose before solving either
    // leg. Using last frame's corrected ball to acquire would self-lock.
    FBootTarget PrepareBoot(ACharacter& Walker, USkeletalMeshComponent& Body, UExplorerMotion& Motion,
                            FExplorerSoleContact& Contact, int32 Side, bool Supported, bool Idle, double Dt)
    {
        static const FName HipNames[]={TEXT("thigh_l"),TEXT("thigh_r")};
        static const FName KneeNames[]={TEXT("calf_l"),TEXT("calf_r")};
        static const FName FootNames[]={TEXT("foot_l"),TEXT("foot_r")};
        static const FName ToeNames[]={TEXT("ball_l"),TEXT("ball_r")};
        const int32 Hip=Find(HipNames[Side]), Knee=Find(KneeNames[Side]);
        const int32 Foot=Find(FootNames[Side]), Toe=Find(ToeNames[Side]);
        const auto& Inverse=Body.GetSkeletalMeshAsset()->GetRefBasesInvMatrix();
        if (Hip<0 || Knee<0 || Foot<0 || Toe<0 || !Inverse.IsValidIndex(Foot) || !Inverse.IsValidIndex(Toe))
        {
            Contact={};
            return {};
        }
        const auto& ToWorld=Body.GetComponentTransform();
        const FVector Up=ToWorld.InverseTransformVectorNoScale(FVector::UpVector);
        const FVector Pivot=Bones[Foot].GetLocation();
        const FVector Ball=Bones[Toe].GetLocation();
        const FVector WorldBall=ToWorld.TransformPosition(Ball);
        const bool Travel=Motion.bPlantFeet && !Idle;
        auto* Move=Walker.GetCharacterMovement();
        const double Now=Walker.GetWorld()->GetTimeSeconds();
        const FVector Origin=Walker.GetActorLocation();
        const double Yaw=Walker.GetActorRotation().Yaw;
        const FVector Velocity=Walker.GetVelocity();
        const double Speed=Velocity.Size2D();
        const auto& Floor=Move->CurrentFloor.HitResult;
        const double Height=Supported ? ((WorldBall-Floor.ImpactPoint)|Floor.ImpactNormal) : 100.;
        // Track the ground below low feet. The forward swing and high
        // steps must stay authored, even with a walkable capsule floor.
        const bool Close=Supported && (Idle || (Travel && Height>=-5. && Height<8.));
        const bool Turning=FMath::Abs(FMath::FindDeltaAngleDegrees(Contact.LastYaw,Yaw))>FMath::Max(4.,190.*Dt);
        const bool Reverse=(Velocity|Contact.LastVelocity)<-45.*45.;
        const double BallSpeed=Dt>0. ? FVector::Dist2D(WorldBall,Contact.LastBall)/Dt : 0.;
        const double Alpha=1.-FMath::Exp(-Dt*(Idle ? 16. : 41.));
        const auto Stationary=[](const UPrimitiveComponent* Surface)
        {
            return IsValid(Surface) && !Surface->IsSimulatingPhysics() &&
                Surface->GetComponentVelocity().IsNearlyZero(1.);
        };
        // Heel and tread can land on a different primitive from the
        // capsule. A rotating platform can even have zero linear speed.
        bool Shifted=false;
        if (Close && !Contact.Normal.IsZero())
        {
            for (int32 I=0;I<2;++I)
            {
                const auto* Surface=Contact.Patch[I].Get();
                if (!Stationary(Surface) || !Surface->GetComponentTransform().Equals(Contact.PatchAt[I],.0001))
                {
                    Shifted=true;
                    break;
                }
            }
        }
        const bool Stable=!Shifted && Contact.Primed && !Turning && !Reverse &&
            (!Contact.Locked || Contact.Base.Get()==Floor.GetComponent());
        Contact.LastBall=WorldBall;
        Contact.LastYaw=Yaw;
        Contact.LastVelocity=Velocity;
        Contact.Primed=Supported;

        double Lift=0.;
        FQuat SoleTurn=FQuat::Identity;
        FVector Slide=FVector::ZeroVector;
        bool Holding=false;
        if (Close)
        {
            // Contact patches in Hill's bind pose, including toe flex.
            const double Sign=Side==0 ? 1. : -1.;
            auto Bind=[&](int32 Bone, FVector P)
            {
                return Bones[Bone].TransformPosition(FVector(FMatrix(Inverse[Bone]).TransformPosition(P)));
            };
            const FVector Heel=Bind(Foot,FVector(Sign*14.2,-3.04,-.04));
            const FVector Tread=Bind(Toe,FVector(Sign*16.49,13.14,.07));
            const FVector Across=Bind(Foot,FVector(Sign*14.2+1.,-3.04,-.04))-Heel;
            const FVector Sole=(Across^(Tread-Heel)).GetSafeNormal();
            const FVector Centre=ToWorld.TransformPosition((Heel+Tread)*.5);
            // The foot may hardly move while its owner advances 32 cm.
            // Refresh against patch travel, independent of root motion.
            const bool Changed=FVector::DistSquared(Centre,Contact.Sample)>36. ||
                FMath::Abs(FMath::FindDeltaAngleDegrees(Contact.Yaw,Yaw))>8. ||
                Contact.Base.Get()!=Floor.GetComponent();
            if (Now>=Contact.Next || Changed || Shifted)
            {
                Contact.Normal=FVector::ZeroVector;
                Contact.Sample=Centre;
                Contact.Yaw=Yaw;
                Contact.Base=Floor.GetComponent();
                Contact.Next=Now+(Idle ? .32 : .075);
                FHitResult A,B;
                auto Probe=[&](FVector P,FHitResult& Hit)
                {
                    P=ToWorld.TransformPosition(P);
                    if (P.ContainsNaN() || FVector::DistSquared2D(P,Origin)>80.*80.) return false;
                    const FVector Offset(0.,0.,Idle ? 9. : 19.);
                    FCollisionQueryParams Query(SCENE_QUERY_STAT(ExplorerSole),false,&Walker);
                    ++Motion.SoleChecks;
                    ++Motion.BootProbes[Side];
                    return Walker.GetWorld()->LineTraceSingleByChannel(Hit,P+Offset,P-Offset,ECC_Visibility,Query) &&
                        Move->IsWalkable(Hit) && Hit.ImpactNormal.Z>.78;
                };
                if (Probe(Heel,A) && Probe(Tread,B) && Stationary(A.GetComponent()) && Stationary(B.GetComponent()) &&
                    (A.ImpactNormal|B.ImpactNormal)>.985 &&
                    FMath::Abs((B.ImpactPoint-A.ImpactPoint)|A.ImpactNormal)<.9 &&
                    FMath::Abs((B.ImpactPoint-A.ImpactPoint)|B.ImpactNormal)<.9)
                {
                    Contact.Patch[0]=A.GetComponent();
                    Contact.Patch[1]=B.GetComponent();
                    Contact.PatchAt[0]=A.GetComponent()->GetComponentTransform();
                    Contact.PatchAt[1]=B.GetComponent()->GetComponentTransform();
                    Contact.Normal=(A.ImpactNormal+B.ImpactNormal).GetSafeNormal();
                    Contact.Point=(A.ImpactPoint+B.ImpactPoint)*.5;
                }
            }
            const FVector N=ToWorld.InverseTransformVectorNoScale(Contact.Normal);
            const double Dot=N|Sole;
            if ((N|Up)>.77 && Dot>.58)
            {
                const double Gap=(WorldBall-Contact.Point)|Contact.Normal;
                const double Low=Idle ? 1. : FMath::Clamp((6.-Gap)/3.,0.,1.);
                // Let the heel roll up through toe-off. Flattening the
                // entire shoe during push-off would point the toes up.
                const double Flat=Idle ? 1. : FMath::Clamp(1.-FMath::Abs((Heel-Tread)|N)/6.,0.,1.);
                const double Angle=FMath::Acos(FMath::Min(1.,Dot));
                const double Cap=FMath::DegreesToRadians(Idle ? 17. : 11.);
                SoleTurn=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(Sole,N),
                    Low*Flat*FMath::Min(1.,Cap/FMath::Max(Angle,.0001)));
                const FVector Point=ToWorld.InverseTransformPosition(Contact.Point);
                const FVector Back=Pivot+SoleTurn.RotateVector(Heel-Pivot);
                const FVector Front=Pivot+SoleTurn.RotateVector(Tread-Pivot);
                const double SoleGap=Idle ? (((Front+Back)*.5-Point)|N) :
                    FMath::Min((Front-Point)|N,(Back-Point)|N);
                const bool Valid=FMath::Abs(SoleGap)<6. && Gap>=-4.;
                if (Valid)
                {
                    Lift=FMath::Clamp((.04-SoleGap)/(N|Up),Idle ? -3.5 : -1.8,Idle ? 5.5 : 3.)*Low;
                    const double Capture=Speed>550. ? 3.15 : 4.5;
                    if (Travel && Stable && Speed>12. && Gap<=(Contact.Locked ? 6. : Capture) &&
                        BallSpeed<FMath::Max(135.,Speed*.64) && !Contact.Spent)
                    {
                        if (!Contact.Locked)
                        {
                            Contact.Anchor=WorldBall+Contact.Offset;
                            Contact.Start=Now;
                        }
                        const FQuat Applied=FQuat::Slerp(Contact.Turn,SoleTurn,Alpha);
                        const FVector RotatedBall=ToWorld.TransformPosition(Pivot+Applied.RotateVector(Ball-Pivot));
                        Slide=Contact.Anchor-RotatedBall;
                        Slide.Z=0.;
                        const double Limit=FMath::Clamp(double(Motion.MaxFootLockCm),0.,10.);
                        Holding=Now-Contact.Start<.46;
                        if (Holding)
                        {
                            // If the authored stride outruns the available
                            // reach, yield only the excess. Snapping back
                            // to zero here would kick a still-loaded boot.
                            Slide=Slide.GetClampedToMaxSize(Limit);
                            Contact.Anchor=RotatedBall+Slide;
                            Lift-=FMath::Clamp((Slide|Contact.Normal)/Contact.Normal.Z,-1.5,1.5);
                        }
                    }
                }
                else SoleTurn=FQuat::Identity;
            }
        }
        else
        {
            Contact.Normal=FVector::ZeroVector;
            Contact.Next=0.;
            Contact.Spent=false;
        }

        if (Holding && !Contact.Locked) ++Motion.BootPlants[Side];
        if (Idle) Contact.Spent=false;
        else if (Close && Contact.Locked && !Holding) Contact.Spent=true;
        Contact.Locked=Holding;
        // Match the planted ball in world space. Fade only on release.
        // Damping toward a planted target would leave a visible skid.
        const double Release=Close && Travel ? 12. : 32.;
        Contact.Offset=Holding ? Slide : Contact.Offset*FMath::Exp(-Release*Dt);
        if (Contact.Offset.SizeSquared()<.0001) Contact.Offset=FVector::ZeroVector;
        Contact.Turn=FQuat::Slerp(Contact.Turn,SoleTurn,Alpha);
        Contact.Lift=FMath::Lerp(Contact.Lift,Lift,Alpha);
        const FVector Shift=Up*Contact.Lift+ToWorld.InverseTransformVectorNoScale(Contact.Offset);
        return {Hip,Knee,Foot,Shift,Contact.Turn};
    }

    // Both targets were measured before the pelvis moves. Lower it only
    // by the reach deficit, keeping a little knee flex on the longer leg.
    FVector SettleHips(const FBootTarget (&Targets)[2],const FVector& Up,bool Supported,double Dt,double& Drop)
    {
        const int32 Pelvis=Find(TEXT("pelvis"));
        if (Pelvis<0) { Drop=0.; return FVector::ZeroVector; }
        double Need=0.;
        if (Supported)
        {
            for (const auto& Target : Targets)
            {
                if (Target.Hip<0 || Target.Shift.IsNearlyZero(.01)) continue;
                const FVector A=Bones[Target.Hip].GetLocation();
                const FVector B=Bones[Target.Knee].GetLocation();
                const FVector C=Bones[Target.Foot].GetLocation();
                const double Reach=(B-A).Size()+(C-B).Size()-.18;
                const FVector Ray=C+Target.Shift-A;
                const double Depth=-(Ray|Up);
                if (Depth<.55*Reach) continue;
                const double SideSquared=FMath::Max(0.,Ray.SizeSquared()-Depth*Depth);
                Need=FMath::Max(Need,Depth-FMath::Sqrt(FMath::Max(0.,Reach*Reach-SideSquared)));
            }
        }
        const double Goal=FMath::Min(Need,2.75);
        Drop=FMath::Lerp(Drop,Goal,1.-FMath::Exp(-Dt*(Goal>Drop || !Supported ? 26. : 13.)));
        if (Drop<.01) { Drop=0.; return FVector::ZeroVector; }
        const FVector Delta=-Up*Drop;
        for (FBoneIndexType Index : Required.GetBoneIndicesArray())
            if (Index==Pelvis || Skeleton.BoneIsChildOf(Index,Pelvis))
                Bones[Index].AddToTranslation(Delta);
        return Delta;
    }

    void FitBoot(const FBootTarget& Goal,const FVector& Hips)
    {
        const auto& [Hip,Knee,Foot,Shift,SoleTurn]=Goal;
        const FVector Correction=Shift-Hips;
        if (Hip<0 || (Correction.SizeSquared()<.000025 && SoleTurn.W>.99999995)) return;
        const FVector From=Bones[Hip].GetLocation();
        const FVector Joint=Bones[Knee].GetLocation();
        const FVector Pivot=Bones[Foot].GetLocation();
        const FQuat Rotation=Bones[Foot].GetRotation();
        // Preserve both segment lengths. Project the knee's current
        // bending plane onto the target ray, without moving the pelvis.
        const double Upper=(Joint-From).Size(), Lower=(Pivot-Joint).Size();
        const FVector To=Pivot+Correction-From;
        const double Distance=To.Size();
        if (Upper<12. || Lower<12. || Distance<.55*(Upper+Lower)) return;
        const FVector Ray=To/Distance;
        const FVector Old=Joint-From;
        // Carry the current bend plane to the new ray. This avoids
        // switching knee poles as the leg straightens for take-off.
        const FVector Original=(Pivot-From).GetSafeNormal();
        FVector Bend=Old-Original*(Old|Original);
        if (Bend.SizeSquared()<.0001)
        {
            const FVector Forward=ActorToMesh.RotateVector(FVector::ForwardVector);
            Bend=Forward-Ray*(Forward|Ray);
        }
        else Bend=FQuat::FindBetweenNormals(Original,Ray).RotateVector(Bend);
        if (!Bend.Normalize()) return;
        const double Reach=FMath::Min(Distance,Upper+Lower-.01);
        const double Along=.5*(Reach+(Upper*Upper-Lower*Lower)/Reach);
        const FVector K=Ray*Along+Bend*FMath::Sqrt(FMath::Max(0.,Upper*Upper-Along*Along));
        Align(Hip,Knee,K);
        Align(Knee,Foot,Ray*Reach-K);
        Rotate(Foot,(SoleTurn*Rotation*Bones[Foot].GetRotation().Inverse()).GetNormalized());
    }

    void Aim(FName Base, FName Tip, const FVector& Direction)
    {
        Align(Find(Base), Find(Tip), ActorToMesh.RotateVector(Direction));
    }

    // Follow the actual swing of each arm. Relax the index first and
    // leave more bend toward the little finger. Do not move the wrist,
    // thumb or any contact target. Read knuckles from the evaluated pose.
    void OpenHand(bool RightHand)
    {
        static const FName Names[2][13]={
            {TEXT("hand_l"),TEXT("index_01_l"),TEXT("index_02_l"),TEXT("index_03_l"),
             TEXT("middle_01_l"),TEXT("middle_02_l"),TEXT("middle_03_l"),
             TEXT("ring_01_l"),TEXT("ring_02_l"),TEXT("ring_03_l"),
             TEXT("pinky_01_l"),TEXT("pinky_02_l"),TEXT("pinky_03_l")},
            {TEXT("hand_r"),TEXT("index_01_r"),TEXT("index_02_r"),TEXT("index_03_r"),
             TEXT("middle_01_r"),TEXT("middle_02_r"),TEXT("middle_03_r"),
             TEXT("ring_01_r"),TEXT("ring_02_r"),TEXT("ring_03_r"),
             TEXT("pinky_01_r"),TEXT("pinky_02_r"),TEXT("pinky_03_r")}
        };
        const auto& Hand=Names[RightHand ? 1 : 0];
        const int32 Wrist=Find(Hand[0]), Centre=Find(Hand[4]);
        if (Wrist<0 || Centre<0) return;
        const FVector Root=Bones[Wrist].GetLocation();
        const FVector Forward=(Bones[Centre].GetLocation()-Root).GetSafeNormal();
        if (Forward.IsNearlyZero()) return;
        const double Swing=(Root|ActorToMesh.GetAxisX());
        constexpr double Release[]={.67,.51,.39,.32};
        for (int32 Digit=0;Digit<4;++Digit)
        {
            const int32 Start=3*Digit+1;
            const int32 A=Find(Hand[Start]), B=Find(Hand[Start+1]), C=Find(Hand[Start+2]);
            if (A<0 || B<0 || C<0) continue;
            const double EaseOut=Release[Digit]*(.38+.62*Ease((Swing+12.-2.*Digit)/44.));
            const FVector Base=Bones[A].GetLocation();
            const FVector Ray=Forward*.76+(Base-Root).GetSafeNormal()*.24;
            const FVector First=(Bones[B].GetLocation()-Base).GetSafeNormal();
            const FVector Next=(Bones[C].GetLocation()-Bones[B].GetLocation()).GetSafeNormal();
            if (First.IsNearlyZero() || Next.IsNearlyZero() || (First|Ray)<-.1 || (First|Next)<-.1) continue;
            // Open the middle hinge first so the second rotation carries
            // both links. Keep the authored distal curl and segment lengths.
            FPose Bend{Bones,Skeleton,Required,ActorToMesh,Weight*EaseOut};
            Bend.Align(B,C,First);
            Bend.Align(A,B,Ray);
        }
    }

    void RestArms(int32 HandSide = 0)
    {
        const int32 Left = Find(TEXT("upperarm_l")), Right = Find(TEXT("upperarm_r"));
        if (Left < 0 || Right < 0) return;
        const FVector L = Bones[Left].GetLocation(), R = Bones[Right].GetLocation();
        const FVector Centre = (L + R)*.5;
        const FVector Up = ActorToMesh.GetAxisZ();
        const FVector Front = ((R - L) ^ Up).GetSafeNormal();
        if (Front.IsNearlyZero()) return;
        const FVector Across = Up ^ Front;

        // Rest each glove beside the buckle. Solve against the evaluated arm
        // lengths, with elbows outboard of the padded waist and thumbs apart.
        auto Settle = [&](int32 Shoulder, int32 Elbow, int32 Hand, int32 Knuckle, double Side)
        {
            if (Elbow < 0 || Hand < 0) return;
            const FVector A = Bones[Shoulder].GetLocation();
            const FVector B = Bones[Elbow].GetLocation();
            const double Upper = (B - A).Size(), Lower = (Bones[Hand].GetLocation() - B).Size();
            if (Upper < 2. || Lower < 2.) return;
            const FVector Out = Across*Side;
            const FVector Target = Centre + Front*(19. + .8*Side) + Out*12.5 - Up*(43. - 1.6*Side);
            const FVector Ray = (Target - A).GetSafeNormal();
            const double Reach = FMath::Clamp((Target - A).Size(), FMath::Abs(Upper - Lower) + 1., Upper + Lower - 1.);
            const double Along = .5*(Reach + (Upper*Upper - Lower*Lower)/Reach);
            const FVector Pole = Out - Front*.74 - Up*.2;
            const FVector Bend = (Pole - Ray*(Pole | Ray)).GetSafeNormal();
            const FVector Joint = Ray*Along + Bend*FMath::Sqrt(FMath::Max(0., Upper*Upper - Along*Along));
            Align(Shoulder, Elbow, Joint);
            Align(Elbow, Hand, Ray*Reach - Joint);
            // Keep the graph's relaxed finger curl and let the glove hang
            // from the cuff. Reduced LODs can omit the middle knuckle.
            Align(Hand, Knuckle, Front*.16 - Out*(.36 + .04*Side) - Up*.92);
        };
        if (HandSide <= 0) Settle(Left, Find(TEXT("lowerarm_l")), Find(TEXT("hand_l")), Find(TEXT("middle_01_l")), -1.);
        if (HandSide >= 0) Settle(Right, Find(TEXT("lowerarm_r")), Find(TEXT("hand_r")), Find(TEXT("middle_01_r")), 1.);
    }

    void Palm(const FVector& Fingers, const FVector& Across, bool bPoint, double Grip = 0., bool Left = false)
    {
        const int32 Hand = Find(Left ? TEXT("hand_l") : TEXT("hand_r"));
        const int32 Middle = Find(Left ? TEXT("middle_01_l") : TEXT("middle_01_r"));
        const int32 Pinky = Find(Left ? TEXT("pinky_01_l") : TEXT("pinky_01_r"));
        const int32 Index = Find(Left ? TEXT("index_01_l") : TEXT("index_01_r"));
        if (Hand < 0 || Middle < 0 || Pinky < 0 || Index < 0) return;
        const FVector Length = Bones[Middle].GetLocation() - Bones[Hand].GetLocation();
        const FVector Span = Bones[Pinky].GetLocation() - Bones[Index].GetLocation();
        if (Length.IsNearlyZero() || Span.IsNearlyZero()) return;
        const FQuat From = FRotationMatrix::MakeFromZY(Length, Span).ToQuat();
        const FQuat To = FRotationMatrix::MakeFromZY(Fingers, Across).ToQuat();
        const FQuat Orient = ActorToMesh * To * From.Inverse();
        const int32 Elbow = Find(Left ? TEXT("lowerarm_l") : TEXT("lowerarm_r"));
        if (Elbow >= 0)
        {
            // Distribute pronation along Quinn's two forearm twist joints.
            // Their order and spacing can differ across compatible rigs.
            const FVector Start = Bones[Elbow].GetLocation();
            const FVector Arm = Bones[Hand].GetLocation() - Start;
            if (Arm.SizeSquared() > 1.)
            {
                const FVector Axis = Arm.GetSafeNormal();
                const double Twist = FMath::Clamp(Orient.GetTwistAngle(Axis), -1.9, 1.9);
                for (FName Joint : {FName(Left ? TEXT("lowerarm_twist_01_l") : TEXT("lowerarm_twist_01_r")), FName(Left ? TEXT("lowerarm_twist_02_l") : TEXT("lowerarm_twist_02_r"))})
                {
                    const int32 Bone = Find(Joint);
                    if (Bone < 0 || Skeleton.BoneIsChildOf(Hand, Bone)) continue;
                    const double Along = ((Bones[Bone].GetLocation() - Start) | Arm)/Arm.SizeSquared();
                    const FQuat Roll(Axis, Weight*Twist*FMath::Clamp(Along, 0., 1.));
                    Bones[Bone].SetRotation((Roll * Bones[Bone].GetRotation()).GetNormalized());
                }
            }
        }
        Rotate(Hand, Orient);

        // Directional curl closes the three trailing fingers for a point.
        // The open hand keeps a small stagger and space between the fingers.
        const FVector Ahead = To.GetAxisZ(), Side = To.GetAxisY(), Normal = To.GetAxisX()*(Left ? -1. : 1.);
        if (!Left && Grip>0.)
        {
            // The knuckles are already opposite the partner's wrist. Curl
            // mostly at the middle phalanges so the two palms stay apart.
            auto Close = [&](FName A, FName B, FName C, double Spread, double Curl)
            {
                // Close from the little finger towards the index. Match
                // the exact open directions at both ends of the stroke.
                const double Start=FMath::Clamp(.16-.86*Spread,0.,.30);
                const double Fold=Ease((Grip-Start)/(1.-Start));
                const double Bend=Curl*Fold;
                const FVector Axis=Ahead+Spread*(1.-.74*Fold)*Side;
                const double Rest=Spread<0. ? 0. : .08;
                Aim(A,B,Axis+Normal*(.32*Bend));
                Aim(B,C,Axis*(1.-.7*Bend)+Normal*(Bend+Rest*(1.-Fold))+Side*(.055*Fold));
            };
            Close(TEXT("index_01_r"), TEXT("index_02_r"), TEXT("index_03_r"), -.12, .85);
            Close(TEXT("middle_01_r"), TEXT("middle_02_r"), TEXT("middle_03_r"), .01, .96);
            Close(TEXT("ring_01_r"), TEXT("ring_02_r"), TEXT("ring_03_r"), .09, .98);
            Close(TEXT("pinky_01_r"), TEXT("pinky_02_r"), TEXT("pinky_03_r"), .20, .90);
            return;
        }
        Aim(Left ? TEXT("index_01_l") : TEXT("index_01_r"), Left ? TEXT("index_02_l") : TEXT("index_02_r"), Ahead - Side*(bPoint ? 0. : .12));
        Aim(Left ? TEXT("index_02_l") : TEXT("index_02_r"), Left ? TEXT("index_03_l") : TEXT("index_03_r"), Ahead - Side*(bPoint ? 0. : .12));
        auto Finger = [&](FName A, FName B, FName C, double Spread)
        {
            Aim(A, B, bPoint ? .22*Ahead + Normal : Ahead + Spread*Side);
            Aim(B, C, bPoint ? -.89*Ahead + .46*Normal : Ahead + Spread*Side + .08*Normal);
        };
        Finger(Left ? TEXT("middle_01_l") : TEXT("middle_01_r"), Left ? TEXT("middle_02_l") : TEXT("middle_02_r"), Left ? TEXT("middle_03_l") : TEXT("middle_03_r"), .01);
        Finger(Left ? TEXT("ring_01_l") : TEXT("ring_01_r"), Left ? TEXT("ring_02_l") : TEXT("ring_02_r"), Left ? TEXT("ring_03_l") : TEXT("ring_03_r"), .09);
        Finger(Left ? TEXT("pinky_01_l") : TEXT("pinky_01_r"), Left ? TEXT("pinky_02_l") : TEXT("pinky_02_r"), Left ? TEXT("pinky_03_l") : TEXT("pinky_03_r"), .2);
    }

    // Transfer weight through both bent knees while retaining the boot
    // positions and orientations from the underlying terrain-aware pose.
    void Balance(const FVector& Shift)
    {
        const int32 Pelvis=Find(TEXT("pelvis"));
        const FBootTarget Feet[]={
            {Find(TEXT("thigh_l")),Find(TEXT("calf_l")),Find(TEXT("foot_l"))},
            {Find(TEXT("thigh_r")),Find(TEXT("calf_r")),Find(TEXT("foot_r"))}};
        if (Pelvis<0 || Shift.SizeSquared()<.000025) return;
        for (const auto& Leg:Feet)
            if (Leg.Hip<0 || Leg.Knee<0 || Leg.Foot<0) return;
        for (FBoneIndexType Index:Required.GetBoneIndicesArray())
            if (Index==Pelvis || Skeleton.BoneIsChildOf(Index,Pelvis))
                Bones[Index].AddToTranslation(Shift);
        FitBoot(Feet[0],Shift);
        FitBoot(Feet[1],Shift);
    }

    void MeetPalm(const FVector& Contact, double T, double AimYaw, bool Shake, bool Lead)
    {
        const int32 Shoulder=Find(TEXT("upperarm_r")), Elbow=Find(TEXT("lowerarm_r"));
        const int32 Hand=Find(TEXT("hand_r")), Middle=Find(TEXT("middle_01_r"));
        if (Shoulder<0 || Elbow<0 || Hand<0 || Middle<0 ||
            Find(TEXT("index_01_r"))<0 || Find(TEXT("pinky_01_r"))<0) return;
        const auto M=ExplorerDynamics::FContactMotion::Sample(T,Shake,Lead);
        const FRotator Facing(0.,AimYaw,0.);
        const FVector Up=ActorToMesh.GetAxisZ(),Out=ActorToMesh.GetAxisY();
        const FVector Forward=ActorToMesh.RotateVector(Facing.Vector());
        const FVector Across=ActorToMesh.RotateVector(Facing.RotateVector(FVector::RightVector));
        const double Load=M.Body-M.Drive;
        const double Press=Shake ? M.Drive+.046*M.Lift : M.Drive;
        const double Follow=Lead ? 1. : .79;
        const double ForwardCm=Shake ? 2.7*Press+.5*M.Body : 3.75*Press-.87*Load;
        const double Compress=Shake ? 1.12*M.Body+.34*M.Nod : 1.32*Load+.62*M.Drive+1.10*M.Spring;
        FPose Solve{Bones,Skeleton,Required,ActorToMesh,1.};
        Solve.Balance((Forward*ForwardCm+Out*(1.36*M.Body-.48*Press)-Up*Compress)*Weight);

        // Wind up through the ribs. The left arm trails the chest, then
        // settles independently. Counter-turn the head toward the partner.
        const double Lean=Shake ? -5.1*Press-1.15*M.Nod : 2.6*Load-6.9*Press+1.9*M.Spring;
        const double Yaw=Shake ? -8.5*Press-2.*M.Body : 5.7*Load-13.*Press+2.*M.Spring;
        const double Roll=Shake ? -1.7*M.Body : -3.8*M.Body+2.4*M.Spring;
        Turn(TEXT("spine_02"),Lean*.45,Yaw*.41,Roll*.35);
        Turn(TEXT("spine_04"),Lean*.55,Yaw*.59,Roll*.65);
        const double EyeLine=AimYaw*M.Body-Yaw;
        const double Pitch=-Lean*.9+(Shake ? -5.2*M.Look-4.6*Follow*M.Nod : 3.7*M.Look-3.2*M.Nod);
        Turn(TEXT("neck_01"),Pitch*.59,EyeLine*.64,-Roll*.52);
        Turn(TEXT("head"),Pitch*.41,EyeLine*.36,-Roll*.33+(Lead ? .86 : -1.13)*M.Nod);
        Turn(TEXT("clavicle_r"),0.,-8.2*Press,Shake ? -1.7*M.Body : -12.5*M.Arm+3.1*M.Spring);
        Turn(TEXT("clavicle_l"),0.,2.4*Press,1.6*M.Body);
        Turn(TEXT("upperarm_l"),(Shake ? -5. : -12.)*Press+4.1*Load,-.6*M.Body,4.1*M.Arm);
        Turn(TEXT("lowerarm_l"),6.7*M.Body+3.4*M.Spring,1.9*M.Arm,0.);
        FPose Loose{Bones,Skeleton,Required,ActorToMesh,Weight*M.Body};
        Loose.OpenHand(false);

        const double Arm=Weight*M.Arm;
        if (Arm<.0001) return;
        const FVector A=Bones[Shoulder].GetLocation(),B=Bones[Elbow].GetLocation();
        const FVector Wrist=Bones[Hand].GetLocation();
        const double Glove=(Bones[Middle].GetLocation()-Wrist).Size();
        if (Glove<1.) return;
        // Avoid an inverted elbow during the lift. Interpolate the wrist
        // path, then solve the two links once with a travelling elbow pole.
        const double Away=M.Apart;
        const double Release=1.-Weight;
        const double Arc=4.*M.Arm*(1.-M.Arm);
        const FVector Fingers=Facing.RotateVector(FVector(1.,-.18-.07*Away,-.12+.19*Away).GetSafeNormal());
        const FVector Ready=Shake ?
            Contact-ActorToMesh.RotateVector(Fingers)*(Glove*.58)
                -Forward*(15.*Away-M.Draw+9.*Release)
                +Across*(ExplorerDynamics::FHandshake::HalfGap+11.*Away)
                +Up*(M.Lift-4.6*Away) :
            Contact-Up*(Glove*.58+2.5*Away-4.3*M.Spring)
                -Forward*(1.88+22.*Away+9.*Release)+Across*(18.*Away);
        const FVector Target=FMath::Lerp(Wrist,Ready,Arm)+
            (Forward*(Shake ? 4.6 : 9.2)+Out*(Shake ? 2.2 : 10.)-Up*(Shake ? 1.1 : 3.))*Arc*Weight;
        const FVector RestRay=(Wrist-A).GetSafeNormal();
        const FVector Ray=(Target-A).GetSafeNormal();
        const FVector Old=B-A;
        const FVector Bend=(Old-RestRay*(RestRay|Old)).GetSafeNormal();
        const FVector StartingPole=FQuat::FindBetweenNormals(RestRay,Ray).RotateVector(Bend);
        const FVector Pole=Shake ? Out*(.26+.13*Away)-Up-Forward*.21 :
            Out*(.39+.25*Away)-Up-Forward*.26;
        Solve.ReachFor(Shoulder,Elbow,Hand,Target,FMath::Lerp(StartingPole,Pole,Ease(Arm/.71)));
        const double Open=M.Open*Weight;
        if (Open<.0001) return;
        FPose GlovePose{Bones,Skeleton,Required,ActorToMesh,Open};
        const double Grip=M.Grip*Ease((Weight-.61)/.39);
        if (Shake)
        {
            GlovePose.Palm(Fingers,-FVector::UpVector,false,Grip);
            const int32 Base=Find(TEXT("thumb_01_r")), Hinge=Find(TEXT("thumb_02_r")), Tip=Find(TEXT("thumb_03_r"));
            if (Base>=0 && Hinge>=0 && Tip>=0)
            {
                GlovePose.Align(Base,Hinge,Up+Forward*(.34+.22*Grip)+Across*.23);
                GlovePose.Align(Hinge,Tip,Forward+Up*(.42-.86*Grip)-Across*(.17*Grip));
            }
            return;
        }
        GlovePose.Palm(Facing.RotateVector(FVector(.015+.18*Away,.075*Away,1.)),
            Facing.RotateVector(FVector::RightVector),false);
        // Open the thumb along the inside edge of the glove. In the
        // graph's relaxed grip both thumb tips project through the plane.
        const int32 Base = Find(TEXT("thumb_01_r")), Hinge = Find(TEXT("thumb_02_r"));
        const int32 Tip = Find(TEXT("thumb_03_r"));
        if (Base >= 0 && Hinge >= 0 && Tip >= 0)
        {
            const FVector Root = Bones[Base].GetLocation();
            const double UpperThumb = (Bones[Hinge].GetLocation() - Root).Size();
            const double LowerThumb = (Bones[Tip].GetLocation() - Bones[Hinge].GetLocation()).Size();
            // Carry a slight bend, keeping the tip level with the palm.
            const double Rise = FMath::Clamp(((Target - Root) | Forward) /
                FMath::Max(UpperThumb + LowerThumb, 1.), -.35, .35);
            const double Side = FMath::Sqrt(1.-Rise*Rise);
            GlovePose.Align(Base, Hinge, Forward*Rise + (Up*.61 - Across*.7924)*Side);
            GlovePose.Align(Hinge, Tip, Forward*Rise + (Up*.82 - Across*.5724)*Side);
        }
    }

    // Fully solve against each interpolated ankle or wrist. Blend the
    // targets, not the two final rotations, to keep the soles in contact.
    void ReachFor(int32 A,int32 B,int32 C,const FVector& Target,const FVector& Pole)
    {
        const FVector Start=Bones[A].GetLocation(),Joint=Bones[B].GetLocation();
        const FVector To=Target-Start;
        ExplorerSeat::Reach Arc;
        if (!Arc.Solve((Joint-Start).Size(),(Bones[C].GetLocation()-Joint).Size(),To.Size())) return;
        const FVector Ray=To.GetSafeNormal();
        const FVector Bend=(Pole-Ray*(Pole|Ray)).GetSafeNormal();
        if (Bend.IsNearlyZero()) return;
        const FVector K=Ray*Arc.Along+Bend*Arc.Height;
        Align(A,B,K);
        Align(B,C,Ray*Arc.Length-K);
    }

#if UE_BUILD_DEVELOPMENT
    // T01 grip centres are inside the stock. Offset the wrist before solving,
    // then align the evaluated palm, preserving the graph's finger curl.
    bool SupportGrip(bool bRight,const FVector& Centre,const FVector& Fingers,const FVector& Span)
    {
        const int32 Arm=Find(bRight ? TEXT("upperarm_r") : TEXT("upperarm_l"));
        const int32 Elbow=Find(bRight ? TEXT("lowerarm_r") : TEXT("lowerarm_l"));
        const int32 Wrist=Find(bRight ? TEXT("hand_r") : TEXT("hand_l"));
        const int32 Middle=Find(bRight ? TEXT("middle_01_r") : TEXT("middle_01_l"));
        const int32 Index=Find(bRight ? TEXT("index_01_r") : TEXT("index_01_l"));
        const int32 Pinky=Find(bRight ? TEXT("pinky_01_r") : TEXT("pinky_01_l"));
        if (Arm<0 || Elbow<0 || Wrist<0 || Middle<0 || Index<0 || Pinky<0) return false;
        const auto At=[this](int32 I){ return Bones[I].GetLocation(); };
        const FVector Area=(At(Middle)-At(Wrist))^(At(Pinky)-At(Index));
        if (Area.ContainsNaN() || Area.SizeSquared()<1.) return false;
        const FQuat Palm=FRotationMatrix::MakeFromZY(Fingers,Span).ToQuat();
        const FVector Goal=Centre-Palm.RotateVector(FVector(bRight ? 2. : -2.5,0.,5.));
        const FVector Pole=ActorToMesh.RotateVector(FVector(-.45,bRight ? .7 : -.7,-1.));
        const FVector Ray=Goal-At(Arm);
        if (Ray.ContainsNaN() || Ray.SizeSquared()>90.*90. || Ray.SizeSquared()<1. ||
            (Ray.GetSafeNormal()^Pole).IsNearlyZero() || At(Elbow).ContainsNaN() ||
            (At(Elbow)-At(Arm)).SizeSquared()<=4. || (At(Wrist)-At(Elbow)).SizeSquared()<=4.) return false;
        ReachFor(Arm,Elbow,Wrist,Goal,Pole);
        const FQuat From=FRotationMatrix::MakeFromZY(At(Middle)-At(Wrist),At(Pinky)-At(Index)).ToQuat();
        Rotate(Wrist,Palm*From.Inverse());
        return true;
    }
#endif

    // A fast walk sample can kick the heel level with a lowered hip. Keep
    // the contact arc, shorten only the free backswing, and unroll the toe.
    // Test both ankle and ball against the walking plane, not the actor origin.
    void Duck(const ACharacter& Walker,const USkeletalMeshComponent& Body,double Blend)
    {
        const int32 Pelvis=Find(TEXT("pelvis"));
        const int32 Thigh[]={Find(TEXT("thigh_l")),Find(TEXT("thigh_r"))};
        const int32 Knee[]={Find(TEXT("calf_l")),Find(TEXT("calf_r"))};
        const int32 Ankle[]={Find(TEXT("foot_l")),Find(TEXT("foot_r"))};
        if (Pelvis<0 || Thigh[0]<0 || Thigh[1]<0 || Knee[0]<0 || Knee[1]<0 ||
            Ankle[0]<0 || Ankle[1]<0) return;
        // Native crouch countertranslates the mesh to keep its root at the
        // floor. Keep the original planted foot, sole pitch and timing.
        // Rise a little in motion to let each free knee clear the torso.
        FTransform Step[]={Bones[Ankle[0]],Bones[Ankle[1]]};
        const auto* Move=Walker.GetCharacterMovement();
        const bool Walking=Move && Move->IsMovingOnGround() && Move->CurrentFloor.IsWalkableFloor();
        const double Drive=Walking ? Ease((Walker.GetVelocity().Size2D()-20.)/135.) : 0.;
        const FVector Shift=ActorToMesh.RotateVector(FVector(-13.+2.*Drive,0.,-46.+6.*Drive))*Blend;
        if (Drive>0.)
        {
            const auto& Ground=Move->CurrentFloor.HitResult;
            const auto& World=Body.GetComponentTransform();
            const FVector Up=ActorToMesh.GetAxisZ();
            const auto Above=[&](const FVector& P)
            {
                return ((World.TransformPosition(P)-Ground.ImpactPoint)|Ground.ImpactNormal)/
                    FMath::Max(.65,Ground.ImpactNormal.Z);
            };
            for (int32 S=0;S<2;++S)
            {
                const int32 Toe=Find(S ? TEXT("ball_r") : TEXT("ball_l"));
                if (Toe<0) continue;
                const FVector A=Step[S].GetLocation(),B=Bones[Toe].GetLocation();
                const double Swing=Blend*Drive*Ease((Above(B)-2.4)/6.5)*Ease((Above(A)-10.)/11.);
                if (Swing<=.001) continue;
                const FVector H=Bones[Thigh[S]].GetLocation(),K=Bones[Knee[S]].GetLocation();
                const double Length=(K-H).Size()+(A-K).Size();
                const FVector Local=ActorToMesh.UnrotateVector(A-H-Shift);
                const double Sign=S ? 1. : -1.;
                const double Release=1.-FMath::Cube(1.-Swing);
                const FVector Tuck=ActorToMesh.RotateVector(FVector(.52*FMath::Max(0.,-Local.X-10.),
                    Sign*FMath::Max(0.,3.-Local.Y*Sign),0.))*Release;
                const FVector ToeRay=(B-A).GetSafeNormal();
                FQuat Roll=FQuat::Identity;
                if ((ToeRay|Up)<-.55)
                {
                    const FVector Forward=ActorToMesh.RotateVector(FVector(1.,Sign*.16,-.52)).GetSafeNormal();
                    Roll=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(ToeRay,Forward),
                        Swing*Ease((-(ToeRay|Up)-.55)/.15)).GetNormalized();
                }
                const FVector Raised=A+Tuck;
                const double Room=FMath::Min(Above(Raised)-12.,Above(Raised+Roll.RotateVector(B-A))-3.);
                if (Room<=0.) continue;
                const double Lower=FMath::Clamp((.355*Length+Local.Z)*Swing,0.,Room);
                Step[S].SetLocation(Raised-Up*Lower);
                Step[S].SetRotation((Roll*Step[S].GetRotation()).GetNormalized());
            }
        }
        for (FBoneIndexType Index : Required.GetBoneIndicesArray())
            if (Index==Pelvis || Skeleton.BoneIsChildOf(Index,Pelvis))
                Bones[Index].AddToTranslation(Shift);

        for (int32 S=0;S<2;++S)
        {
            const FVector Hip=Bones[Thigh[S]].GetLocation();
            const FVector Line=(Bones[Ankle[S]].GetLocation()-Hip).GetSafeNormal();
            const FVector Old=Bones[Knee[S]].GetLocation()-Hip;
            const FVector Lead=ActorToMesh.RotateVector(FVector(1.,S ? .17 : -.17,0.));
            const FVector Ray=(Step[S].GetLocation()-Hip).GetSafeNormal();
            const FVector Previous=Old-Line*(Line|Old);
            // Carry the fitted bend plane onto the new hip-to-ankle ray.
            // A nearly straight leg has no reliable pole.
            const FVector Bend=Previous.SizeSquared()<.25 || (Previous|Lead)<0. ? Lead :
                FQuat::FindBetweenNormals(Line,Ray).RotateVector(Previous.GetSafeNormal());
            const FVector Pole=FMath::Lerp(Bend,Lead,FMath::Min(1.,Blend*2.));
            ReachFor(Thigh[S],Knee[S],Ankle[S],Step[S].GetLocation(),Pole);
            Rotate(Ankle[S],(Step[S].GetRotation()*Bones[Ankle[S]].GetRotation().Inverse()).GetNormalized());
        }
        Turn(TEXT("spine_01"),-14.*Blend,0.);
        Turn(TEXT("spine_03"),-15.*Blend,0.);
        Turn(TEXT("neck_01"),16.*Blend,0.);
        Turn(TEXT("head"),10.*Blend,0.);
        for (int32 S=0;S<2;++S)
        {
            // Let the hands swing beyond the knees. Equipment solves last.
            Turn(S ? TEXT("upperarm_r") : TEXT("upperarm_l"),24.*Blend,0.,(S ? -9. : 9.)*Blend);
            Turn(S ? TEXT("lowerarm_r") : TEXT("lowerarm_l"),18.*Blend,0.);
        }
    }

    // Prepare both sides before committing either. ReachFor runs exactly once
    // per arm, with the existing brace as the start of the wrist trajectory.
    struct FReadFit
    {
        FVector Wrist[2]{}, Contact[2]{};
        FQuat Palm[2]{};
        int32 Middle[2]{},Index[2]{},Pinky[2]{};
        double Blend=0., Page=0., Pinch=0.;
        FExplorerBook* Prop=nullptr;
        FQuat Plane=FQuat::Identity;
        TOptional<ExplorerReading::Book> Shape;
    };

    FReadFit ReadingFit(FExplorerBook* Book,const ExplorerReading::Frame& Sample,
                        const FQuat& Surface,FVector2D& Eyes)
    {
        if (!Book || !Sample.Visible() || !Book->Ready()) return {};
        CSV_SCOPED_TIMING_STAT_GLOBAL(WandererReading);
        const int32 Hip=Find(TEXT("pelvis")),Head=Find(TEXT("head"));
        const int32 Arms[]={Find(TEXT("upperarm_l")),Find(TEXT("upperarm_r"))};
        const int32 Knees[]={Find(TEXT("calf_l")),Find(TEXT("calf_r"))};
        if (Hip<0 || Head<0 || Arms[0]<0 || Arms[1]<0 || Knees[0]<0 || Knees[1]<0) return {};
        const auto At=[this](int32 I){ return Bones[I].GetLocation(); };
        const FTransform Seat(Surface,At(Hip));
        const FVector Up=Surface.GetAxisZ();
        const double Height=((At(Arms[0])+At(Arms[1]))*.5-At(Hip))|Up;
        const double Knee=FMath::Max((At(Knees[0])-At(Hip))|Up,(At(Knees[1])-At(Hip))|Up);
        if (!(Height>31. && Height<68.)) return {};
        FReadFit Fit;
        Fit.Shape.Emplace(Sample,Height,Knee);
        const auto& Shape=Fit.Shape.GetValue();
        for (int S=0;S<2;++S)
        {
            const int32 A=Arms[S],B=Find(S ? TEXT("lowerarm_r") : TEXT("lowerarm_l"));
            const int32 W=Find(S ? TEXT("hand_r") : TEXT("hand_l"));
            const int32 M=Fit.Middle[S]=Find(S ? TEXT("middle_01_r") : TEXT("middle_01_l"));
            const int32 I=Fit.Index[S]=Find(S ? TEXT("index_01_r") : TEXT("index_01_l"));
            const int32 P=Fit.Pinky[S]=Find(S ? TEXT("pinky_01_r") : TEXT("pinky_01_l"));
            if (B<0 || W<0 || M<0 || I<0 || P<0 ||
                ((At(M)-At(W))^(At(P)-At(I))).SizeSquared()<1.) return {};
            const auto Grip=Shape.Hand(S,(At(M)-At(W)).Size(),Sample.Lift);
            const auto V=[](ExplorerReading::Point Value){ return FVector(Value.X,Value.Y,Value.Z); };
            Fit.Palm[S]=Surface*FRotationMatrix::MakeFromZY(V(Grip.Along),V(Grip.Across)).ToQuat();
            Fit.Contact[S]=Seat.TransformPosition(V(Shape.Palm[S]));
            Fit.Wrist[S]=Seat.TransformPosition(V(Grip.Wrist));
            if (!ExplorerReading::Fits((At(A)-At(B)).Size(),(At(B)-At(W)).Size(),(Fit.Wrist[S]-At(A)).Size()))
                return {};
        }
        Fit.Blend=Sample.Reach;
        const auto& Focus=Shape.Spine;
        const FVector Delta=Seat.TransformPosition(FVector(Focus.X,Focus.Y,Focus.Z))-At(Head);
        const FRotator Aim=ActorToMesh.UnrotateVector(Delta).Rotation();
        const double Bow=FMath::Clamp(Aim.Pitch,-29.,0.)*Sample.Look;
        const double Yaw=FMath::Clamp(Aim.Yaw,-12.,12.)*Sample.Look;
        Eyes=FVector2D((.22-.44*Sample.Page)*Sample.Eyes,-.68*Sample.Eyes);
        Turn(TEXT("neck_01"),.62*Bow,.62*Yaw);
        Turn(TEXT("head"),.38*Bow,.38*Yaw);
        Fit.Prop=Book;
        Fit.Plane=Surface;
        Fit.Page=Sample.Page;
        Fit.Pinch=Sample.Lift;
        return Fit;
    }

    void PlaceHand(const FReadFit& Fit,int S,int32 Wrist,const USkeletalMeshComponent& Body)
    {
        if (Fit.Blend<=0.) return;
        const auto At=[this](int32 I){ return Bones[I].GetLocation(); };
        const FVector Fingers=At(Fit.Middle[S])-At(Wrist),Span=At(Fit.Pinky[S])-At(Fit.Index[S]);
        const FQuat From=FRotationMatrix::MakeFromZY(Fingers,Span).ToQuat();
        Rotate(Wrist,FQuat::Slerp(FQuat::Identity,Fit.Palm[S]*From.Inverse(),Fit.Blend));
        FPose Glove{Bones,Skeleton,Required,ActorToMesh,Fit.Blend};
        Glove.OpenHand(S==1);
        // The binding hand is solved first in both the chair and ground poses.
        const auto PalmCentre=[&]()
        {
            const FVector Length=At(Fit.Middle[S])-At(Wrist);
            const FVector Inside=((At(Fit.Pinky[S])-At(Fit.Index[S]))^Length).GetSafeNormal()*(S ? 1. : -1.);
            return At(Wrist)+.78*Length+2.35*Inside;
        };
        if (!S)
        {
            CSV_SCOPED_TIMING_STAT_GLOBAL(WandererBookPlacement);
            Fit.Prop->Place(Fit.Plane,PalmCentre(),Fit.Shape.GetValue(),Fit.Blend,Fit.Page);
        }
#if WITH_EDITOR
        static const bool Probe=FParse::Param(FCommandLine::Get(),TEXT("ReadingProbe"));
        if (Probe)
        {
            const FVector Centre=PalmCentre();
            UE_LOG(LogTemp,Display,TEXT("WREN_HAND frame=%llu mesh=%u net=%d side=%d weight=%.4f palm_cm=%.4f prop_cm=%.4f"),
                GFrameCounter,Body.GetUniqueID(),int32(Body.GetWorld()->GetNetMode()),S,
                Fit.Blend,FVector::Distance(Centre,Fit.Contact[S]),Fit.Prop->ContactGap(S,Fit.Pinch,Centre));
        }
#endif
    }

    bool Sit(USkeletalMeshComponent& Body,const FVector& Floor,const FExplorerGestureState& Fit,double Phase,double TimeInSeat,
             FExplorerBook* Book,const ExplorerReading::Frame& Sample,FVector2D& Eyes,bool& Placed)
    {
        const int32 Pelvis=Find(TEXT("pelvis"));
        if (Pelvis<0) return false;
        const int32 Thigh[]={Find(TEXT("thigh_l")),Find(TEXT("thigh_r"))};
        const int32 Knee[]={Find(TEXT("calf_l")),Find(TEXT("calf_r"))};
        const int32 Ankle[]={Find(TEXT("foot_l")),Find(TEXT("foot_r"))};
        const int32 Toe[]={Find(TEXT("ball_l")),Find(TEXT("ball_r"))};
        const auto& Inverse=Body.GetSkeletalMeshAsset()->GetRefBasesInvMatrix();
        for (int32 S=0;S<2;++S)
            if (Thigh[S]<0 || Knee[S]<0 || Ankle[S]<0 || Toe[S]<0 ||
                !Inverse.IsValidIndex(Ankle[S]) || !Inverse.IsValidIndex(Toe[S])) return false;

        const ExplorerSeat::Form Seat(Phase,TimeInSeat);
        const auto& MeshFrame=Body.GetComponentTransform();
        const FVector Up=MeshFrame.InverseTransformVectorNoScale(Fit.SeatUp).GetSafeNormal();
        const FVector Facing=MeshFrame.InverseTransformVectorNoScale(FRotator(0.,Fit.AimYaw,0.).Vector());
        const FQuat Surface=FRotationMatrix::MakeFromZX(Up,Facing).ToQuat();
        const FVector Front=Surface.GetAxisX(),Right=Surface.GetAxisY();
        const FVector Origin=Body.GetComponentTransform().InverseTransformPosition(Floor);
        const FVector Target=Origin+Front*ExplorerSeat::Back+Up*ExplorerSeat::Hips;
        const FVector Shift=(Target-Bones[Pelvis].GetLocation())*Seat.Drop;
        // Follow the slope at the hips, keeping the upper body closer
        // to gravity. Undo the tilt on the starting heel while lowering.
        const FVector Pivot=Bones[Pelvis].GetLocation();
        const FQuat Tilt=FQuat::Slerp(FQuat::Identity,
            FQuat::FindBetweenNormals(ActorToMesh.GetAxisZ(),Up),Seat.Drop);
        if (!Tilt.IsIdentity())
        {
            Rotate(Pelvis,Tilt);
            Rotate(Find(TEXT("spine_01")),FQuat::Slerp(FQuat::Identity,Tilt.Inverse(),.60));
        }
        const FVector OriginalKnee[]={Bones[Knee[0]].GetLocation(),Bones[Knee[1]].GetLocation()};
        for (FBoneIndexType Index : Required.GetBoneIndicesArray())
            if (Index==Pelvis || Skeleton.BoneIsChildOf(Index,Pelvis))
                Bones[Index].AddToTranslation(Shift);

        for (int32 S=0;S<2;++S)
        {
            const int32 A=Ankle[S],B=Toe[S];
            const double Side=S ? 1. : -1.;
            const double Slide=Seat.Heel[S];
            const auto Bind=[&](int32 Joint,FVector Point)
            {
                return Bones[Joint].TransformPosition(FVector(FMatrix(Inverse[Joint]).TransformPosition(Point)));
            };
            const FVector Heel=Bind(A,FVector(-Side*14.2,-3.04,-.04));
            const FVector Tread=Bind(B,FVector(-Side*16.49,13.14,.07));
            const FVector Across=Bind(A,FVector(-Side*14.2+1.,-3.04,-.04))-Heel;
            const FVector Sole=(Across^(Tread-Heel)).GetSafeNormal();
            const FQuat From=FRotationMatrix::MakeFromXZ(Tread-Heel,Sole).ToQuat();
            const double TreadPitch=(S ? 22. : 2.)+Fit.SeatPitch[S];
            const FQuat To=Surface*FRotator(TreadPitch,Side*(S ? 13. : 8.),0.).Quaternion();
            const FQuat TurnFoot=FQuat::Slerp(FQuat::Identity,To*From.Inverse(),Slide);
            const FQuat FinalFoot=(TurnFoot*Bones[A].GetRotation()).GetNormalized();
            // Roll the extended boot onto its heel. The small lift keeps the
            // back corner of the block heel clear as the toes come up.
            const FVector Plant=Origin+Front*(S ? ExplorerSeat::FrontFoot : ExplorerSeat::NearFoot)
                +Right*(S ? 21. : -19.)+Up*((S ? 1.43 : .20)+Fit.SeatLift[S]);
            const FVector StartHeel=Pivot+Tilt.UnrotateVector(Heel-Shift-Pivot);
            const FVector GoalHeel=FMath::Lerp(StartHeel,Plant,Slide);
            const FVector Goal=GoalHeel+TurnFoot.RotateVector(Bones[A].GetLocation()-Heel);
            const FVector Ray=(Goal-Bones[Thigh[S]].GetLocation()).GetSafeNormal();
            const FVector Forward=Front+Right*(Side*.28);
            FVector Pole=Up*(Forward|Ray)-Forward*(Up|Ray)+Right*(Side*.16*Seat.Drop);
            // Start in the graph's knee plane. This keeps a barely bent
            // idle leg from flipping as the weight goes back.
            const FVector Hip=Bones[Thigh[S]].GetLocation();
            const FVector Old=OriginalKnee[S]+Shift-Hip;
            const FVector Initial=(Bones[A].GetLocation()-Hip).GetSafeNormal();
            const FVector RestBend=(Old-Initial*(Old|Initial)).GetSafeNormal();
            Pole=FMath::Lerp(RestBend,Pole,ExplorerSeat::Ease(Phase/.19));
            ReachFor(Thigh[S],Knee[S],A,Goal,Pole);
            Rotate(A,(FinalFoot*Bones[A].GetRotation().Inverse()).GetNormalized());
        }
        Turn(TEXT("spine_01"),-.47*Seat.Lean,0.);
        Turn(TEXT("spine_03"),-.53*Seat.Lean+.48*Seat.Breath,0.,1.8*Seat.Drop);
        Turn(TEXT("neck_01"),.62*Seat.Lean,0.);
        Turn(TEXT("head"),.19*Seat.Lean+.27*Seat.Breath,0.);
        const FReadFit Read=ReadingFit(Book,Sample,Surface,Eyes);
        Placed=Read.Blend>0.;
        const int32 Shoulder[]={Find(TEXT("upperarm_l")),Find(TEXT("upperarm_r"))};
        const int32 Elbow[]={Find(TEXT("lowerarm_l")),Find(TEXT("lowerarm_r"))};
        const int32 Wrist[]={Find(TEXT("hand_l")),Find(TEXT("hand_r"))};
        const int32 Knuckle[]={Find(TEXT("middle_01_l")),Find(TEXT("middle_01_r"))};
        for (int32 S=0;S<2;++S)
        {
            if (Shoulder[S]<0 || Elbow[S]<0 || Wrist[S]<0) continue;
            const FVector Out=S ? Right : -Right;
            const FVector Joint=Bones[Shoulder[S]].GetLocation();
            const FVector Balance=Joint+Front*32.+Out*11.-Up*31.;
            const FVector Place=S ? Origin+Front*ExplorerSeat::Back+Right*28.+Up*(3.8+Fit.SeatLift.Z) :
                Bones[Knee[0]].GetLocation()+Front*9.+Right*3.+Up*11.;
            const FVector Hold=FMath::Lerp(Balance,Place,Seat.Brace);
            const FVector Rest=Bones[Wrist[S]].GetLocation();
            FVector End=FMath::Lerp(Rest,Hold,Seat.Arm);
            if (Placed) End=FMath::Lerp(End,Read.Wrist[S],Read.Blend);
            const FVector Pole=Out*.91-Front*.55-Up*.78;
            const FVector Ray=(End-Joint).GetSafeNormal();
            const FVector Old=Bones[Elbow[S]].GetLocation()-Joint;
            const FVector Bend=(Old-Ray*(Old|Ray)).GetSafeNormal();
            ReachFor(Shoulder[S],Elbow[S],Wrist[S],End,FMath::Lerp(Bend,Pole,Seat.Arm));
            FPose Hand{Bones,Skeleton,Required,Surface,Seat.Brace};
            if (S && Seat.Brace>0.)
            {
                // Open the supporting hand toward the ground. Account for
                // any gap the elbow cannot reach without stretching.
                const double Height=((Bones[Wrist[S]].GetLocation()-Origin)|Up)-Fit.SeatLift.Z;
                const double Dip=FMath::Clamp((Height-1.8)/15.,.06,.42);
                Hand.Palm(FVector(.82,.57,-Dip),FVector(-.57,.82,0.),false);
                Hand.Aim(TEXT("thumb_01_r"),TEXT("thumb_02_r"),FVector(.96,-.22,-.16));
                Hand.Aim(TEXT("thumb_02_r"),TEXT("thumb_03_r"),FVector(.94,.04,-.04));
            }
            else if (!S)
                Hand.Align(Wrist[S],Knuckle[S],Front*.67+Right*.35-Up*.52);
            PlaceHand(Read,S,Wrist[S],Body);
        }
        return true;
    }

    void Animate(const FExplorerGestureState& State, double T, const FTransform& MeshToWorld)
    {
        const auto Action = State.Gesture;
        if (Action == Gesture::HighFive || Action == Gesture::Handshake)
        {
            CSV_SCOPED_TIMING_STAT_GLOBAL(WandererContact);
            MeetPalm(MeshToWorld.InverseTransformPosition(State.FocusPoint), T, State.AimYaw,
                Action == Gesture::Handshake, State.bContactLead);
            return;
        }
        const bool Paired = Action == Gesture::Greeting;
        const double Nod = Paired ? -11.*FMath::Square(FMath::Sin(UE_DOUBLE_PI*FMath::Clamp((T-.42)/.72, 0., 1.))) : 0.;
        const double Yaw = State.AimYaw;
        const double Pitch = State.AimPitch;
        Turn(TEXT("spine_03"), Pitch*.16 + Nod*.21, Yaw*.28);
        Turn(TEXT("neck_01"), Pitch*.32 + Nod*.37, Yaw*.32);
        Turn(TEXT("head"), Pitch*.36 + Nod*.42, Yaw*.3);
        if (Action == Gesture::Look) return;
        if (Action == Gesture::Portrait)
        {
            // Keep one hand on the belt, the other in the relaxed base
            // animation. Mirror the stance across a shared point of focus.
            const int32 Side = Yaw < 0. ? 1 : -1;
            const double Breath = FMath::Sin(1.54*T + Side*.84);
            Turn(TEXT("spine_04"), -.84 + .52*Breath, 0., Side*1.65);
            Turn(TEXT("neck_01"), .69 - .34*Breath, 0., -Side*2.7);
            RestArms(Side);
            return;
        }
        if (Action == Gesture::Rest)
        {
            Turn(TEXT("spine_04"), -2.5, 1.5, 1.);
            RestArms();
            return;
        }
        const bool Left=Action==Gesture::Wave && State.bWaveLeft;
        const double Side=Left ? -1. : 1.;
        Turn(Left ? TEXT("clavicle_l") : TEXT("clavicle_r"), 0., -6.*Side, -8.*Side);
        if (Action == Gesture::Point)
        {
            const FRotator Direction(Pitch, Yaw, 0.);
            Aim(TEXT("upperarm_r"), TEXT("lowerarm_r"), Direction.RotateVector(FVector(1., .11, -.17)));
            Aim(TEXT("lowerarm_r"), TEXT("hand_r"), Direction.RotateVector(FVector(1., -.04, .08)));
            Palm(Direction.Vector(), Direction.RotateVector(FVector::RightVector), true);
            return;
        }
        const double Beat = FMath::Sin((T-.42)*8.5)*Ease((T-.34)/.36);
        const FRotator Reach(0., Paired ? Yaw*.62 : 0., 0.);
        const FName Elbow(Left ? TEXT("lowerarm_l") : TEXT("lowerarm_r"));
        Aim(Left ? TEXT("upperarm_l") : TEXT("upperarm_r"), Elbow, Reach.RotateVector(FVector(.62, Side*.72, -.22)));
        Aim(Elbow, Left ? TEXT("hand_l") : TEXT("hand_r"), Reach.RotateVector(FVector(.16, Side*(.09 + .16*Beat), 1.)));
        Palm(Reach.RotateVector(FVector(.05, Side*(.05 + .41*Beat), 1.)), Reach.RotateVector(FVector::RightVector*Side), false, 0., Left);
    }
};
}

void UExplorerPoseLayer::NativePostEvaluateAnimation()
{
    Super::NativePostEvaluateAnimation();
    SeatDrop=0.;
    GroundTicket.Invalidate();
    const double PriorStroke=LastStrokeTime;
    LastStrokeTime=-1.;
    const bool HadChair=ChairWeight>.001 || bChairRelease;
    ChairWeight=0.;
    bChairRelease=false;
    IdleEyes=FVector2D::ZeroVector;
    const double LastPhase=PreviousSeatPhase;
    PreviousSeatPhase=0.;
    CSV_SCOPED_TIMING_STAT_GLOBAL(WandererPose);
    using namespace ExplorerExpression;
    const auto* Component = Source.Get();
    FExplorerBook* Book=Component ? Component->Reading.Get() : nullptr;
    bool Placed=false;
    ON_SCOPE_EXIT { if (Book && !Placed) Book->Hide(); };
#if UE_BUILD_DEVELOPMENT
    // A skipped pose, boarding or seating can return before the grip layer.
    bool bCutterPlaced=false,bSpoolPlaced=false;
    ON_SCOPE_EXIT
    {
        if (!bCutterPlaced && Component && Component->Cutter) Component->Cutter->Hide();
        if (!bSpoolPlaced && Component && Component->Spool) Component->Spool->Hide();
    };
#endif
    auto ResetSupport=[this]()
    {
        Soles[0]=Soles[1]={};
        PelvisDrop=0.;
        PreviousFitTime=-1.;
        IdleBase.Reset();
        FittedBody.Reset();
    };
    auto* Body = GetSkelMeshComponent();
    if (!Component || !Body) { ResetSupport(); return; }
    auto* Walker = Cast<ACharacter>(Body->GetOwner());
    auto* Asset = Body->GetSkeletalMeshAsset();
    if (!Asset || !Walker || Body->IsSimulatingPhysics()) { ResetSupport(); return; }
    const bool Far=Body->GetPredictedLODLevel()>2;
    if (Far && (!Walker->bIsCrouched || Walker->GetAttachParentActor())) { ResetSupport(); return; }
    if (Asset!=FittedBody.Get()) ResetSupport();

    // UE 5.9 calls this only for a newly evaluated pose, before it flips the
    // editable buffer. Never reapply a rotation to a cached/replayed pose.
    auto& Bones = Body->GetEditableComponentSpaceTransforms();
    const auto& Required = GetRequiredBones();
    if (!Required.IsValid() || Required.GetAsset() != Asset || Bones.Num() != Asset->GetRefSkeleton().GetNum())
    {
        ResetSupport();
        return;
    }
    const FQuat Basis = Body->GetComponentQuat().Inverse() * Walker->GetActorQuat();
    if (Far)
    {
        // Distant peers still need the lowered silhouette. Skip all ground
        // probes, fingers, gestures and facial work at reduced detail.
        ResetSupport();
        FPose FarRig{Bones,Asset->GetRefSkeleton(),Required,Basis,1.};
        FarRig.Duck(*Walker,*Body,ExplorerCrouch::Amount(Walker));
        return;
    }
    if(const auto* Wing=Walker->FindComponentByClass<UKestrelPractice>(); Wing&&Wing->Armed()&&Wing->OpenFraction()>0.&&Walker->GetCharacterMovement()&&Walker->GetCharacterMovement()->IsFalling()&&!Walker->IsPlayingRootMotion()){
        const auto Limb=Wing->SuspendedPose();
        if(Limb.Valid){
            ResetSupport();IdleSeconds=0.;LastStrength=0.;LastAttention=-1.;
            const double Weight=Kestrel::Smooth01(Wing->OpenFraction());
            FPose Rig{Bones,Asset->GetRefSkeleton(),Required,Basis,Weight};
            const FQuat Lean=FRotator(0.,0.,Wing->WingBankDegrees()*Weight).Quaternion();
            const auto Direction=[&](Kestrel::Vec V){return Basis.RotateVector(Lean.RotateVector(FVector(V.x,V.y,V.z)));};
            const FName Thigh[]={TEXT("thigh_l"),TEXT("thigh_r")},Calf[]={TEXT("calf_l"),TEXT("calf_r")},Foot[]={TEXT("foot_l"),TEXT("foot_r")};
            const FName Arm[]={TEXT("upperarm_l"),TEXT("upperarm_r")},Elbow[]={TEXT("lowerarm_l"),TEXT("lowerarm_r")},Hand[]={TEXT("hand_l"),TEXT("hand_r")};
            for(std::size_t I=0;I<2;++I){
                Rig.Align(Rig.Find(Thigh[I]),Rig.Find(Calf[I]),Direction(Limb.Thigh[I]));
                Rig.Align(Rig.Find(Calf[I]),Rig.Find(Foot[I]),Direction(Limb.Calf[I]));
                Rig.Align(Rig.Find(Arm[I]),Rig.Find(Elbow[I]),Direction(Limb.UpperArm[I]));
                Rig.Align(Rig.Find(Elbow[I]),Rig.Find(Hand[I]),Direction(Limb.Forearm[I]));
            }
            return; // flight owns limbs, but never independently rotates torso/heading
        }
    }
    FDriftwoodPose Boat;
    if (Walker->GetAttachParentActor() && ReadDriftwoodPose(*Walker,Boat) && Boat.Seat.IsValid() && Boat.LeftGrip.IsValid() &&
        Boat.RightGrip.IsValid() && FMath::IsFinite(Boat.Progress))
    {
        CSV_SCOPED_TIMING_STAT_GLOBAL(WandererPaddle);
        ResetSupport();
        LastStrength=0.;
        IdleSeconds=0.;
        LastPose={};
        FPose Rig{Bones,Asset->GetRefSkeleton(),Required,Basis,1.};
        ExplorerInteraction::FSeat Bench;
        Bench.Surface=Boat.Seat;
        const double Side=FMath::IsFinite(Boat.GripSide) ? FMath::Clamp(Boat.GripSide,-1.,1.) :
            (Boat.Side<0 ? -1.:1.);
        const double WindUp=ExplorerPaddle::Signed(Boat.WindUp),Press=ExplorerPaddle::Signed(Boat.Press);
        const double Follow=ExplorerPaddle::Signed(Boat.FollowThrough);
        const FVector Low=FMath::Lerp(Boat.LeftGrip.GetLocation(),Boat.RightGrip.GetLocation(),.5+.5*Side);
        const FVector Hand=Boat.Seat.InverseTransformPosition(Low);
        // Follow the actual shaft through the catch and extraction.
        // The boat owns direction and progress, even during a reversal.
        const double Extension=FMath::Clamp((Hand.X-24.)/22.,-1.,1.);
        Bench.bPaddle=true;
        Bench.FloorDepth=18.;
        Bench.bNarrowBow=Boat.SeatOffsetCm>0.;
        const double ForwardLoad=FMath::IsFinite(Boat.Reach) ? FMath::Clamp(Boat.Reach,-1.,1.) : 0.;
        const double LateralLoad=FMath::IsFinite(Boat.Lean) ? FMath::Clamp(Boat.Lean,-1.,1.) : 0.;
        // Wind up before blade entry. The torso unwinds through the power
        // phase and settles ahead of the arms, which still track the shaft.
        Bench.Lean=5.+4.*Extension+6.5*WindUp+2.2*Press-3.1*Follow+5.*ForwardLoad;
        Bench.Turn=Side*(-5.*Extension-13.*WindUp+10.5*Follow-2.*Press);
        Bench.Roll=Side*(2.+4.8*Press+1.1*WindUp-1.6*Follow)+4.*LateralLoad;
        if (ExplorerInteraction::SitOn(Rig,*Body,Bench))
        {
            SeatDrop=1.;
            SeatFloorZ=Boat.Seat.GetLocation().Z;
            LastStrokeTime=Walker->GetWorld()->GetTimeSeconds();
            const double Dt=PriorStroke>=0. && LastBoat.Get()==Walker->GetAttachParentActor() &&
                LastBench==Boat.SeatOffsetCm ? LastStrokeTime-PriorStroke : 0.;
            LastBoat=Walker->GetAttachParentActor();
            LastBench=Boat.SeatOffsetCm;
            for (int S=0;S<2;++S)
            {
                const bool RightHand=S==1;
                const auto& Anchor=RightHand ? Boat.RightGrip : Boat.LeftGrip;
                const FVector Shaft=Anchor.GetRotation().GetAxisZ();
                const FVector Between=Boat.RightGrip.GetLocation()-Boat.LeftGrip.GetLocation();
                const ExplorerPaddle::Exchange SwapHand(RightHand,Side,Boat.FreeHand,(Between^Shaft).Size());
                const double Lower=SwapHand.Lower;
                const double Sign=RightHand ? 1.:-1.;
                // The shoulder behind the T comes around the chest. The shaft
                // shoulder reaches at the catch and drops under blade load.
                const double ReachYaw=1.+(1.-Lower)*(12.+7.*Press+2.*WindUp)+Lower*(5.*WindUp-4.*Follow);
                const double Rise=(1.-Lower)*(3.+4.5*Press)+Lower*(1.5*WindUp-1.75*Press);
                Rig.Turn(RightHand ? TEXT("clavicle_r") : TEXT("clavicle_l"),0.,-Sign*ReachYaw,-Sign*Rise);
                const FVector Drive(-.50+.15*WindUp-.13*Follow,Sign*(.50+.10*Press),-.80+.12*Follow);
                const FVector Guide=FMath::Lerp(FVector(.32,-.18*Sign,-1.),Drive,Lower);
                ExplorerInteraction::FPaddleArm Arm{Rig.ActorToMesh.RotateVector(Guide),Lower};
                if (TrackElbow[S] && Dt>0. && Dt<=.10)
                {
                    Arm.Delta=Dt;
                    Arm.LastJoint=Body->GetComponentTransform().InverseTransformPosition(
                        Boat.Seat.TransformPosition(BenchElbow[S]));
                }
                ExplorerInteraction::FHandle Bar;
                Bar.Centre=Anchor.GetLocation();
                // Carry the wrist from the T to the shaft through a continuous
                // orthonormal frame as the supporting hand changes sides.
                const FVector Ahead=Anchor.GetRotation().GetAxisX();
                const FVector Across=Anchor.GetRotation().GetAxisY()*(RightHand ? -1.:1.);
                // Start square to the T. The grip solver rolls the palm toward
                // the incoming forearm instead of first tipping it down the shaft.
                const auto Top=FRotationMatrix::MakeFromXZ(Ahead,Across).ToQuat().GetNormalized();
                const auto Bottom=FRotationMatrix::MakeFromXZ(Ahead,Shaft).ToQuat().GetNormalized();
                // Keep the supporting hand around the shaft until it nears the T.
                // The passing hand starts to close before the swap ends.
                // Recover the sliding hand from the roles on that last beat.
                const auto GripFrame=FQuat::Slerp(Top,Bottom,SwapHand.Slide).GetNormalized();
                Bar.Axis=GripFrame.GetAxisZ();
                Bar.Approach=GripFrame.GetAxisX();
                const double Relax=SwapHand.Relax;
                Bar.Closure=.83+.11*Lower-.63*Relax;
                const bool Reached=ExplorerInteraction::Grip(Rig,Body->GetComponentTransform(),Bar,RightHand,&Arm);
                const int32 JointIndex=Rig.Find(RightHand ? TEXT("lowerarm_r") : TEXT("lowerarm_l"));
                TrackElbow[S]=Reached && JointIndex>=0;
                if (TrackElbow[S])
                    BenchElbow[S]=Boat.Seat.InverseTransformPosition(Body->GetComponentTransform().TransformPosition(
                        Bones[JointIndex].GetLocation()));
#if WITH_EDITOR
                static const bool bMeasureGrip=FParse::Param(FCommandLine::Get(),TEXT("ExplorerGripProbe"));
                if (bMeasureGrip)
                {
                    UE_LOG(LogTemp,Display,TEXT("EMBODY_PADDLE_GRIP side=%d hand=%d phase=%.3f wrist=%d"),
                        Boat.Side,S,Boat.Progress,int32(Reached));
                    const int32 E=JointIndex;
                    const int32 W=Rig.Find(RightHand ? TEXT("hand_r") : TEXT("hand_l"));
                    const int32 M=Rig.Find(RightHand ? TEXT("middle_01_r") : TEXT("middle_01_l"));
                    const int32 I=Rig.Find(RightHand ? TEXT("index_01_r") : TEXT("index_01_l"));
                    const int32 P=Rig.Find(RightHand ? TEXT("pinky_01_r") : TEXT("pinky_01_l"));
                    if (E>=0 && W>=0 && M>=0 && I>=0 && P>=0)
                    {
                        const auto At=[&](int32 Bone){return Body->GetComponentTransform().TransformPosition(Rig.Bones[Bone].GetLocation());};
                        const FVector Joint=At(E),Palm=At(W),Finger=At(M)-Palm,Forearm=Palm-Joint;
                        const FVector Inside=((At(P)-At(I))^Finger).GetSafeNormal()*Sign;
                        const FVector Offset=Palm+.78*Finger+2.35*Inside-Bar.Centre;
                        const FVector LocalElbow=Boat.Seat.InverseTransformPosition(Joint);
                        const double BendDeg=FMath::RadiansToDegrees(FMath::Atan2((Forearm^Finger).Size(),Forearm|Finger));
                        UE_LOG(LogTemp,Display,TEXT("EMBODY_OAR hand=%d lower=%.3f open=%.3f bend=%.2f centre=%.3f elbow=%.2f,%.2f,%.2f"),
                            S,Lower,Relax,BendDeg,Offset.Size(),LocalElbow.X,LocalElbow.Y,LocalElbow.Z);
                    }
                }
#else
                (void)Reached;
#endif
            }
        }
        return;
    }
    // Keep the authored pose unless an eligible fitted garment is
    // visible. The optional ankle correction never moves the capsule.
    auto* Motion=Walker->FindComponentByClass<UExplorerMotion>();
    const bool Quiet = AtRest(Walker);
    const double Now = Time(Walker->GetWorld());
    const auto& State = Component->Expression;
    const bool Sitting=State.Gesture==Gesture::Sit;
    // After a cancellation, let the hips and feet return together. Never
    // project a previous seat onto a new location after a teleport.
    const bool Released=State.Gesture==Gesture::Idle && LastPose.Gesture==Gesture::Sit &&
        Component->ReleasedSeat.IsValid() && LastPose.Ticket==Component->ReleasedSeat;
    const double Unwind=Released ? ExplorerSeat::ReturnPhase(LastPose.StartSeconds,
        LastPose.EndSeconds,State.StartSeconds,Component->StandTime(Now),Quiet) : 0.;
    const bool Rising=Unwind>.001;
    const double DuckWeight=ExplorerCrouch::Amount(Walker);
    if (!Sitting && !Rising && Motion && (Motion->bFitStandingBoots || Motion->bPlantFeet) && Motion->IsComponentTickEnabled())
    {
        const auto* Dress=Walker->FindComponentByClass<UExplorerWardrobe>();
        const auto* Boots=Dress ? Dress->Boots.Get() : nullptr;
        auto* Anim=Body->GetAnimInstance();
        static const FName Unarmed(TEXT("ABP_Unarmed_C"));
        const bool Eligible=IsValid(Boots) && Boots->IsVisible() && Boots->IsRegistered() &&
            !(Boots->bOwnerNoSee && Walker->IsLocallyControlled()) &&
            Boots->WasRecentlyRendered(.25f) && Body->GetPredictedLODLevel()<=1 && Boots->GetPredictedLODLevel()<=1 &&
            Anim && Anim->GetClass()->GetFName()==Unarmed && !Anim->IsAnyMontagePlaying() &&
            !Walker->IsPlayingRootMotion();
        if (Eligible)
        {
            const auto* Move=Walker->GetCharacterMovement();
            // The capsule centre moves when shrinking, even though the
            // feet have not changed support. Measure continuity at the base.
            const FVector Origin=Walker->GetActorLocation()-
                FVector::UpVector*Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
            const double Clock=Walker->GetWorld()->GetTimeSeconds();
            const double Dt=Clock-PreviousFitTime;
            const auto* Support=Cast<UPrimitiveComponent>(Walker->GetMovementBaseObject());
            const bool Supported=Move && Move->IsMovingOnGround() && Move->CurrentFloor.IsWalkableFloor() &&
                IsValid(Support) && !Support->IsSimulatingPhysics() &&
                Support->GetComponentVelocity().IsNearlyZero(1.);
            // Gesture eligibility intentionally excludes crouch. A quiet
            // crouched sole still needs the idle sampling rate and fit.
            const bool LowStill=(DuckWeight>.001 || Walker->bIsCrouched) && Supported &&
                Walker->GetVelocity().SizeSquared()<16. &&
                (Walker->GetLocalRole()==ROLE_SimulatedProxy || Move->GetCurrentAcceleration().IsNearlyZero());
            const bool Standing=(Quiet || LowStill) && Supported;
            const bool UnitScale=Body->GetComponentScale().Equals(FVector::OneVector,.01);
            const double Expected=Walker->GetVelocity().Size()*FMath::Max(0.,Dt);
            const double Travel=FVector::Dist(Origin,PreviousOrigin);
            // A long gap invalidates a moving foot lock. An idle frame can
            // span that gap without losing its lift, tilt and pelvis blend.
            // Keep the normal patch invalidation and probe deadlines.
            const bool Resting=Standing && UnitScale && Move->CurrentFloor.HitResult.GetComponent()==Support;
            const bool Steady=Dt>.11 && Dt<=.25 && Resting && Travel<=.5 &&
                IdleBase.Get()==Support && IdleItem==Move->CurrentFloor.HitResult.Item &&
                Support->GetComponentTransform().Equals(IdleBaseAt,.0001) &&
                FMath::Abs(FMath::FindDeltaAngleDegrees(IdleYaw,Walker->GetActorRotation().Yaw))<=1.;
            const bool Continuous=Move && UnitScale && Dt>=0. &&
                ((Dt<=.11 && Travel<=Expected+25.) || Steady);
            if (!Continuous) ResetSupport();
            // Prime on the first visible pose even when there is no usable
            // previous sample. A later pose can then advance the blend.
            FittedBody=Asset;
            PreviousOrigin=Origin;
            PreviousFitTime=Clock;
            if (Resting && Dt>0.)
            {
                IdleBase=Move->CurrentFloor.HitResult.GetComponent();
                IdleItem=Move->CurrentFloor.HitResult.Item;
                IdleBaseAt=Support->GetComponentTransform();
                IdleYaw=Walker->GetActorRotation().Yaw;
            }
            else IdleBase.Reset();
            if (Continuous && Dt>0.)
            {
                CSV_SCOPED_TIMING_STAT_GLOBAL(WandererSoles);
                FPose Stance{Bones, Asset->GetRefSkeleton(), Required, Basis, 1.};
                FPose::FBootTarget Targets[2];
                for (int32 Side=0;Side<2;++Side)
                {
                    auto& Sole=Soles[Side];
                    if (PelvisDrop>.005 || Standing || (Motion->bPlantFeet && Supported) || Sole.Locked || !Sole.Offset.IsNearlyZero() ||
                        FMath::Abs(Sole.Lift)>.005 || Sole.Turn.W<.99999995)
                        Targets[Side]=Stance.PrepareBoot(*Walker,*Body,*Motion,Sole,Side,Supported,Standing,Dt);
                    else Sole={};
                }
                const FVector Up=Body->GetComponentTransform().InverseTransformVectorNoScale(FVector::UpVector);
                const FVector Hips=Stance.SettleHips(Targets,Up,Motion->bPlantFeet && Supported,Dt,PelvisDrop);
                for (const auto& Target : Targets) Stance.FitBoot(Target,Hips);
            }
        }
        else ResetSupport();
    }
    else if (!FittedBody.IsExplicitlyNull()) ResetSupport();
    if (Motion && Motion->IsComponentTickEnabled() && !Walker->IsPlayingRootMotion() &&
        Body->GetAnimInstance() && !Body->GetAnimInstance()->IsAnyMontagePlaying())
    {
        const double Lean = Motion->TorsoPitch, Bank = Motion->TorsoRoll;
        if (FMath::Abs(Lean)+FMath::Abs(Bank)>.04)
        {
            FPose Posture{Bones, Asset->GetRefSkeleton(), Required, Basis, 1.};
            Posture.Turn(TEXT("spine_02"), Lean*.56, 0., Bank*.56);
            Posture.Turn(TEXT("spine_04"), Lean*.44, 0., Bank*.44);
            Posture.Turn(TEXT("neck_01"), -Lean*.49, 0., -Bank*.62);
        }
    }
    if (!Sitting && !Rising && DuckWeight>.001 && !Walker->IsPlayingRootMotion())
    {
        FPose Rig{Bones,Asset->GetRefSkeleton(),Required,Basis,1.};
        Rig.Duck(*Walker,*Body,DuckWeight);
    }
    auto ReadSample=[&](FGuid Ticket,double Start,double Age,double Remaining,double Weight)
    {
        if (!Book || Ticket!=Book->Ticket || Start!=Book->SeatStart || Weight<=.001)
            return ExplorerReading::Frame{};
        if (const auto* Kit=Walker->FindComponentByClass<UFieldCamera>())
        {
            FVector L,R;
            float Lift=0.f;
            if (Kit->CameraPhase()!=0 || Kit->GripTargets(L,R,Lift)) return ExplorerReading::Frame{};
        }
#if UE_BUILD_DEVELOPMENT
        const auto* Driver=Cast<AHorizonController>(Walker->GetController());
        if ((Driver && Driver->GrappleInHand()) || Component->Cutter || Component->Spool)
            return ExplorerReading::Frame{};
#endif
        return ExplorerReading::Supported(ExplorerReading::Evaluate(Book->Cue,Age,Remaining),Weight);
    };

    // Homestead owns use, occupancy, direction, duration and exit. Read the
    // existing witness, never issue a second sit or move the capsule.
    if (!Sitting && !Rising && State.Gesture==Gesture::Idle && !Walker->GetAttachParentActor() &&
        !Walker->bIsCrouched && !Walker->IsPlayingRootMotion() && Walker->GetCharacterMovement() &&
        Walker->GetCharacterMovement()->IsMovingOnGround() && Body->GetAnimInstance() &&
        !Body->GetAnimInstance()->IsAnyMontagePlaying() && (HadChair || (Quiet && Now>=NextChair)))
    {
        FHomePose Home;
        const bool ActiveChair=ReadHomePose(*Walker,Home) && Home.Action==1 && Home.Anchor.IsValid();
        NextChair=Now+.10;
        const double LocalTime=Walker->GetWorld()->GetTimeSeconds();
        const double Rise=HadChair && !ActiveChair ? ChairRise.Advance(LocalTime,
            FVector::Dist(ChairOrigin,Walker->GetActorLocation()),Walker->GetVelocity().Size(),
            ChairAsset.Get()==Asset,Walker->GetWorld()->GetDeltaSeconds()) : 0.;
        if (ActiveChair || Rise>.001)
        {
            CSV_SCOPED_TIMING_STAT_GLOBAL(WandererChair);
            const double Age=Now-(ActiveChair ? Home.StartSeconds : ChairStart);
            const double Remaining=ActiveChair ? Home.Duration-Age : 0.;
            const double Lower=ActiveChair ? Ease(FMath::Min(Age/1.18,Remaining/1.07)) : Rise;
            ExplorerInteraction::FSeat Chair;
            Chair.Surface=ActiveChair ? Home.Anchor : ChairRelative*Walker->GetActorTransform();
            Chair.Weight=Lower;
            Chair.Lean=6.+52.*Lower*(1.-Lower);
            Chair.FloorDepth=46.;
            FPose Rig{Bones,Asset->GetRefSkeleton(),Required,Basis,1.};
            if (!ExplorerInteraction::SitOn(Rig,*Body,Chair)) return;
            ChairOrigin=Walker->GetActorLocation();
            if (ActiveChair)
            {
                ChairSurface=Home.Anchor;
                ChairStart=Home.StartSeconds;
                LastChairAge=Age;
                LastChairRemaining=Remaining;
                ChairWeight=Lower;
                ChairRelative=Home.Anchor.GetRelativeTransform(Walker->GetActorTransform());
                ChairAsset=Asset;
                ChairRise.Sit(LocalTime,Lower);
                SeatFloorZ=Home.Anchor.GetLocation().Z;
                const double Floor=ChairOrigin.Z-Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-2.15;
                ChairDrop=1.-FMath::Clamp(SeatFloorZ-Floor,0.,72.)/76.;
            }
            bChairRelease=!ActiveChair;
            SeatDrop=Lower*ChairDrop;
            const FQuat Surface=Body->GetComponentQuat().Inverse()*Chair.Surface.GetRotation();
            const auto Sample=ReadSample(FGuid(),ChairStart,ActiveChair ? Age : LastChairAge,
                ActiveChair ? Remaining : LastChairRemaining,Lower);
            const auto Read=Rig.ReadingFit(Book,Sample,Surface,IdleEyes);
            Placed=Read.Blend>0.;
            const double Settle=Ease(Lower);
            for (int S=0;S<2;++S)
            {
                const int32 A=Rig.Find(S ? TEXT("upperarm_r") : TEXT("upperarm_l"));
                const int32 B=Rig.Find(S ? TEXT("lowerarm_r") : TEXT("lowerarm_l"));
                const int32 C=Rig.Find(S ? TEXT("hand_r") : TEXT("hand_l"));
                const int32 Knee=Rig.Find(S ? TEXT("calf_r") : TEXT("calf_l"));
                const int32 M=Rig.Find(S ? TEXT("middle_01_r") : TEXT("middle_01_l"));
                if (A<0 || B<0 || C<0 || Knee<0) continue;
                const double Side=S ? 1. : -1.;
                const FVector Rest=Bones[C].GetLocation();
                const FVector Out=Surface.GetAxisY()*Side;
                const FVector Lap=Bones[Knee].GetLocation()+Surface.RotateVector(FVector(-14.+Side*2.,Side*3.,10.));
                const FVector Ray=(Rest-Bones[A].GetLocation()).GetSafeNormal();
                const FVector Old=Bones[B].GetLocation()-Bones[A].GetLocation();
                const FVector Pole=(Old-Ray*(Ray|Old)).GetSafeNormal();
                const FVector Bend=Out*.83-Surface.GetAxisX()*.64-Surface.GetAxisZ();
                FVector Target=FMath::Lerp(Rest,Lap,Settle)+Out*(18.*Settle*(1.-Settle));
                if (Placed) Target=FMath::Lerp(Target,Read.Wrist[S],Read.Blend);
                Rig.ReachFor(A,B,C,Target,FMath::Lerp(Pole,Bend,Settle));
                FPose Fingers{Bones,Asset->GetRefSkeleton(),Required,Basis,Settle};
                Fingers.Align(C,M,Surface.RotateVector(FVector(1.,-.16*Side,-.30)));
                Rig.PlaceHand(Read,S,C,*Body);
            }
            LastAttention=-1.;
            IdleSeconds=0.;
            LastStrength=0.;
            return;
        }
    }
    if (Sitting || Rising)
    {
        if (Sitting && Quiet && Now>=State.StartSeconds && Now<State.EndSeconds)
        {
            LastPose=State;
            LastSample=Now;
            LastStrength=0.;
            IdleSeconds=0.;
            LastSit=ExplorerSeat::Phase(Now-State.StartSeconds,State.EndSeconds-Now);
        }
        auto* Move=Walker->GetCharacterMovement();
        const FVector Floor=LastPose.FocusPoint;
        const bool Leaving=!Sitting || !Quiet;
        const double Stop=Quiet ? ExplorerSeat::Stop : .28;
        const double Phase=Rising ? FMath::Min(LastPhase,Unwind) :
            Leaving ? FMath::Min(LastPhase,LastSit*FMath::Clamp(1.-(Now-LastSample)/Stop,0.,1.)) : LastSit;
        const auto* Capsule=Walker->GetCapsuleComponent();
        const double Lift=Capsule ? ExplorerSeat::CapsuleHeight(Capsule->GetScaledCapsuleHalfHeight(),
            Capsule->GetScaledCapsuleRadius(),LastPose.SeatUp.Z) : 0.;
        if (LastPose.Gesture==Gesture::Sit && Phase>.001 && Move && Move->IsMovingOnGround() && Capsule &&
            !Walker->IsPlayingRootMotion() && !Walker->bIsCrouched &&
            Body->GetAnimInstance() && !Body->GetAnimInstance()->IsAnyMontagePlaying() &&
            FVector::DistSquared2D(Walker->GetActorLocation(),Floor)<(Leaving ? 130.*130. : 4.*4.) &&
            FMath::Abs(Walker->GetActorLocation().Z-Floor.Z-Lift)<(Leaving ? 48. : 8.))
        {
            CSV_SCOPED_TIMING_STAT_GLOBAL(WandererSeat);
            FPose Pose{Bones,Asset->GetRefSkeleton(),Required,Basis,1.};
            // While walking out the visual recovery follows the moving
            // capsule. The player never has to wait to move.
            FVector Base=Floor;
            if (Leaving)
            {
                const FVector Walk=Walker->GetActorLocation()-Floor;
                const FVector Horizontal(Walk.X,Walk.Y,0.);
                const double Rise=-(Horizontal|LastPose.SeatUp)/FMath::Max(.86,LastPose.SeatUp.Z);
                Base+=Horizontal+FVector::UpVector*Rise;
                // The old patch is valid only while the walk is still
                // crossing that plane. A step must release to locomotion.
                if (Horizontal.SizeSquared()>4.*4.)
                {
                    const auto& NowFloor=Move->CurrentFloor;
                    if (!NowFloor.IsWalkableFloor() ||
                        (NowFloor.HitResult.ImpactNormal|LastPose.SeatUp)<.94 ||
                        FMath::Abs((NowFloor.HitResult.ImpactPoint-Base)|LastPose.SeatUp)>4.)
                        return;
                }
            }
            const double ReadTime=Leaving ? LastSample : Now;
            const auto Sample=ReadSample(LastPose.Ticket,LastPose.StartSeconds,ReadTime-LastPose.StartSeconds,
                LastPose.EndSeconds-ReadTime,Ease(Phase));
            if (Pose.Sit(*Body,Base,LastPose,Phase,Now-LastPose.StartSeconds,Book,Sample,IdleEyes,Placed))
            {
                PreviousSeatPhase=Phase;
                GroundTicket=LastPose.Ticket;
                SeatDrop=ExplorerSeat::Form(Phase,0.).Drop;
                // The cloth solver uses a horizontal limit. Include the
                // uphill rise behind the seated hips for the trailing hem.
                const FVector Behind=Walker->GetActorForwardVector()*47.;
                SeatFloorZ=Base.Z+FMath::Max(0.,(Behind|LastPose.SeatUp)/FMath::Max(.86,LastPose.SeatUp.Z));
            }
        }
        return;
    }
    const bool Following = State.Gesture == Gesture::Look && State.Invitation == EExplorerInvitation::SharedView;
    const double Cue = State.StartSeconds + (Following ? .32 : 0.);
    const bool Wave=State.Gesture==Gesture::Wave && State.Invitation==EExplorerInvitation::None;
    const bool Active = (Wave ? ReadyForPose(Walker,true) : Quiet) && State.Gesture != Gesture::Idle && State.Gesture != Gesture::Offered &&
        State.Gesture != Gesture::Invited && Now >= Cue && Now < State.EndSeconds;
    if (Active)
    {
        LastPose = State;
        if (State.Gesture == Gesture::Greeting && IsValid(State.Partner))
        {
            const FVector Direction = Walker->GetActorTransform().InverseTransformPosition(State.Partner->GetActorLocation());
            LastPose.AimYaw = float(FMath::Clamp(Direction.Rotation().Yaw, -65., 65.));
        }
        if (State.Gesture == Gesture::HighFive || State.Gesture == Gesture::Handshake)
        {
            const FVector Delta = Walker->GetActorTransform().InverseTransformPosition(State.FocusPoint);
            LastPose.AimYaw = float(Delta.Rotation().Yaw);
            LocalContact=Delta;
            ContactReturn=0.;
            ContactAlpha=1.;
        }
        LastPose.Partner = nullptr;
        // Contact actions interpolate a wrist in space, with their own
        // attack and recovery. A second rotation fade would bend the path.
        LastStrength = State.Gesture==Gesture::HighFive || State.Gesture==Gesture::Handshake ?
            1. : Ease((Now - Cue)/.56) * Ease((State.EndSeconds - Now)/.56);
        LastSample = Now;
        IdleSeconds = 0.;
    }
    const bool WasContact=LastPose.Gesture==Gesture::HighFive || LastPose.Gesture==Gesture::Handshake;
    // Release consent on the authority immediately. Only the visual arm
    // needs time to come home. Never chase the partner after cancellation.
    if (WasContact && !Active && ContactAlpha>0.)
    {
        ContactAlpha=ExplorerDynamics::FContactMotion::Withdraw(Now-LastSample,Quiet,
            Now>=LastPose.EndSeconds,ContactReturn,ContactAlpha);
        // The last accepted point travels with this character only.
        LastPose.FocusPoint=Walker->GetActorTransform().TransformPosition(LocalContact);
    }
    // Never fade a wave through a newly occupied grip or over a jump.
    if (LastPose.Gesture==Gesture::Wave && LastStrength>0.)
    {
        const auto Locked=LastPose.bWaveLeft ? Traverse::Hand::Left : Traverse::Hand::Right;
        if (!ReadyForPose(Walker,true) ||
            Traverse::WaveHand(Traverse::Hand(Component->OccupiedHands()),Locked)!=Locked)
            LastStrength=0.;
    }
    const double Strength=LastStrength*(WasContact ? ContactAlpha : 1.-Ease((Now-LastSample)/.22));
#if UE_BUILD_DEVELOPMENT
    if (Component->Cutter)
    {
        FPose ToolPose{Bones,Asset->GetRefSkeleton(),Required,Basis,1.};
        if (!Sitting && !Rising && State.Gesture==Gesture::Idle && Strength<=.001 &&
            Component->Cutter->Fit(ToolPose,Body->GetComponentTransform()))
        {
            bCutterPlaced=true;
            IdleSeconds=0.;
            LastAttention=-1.;
            return;
        }
    }
    if (Component->Spool && !Component->Cutter && !Sitting && !Rising &&
        State.Gesture==Gesture::Idle && Strength<=.001)
    {
        FPose RollPose{Bones,Asset->GetRefSkeleton(),Required,Basis,1.};
        if (Component->Spool->Fit(RollPose,Body->GetComponentTransform()))
        {
            bSpoolPlaced=true;
            IdleSeconds=0.;
            LastAttention=-1.;
            return;
        }
    }
    // Leave seats, gesture recovery, montages and the camera's own hand layer alone.
    if (AHorizonController::GrappleTrial() && State.Gesture==Gesture::Idle && Strength<=.001 &&
        Walker->IsLocallyControlled() && !Walker->IsPlayingRootMotion() &&
        Body->GetAnimInstance() && !Body->GetAnimInstance()->IsAnyMontagePlaying())
    {
        const auto* PC=Cast<AHorizonController>(Walker->GetController());
        if (PC && PC->GetPawn()==Walker && PC->GrappleInHand())
        {
            const auto* Kit=Walker->FindComponentByClass<UFieldCamera>();
            const bool NearView=PC->FirstPersonWalk();
            const auto* Display=Body;
            if (NearView && Body->bOwnerNoSee)
            {
                const auto* Gear=Walker->FindComponentByClass<UExplorerGear>();
                Display=Gear ? Gear->NearBody.Get() : nullptr;
            }
            FVector Left,Right;
            TOptional<FQuat> RetainedGrip;
            float Lift=0.f;
            if (IsValid(Display) && Display->IsRegistered() && Display->IsVisible() && !Display->bOwnerNoSee &&
                Display->GetSkeletalMeshAsset()==Asset &&
                (!Kit || (Kit->CameraPhase()==0 && !Kit->GripTargets(Left,Right,Lift))) &&
                PC->GrappleGrip(Left,Right,RetainedGrip) && !Left.ContainsNaN() && !Right.ContainsNaN())
            {
                FPose Grip{Bones,Asset->GetRefSkeleton(),Required,Basis,1.};
                const auto& Mesh=Body->GetComponentTransform();
                const FVector Axis=Mesh.InverseTransformVectorNoScale(Left-Right).GetSafeNormal();
                FVector Across=(Basis.GetAxisZ()^Axis).GetSafeNormal();
#if WITH_EDITOR
                // Retain the unbraced grip as a private editor comparison.
                static const bool PierReview=[]()
                {
                    const TCHAR* Args=FCommandLine::Get();
                    return FParse::Param(Args,TEXT("game")) && FParse::Param(Args,TEXT("unattended")) &&
                        FParse::Param(Args,TEXT("RenderOffscreen")) && FParse::Param(Args,TEXT("WaymarkTest")) &&
                        FParse::Param(Args,TEXT("TetherRig")) && FParse::Param(Args,TEXT("TetherReview")) &&
                        !FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT")).IsEmpty();
                }();
                static const bool Brace=!PierReview || FParse::Param(FCommandLine::Get(),TEXT("ExplorerPierBrace"));
                static const bool Probe=PierReview && FParse::Param(FCommandLine::Get(),TEXT("ExplorerPierProbe"));
#else
                constexpr bool Brace=true,Probe=false;
#endif
                // Only move the support hand. Keep the muzzle, line and fire ray fixed.
                const bool NearTool=(Brace || Probe) && NearView && Display!=Body && Axis.IsNormalized() &&
                    Walker->GetNetMode()==NM_Standalone && Walker->GetWorld()->WorldType==EWorldType::Game &&
                    IsValid(PC->PlayerCameraManager) && PC->GetViewTarget()==Walker;
                double PierWeight=0.;
                if (NearTool && Brace)
                {
                    const auto& View=PC->PlayerCameraManager->GetCameraCacheView();
                    const FQuat Sight=RetainedGrip.Get(View.Rotation.Vector().ToOrientationQuat());
                    const FVector Along=Mesh.InverseTransformVectorNoScale(Sight.GetAxisX());
                    // The 16 cm forward, 4 cm raised foregrip passes vertical
                    // at 75.96 degrees. Up cross Axis reverses at that point.
                    const double Raised=FMath::SmoothStep(.57,.91,Sight.GetAxisX().Z);
                    const double Seen=FMath::SmoothStep(.68,.90,Axis|Along);
                    PierWeight=Raised*Seen;
                    if (PierWeight>0.)
                    {
                        const FVector Side=Mesh.InverseTransformVectorNoScale(Sight.GetAxisY());
                        const FVector Guide=(Side-Axis*(Side|Axis)).GetSafeNormal();
                        if (Guide.IsNormalized())
                        {
                            Across=Guide;
                            const FVector Normal=Axis^Guide;
                            const FVector Forward=(4.*Axis-Normal).GetSafeNormal();
                            const FVector Up=Forward^Guide;
                            // Cup the heel of the rear grip. Pass underneath
                            // the trigger guard on the way back to the stock.
                            const FVector Heel=Right-Mesh.TransformVectorNoScale(5.5*Forward+5.*Guide+6.*Up);
                            Left=FMath::Lerp(Left,Heel,PierWeight)-
                                Mesh.TransformVectorNoScale(Up)*(12.*PierWeight*(1.-PierWeight));
                        }
                    }
                }
                if (Across.IsNormalized())
                {
                    const FVector Fingers=Axis*.45+Across*.89;
                    bool Held=Grip.SupportGrip(false,Mesh.InverseTransformPosition(Left),
                        Fingers,(Axis^Across)^Fingers);
                    // Follow the locked thrower through a look-down or recall.
                    // A free tool still lowers around the original palm.
                    if (IsValid(PC->PlayerCameraManager))
                    {
                        const auto& Eye=PC->PlayerCameraManager->GetCameraCacheView();
                        const FQuat Look=RetainedGrip.Get(Eye.Rotation.Vector().ToOrientationQuat());
                        Held=Grip.SupportGrip(true,Mesh.InverseTransformPosition(Right),
                            Mesh.InverseTransformVectorNoScale(Look.GetAxisX()),
                            Mesh.InverseTransformVectorNoScale(-Look.GetAxisZ())) || Held;
                    }
#if WITH_EDITOR
                    if (NearTool && Probe)
                    {
                        const auto& View=PC->PlayerCameraManager->GetCameraCacheView();
                        auto Distance=[&](bool bRight)
                        {
                            const int32 E=Grip.Find(bRight ? TEXT("lowerarm_r") : TEXT("lowerarm_l"));
                            const int32 W=Grip.Find(bRight ? TEXT("hand_r") : TEXT("hand_l"));
                            if (E<0 || W<0) return -1.;
                            auto ToEye=[&](int32 Joint)
                            {
                                return View.Rotation.UnrotateVector(
                                    Mesh.TransformPosition(Bones[Joint].GetLocation())-View.Location);
                            };
                            FVector A=ToEye(E), B=ToEye(W);
                            // The near material rejects points inside 15 cm.
                            // Include centres as close as 7 cm for an 8 cm
                            // sleeve. Distance to the ray is a proxy only.
                            if (A.X<7. && B.X<7.) return -1.;
                            if (A.X<7.) A=FMath::Lerp(A,B,(7.-A.X)/(B.X-A.X));
                            if (B.X<7.) B=FMath::Lerp(B,A,(7.-B.X)/(A.X-B.X));
                            A.X=B.X=0.;
                            const FVector D=B-A;
                            return (A+D*FMath::Clamp(-(A|D)/FMath::Max(1.e-8,D.SizeSquared()),0.,1.)).Size();
                        };
                        UE_LOG(LogTemp,Display,TEXT("PIER_SLEEVE f=%llu pitch=%.2f brace=%.3f left_cm=%.3f right_cm=%.3f"),
                            GFrameCounter,View.Rotation.Pitch,PierWeight,Distance(false),Distance(true));
                    }
#endif
                    if (Held) { IdleSeconds=0.; LastAttention=-1.; return; }
                }
            }
        }
    }
#endif
    if (Strength > .001)
    {
        FPose Pose{Bones, Asset->GetRefSkeleton(), Required, Basis, Strength};
        Pose.Animate(LastPose, LastSample - LastPose.StartSeconds, Body->GetComponentTransform());
    }
    else if (Motion && Motion->IsComponentTickEnabled() && Motion->HandRelease>.002f && !Active &&
             State.Gesture==Gesture::Idle && Body->GetPredictedLODLevel()<=1 &&
             Walker->IsLocallyControlled() && !Walker->bIsCrouched &&
             Body->GetAnimInstance() && !Body->GetAnimInstance()->IsAnyMontagePlaying() &&
             !Walker->IsPlayingRootMotion())
    {
        IdleSeconds=0.;
        static const FName UnarmedHands(TEXT("ABP_Unarmed_C"));
        if (Body->GetAnimInstance()->GetClass()->GetFName()==UnarmedHands)
        {
            CSV_SCOPED_TIMING_STAT_GLOBAL(WandererFingers);
            FPose Swing{Bones,Asset->GetRefSkeleton(),Required,Basis,Motion->HandRelease};
            Swing.OpenHand(false);
            Swing.OpenHand(true);
        }
    }
    else if (Quiet && !Active && Component->IdleAmount > 0.f)
    {
        if (IdleSeconds == 0.) IdleSeconds = Now;
        const double Weight = Ease((Now - IdleSeconds - .55)/1.2)*Component->IdleAmount;
        if (Weight <= .001) return;
        const double Phase = Now + Walker->GetActorLocation().Y*.013;
        FPose Pose{Bones, Asset->GetRefSkeleton(), Required, Basis, Weight};
        if (Component->bFollowAttention &&
            (State.Gesture==Gesture::Idle || State.Gesture==Gesture::Offered || State.Gesture==Gesture::Invited ||
             ((State.Gesture==Gesture::HighFive || State.Gesture==Gesture::Handshake) && Now<Cue)) &&
            !(Body->bOwnerNoSee && Walker->IsLocallyControlled()))
        {
            const auto* Player=Walker->GetPlayerState();
            const double Offset=Player ? FMath::Fmod(double(Player->GetPlayerId())*3.749,13.7) : 0.;
            const auto CuePose=ExplorerDynamics::FIdleAttention::Sample(Now,Offset);
            IdleEyes=FVector2D(CuePose.EyesX,CuePose.EyesY)*Weight;
            // Settle onto one side with the shoulders, compensating at
            // the neck so the gaze stays nearly level. No root offset.
            ChestOffset=FRotator(CuePose.Lift,CuePose.Chest,CuePose.Sway*1.35)*Weight;
            NeckOffset=FRotator(CuePose.HeadY*.64-CuePose.Lift*.67,
                                CuePose.HeadX*.67,-CuePose.Sway*1.12)*Weight;
            HeadOffset=FRotator(CuePose.HeadY*.36,CuePose.HeadX*.33,.16*CuePose.HeadX)*Weight;
            LastAttention=Now;
        }
        else
        {
            Pose.Turn(TEXT("spine_04"), .62*FMath::Sin(Phase*1.46), .7*FMath::Sin(Phase*.75));
            if (!(Body->bOwnerNoSee && Walker->IsLocallyControlled()))
            {
                const double Yaw = 3.1*FMath::PerlinNoise1D(float(Phase*.32))
                                 + .55*FMath::PerlinNoise1D(float(Phase*.701 + 8.4));
                const double Pitch = 1.3*FMath::PerlinNoise1D(float(Phase*.423 + 23.1));
                Pose.Turn(TEXT("neck_01"), Pitch, Yaw);
            }
            LastAttention=-1.;
        }
    }
    else IdleSeconds = 0.;

    // Fade the last real pose over the first step or the gesture windup.
    // Never reapply it to a first-person view, montage or airborne pose.
    if (LastAttention>=0. && Now>=LastAttention && Now-LastAttention<.23 &&
        !(Body->bOwnerNoSee && Walker->IsLocallyControlled()) &&
        Walker->GetCharacterMovement() && Walker->GetCharacterMovement()->IsMovingOnGround() &&
        Body->GetAnimInstance() && !Body->GetAnimInstance()->IsAnyMontagePlaying() &&
        !Walker->IsPlayingRootMotion() && !Walker->bIsCrouched)
    {
        FPose Attention{Bones, Asset->GetRefSkeleton(), Required, Basis, 1.-Ease((Now-LastAttention)/.23)};
        Attention.Turn(TEXT("spine_04"),ChestOffset.Pitch,ChestOffset.Yaw,ChestOffset.Roll);
        Attention.Turn(TEXT("neck_01"),NeckOffset.Pitch,NeckOffset.Yaw,NeckOffset.Roll);
        Attention.Turn(TEXT("head"),HeadOffset.Pitch,HeadOffset.Yaw,HeadOffset.Roll);
    }
    else LastAttention=-1.;
}
