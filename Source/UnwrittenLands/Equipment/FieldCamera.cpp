#include "FieldCamera.h"
#include "BodyMount.h"
#include "../Kestrel/KestrelPractice.h"
#include "../DiscoveryMode.h"
#include "../Horizon.h"
#include "../Camera/GazeMotion.h"
#include "../UI/WayfinderHUD.h"
#include "../UI/WayfinderPreferences.h"
#include "../Character/ExplorerExpression.h"
#include "../Character/ExplorerCrouch.h"
#if __has_include("../Driftwood/DriftwoodPose.h")
#include "../Driftwood/DriftwoodPose.h"
#endif
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "Camera/PlayerCameraManager.h"
#include "UnrealClient.h"
#include "Sound/SoundWave.h"
#include "Misc/PackageName.h"

#if WITH_EDITOR
namespace FieldJournalTest { void Reopen(const UWorld*); }
#endif

using FieldKit::Intent;
using FieldKit::Phase;

bool UFieldCameraTrial::ShouldCreateSubsystem(UObject* Outer) const
{
#if WITH_EDITOR
    return Super::ShouldCreateSubsystem(Outer) && Unwritten::Discovery::Current().Field;
#else
    // The packaged game always uses the shared local coordinator.
    return AHorizonController::FieldTrial() && Super::ShouldCreateSubsystem(Outer);
#endif
}

void UFieldCameraTrial::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Listener=APawn::OnPawnBeginPlay.AddUObject(this,&UFieldCameraTrial::Observe);
}

void UFieldCameraTrial::Deinitialize()
{
    APawn::OnPawnBeginPlay.Remove(Listener);
    Super::Deinitialize();
}

void UFieldCameraTrial::Observe(APawn* Pawn)
{
    if (!Pawn || Pawn->GetWorld()!=GetWorld() || !GetWorld()->IsGameWorld() || !Pawn->HasAuthority() ||
        Pawn->GetClass()->GetPathName()!=TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C") ||
        Pawn->FindComponentByClass<UFieldCamera>()) return;
    NewObject<UFieldCamera>(Pawn,NAME_None,RF_Transient)->RegisterComponent();
}

UFieldCamera::UFieldCamera()
{
    SetIsReplicatedByDefault(true);
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bTickEvenWhenPaused=true;
    PrimaryComponentTick.TickGroup=TG_PostPhysics;
}

void UFieldCamera::BeginPlay()
{
    Super::BeginPlay();
    auto* Body=Cast<ACharacter>(GetOwner());
    if (!Body) { SetComponentTickEnabled(false); return; }
    if (!Definition)
    {
        Definition=NewObject<UHandheldDefinition>(this);
        if (Unwritten::Discovery::Current().Field)
            Definition->ShutterClick=TSoftObjectPtr<USoundWave>(FSoftObjectPath(
                TEXT("/Game/UnwrittenLands/Equipment/SW_FieldShutter.SW_FieldShutter")));
    }
#if WITH_EDITOR
    FieldJournalTest::Reopen(GetWorld());
#endif
    LastPosition=Body->GetActorLocation();
    UseCoreBindings(AHorizonController::FieldTrial());
    Body->ReceiveControllerChangedDelegate.AddUniqueDynamic(this,&UFieldCamera::DriverChanged);
    if (GetNetMode()!=NM_DedicatedServer)
        DrawHandle=AHUD::OnHUDPostRender.AddUObject(this,&UFieldCamera::Draw);
}

