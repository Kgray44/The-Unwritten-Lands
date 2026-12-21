#include "ExplorerCutter.h"

#if UE_BUILD_DEVELOPMENT
#include "BoneContainer.h"
#include "ExplorerCrouch.h"
#include "ExplorerCutterRig.h"
#include "ExplorerCutterArt.h"
#include "ExplorerExpression.h"
#include "ExplorerGear.h"
#include "../Horizon.h"
#include "../Equipment/FieldCamera.h"
#include "Animation/AnimInstance.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
constexpr double GripToPivot=7.55, Throat=5.55, OpenDegrees=23., HandleDegrees=9.;

// Only an explicitly instrumented editor session emits hand and jaw data.
bool CutterProbe()
{
#if WITH_EDITOR
    static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("ExplorerCutterProbe")) &&
        FParse::Param(FCommandLine::Get(),TEXT("unattended")) &&
        FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest")) &&
        !FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT")).IsEmpty();
    return Enabled;
#else
    return false;
#endif
}
}

TSharedPtr<FExplorerCutterRig>* FExplorerCutterRig::Slot(APlayerController& PC)
{
    auto* Pawn=PC.GetCharacter();
    auto* Host=IsValid(Pawn) ? Pawn->FindComponentByClass<UExplorerExpression>() : nullptr;
    return IsValid(Host) ? &Host->Cutter : nullptr;
}

bool FExplorerCutterRig::Supported(APlayerController& PC,bool CheckBones)
{
    const auto* OwnerPC=Cast<AHorizonController>(&PC);
    auto* Pawn=PC.GetCharacter();
    if (!OwnerPC || !PC.IsLocalController() || !PC.HasAuthority() || PC.GetNetMode()!=NM_Standalone ||
        !PC.GetLocalPlayer() || !PC.GetWorld() || !PC.GetWorld()->IsGameWorld() ||
        !IsValid(Pawn) || Pawn->GetController()!=&PC || PC.GetViewTarget()!=Pawn || Pawn->IsHidden() ||
        !IsValid(PC.PlayerCameraManager) || Pawn->GetAttachParentActor() || Pawn->IsPlayingRootMotion() ||
        OwnerPC->GrappleInHand() || OwnerPC->IsRefittingReel()) return false;
    auto* Host=Pawn->FindComponentByClass<UExplorerExpression>();
    auto* Mesh=Pawn->GetMesh();
    if (!IsValid(Host) || !Host->Layer.IsValid() || Host->Layer->GetSkelMeshComponent()!=Mesh ||
        Host->Expression.Gesture!=EExplorerGesture::Idle || Host->Layer->SeatDrop>.001 ||
        !IsValid(Mesh) || !Mesh->IsRegistered() || !Mesh->GetSkeletalMeshAsset() ||
        !Mesh->GetAnimInstance() || Mesh->GetAnimInstance()->IsAnyMontagePlaying() ||
        Mesh->GetPredictedLODLevel()>2 || Mesh->IsSimulatingPhysics() ||
        !Pawn->GetCharacterMovement() || !Pawn->GetCharacterMovement()->IsMovingOnGround()) return false;
    if (auto* Kit=Pawn->FindComponentByClass<UFieldCamera>(); Kit && (Kit->CameraPhase()!=0 || Kit->OwnsOptics()))
        return false;
    auto* Visible=Mesh;
    if (Mesh->bOwnerNoSee)
    {
        const auto* Gear=Pawn->FindComponentByClass<UExplorerGear>();
        Visible=Gear ? Gear->NearBody.Get() : nullptr;
        if (!OwnerPC->FirstPersonWalk() || !IsValid(Visible) || Visible->LeaderPoseComponent.Get()!=Mesh ||
            Visible->GetSkeletalMeshAsset()!=Mesh->GetSkeletalMeshAsset()) return false;
    }
    if (!Visible->IsRegistered() || !Visible->IsVisible() || Visible->bHiddenInGame || Visible->bOwnerNoSee)
        return false;
    if (!CheckBones) return true; // Fit checks the current LOD indices itself.
    const auto& Required=Host->Layer->GetRequiredBones();
    if (!Required.IsValid() || Required.GetAsset()!=Mesh->GetSkeletalMeshAsset()) return false;
    for (const TCHAR* Name : {TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r"),
             TEXT("middle_01_r"),TEXT("index_01_r"),TEXT("pinky_01_r")})
    {
        const int32 Id=Mesh->GetBoneIndex(FName(Name));
        if (Id<0 || !Required.Contains(FBoneIndexType(Id))) return false;
    }
    return true;
}

