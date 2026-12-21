#include "ExplorerSpool.h"

#if UE_BUILD_DEVELOPMENT
#include "ExplorerCrouch.h"
#include "ExplorerGear.h"
#include "BoneContainer.h"
#include "../Equipment/FieldCamera.h"
#include "Animation/AnimInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ExplorerExpression.h"
#include "ExplorerSpoolRig.h"
#include "../Horizon.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
bool ExplorerRollProbe()
{
#if WITH_EDITOR
    static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("ExplorerSpoolProbe"));
    return Enabled;
#else
    return false;
#endif
}
}

UExplorerExpression* FExplorerSpoolRig::Host(APlayerController& PC)
{
    auto* Pawn=PC.GetCharacter();
    return IsValid(Pawn) ? Pawn->FindComponentByClass<UExplorerExpression>() : nullptr;
}

TSharedPtr<FExplorerSpoolRig>* FExplorerSpoolRig::Slot(APlayerController& PC)
{
    auto* Owner=Host(PC);
    return IsValid(Owner) ? &Owner->Spool : nullptr;
}

bool FExplorerSpoolRig::Supported(APlayerController& PC,bool CheckBones)
{
    auto* Controller=Cast<AHorizonController>(&PC);
    auto* Pawn=PC.GetCharacter();
    if (!Controller || !PC.IsLocalController() || !PC.HasAuthority() || PC.GetNetMode()!=NM_Standalone ||
        !PC.GetLocalPlayer() || !IsValid(Pawn) || Pawn->GetController()!=&PC || PC.GetViewTarget()!=Pawn ||
        !PC.GetWorld() || !PC.GetWorld()->IsGameWorld() || !IsValid(PC.PlayerCameraManager) ||
        Controller->GrappleInHand() || Controller->IsRefittingReel() || Pawn->GetAttachParentActor() ||
        Pawn->IsHidden() || Pawn->IsPlayingRootMotion() || !Pawn->GetCharacterMovement() ||
        !Pawn->GetCharacterMovement()->IsMovingOnGround()) return false;
    const auto* Owner=Host(PC);
    auto* Mesh=Pawn->GetMesh();
    if (!IsValid(Owner) || Owner->Cutter || !IsValid(Mesh) || !Mesh->IsRegistered() ||
        !Owner->Layer.IsValid() || Owner->Layer->GetSkelMeshComponent()!=Mesh ||
        Owner->Expression.Gesture!=EExplorerGesture::Idle || Owner->Layer->SeatDrop>.001 ||
        !Mesh->GetSkeletalMeshAsset() || Mesh->GetPredictedLODLevel()>2 || Mesh->IsSimulatingPhysics() ||
        !Mesh->GetAnimInstance() || Mesh->GetAnimInstance()->IsAnyMontagePlaying()) return false;
    if (auto* Kit=Pawn->FindComponentByClass<UFieldCamera>(); Kit && (Kit->CameraPhase()!=0 || Kit->OwnsOptics()))
        return false;
    // V changes the requested view before the camera finishes its blend.
    // Accept only the actual visible body or its matching near-body follower.
    auto* Visible=Mesh;
    if (Mesh->bOwnerNoSee)
    {
        const auto* Gear=Pawn->FindComponentByClass<UExplorerGear>();
        Visible=Gear ? Gear->NearBody.Get() : nullptr;
        if (!IsValid(Visible) || Visible->LeaderPoseComponent.Get()!=Mesh ||
            Visible->GetSkeletalMeshAsset()!=Mesh->GetSkeletalMeshAsset()) return false;
    }
    if (!Visible->IsRegistered() || Visible->bOwnerNoSee || !Visible->IsVisible() || Visible->bHiddenInGame)
        return false;
    if (!CheckBones) return true;
    const auto& Bones=Owner->Layer->GetRequiredBones();
    if (!Bones.IsValid() || Bones.GetAsset()!=Mesh->GetSkeletalMeshAsset()) return false;
    for (const TCHAR* Name : {TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r"),
             TEXT("middle_01_r"),TEXT("index_01_r"),TEXT("pinky_01_r")})
    {
        const int32 Bone=Mesh->GetBoneIndex(FName(Name));
        if (Bone<0 || !Bones.Contains(FBoneIndexType(Bone))) return false;
    }
    return true;
}