bool UFieldCamera::PrepareProp()
{
    if (Prop || GetNetMode()==NM_DedicatedServer) return true;
    auto* Body=CastChecked<ACharacter>(GetOwner())->GetMesh();
    if (!Body || Definition->TypeId.IsNone() || !Body->DoesSocketExist(Definition->CarrySocket)) return false;
    auto* Mesh=Definition->Instrument.LoadSynchronous();
    if (!Mesh) return false;
    Prop=NewObject<UStaticMeshComponent>(GetOwner(),NAME_None,RF_Transient);
    Prop->SetStaticMesh(Mesh);
    if (Definition->Finish) Prop->SetMaterial(0,Definition->Finish);
    Prop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Prop->SetCanEverAffectNavigation(false);
    Prop->SetGenerateOverlapEvents(false);
    Prop->SetupAttachment(GetOwner()->GetRootComponent());
    Prop->SetVisibility(false);
    Prop->RegisterComponent();
#if !UE_BUILD_SHIPPING
    // Temporary pose adapter on the isolated trial only. Use GripTargets in
    // Embodiment's evaluated layer for production. Never replace the AnimBP.
    if (Body->GetAnimInstance() && Unwritten::Discovery::Current().Field)
    {
        Body->HandleExistingParallelEvaluationTask(true,true);
        auto* Layer=NewObject<UFieldGripTrial>(Body,NAME_None,RF_Transient);
        Layer->Equipment=this;
        Layer->InitializeAnimation();
        FLinkedInstancesAdapter::AddLinkedInstance(Body,Layer);
        Hands=Layer;
    }
#endif
    return true;
}

void UFieldCamera::EndPlay(const EEndPlayReason::Type Reason)
{
    FirstView=false;
    FaceView(false);
    ClearCaptureProbe();
    LatestPrint.Reset();
    RecentPrints.Reset();
    AHUD::OnHUDPostRender.Remove(DrawHandle);
    UGameViewportClient::OnViewportRendered().Remove(RenderHandle);
    if (auto* Pawn=Cast<APawn>(GetOwner())) Pawn->ReceiveControllerChangedDelegate.RemoveDynamic(this,&UFieldCamera::DriverChanged);
    if (Action.Goal==Intent::Raised) RefreshIntent(true);
    Release();
    // An ordinary shutter may finish after lowering, never after travel.
    PendingId=0;
    PendingPath.Reset();
    Draft=FFieldPrint{};
    Driver.Reset();
    if (auto* Layer=Hands.Get())
    {
        Layer->Equipment.Reset();
        if (auto* Body=Layer->GetSkelMeshComponent())
        {
            Body->HandleExistingParallelEvaluationTask(true,true);
            FLinkedInstancesAdapter::RemoveLinkedInstance(Body,Layer);
            Layer->UninitializeAnimation();
        }
    }
    if (IsValid(Prop)) Prop->DestroyComponent();
    Action.Interrupt();
    Super::EndPlay(Reason);
}

void UFieldCamera::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UFieldCamera,SharedIntent);
}

void UFieldCamera::DriverChanged(APawn*,AController*,AController*)
{
    FirstView=false;
    FaceView(false);
    ClearCaptureProbe();
    Interrupt();
    ManualFocus=DistantFocus=PadHints=ShownEquip=false;
    NextFocus=FirstHintUntil=0.;
    Latched.Reset();
    ++Prediction;
    PendingId=0;
    PendingPath.Reset();
    Draft=FFieldPrint{};
    LatestPrint.Reset();
    RecentPrints.Reset();
    UGameViewportClient::OnViewportRendered().Remove(RenderHandle);
    RenderHandle.Reset();
    Lens={};
    PrintFormat=FieldKit::PrintShape::Full;
    Click=nullptr;
    bSilentShutter=false;
    ShowHistogram=false;
    VerifiedPrints=Display=0;
    MessageUntil=0.;
    Driver.Reset();
    if (GetOwner()->HasAuthority()) SharedIntent=0;
}

// The movement component already transports control yaw and applies the
// authored turn rate. Only the perspective edge needs to cross the wire.
void UFieldCamera::ServerFirstView_Implementation(bool First)
{
    auto* Pawn=CastChecked<APawn>(GetOwner());
    const auto* PC=Cast<AHorizonController>(Pawn->GetController());
    if (!PC || PC->GetPawn()!=Pawn || !PC->ClientReady) return;
    FirstView=First;
    FaceView(FirstView || Action.Goal==Intent::Raised);
}