bool FExplorerCutterRig::Attach(APlayerController& PC)
{
    auto* Pawn=PC.GetCharacter();
    auto* Finish=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/UnwrittenLands/Equipment/M_FieldFinish.M_FieldFinish"));
    if (!Finish || !Supported(PC) || Pawn!=PC.GetCharacter()) return false;
    Driver=&PC;
    Body=Pawn->GetMesh();
    DrawTime=PC.GetWorld()->GetTimeSeconds();
    auto Half=[&](USceneComponent* Parent,FName Socket,double Sign,FName Tag,bool Cutting)
    {
        auto* Part=NewObject<UProceduralMeshComponent>(Pawn,NAME_None,RF_Transient);
        Part->ComponentTags.Add(Tag);
        Part->SetupAttachment(Parent,Socket);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetVisibility(false);
        Part->SetMaterial(0,Finish);
        ExplorerCutterArt::FForge Forge;
        Forge.Build(*Part,Sign,Cutting);
        Part->RegisterComponent();
        return Part;
    };
    Hook=Half(Body.Get(),TEXT("hand_r"),1.,TEXT("ExplorerCutterHandle"),false);
    if (Hook.IsValid() && Hook->IsRegistered())
    {
        Blade=Half(Hook.Get(),NAME_None,-1.,TEXT("ExplorerCutterLever"),false);
        UpperJaw=Half(Hook.Get(),NAME_None,1.,TEXT("ExplorerCutterHook"),true);
        LowerJaw=Half(Hook.Get(),NAME_None,-1.,TEXT("ExplorerCutterBlade"),true);
    }
    if (!Bound(PC)) {Remove(); return false;}
    // Seed the socket from the last completed hand. Ready can now be
    // true during draw without admitting an invisible or unposed tool.
    auto Joint=[&](FName Bone){return Body->GetSocketTransform(Bone,RTS_Component);};
    FMotion Initial;
    Initial.First=CastChecked<AHorizonController>(&PC)->FirstPersonWalk();
    Initial.Handle.Weight=0.;
    const auto Hand=Joint(TEXT("hand_r"));
    const FVector Middle=Joint(TEXT("middle_01_r")).GetLocation();
    const FVector Span=Joint(TEXT("pinky_01_r")).GetLocation()-Joint(TEXT("index_01_r")).GetLocation();
    if (!Place(Initial,Hand,Middle,Span,Body->GetComponentTransform())) {Remove(); return false;}
    if (CutterProbe()) UE_LOG(LogTemp,Display,TEXT("CUTTER_DRAW f=%llu id=%u"),GFrameCounter,Hook->GetUniqueID());
    return true;
}

bool FExplorerCutterRig::Bound(const APlayerController& PC) const
{
    return Driver.Get()==&PC && Body.IsValid() && Body->GetOwner()==PC.GetPawn() &&
        Hook.IsValid() && Blade.IsValid() && Hook->IsRegistered() && Blade->IsRegistered() &&
        Hook->GetAttachParent()==Body.Get() && Hook->GetAttachSocketName()==TEXT("hand_r") &&
        Blade->GetAttachParent()==Hook.Get() && UpperJaw.IsValid() && LowerJaw.IsValid() &&
        UpperJaw->IsRegistered() && LowerJaw->IsRegistered() &&
        UpperJaw->GetAttachParent()==Hook.Get() && LowerJaw->GetAttachParent()==Hook.Get();
}

bool FExplorerCutterRig::Presented() const
{
    return bShown && GFrameCounter-LastFit<=2 && Hook->IsVisible() && Blade->IsVisible() &&
        UpperJaw->IsVisible() && LowerJaw->IsVisible();
}

void FExplorerCutterRig::Hide()
{
    if (bShown && Hook.IsValid()) Hook->SetVisibility(false,true);
    bShown=false;
}

void FExplorerCutterRig::Remove()
{
    if (CutterProbe() && Hook.IsValid())
        UE_LOG(LogTemp,Display,TEXT("CUTTER_STOW f=%llu id=%u strokes=%u"),GFrameCounter,Hook->GetUniqueID(),Serial);
    if (LowerJaw.IsValid()) LowerJaw->DestroyComponent();
    if (UpperJaw.IsValid()) UpperJaw->DestroyComponent();
    LowerJaw.Reset();
    UpperJaw.Reset();
    if (Blade.IsValid()) Blade->DestroyComponent();
    if (Hook.IsValid()) Hook->DestroyComponent();
    Blade.Reset();
    Hook.Reset();
    Driver.Reset();
    Body.Reset();
    bShown=false;
}