void FExplorerSpoolRig::Release(UExplorerExpression& Owner)
{
    auto Old=MoveTemp(Owner.Spool);
    if (Old) Old->Remove();
}

bool FExplorerSpoolRig::Attach(APlayerController& PC,uint64 RunId,double Radius,FLinearColor Finish,double Stock)
{
    if (!W.Build(Radius,Stock) || !FMath::IsFinite(Finish.R+Finish.G+Finish.B+Finish.A)) return false;
    auto* Pawn=PC.GetCharacter();
    auto* Surface=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/UnwrittenLands/Equipment/M_FieldFinish.M_FieldFinish"));
    if (!Surface || !Supported(PC) || PC.GetCharacter()!=Pawn) return false;
    Id=RunId;
    Jacket=Finish;
    Driver=&PC;
    Body=Pawn->GetMesh();
    DrawTime=PC.GetWorld()->GetTimeSeconds();
    auto Make=[&](USceneComponent* Parent,FName Socket,FName Tag)
    {
        auto* Part=NewObject<UProceduralMeshComponent>(Pawn,NAME_None,RF_Transient);
        Part->ComponentTags.Add(Tag);
        Part->SetupAttachment(Parent,Socket);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetVisibility(false);
        Part->SetMaterial(0,Surface);
        return Part;
    };
    Handle=Make(Body.Get(),TEXT("hand_r"),TEXT("ExplorerSpoolCarry"));
    Drum=Make(Handle.Get(),NAME_None,TEXT("ExplorerSpoolDrum"));
    Lead=Make(Handle.Get(),NAME_None,TEXT("ExplorerSpoolLead"));
    Shape.Hardware(*Handle.Get(),*Drum.Get(),W);
    for (int I=1;I<=W.Count;++I) Drum->SetMaterial(I,Surface);
    Wind(W.Stock);
    Handle->RegisterComponent();
    Drum->RegisterComponent();
    Lead->RegisterComponent();
    if (!Bound(PC)) {Remove();return false;}
    return true;
}

bool FExplorerSpoolRig::Bound(const APlayerController& PC) const
{
    return Driver.Get()==&PC && Body.IsValid() && IsValid(PC.GetCharacter()) &&
        Body.Get()==PC.GetCharacter()->GetMesh() &&
        Handle.IsValid() && Drum.IsValid() && Lead.IsValid() &&
        Handle->IsRegistered() && Drum->IsRegistered() && Lead->IsRegistered() &&
        Handle->GetAttachParent()==Body.Get() && Handle->GetAttachSocketName()==TEXT("hand_r") &&
        Drum->GetAttachParent()==Handle.Get() && Lead->GetAttachParent()==Handle.Get();
}

bool FExplorerSpoolRig::Presented() const
{
    return bShown && GFrameCounter-LastFit<=2 && Handle->IsVisible() && Drum->IsVisible() &&
        (!bEnd || Lead->IsVisible());
}

void FExplorerSpoolRig::Hide()
{
    if (bShown && Handle.IsValid()) Handle->SetVisibility(false,true);
    bShown=false;
}

void FExplorerSpoolRig::Remove()
{
    if (ExplorerRollProbe()) UE_LOG(LogTemp,Display,TEXT("SPOOL_STOW f=%llu run=%llu"),GFrameCounter,Id);
    if (Lead.IsValid()) Lead->DestroyComponent();
    if (Drum.IsValid()) Drum->DestroyComponent();
    if (Handle.IsValid()) Handle->DestroyComponent();
    Lead.Reset();
    Drum.Reset();
    Handle.Reset();
    Driver.Reset();
    Body.Reset();
    bShown=bEnd=false;
}

void FExplorerSpoolRig::Wind(double Left)
{
    if (Left==Remaining) return;
    // Full sections rotate rigidly. Only a moving boundary or a layer
    // restored by take-up needs a buffer update. Empty layers stay hidden.
    for (int I=0;I<W.Count;++I)
    {
        const double Stop=W.Stop(I,Left);
        if (Stop>0. && (Remaining<0. || W.Stop(I,Remaining)!=Stop))
            Shape.Wrap(*Drum.Get(),W,I,Stop,Jacket);
        if (Remaining>=0. && (Stop>0.)!=(W.Stop(I,Remaining)>0.))
            Drum->SetMeshSectionVisible(I+1,Stop>0.);
    }
    const double Angle=W.Tip(Left).Turns*ExplorerSpool::FWinding::Tau;
    Drum->SetRelativeRotation(FQuat(FVector::ForwardVector,Angle));
    Remaining=Left;
}