void UFieldCamera::FaceView(bool Enable)
{
    if (Facing==Enable) return;
    // Let the flight carrier release its saved orientation before a deliberate
    // perspective change; it will capture the new ordinary settings next tick.
    if(auto* K=GetOwner()->FindComponentByClass<UKestrelPractice>())K->ReleasePilotOrientation();
    auto* Move=CastChecked<ACharacter>(GetOwner())->GetCharacterMovement();
    if (!Move) return;
    if (Enable)
    {
        SavedOrient=Move->bOrientRotationToMovement;
        SavedDesired=Move->bUseControllerDesiredRotation;
    }
    Move->bOrientRotationToMovement=Enable ? false : SavedOrient;
    Move->bUseControllerDesiredRotation=Enable || SavedDesired;
    Facing=Enable;
}

void UFieldCamera::OnIntent()
{
    if (!CastChecked<APawn>(GetOwner())->IsLocallyControlled()) Action.Set(Intent(SharedIntent));
}

void UFieldCamera::ServerIntent_Implementation(uint8 Next,uint32 Sequence)
{
    auto* Pawn=CastChecked<APawn>(GetOwner());
    const auto* PC=Cast<AHorizonController>(Pawn->GetController());
    const double Now=GetWorld()->GetRealTimeSeconds();
    if (!PC || PC->GetPawn()!=Pawn || (!PC->IsLocalController() && !PC->ClientReady)) return;
    if (Next>2 || (Next>SharedIntent && (Now-LastChange<.045 || (Next==2 && !SharedIntent))))
    {
        if (!PC->IsLocalController()) Reconcile(SharedIntent,Sequence);
        else Action.Set(Intent(SharedIntent));
        return;
    }
    LastChange=Now;
    SharedIntent=Next;
    if (!PC->IsLocalController())
    {
        OnIntent();
        FaceView(FirstView || Action.Goal==Intent::Raised);
    }
    Pawn->ForceNetUpdate();
}

void UFieldCamera::Reconcile_Implementation(uint8 Accepted,uint32 Sequence)
{
    if (Prediction!=Sequence) return;
    if (Accepted!=2)
    {
        if (Action.Goal==Intent::Raised) RefreshIntent(true);
        Release();
    }
    Action.Set(Intent(Accepted));
}

void UFieldCamera::Select(Intent Next)
{
    if (Action.Goal==Next) return;
    if (Next!=Intent::Stowed && !PrepareProp()) { Notice(TEXT("Camera unavailable")); return; }
    if (Action.Goal==Intent::Raised) RefreshIntent(true);
    // Resolve the optional, local one-shot on equip, never in the render callback.
    if (Next==Intent::Held && Action.Goal==Intent::Stowed && Driver.IsValid() &&
        !Click && !Definition->ShutterClick.IsNull() && Definition->ShutterGain>0.f &&
        FPackageName::DoesPackageExist(Definition->ShutterClick.ToSoftObjectPath().GetLongPackageName()))
    {
        auto* Wave=Definition->ShutterClick.LoadSynchronous();
        if (Wave && !Wave->IsLooping() && Wave->GetDuration()>0.f && Wave->GetDuration()<=.4f) Click=Wave;
    }
    if (Next!=Intent::Raised) Release();
    else { ++ViewGeneration; NextHint=0.; }
    Action.Set(Next);
    if (CastChecked<APawn>(GetOwner())->IsLocallyControlled()) ServerIntent(uint8(Next),++Prediction);
}

void UFieldCamera::Interrupt()
{
    Select(Intent::Stowed);
    Release();
    Action.Interrupt();
    if (Prop)
    {
        Prop->SetCastHiddenShadow(false);
        Prop->SetVisibility(false);
    }
}