void FExplorerCutterRig::Release(UExplorerExpression& Host)
{
    auto Mount=MoveTemp(Host.Cutter);
    if (Mount) Mount->Remove();
}

void FExplorerCutterRig::Start(const FVector& Point)
{
    Hit=Point;
    UseTime=FMath::Max(double(Driver->GetWorld()->GetTimeSeconds()),DrawTime+.08);
    ++Serial;
    if (CutterProbe())
        UE_LOG(LogTemp,Display,TEXT("CUTTER_USE f=%llu id=%u stroke=%u point=%.3f,%.3f,%.3f"),
            GFrameCounter,Hook->GetUniqueID(),Serial,Hit.X,Hit.Y,Hit.Z);
}

bool FExplorerCutterRig::Aim(FMotion& Out,const FVector& Shoulder,double ArmLength,double PalmLength) const
{
    auto* PC=Cast<AHorizonController>(Driver.Get());
    if (!IsValid(PC) || !Bound(*PC) || !Supported(*PC,false) || Shoulder.ContainsNaN() ||
        !(ArmLength>20. && ArmLength<92. && PalmLength>1. && PalmLength<15.)) return false;
    const auto* Pawn=PC->GetCharacter();
    const double Now=PC->GetWorld()->GetTimeSeconds();
    const double Age=Now-UseTime;
    auto S=[](double T){return ExplorerSeat::Ease(T);};
    // Shoulder starts the motion. Squeeze at the end of the reach, keep
    // pressure for several display frames, then let the return spring open.
    Out.Reach=S(Age/.155)*(1.-S((Age-.245)/.255));
    Out.Press=S((Age-.074)/.090)*(1.-S((Age-.223)/.135));
    Out.First=PC->FirstPersonWalk();
    const auto& View=PC->PlayerCameraManager->GetCameraCacheView();
    const FQuat Frame=Out.First ? View.Rotation.Quaternion() : Pawn->GetActorQuat();
    if (Frame.ContainsNaN() || View.Location.ContainsNaN()) return false;
    auto& H=Out.Handle;
    H.Weight=FMath::Max(.001,S((Now-DrawTime)/.22));
    H.Closure=.63+.31*Out.Press;
    const FVector Carry=Out.First ? View.Location+Frame.RotateVector(FVector(41.,15.5,-15.5)) :
        Shoulder+Frame.RotateVector(FVector(32.,8.,-23.+11.*ExplorerCrouch::Amount(Pawn)));
    const FVector LocalHit=Frame.UnrotateVector(Hit-Shoulder);
    const FRotator Toward=LocalHit.Rotation();
    const double Pitch=FMath::Lerp(Out.First ? 18. : 32.,
        FMath::Clamp(Toward.Pitch+6.,-34.,45.),Out.Reach);
    const double Yaw=FMath::Lerp(-12.,FMath::Clamp(Toward.Yaw,-50.,40.),Out.Reach);
    const FQuat Tool=Frame*FRotator(Pitch,Yaw,-14.+9.*Out.Press).Quaternion();
    H.Axis=Tool.GetAxisX();
    H.Approach=-Tool.GetAxisZ();
    // The cutting seat lies beyond the pivot. Stay in the forward reach
    // envelope, even when the player selects a wire well beyond arm's length.
    const FVector Offset=H.Approach*(PalmLength*.78)-Tool.GetAxisY()*2.35;
    FVector Cut=Hit-Tool.RotateVector(FVector(GripToPivot+Throat,0.,.66));
    if (LocalHit.X<0. || LocalHit.SizeSquared()<12.*12.)
        Cut=Carry+Frame.RotateVector(FVector(7.,-3.,-2.));
    FVector Delta=FMath::Lerp(Carry,Cut,Out.Reach)-Offset-Shoulder;
    const double Distance=Delta.Size();
    if (!FMath::IsFinite(Distance) || Distance<1.) return false;
    const double Reach=FMath::Clamp(Distance,15.,ArmLength-1.5);
    H.Centre=Shoulder+Delta*(Reach/Distance)+Offset;
    return true;
}