bool FExplorerSpoolRig::Feed(double PaidCm,const FVector* End)
{
    if (!FMath::IsFinite(PaidCm) || PaidCm<-.001 || PaidCm>W.Stock+.001 ||
        (End && End->ContainsNaN())) return false;
    Wind(FMath::Clamp(W.Stock-PaidCm,0.,W.Stock));
    bEnd=End!=nullptr;
    if (End) Tail=*End;
    if (!bEnd && Lead->IsVisible()) Lead->SetVisibility(false);
    if (bShown && bEnd) Connect(Handle->GetComponentTransform());
    return true;
}

void FExplorerSpoolRig::Connect(const FTransform& Axle)
{
    if (!bEnd || !Axle.IsValid()) {Lead->SetVisibility(false);return;}
    const auto Tip=W.Tip(Remaining);
    // At the payout angle the last helix sample is at +Y. The lead is
    // parented to the bearing, not the spinning part. Its far end is the
    // actual final ground sample in the same render pose.
    const FVector A(Tip.X,Tip.R,0.);
    const FVector B=Axle.InverseTransformPosition(Tail);
    if (B.ContainsNaN() || B.SizeSquared()>FMath::Square(W.Stock+400.) || (B-A).SizeSquared()<.01)
    {
        Lead->SetVisibility(false);
        return;
    }
    if (LastLead==Remaining && B.Equals(LastLocal,.005) && Lead->GetNumSections())
    {
        if (!Lead->IsVisible()) Lead->SetVisibility(true);
        return;
    }
    const FVector Down=Axle.InverseTransformVectorNoScale(-FVector::UpVector);
    const double Span=(B-A).Size();
    const double Run=FMath::Min(Span*.45,W.Rim+W.Radius+1.);
    const FVector Exit=A+Down*Run;
    const FVector Pull=B-Exit;
    const double L=Pull.Size();
    const double Fall=FMath::Max(0.,Pull|Down);
    // Pay off tangentially below the cheeks, ease into a hanging bow and
    // flatten toward a low ground contact. No second floor trace or stock.
    const double Bow=FMath::Min(.65*L,.80*Fall+FMath::Min(9.,.12*L));
    const FVector C1=Exit+Down*Bow;
    const FVector C2=B-.24*(Pull-Down*(Pull|Down));
    constexpr int Steps=22;
    FVector Spine[Steps+1];
    Spine[0]=A;
    Spine[1]=Exit;
    for (int I=2;I<Steps;++I)
    {
        const double T=double(I-1)/(Steps-1),U=1.-T;
        Spine[I]=Exit*(U*U*U)+C1*(3.*U*U*T)+C2*(3.*U*T*T)+B*(T*T*T);
    }
    Spine[Steps]=B;
    Shape.Reset();
    const bool Build=Lead->GetNumSections()==0;
    FVector Rim=FVector::RightVector;
    int First=0;
    // Reuse the departing ring, including the cant at a crossover. The
    // visible top layer may be only a fraction of a revolution.
    int Layer=0;
    while (Layer+1<W.Count && Remaining>W.Layers[Layer].End()) ++Layer;
    const auto* Wrap=Drum->GetProcMeshSection(1+Layer);
    constexpr int Count=ExplorerSpool::FSurface::Sides;
    if (Remaining>0. && Wrap && Wrap->ProcVertexBuffer.Num()>=Count)
    {
        const FQuat Spin=Drum->GetRelativeTransform().GetRotation();
        for (int J=0;J<Count;++J)
        {
            const auto& V=Wrap->ProcVertexBuffer[Wrap->ProcVertexBuffer.Num()-Count+J];
            Shape.Vertex(Spin.RotateVector(V.Position),Spin.RotateVector(V.Normal),Jacket);
        }
        Rim=Shape.N[0];
        First=1;
    }
    for (int I=First;I<=Steps;++I)
    {
        FVector Axis=(Spine[FMath::Min(I+1,Steps)]-Spine[FMath::Max(I-1,0)]).GetSafeNormal();
        if (Axis.IsNearlyZero()) Axis=Down;
        FVector Side=(Axis^Rim).GetSafeNormal();
        if (Side.IsNearlyZero()) Axis.FindBestAxisVectors(Rim,Side);
        Side=(Axis^Rim).GetSafeNormal();
        Rim=Side^Axis;
        Shape.Ring(Spine[I],Rim,Side,W.Radius,Jacket,I>0,Build);
    }
    Shape.Submit(*Lead.Get(),0);
    if (!Lead->IsVisible()) Lead->SetVisibility(true);
    LastLocal=B;
    LastLead=Remaining;
}