void UFieldCamera::TickComponent(float Dt,ELevelTick Type,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Dt,Type,Tick);
    auto* Body=CastChecked<ACharacter>(GetOwner());
    auto* PC=Cast<AHorizonController>(Body->GetController());
    const bool Local=PC && PC->IsLocalController() && PC->GetPawn()==Body;
    const bool Jumped=FVector::DistSquared(LastPosition,Body->GetActorLocation())>FMath::Square(400.);
    LastPosition=Body->GetActorLocation();
    if (!Local && Driver.IsValid()) { Interrupt(); Driver.Reset(); }
    if (Local && FirstView!=PC->FirstPersonWalk())
    {
        FirstView=PC->FirstPersonWalk();
        if (!Body->HasAuthority()) ServerFirstView(FirstView);
    }
    FaceView((Local || (Body->HasAuthority() && PC)) && (FirstView || Action.Goal==Intent::Raised));
    if (Local)
    {
        Driver=PC;
        CheckPrint();
        auto* HUD=Cast<AWayfinderHUD>(PC->GetHUD());
        if (!HUD || HUD->IsFieldMenuOpen() || PC->IsPaused() || PC->GetViewTarget()!=Body ||
            Jumped || !PC->PlayerCameraManager || !PC->GetLocalPlayer() ||
            (!Definition->bAllowAirborne && Body->GetCharacterMovement()->IsFalling()))
        {
            Interrupt();
            return;
        }
        UpdateInput(*PC);
    }
    // Carry the weight through the existing perspective transition, even
    // while looking through the finder. A subsequent lower uses the new stance.
    const double Goal=FirstView ? 1. : 0.;
    if (Reduced || Action.State==Phase::Stowed) CarryView=Goal;
    else CarryView=FMath::FInterpConstantTo(CarryView,Goal,double(Dt),2.5);
    if (Action.State==Phase::Stowed) return;
    if (Local)
    {
        if (HandsOccupied()) { Interrupt(); return; }
        if (Action.Goal==Intent::Raised && !Looking() && FPlatformTime::Seconds()>=NextHint)
        {
            NextHint=FPlatformTime::Seconds()+.15;
            RefreshIntent(false);
        }
        if (GazeId && !Gaze(*PC,false)) Select(Intent::Held);
    }
    if (!PrepareProp()) { Interrupt(); return; }
    Action.Advance(Dt,Reduced);
    if (Local && Action.Goal==Intent::Raised && Action.Eye==1. && !Looking() && !Acquire(*PC))
    {
        Select(Intent::Held);
        Notice(TEXT("View unavailable"));
    }
    Present();
}

bool UFieldCamera::HandsOccupied() const
{
#if __has_include("../Driftwood/DriftwoodPose.h")
    // Both initial seats reserve both hands, including the gap between strokes.
    FDriftwoodPose Seat;
    if (ReadDriftwoodPose(*CastChecked<ACharacter>(GetOwner()),Seat)) return true;
#endif
    const auto* Gesture=GetOwner()->FindComponentByClass<UExplorerExpression>();
    return Gesture && Gesture->Expression.Gesture!=EExplorerGesture::Idle;
}

void UFieldCamera::Present()
{
    if (!Prop) return;
    const bool Visible=Action.Lift>0.;
    const bool Starting=Visible && !Prop->IsVisible() && Action.Lift<1.;
    Prop->SetVisibility(Visible);
    Prop->SetOwnerNoSee(Looking());
    Prop->SetCastHiddenShadow(Visible && Looking());
    if (Visible && PlacedFrame!=GFrameCounter)
    {
        PlaceInstrument();
        // The equipment tick can make the camera visible a frame before
        // the first arm evaluation. Attach to the published wrist just once.
        if (Starting && Definition->CarrySocket==TEXT("hand_r"))
        {
            auto* Body=CastChecked<ACharacter>(GetOwner())->GetMesh();
            if (!Body->GetSocketByName(Definition->CarrySocket))
            {
                const FVector Wrist=Body->GetSocketLocation(Definition->CarrySocket);
                Prop->AddWorldOffset(Wrist-Prop->GetComponentTransform().TransformPosition(Definition->RightGrip));
            }
        }
    }
}