bool FExplorerCutterRig::Place(const FMotion& Motion,const FTransform& Hand,const FVector& Middle,
                               const FVector& Span,const FTransform& Mesh)
{
    const FVector Along=Middle-Hand.GetLocation();
    if (!Hand.IsValid() || Along.ContainsNaN() || Span.ContainsNaN() ||
        Along.SizeSquared()<1. || (Span^Along).SizeSquared()<1.) return false;
    // Reconstruct the palm AFTER the two-link solve, even mid-draw or at
    // extension. The prop is a child of the wrist, never its own IK target.
    const FQuat Frame=FRotationMatrix::MakeFromZX(-Along,-Span).ToQuat();
    const FVector Centre=Hand.GetLocation()+Along*.78-Frame.GetAxisY()*2.35;
    const FVector Pivot=Centre+Frame.GetAxisX()*GripToPivot;
    const double Angle=OpenDegrees*(1.-Motion.Press);
    // One closure drives the bearing and both sides of the bypass head.
    const double Lever=HandleDegrees*(1.-Motion.Press);
    const FTransform Upper(Frame*FRotator(Lever,0.,0.).Quaternion(),Pivot);
    const FTransform Relative=Upper.GetRelativeTransform(Hand);
    if (!Relative.IsValid()) return false;
    Hook->SetRelativeTransform(Relative);
    Blade->SetRelativeRotation(FRotator(-2.*Lever,0.,0.));
    UpperJaw->SetRelativeRotation(FRotator(Angle-Lever,0.,0.));
    LowerJaw->SetRelativeRotation(FRotator(-Angle-Lever,0.,0.));
    LastFit=GFrameCounter;
    if (!bShown) { Hook->SetVisibility(true,true); bShown=true; }
    if (CutterProbe() && Motion.Handle.Weight>0.)
    {
        const FVector ThroatWorld=Mesh.TransformPosition(Pivot+Frame.RotateVector(FVector(Throat,0.,.66)));
        const double Gap=Serial ? FVector::Dist(ThroatWorld,Hit) : -1.;
        const auto& Eye=Driver->PlayerCameraManager->GetCameraCacheView();
        const FVector Tip=Eye.Rotation.UnrotateVector(ThroatWorld-Eye.Location);
        UE_LOG(LogTemp,Display,TEXT("CUTTER_HAND f=%llu id=%u first=%d stroke=%u draw=%.4f reach=%.4f press=%.4f open_deg=%.3f palm_cm=%.4f gap_cm=%.4f view=%.3f,%.3f,%.3f"),
            GFrameCounter,Hook->GetUniqueID(),int32(Motion.First),Serial,Motion.Handle.Weight,
            Motion.Reach,Motion.Press,2.*Angle,FVector::Dist(Mesh.TransformPosition(Centre),Motion.Handle.Centre),
            Gap,Tip.X,Tip.Y,Tip.Z);
    }
    return true;
}

bool ExplorerCutter::Equip(APlayerController& PC)
{
    if (!FExplorerCutterRig::Supported(PC)) {Stow(PC); return false;}
    auto* Mount=FExplorerCutterRig::Slot(PC);
    if (!Mount) return false;
    if (*Mount && (*Mount)->Bound(PC) && (*Mount)->Presented()) return true;
    Stow(PC);
    auto Fresh=MakeShared<FExplorerCutterRig>();
    if (!Fresh->Attach(PC)) return false;
    // Asset resolution can re-enter the host. Reacquire the binding.
    Mount=FExplorerCutterRig::Slot(PC);
    if (!Mount || *Mount || !Fresh->Bound(PC)) {Fresh->Remove(); return false;}
    *Mount=Fresh;
    return true;
}

bool ExplorerCutter::Ready(APlayerController& PC)
{
    const auto* Mount=FExplorerCutterRig::Slot(PC);
    return Mount && *Mount && (*Mount)->Bound(PC) && (*Mount)->Presented() && FExplorerCutterRig::Supported(PC);
}

void ExplorerCutter::Stow(APlayerController& PC)
{
    auto* Mount=FExplorerCutterRig::Slot(PC);
    if (Mount && *Mount)
    {
        auto Old=MoveTemp(*Mount);
        Old->Remove();
    }
}

void ExplorerCutter::Stroke(APlayerController& PC,const FVector& CutWorldCm)
{
    if (CutWorldCm.ContainsNaN() || !Ready(PC)) return;
    (*FExplorerCutterRig::Slot(PC))->Start(CutWorldCm);
}

#else
bool ExplorerCutter::Equip(APlayerController&) { return false; }
bool ExplorerCutter::Ready(APlayerController&) { return false; }
void ExplorerCutter::Stow(APlayerController&) {}
void ExplorerCutter::Stroke(APlayerController&,const FVector&) {}
#endif