bool FExplorerSpoolRig::Aim(ExplorerInteraction::FHandle& Grip,FQuat& Frame,const FVector& Shoulder,
                            double ArmLength,double PalmLength) const
{
    auto* PC=Cast<AHorizonController>(Driver.Get());
    if (!IsValid(PC) || !Bound(*PC) || !Supported(*PC,false) || Shoulder.ContainsNaN() ||
        !(ArmLength>20. && ArmLength<92. && PalmLength>1. && PalmLength<15.)) return false;
    const auto* Pawn=PC->GetCharacter();
    const auto& Eye=PC->PlayerCameraManager->GetCameraCacheView();
    if (Eye.Location.ContainsNaN() || Eye.Rotation.ContainsNaN()) return false;
    // The cached camera can still be at the end of the boom after V.
    // Never reach toward a remote spectator location or behind the ribs.
    const double Heading=Pawn->GetActorRotation().Yaw;
    const FVector Neck=Shoulder-16.*Pawn->GetActorRightVector()+FVector(0.,0.,12.);
    const FVector Shift=Eye.Location-Neck;
    const double Near=(PC->FirstPersonWalk() || Body->bOwnerNoSee) ?
        ExplorerSeat::Ease((53.-Shift.Size())/32.) : 0.;
    const double Yaw=Heading+FMath::Clamp(FRotator::NormalizeAxis(Eye.Rotation.Yaw-Heading),-48.,48.);
    // Keep the axle level when looking down at the route. Offset the
    // carrying hand further out for a full multicore drum.
    Frame=FRotator(0.,Heading-13.+Near*(Yaw-Heading-15.),0.).Quaternion();
    Grip.Axis=Frame.GetAxisX();
    Grip.Approach=-FVector::UpVector;
    Grip.Closure=.79;
    Grip.Weight=FMath::Max(.001,ExplorerSeat::Ease((PC->GetWorld()->GetTimeSeconds()-DrawTime)/.19));
    const double Low=ExplorerCrouch::Amount(Pawn);
    FVector Target=Shoulder+Pawn->GetActorQuat().RotateVector(
        FVector(24.,9.+.92*W.Rim,-32.+.32*W.Rim+14.*Low));
    if (Near>0.)
    {
        const double Pitch=FMath::Clamp(FRotator::NormalizeAxis(Eye.Rotation.Pitch),-48.+10.*Low,24.);
        const FQuat View=FRotator(Pitch,Yaw,0.).Quaternion();
        const FVector Lift=Neck+Shift.GetClampedToMaxSize(21.)+
            View.RotateVector(FVector(43.+.48*W.Rim,12.+.98*W.Rim,-12.-.46*W.Rim))+
            FVector::UpVector*ExplorerSpool::FSurface::Drop(W);
        Target=FMath::Lerp(Target,Lift,Near);
    }
    const FVector Offset=Grip.Approach*(PalmLength*.78)-Frame.GetAxisY()*2.35;
    const FVector Delta=Target-Offset-Shoulder;
    const double Distance=Delta.Size();
    if (!(Distance>1.) || !FMath::IsFinite(Distance)) return false;
    Grip.Centre=Shoulder+Delta*(FMath::Clamp(Distance,15.,ArmLength-2.)/Distance)+Offset;
    return true;
}