void UFieldCamera::PlaceInstrument(const FVector* CarryWrist)
{
    // Never advance the prop underneath an already evaluated grip. The
    // component tick remains the fallback for skipped poses and distant LODs.
    PlacedFrame=GFrameCounter;
    auto Ease=[](double A){return A*A*(3.-2.*A);};
    const double Lift=Ease(Action.Lift), Eye=Ease(Action.Eye);
    FVector Start=FVector(15,25,-11);
    if (!CarryWrist && Lift<1.)
    {
        auto* Body=CastChecked<ACharacter>(GetOwner())->GetMesh();
        Start=GetOwner()->GetActorTransform().InverseTransformPosition(Body->GetSocketLocation(Definition->CarrySocket));
    }
    auto* Walker=CastChecked<ACharacter>(GetOwner());
    const auto Aim=(Walker->GetBaseAimRotation()-Walker->GetActorRotation()).GetNormalized();
    // Work in the current torso frame. The cached view can be a frame
    // behind a quick turn and a third-person orbit can point behind us.
    FVector Hold=Definition->HeldCm;
    double CarryPitch=-9.;
    if (CarryView>0.)
    {
        const double Pitch=FMath::Clamp(Aim.Pitch,-65.,18.);
        Hold=FVector(FreeGaze::ViewReach(30.,Pitch,0.),0.,64.)+FRotator(Pitch,0.,0.).RotateVector({23.,4.,-11.});
        Hold.X=FMath::Clamp(Hold.X,30.,41.);
        Hold.Z=FMath::Min(Hold.Z,55.);
        Hold=FMath::Lerp(Definition->HeldCm,Hold,Ease(CarryView));
        CarryPitch=FMath::Lerp(CarryPitch,FMath::Clamp(Pitch-12.,-48.,4.),Ease(CarryView));
    }
    const FVector Posture(0.,0.,ExplorerCrouch::CarryZ(Walker));
    FVector Raise=Definition->RaisedCm+Posture;
    FTransform Torso;
    const bool Fitted=BodyMount::Delta(*Walker,TEXT("spine_03"),Torso);
    if(Fitted){Hold=Torso.TransformPosition(Hold);Raise=FMath::Lerp(Torso.TransformPosition(Definition->RaisedCm),Raise,Eye);}
    else Hold+=Posture;
    FRotator Orientation(FMath::Lerp(CarryPitch,FMath::Clamp(Aim.Pitch,-36.,36.),Eye)-37.*(1.-Lift),
        FMath::Clamp(Aim.Yaw,-12.,12.)*Eye,12.*(1.-Lift));
    if (CarryWrist)
    {
        // This point is the wrist, not the model origin. Keep the grip
        // over it when the instrument starts to rise or finishes stowing.
        Start=GetOwner()->GetActorTransform().InverseTransformPosition(*CarryWrist)-
            Orientation.RotateVector(Definition->RightGrip*Prop->GetRelativeScale3D());
    }
    // Lift out from the body, then draw the finder in. Reverse the
    // same arc on lowering, with no lateral jump on mid-lift reversals.
    const FVector Chest=FMath::Lerp(Start,Hold,Lift)+FVector(4.,3.,0.)*(4.*Lift*(1.-Lift));
    const FVector At=FMath::Lerp(Chest,Raise,Eye)+FVector(2.5,0.,1.5)*(4.*Eye*(1.-Eye));
    Prop->SetRelativeLocationAndRotation(At,Fitted?FQuat::Slerp(Torso.GetRotation(),FQuat::Identity,Eye)*Orientation.Quaternion():Orientation.Quaternion());
}

bool UFieldCamera::GripTargets(FVector& Left,FVector& Right,float& Weight) const
{
    if (!Prop || Action.Lift<=0.) return false;
    Left=Prop->GetComponentTransform().TransformPosition(Definition->LeftGrip);
    Right=Prop->GetComponentTransform().TransformPosition(Definition->RightGrip);
    Weight=float(Action.Lift*Action.Lift*(3.-2.*Action.Lift));
    return true;
}