bool FExplorerSpoolRig::Place(const FTransform& Wrist,const FTransform& Mesh,const FVector& Centre,
                              const FQuat& Frame,const ExplorerInteraction::FHandle& Grip)
{
    const FVector Palm=Mesh.TransformPosition(Centre);
    const FTransform Axle(Frame,Palm-Frame.GetAxisZ()*ExplorerSpool::FSurface::Drop(W));
    const FTransform Relative=Axle.GetRelativeTransform(Wrist*Mesh);
    if (!Relative.IsValid()) return false;
    Handle->SetRelativeTransform(Relative);
    LastFit=GFrameCounter;
    if (!bShown)
    {
        Handle->SetVisibility(true);
        Drum->SetVisibility(true);
        bShown=true;
    }
    Connect(Axle);
    if (ExplorerRollProbe())
    {
        const auto& Eye=Driver->PlayerCameraManager->GetCameraCacheView();
        const FVector Screen=Eye.Rotation.UnrotateVector(Axle.GetLocation()-Eye.Location);
        double Gap=-1.;
        const auto* Tube=bEnd && Lead->IsVisible() ? Lead->GetProcMeshSection(0) : nullptr;
        constexpr int Count=ExplorerSpool::FSurface::Sides;
        if (Tube && Tube->ProcVertexBuffer.Num()>=Count)
        {
            FVector Sum=FVector::ZeroVector;
            for (int J=0;J<Count;++J) Sum+=Tube->ProcVertexBuffer.Last(J).Position;
            Gap=FVector::Dist(Axle.TransformPosition(Sum/double(Count)),Tail);
        }
        UE_LOG(LogTemp,Display,TEXT("SPOOL_HAND f=%llu run=%llu first=%d paid_cm=%.4f turns=%.7f layer_r=%.3f draw=%.4f palm_cm=%.4f anchored=%d gap_cm=%.4f view=%.3f,%.3f,%.3f"),
            GFrameCounter,Id,int32(CastChecked<AHorizonController>(Driver.Get())->FirstPersonWalk()),W.Stock-Remaining,
            W.Tip(W.Stock).Turns-W.Tip(Remaining).Turns,W.Tip(Remaining).R,Grip.Weight,FVector::Dist(Palm,Grip.Centre),
            int32(bEnd),Gap,Screen.X,Screen.Y,Screen.Z);
    }
    return true;
}

bool ExplorerSpool::Equip(APlayerController& PC,uint64 RunId,double RadiusCm,FLinearColor Jacket,double StockCm)
{
    if (!RunId || !FExplorerSpoolRig::Supported(PC)) return false;
    auto* Slot=FExplorerSpoolRig::Slot(PC);
    if (!Slot) return false;
    if (*Slot) return (*Slot)->Same(RunId) && (*Slot)->Bound(PC) && (*Slot)->Matches(RadiusCm,Jacket,StockCm);
    auto Fresh=MakeShared<FExplorerSpoolRig>();
    if (!Fresh->Attach(PC,RunId,RadiusCm,Jacket,StockCm)) return false;
    Slot=FExplorerSpoolRig::Slot(PC);
    if (!Slot || *Slot || !Fresh->Bound(PC) || !FExplorerSpoolRig::Supported(PC))
    {
        Fresh->Remove();
        return false;
    }
    *Slot=Fresh;
    return true;
}

bool ExplorerSpool::Ready(APlayerController& PC,uint64 RunId)
{
    const auto* Slot=FExplorerSpoolRig::Slot(PC);
    return Slot && *Slot && (*Slot)->Same(RunId) && (*Slot)->Bound(PC) &&
        (*Slot)->Presented() && FExplorerSpoolRig::Supported(PC);
}

bool ExplorerSpool::Feed(APlayerController& PC,uint64 RunId,double PaidCm,const FVector* EndWorldCm)
{
    auto* Slot=FExplorerSpoolRig::Slot(PC);
    if (!Slot || !*Slot || !(*Slot)->Same(RunId)) return false;
    if ((*Slot)->Bound(PC) && FExplorerSpoolRig::Supported(PC,false) && (*Slot)->Feed(PaidCm,EndWorldCm))
        return true;
    Stow(PC,RunId);
    return false;
}

void ExplorerSpool::Stow(APlayerController& PC,uint64 RunId)
{
    auto* Slot=FExplorerSpoolRig::Slot(PC);
    if (!Slot || !*Slot || (RunId && !(*Slot)->Same(RunId))) return;
    auto Old=MoveTemp(*Slot);
    Old->Remove();
}

#else
bool ExplorerSpool::Equip(APlayerController&,uint64,double,FLinearColor,double) {return false;}
bool ExplorerSpool::Ready(APlayerController&,uint64) {return false;}
bool ExplorerSpool::Feed(APlayerController&,uint64,double,const FVector*) {return false;}
void ExplorerSpool::Stow(APlayerController&,uint64) {}
#endif
