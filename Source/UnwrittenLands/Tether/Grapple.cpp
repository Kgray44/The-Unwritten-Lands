#include "Grapple.h"

#include "Shot.h"
#include "FittedLine.h"
#include "FieldThrower.h"
#include "../Equipment/BodyMount.h"
#include "Ratchet.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Misc/App.h"
#include "TreeGripScene.h"

namespace Tether
{
namespace
{
Point Cm(FVector P) { return {P.X,P.Y,P.Z}; }
FVector Unreal(Point P) { return {P.X,P.Y,P.Z}; }

// Give the physical braid enough projected coverage to survive filtering.
// Pass the reference for 1 mm. The shared tube scales by actual diameter.
Line::MeshView LineView(const FFrame& F)
{
    const auto* PC = Cast<APlayerController>(F.Pawn->GetController());
    if (!PC || !IsValid(PC->PlayerCameraManager)) return {};
    int32 Width=0,Height=0;
    PC->GetViewportSize(Width,Height);
    const double Horizontal=PC->PlayerCameraManager->GetCameraCacheView().FOV;
    if (Width<=0 || Height<=0 || !(Horizontal>0. && Horizontal<179.)) return {};
    const double Half=FMath::DegreesToRadians(Horizontal*.5);
    return {Cm(F.Eye),Cm(F.Forward),1.6*FMath::Tan(Half)/Width,3.5};
}

bool LocalOwner(const FFrame& F)
{
    return IsValid(F.Pawn) && F.Pawn->HasAuthority() && F.Pawn->IsLocallyControlled() &&
        IsValid(F.Pawn->GetWorld()) && F.Pawn->GetWorld()->GetNetMode()==NM_Standalone &&
        (F.WorldHi || F.WorldLo) && F.WorldRevision && F.Player && F.Generation;
}

double EyeBlend(const FFrame& F)
{
    // FirstPersonWalk changes before the eye reaches the pawn.
    if (!F.FirstPerson) return 0.;
    const FVector EyeOffset = F.Eye-F.Pawn->GetPawnViewLocation();
    return 1.-FMath::SmoothStep(40.,86.,EyeOffset.Size());
}

bool ValidFrame(const FFrame& F)
{
    return LocalOwner(F) && !F.Eye.ContainsNaN() && !F.Muzzle.ContainsNaN() &&
        !F.Forward.ContainsNaN() && F.Forward.IsNormalized() && !F.Aim.ContainsNaN() &&
        F.Aim.IsNormalized() && (F.Aim.GetForwardVector() | F.Forward) > .999 &&
        (F.Muzzle-F.Pawn->GetActorLocation()).SizeSquared() < 180.*180. &&
        (F.Eye-F.Pawn->GetActorLocation()).SizeSquared() < 1500.*1500.;
}

}

bool FGrapple::Fit(FFrame& F)
{
    if (!LocalOwner(F) || F.Eye.ContainsNaN() || F.Forward.ContainsNaN() || !F.Forward.IsNormalized())
        return false;
    F.Aim = F.Forward.ToOrientationQuat();
    const double Close = EyeBlend(F);
    const FVector NearTip = F.Eye + F.Aim.RotateVector({48.,10.5,-8.5});
    if (Close>=1.) F.Muzzle = NearTip;
    else if (F.BodyGrip)
    {
        // The paired pose follows these targets. No bone reads on this
        // path, including while the camera is travelling along the arm.
        const FVector Rest(0.,0.,F.Pawn->BaseEyeHeight-ThrowerFit::ChestDrop);
        const auto* Walker=Cast<ACharacter>(F.Pawn);
        const FVector Chest=F.Pawn->GetActorTransform().TransformPosition(Walker?BodyMount::Point(*Walker,TEXT("spine_03"),Rest):Rest);
        const FVector Palm = Chest+F.Aim.RotateVector(Unreal(ThrowerFit::Palm));
        const FVector ShoulderTip = Palm-F.Aim.RotateVector(FFieldThrower::RightGrip);
        F.Muzzle = FMath::Lerp(ShoulderTip,NearTip,Close);
    }
    else
    {
        const auto* Walker = Cast<ACharacter>(F.Pawn);
        auto* Body = Walker ? Walker->GetMesh() : nullptr;
        static const FName Wrist(TEXT("hand_r")), Middle(TEXT("middle_01_r")),
            Index(TEXT("index_01_r")), Pinky(TEXT("pinky_01_r"));
        if (!IsValid(Body) || !Body->IsRegistered() || !Body->DoesSocketExist(Wrist)) return false;
        const FVector W = Body->GetSocketLocation(Wrist);
        FVector Palm = W;
        if (Body->DoesSocketExist(Middle) && Body->DoesSocketExist(Index) && Body->DoesSocketExist(Pinky))
        {
            const FVector Fingers = Body->GetSocketLocation(Middle)-W;
            const FVector Across = Body->GetSocketLocation(Pinky)-Body->GetSocketLocation(Index);
            if ((Fingers^Across).SizeSquared()>1.)
                Palm += FRotationMatrix::MakeFromZY(Fingers,Across).TransformVector(FVector(2.,0.,5.));
        }
        const FVector HandTip = Palm - F.Aim.RotateVector(FFieldThrower::RightGrip);
        F.Muzzle = FMath::Lerp(HandTip,NearTip,Close);
    }
    return ValidFrame(F);
}

struct FGrapple::FDevice
{
    TWeakObjectPtr<APawn> Owner;
    FResolve ResolveHit = nullptr;
    TSharedPtr<TreeGrip::FAttachment> Tree;
    FShot Shot;
    FFieldThrower Prop;
    FRatchet Sound;
    Line::Ledger Meter{};
    double ToothRad=0.;
    FHitResult First;
    Line::Key Grant{};
    Ingenuity::Reel::Report Installed{};
    Id Player = 0;
    FTransform Pose;
    bool PoseFromMount = false;
    std::optional<Point> MountOffset;
    double ImpactRatingN=0.;
    double Lift = 0.;
#if UE_BUILD_DEVELOPMENT
    const bool Review = FParse::Param(FCommandLine::Get(),TEXT("TetherReview"));
    const TCHAR* Refusal = nullptr;
    const bool ReviewSpan = Review && FApp::IsUnattended() &&
        FParse::Param(FCommandLine::Get(),TEXT("TetherSpanReview"));
    uint64 SpanSerial=0;
    double SeatTime=0.;
    FVector SeatView{};
    int Samples=0;

    // Inspect the actual displayed nodes at catch, after settling and on
    // the first substantial turn. Never supply these probes to the drive.
    void InspectSpan(const FFrame& F, double Dt, const Line::MeshView& View)
    {
        auto* Surface=First.GetComponent();
        if (Shot.Mode!=EStage::Seated || Shot.Claimed() || !IsValid(Surface)) return;
        if (SpanSerial!=Shot.Serial)
        {
            SpanSerial=Shot.Serial;
            SeatTime=0.;
            SeatView=F.Forward;
            Samples=0;
        }
        else SeatTime+=Dt;
        if (Samples>=3 || (Samples==1 && SeatTime<.4) ||
            (Samples==2 && (F.Forward|SeatView)>.88)) return;
        ++Samples;
        const auto& S=Shot.Read().Current;
        std::array<Point,13> Nodes{};
        if (!Prop.Strand.ReadNodes(S.Tag,Nodes))
        {
            UE_LOG(LogTemp,Display,TEXT("TETHER_SPAN seq=%llu sample=%d visible=0"),SpanSerial,Samples);
            return;
        }
        const auto Params=Query();
        int Found=0,Under=0,Obscured=0;
        const double Radius=Installed.DiameterM*50.;
        for (int I=1; I<12; ++I)
        {
            const auto P=Unreal(Nodes[I]);
            const FVector Top(P.X,P.Y,FMath::Max3(P.Z,S.A.WorldCm.Z,S.B.WorldCm.Z)+100.);
            FHitResult Floor,Block;
            const bool Sampled=Surface->LineTraceComponent(Floor,Top,P-FVector(0.,0.,250.),Params) &&
                Floor.IsValidBlockingHit() && Floor.ImpactNormal.Z>0.;
            const double Gap=Sampled ? P.Z-Floor.ImpactPoint.Z : 0.;
            const bool Hidden=Owner->GetWorld()->LineTraceSingleByChannel(Block,F.Eye,P,ECC_Visibility,Params) &&
                Block.Distance+.1<FVector::Distance(F.Eye,P);
            Found+=int(Sampled);
            Under+=int(Sampled && Gap<0.);
            Obscured+=int(Hidden);
            UE_LOG(LogTemp,Display,TEXT("TETHER_NODE i=%d world=%s surface=%d gapCm=%.3f obscured=%d drawRadiusCm=%.4f"),
                I,*P.ToString(),int(Sampled),Gap,int(Hidden),View.DrawRadius(Radius,Cm(F.Eye),Nodes[I]-Cm(F.Eye)));
        }
        UE_LOG(LogTemp,Display,TEXT("TETHER_SPAN seq=%llu sample=%d first=%d visible=1 t=%.4f found=%d under=%d obscured=%d paid=%.4f slack=%.4f pinA=%.5f pinB=%.5f"),
            SpanSerial,Samples,int(F.FirstPerson),SeatTime,Found,Under,Obscured,S.PaidM,Shot.Read().SlackM,
            (Nodes.front()-S.A.WorldCm).Size(),(Nodes.back()-S.B.WorldCm).Size());
    }
#endif

    void Rejected(const TCHAR* Reason, const FHitResult& Hit) const
    {
#if UE_BUILD_DEVELOPMENT
        if (!Review) return;
        UE_LOG(LogTemp,Display,TEXT("TETHER_REFUSAL reason=%s actor=%s component=%s face=%d penetration=%d from=%s to=%s centre=%s impact=%s normal=%s approach=%.4f item=%d"),
            Reason,*GetNameSafe(Hit.GetActor()),*GetNameSafe(Hit.GetComponent()),Hit.FaceIndex,
            int(Hit.bStartPenetrating),*Hit.TraceStart.ToString(),*Hit.TraceEnd.ToString(),
            *Hit.Location.ToString(),*Hit.ImpactPoint.ToString(),*Hit.ImpactNormal.ToString(),
            -Shot.Facing.Dot(Cm(Hit.ImpactNormal)),Hit.Item);
#endif
    }

    ~FDevice()
    {
        Shot.Reset();
        if (Tree) Tree->Clear();
        Sound.Clear();
        Prop.Clear();
    }

    bool Owns(const FFrame& F) const
    {
        return F.Pawn == Owner.Get() && F.Player == Player && Grant.WorldHi==F.WorldHi &&
            Grant.WorldLo==F.WorldLo && Grant.WorldRevision==F.WorldRevision &&
            Grant.Generation==F.Generation && ValidFrame(F) && FFittedLine::Ready(F.Assembly,F.Player) &&
            F.Assembly->Device==Installed.Device && F.Assembly->Revision==Installed.Revision;
    }

    FCollisionQueryParams Query() const
    {
        FCollisionQueryParams Params(SCENE_QUERY_STAT(TetherShot),true,Owner.Get());
        Params.bReturnFaceIndex = true;
        Params.bFindInitialOverlaps = true;
        return Params;
    }
    Point Sight(Point Eye, Point Far) const
    {
        FHitResult Hit;
        const bool Found=Owner->GetWorld()->LineTraceSingleByChannel(Hit,Unreal(Eye),Unreal(Far),ECC_Visibility,Query());
        if (Tree) Tree->Sight(Hit);
        return Found ? Cm(Hit.ImpactPoint) : Far;
    }
    bool CastBall(FHitResult& Hit, Point A, Point B, double Radius) const
    {
        return Owner->GetWorld()->SweepSingleByChannel(Hit,Unreal(A),Unreal(B),FQuat::Identity,
            ECC_Visibility,FCollisionShape::MakeSphere(float(Radius)),Query());
    }
    bool Covered(Point Muzzle, double Radius, bool Report=true) const
    {
        // A shoulder camera may be clear while the entire barrel protrudes
        // through cover. Start inside the pawn's collision capsule.
        const FVector Chest = Owner->GetActorLocation()+FVector(0,0,38);
        FHitResult Cover;
        if (!CastBall(Cover,Cm(Chest),Muzzle,Radius)) return false;
        if (Report) Rejected(TEXT("muzzle"),Cover);
        return true;
    }
    bool Sweep(Point From, Point To, double Radius, FImpact& Impact)
    {
        if (!CastBall(First,From,To,Radius)) return false;
        Impact = {Cm(First.Location),Cm(First.ImpactPoint),Cm(First.ImpactNormal),!!First.bStartPenetrating};
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (Review && FApp::IsUnattended() &&
            FParse::Param(FCommandLine::Get(),TEXT("TetherNaturalReview")))
        {
            auto* Island=Cast<AIsland>(First.GetActor());
            auto* Group=Cast<UInstancedStaticMeshComponent>(First.GetComponent());
            if (IsValid(Island) && IsValid(Group) && Owner.IsValid())
            {
                WildHold::FWitness Witness;
                WildHold::FReadback Report;
                const bool Found=WildHold::Inspect(*Owner.Get(),*Island,First,Witness,&Report);
                UE_LOG(LogTemp,Display,TEXT("TETHER_NATURAL stage=%s witness=%d mesh=%s item=%d face=%d form=%u localZ=%.4f radialError=%.4f pawnItem=%d gap=%.4f"),
                    Report.Stage,int(Found),*GetNameSafe(Group->GetStaticMesh()),First.Item,First.FaceIndex,
                    Report.Form,Report.Height,Report.RadiusError,Report.PhysicalItem,Report.ImpactGap);
                if (Found && FParse::Param(FCommandLine::Get(),TEXT("WoodGripReview")))
                    UE_LOG(LogTemp,Display,TEXT("WOOD_HIT stem=%llu item=%d form=%u height=%.4f"),
                        Witness.Stem,First.Item,Witness.Form,Witness.Local.Z*Witness.Pose.GetScale3D().Z);
            }
        }
#endif
        return true;
    }
    bool GripSelected() const { return Tree && Tree->Active(); }
    bool Resolve(End& Out, FSupport* Info = nullptr)
    {
        FSupport Seat;
        auto Reject=[&](const TCHAR* Reason)
        {
#if UE_BUILD_DEVELOPMENT
            Refusal = Reason;
#endif
            return false;
        };
        if (!First.IsValidBlockingHit() || !IsValid(First.GetComponent())) return Reject(TEXT("support-lost"));
        if (Tree && Tree->Active())
        {
            if (!Owner.IsValid() || !Tree->Resolve(*Owner.Get(),First,Installed,Grant,
                Shot.Mode==EStage::Flight,Seat))
            {
                // Try the field head on the very same first hit, only before
                // a clamp starts closing. Never exchange a seated mount.
                if (Shot.Mode!=EStage::Flight || !ResolveHit(Owner.Get(),First,Seat))
                    return Reject(TEXT("tree-grip"));
                Tree->Sight(FHitResult{});
            }
        }
        else if (!ResolveHit(Owner.Get(),First,Seat)) return Reject(TEXT("support-declined"));
        if (!FMath::IsFinite(Seat.RatingN) || Seat.RatingN<=0. ||
            Seat.World.ContainsNaN() || Seat.Local.ContainsNaN() ||
            !Seat.World.Equals(First.ImpactPoint,1.)) return Reject(TEXT("support-read"));
#if UE_BUILD_DEVELOPMENT
        Refusal = TEXT("mount-or-route");
#endif
        Out = {Seat.Body,Seat.Component,Seat.Generation,Cm(Seat.Local),Cm(Seat.World)};
        if (Shot.Mode==EStage::Flight) ImpactRatingN=Seat.RatingN;
        if (Info) *Info = Seat;
        return true;
    }
    bool ClearPath(Point A, Point B, bool Seated) const
    {
        FHitResult Hit;
        if (!CastBall(Hit,A,B,Installed.DiameterM*50.)) return true;
        // Accept only the terminal skin on the original support. A closer
        // face of the very same terrain mesh is still an obstruction.
        auto* Support=First.GetComponent();
        if ((Seated || Shot.Mode==EStage::Recall) && Hit.IsValidBlockingHit() &&
            IsValid(Support) && Hit.GetComponent()==Support && (Cm(Hit.ImpactPoint)-B).Size()<=4.)
        {
            // Woodland trunks and rocks can share one component across
            // thousands of instances. A neighbouring item is a blocker.
            const auto* Batch=Cast<UInstancedStaticMeshComponent>(Support);
            if (!Batch || (First.Item>=0 && First.Item<Batch->GetInstanceCount() &&
                Hit.Item==First.Item)) return true;
        }
        Rejected(Seated ? TEXT("seat-path") : Shot.Mode==EStage::Recall ?
            TEXT("return-path") : TEXT("flight-path"),Hit);
        return false;
    }

    bool LocalSeat() const
    {
        auto* Pawn = Owner.Get();
        return Pawn && Pawn->HasAuthority() && Pawn->IsLocallyControlled() &&
            IsValid(Pawn->GetWorld()) && Pawn->GetWorld()->GetNetMode()==NM_Standalone &&
            Shot.Mode==EStage::Seated && Shot.Read().Mode==Line::Phase::Latched &&
            Shot.Read().Current.Tag.Identity==Grant;
    }

    bool ReadSeat(FSupport& Support)
    {
        if (!LocalSeat() || (Tree && Tree->Active() && Tree->Stage()!=TreeGrip::EGrip::Locked)) return false;
        const auto& S = Shot.Read().Current;
        End Check{};
        return Resolve(Check,&Support) && Check==S.B && ClearPath(S.A.WorldCm,S.B.WorldCm,true);
    }

    bool Update(const FFrame& F, double Dt)
    {
#if UE_BUILD_DEVELOPMENT
        const uint64 Before = Shot.Serial;
        Refusal = nullptr;
#endif
        Shot.ApplyInput(F.Hands,F.Focused);
        if (MountOffset && (Shot.Mode==EStage::Seated || Shot.Mode==EStage::Recall))
        {
            // Looking down or changing view must not consume slack between
            // a rated catch and the next press. Body motion still counts.
            const FVector Tip = Shot.Claimed() ? Unreal(Shot.Read().Current.A.WorldCm) :
                F.Pawn->GetActorLocation()+Unreal(*MountOffset);
            Pose.SetLocation(Tip);
            // Advance can dock the head and retire the mount this tick.
            // The displayed thrower keeps this rotation until the next fit.
            PoseFromMount=true;
            if (Tree && Shot.Mode==EStage::Recall && Tree->Retracting())
                Shot.OpenGrip(*this,Cm(Tip));
            else if (!Shot.Claimed())
                Shot.Advance(*this,Cm(Tip),Dt);
        }
        else UpdateFreePose(F,Dt);
        if (Tree)
        {
            if (!Tree->Tick(*F.Pawn,Shot,Dt)) return false;
            for (auto& Claw:Prop.Claws)
            {
                if (!Claw.IsValid()) return false;
                if (Claw->IsVisible()==Tree->Active()) Claw->SetVisibility(!Tree->Active());
            }
        }
#if UE_BUILD_DEVELOPMENT
        if (Review && Before!=Shot.Serial &&
            (Shot.Cue==ECue::Glanced || Shot.Cue==ECue::Lost || Shot.Cue==ECue::Blocked))
        {
            if (First.bBlockingHit) Rejected(Refusal ? Refusal : TEXT("contact"),First);
            UE_LOG(LogTemp,Display,TEXT("TETHER_FAILED_SHOT cue=%d first=%d muzzle=%s head=%s view=%s forward=%s"),
                int(Shot.Cue),int(F.FirstPerson),*Pose.GetLocation().ToString(),*Unreal(Shot.Head).ToString(),
                *F.Eye.ToString(),*F.Forward.ToString());
        }
#endif
        if (Shot.Mode==EStage::Ready)
        {
            First = FHitResult();
            MountOffset.reset();
            ImpactRatingN=0.;
        }
        Sound.Update(Shot.Cue,Shot.Serial,Dt);
        const auto View=Shot.Mode==EStage::Ready ? Line::MeshView{} : LineView(F);
        const bool Current=Shot.Claimed() && Meter.Tag==Shot.Read().Current.Tag;
        const bool Running=Current && (Meter.Status==Line::Response::Winding ||
            Meter.Status==Line::Response::Lowering);
        const bool Shown=Prop.Present(Pose,Shot.Read(),Unreal(Shot.Head),Unreal(Shot.Facing),Shot.Mode,Dt,View,
            Current ? Meter.LoadFraction : 0.,Running);
#if UE_BUILD_DEVELOPMENT
        if (ReviewSpan && Shown) InspectSpan(F,Dt,View);
#endif
        return Shown;
    }

    void UpdateFreePose(const FFrame& F, double Dt)
    {
        Lift = FMath::FInterpConstantTo(Lift, Shot.Up ? 1. : 0., Dt, ThrowerFit::RaiseRate);
        if (Shot.Pending) Lift = 1.;
        const double Low = 1.-ThrowerFit::Ease(Lift);
        FQuat Rotation = F.Aim*FRotator(ThrowerFit::LowerPitch*Low,0.,ThrowerFit::LowerRoll*Low).Quaternion();
        // The lowered tool rides with the animated chest; the fully raised
        // aiming/launch frame stays exact and independent of walk sway.
        if(F.BodyGrip&&Low>0.)if(const auto* Walker=Cast<ACharacter>(F.Pawn)){
            FTransform Torso;if(BodyMount::Delta(*Walker,TEXT("spine_03"),Torso)){
                const FQuat Actor=Walker->GetActorQuat();const FQuat WorldDelta=Actor*Torso.GetRotation()*Actor.Inverse();
                Rotation=FQuat::Slerp(FQuat::Identity,WorldDelta,Low*(1.-EyeBlend(F)))*Rotation;
            }
        }
        FVector Grip = F.Muzzle+F.Aim.RotateVector(FFieldThrower::RightGrip);
        if (F.BodyGrip && F.Forward.Z>ThrowerFit::StartZ)
        {
            const FVector Ahead = F.Aim.GetAxisY() ^ FVector::UpVector;
            Grip += Unreal(ThrowerFit::Brace(Cm(F.Forward),Cm(Ahead),EyeBlend(F),Low,Shot.Mode==EStage::Flight));
        }
        const FVector Tip = Grip-Rotation.RotateVector(FFieldThrower::RightGrip);
        Pose = FTransform(Rotation,Tip);
        PoseFromMount=false;
        if (Shot.Pending)
        {
            First = FHitResult();
            // A host-monotonic serial across equip lifetimes. The world
            // and equipment generation guard against a previous journey.
            static Id Sequence = 0;
            Grant.Line = ++Sequence;
            // Keep the equipment generation on the shot key. Both the
            // shot and every drive frame retain this exact device mount.
            Shot.Launch(*this,Grant,FFittedLine::Mount(Installed,Player,Cm(Tip)),Cm(F.Eye),
                Cm(F.Forward),F.Pawn->GetWorld()->GetGravityZ(),Installed.ReachM);
        }
        const bool Flying=Shot.Mode==EStage::Flight;
        Shot.Advance(*this,Cm(Tip),Dt,Tree && Tree->Active());
        if (Flying && Shot.Mode==EStage::Seated)
            MountOffset=FFittedLine::CatchOffset(Installed,ImpactRatingN,
                Shot.Read().Current.A.WorldCm,Cm(F.Pawn->GetActorLocation()));
    }
};

FGrapple::FGrapple() = default;
FGrapple::~FGrapple() { Clear(); }

bool FGrapple::Equip(const FFrame& F, FResolve Resolve, UMaterialInterface* Material)
{
    if (Device || !Resolve || F.Hands!=EHandUse::Grapple || !ValidFrame(F) || !F.Focused || !IsValid(Material) ||
        !FFittedLine::Ready(F.Assembly,F.Player))
        return false;
    auto* Root = F.Pawn->GetRootComponent();
    if (!IsValid(Root) || !Root->IsRegistered()) return false;
    auto D = MakeShared<FDevice>();
    D->Owner = F.Pawn;
    D->ResolveHit = Resolve;
    D->Player = F.Player;
    D->Installed = *F.Assembly;
    D->Grant = {F.WorldHi,F.WorldLo,F.WorldRevision,0,F.Generation};
    if (!D->Prop.Build(Root,Material,D->Installed) || !D->Update(F,0.)) return false;
    D->Sound.Build(Root);
    Device = MoveTemp(D);
    return true;
}

bool FGrapple::FitTreeGrip(const TSharedPtr<TreeGrip::FAttachment>& Grip)
{
    if (!IsInGameThread() || !Grip || !Device || Device->Tree || Device->Shot.Mode!=EStage::Ready ||
        Device->Shot.Pending || Device->Shot.Held || !Device->Prop.Valid() ||
        !Grip->Install(Device->Installed,Device->Prop.Nose.Get(),Device->Prop.Finish.Get())) return false;
    Device->Tree=Grip;
    return true;
}

void FGrapple::Tick(const FFrame& F, double Seconds)
{
    if (!Device) return;
    if (!Device->Owns(F) || !FMath::IsFinite(Seconds) || Seconds<0.) { Clear(); return; }
    const auto Held=Device;
    if (!Held->Shot.InUse() && !Held->Update(F,Seconds) && Device==Held) Clear();
}
void FGrapple::Raise(bool Up) { if (Device) Device->Shot.Raise(Up); }
bool FGrapple::Trigger(bool Down) { return Device && Device->Shot.Trigger(Down); }
bool FGrapple::Handoff(EHandUse Use)
{
    return Device ? Device->Shot.Handoff(Use) : OtherHandUse(Use);
}
void FGrapple::Release() { if (Device) Device->Shot.Release(); }
bool FGrapple::Stow()
{
    if (Loaded()) return false;
    Clear();
    return true;
}
void FGrapple::Clear()
{
    if (Device && Device->Shot.InUse()) Device->Shot.Release(ECue::Lost);
    Device.Reset();
}
bool FGrapple::Equipped() const { return !!Device; }
bool FGrapple::Raised() const { return Device && Device->Shot.Up; }
bool FGrapple::Loaded() const { return Device && Device->Shot.Loaded(); }
EStage FGrapple::Stage() const
{
    if (!Device) return EStage::Stowed;
    // Keep the original press pending through closure. The attachment
    // becomes available to the controller and cues only after locking.
    if (Device->Tree && Device->Tree->Active() && Device->Shot.Mode==EStage::Seated &&
        Device->Tree->Stage()!=TreeGrip::EGrip::Locked) return EStage::Flight;
    return Device->Shot.Mode;
}
ECue FGrapple::LastCue() const { return Device ? Device->Shot.Cue : ECue::None; }
uint64 FGrapple::CueSerial() const { return Device ? Device->Shot.Serial : 0; }
double FGrapple::PaidMetres() const { return Device ? Device->Shot.Read().Current.PaidM : 0.; }
double FGrapple::SlackMetres() const { return Device ? Device->Shot.Read().SlackM : 0.; }
FVector FGrapple::HeadLocation() const { return Device ? Unreal(Device->Shot.Head) : FVector::ZeroVector; }
bool FGrapple::MuzzleClear() const
{
    return Device && Device->Owner.IsValid() && Device->Owner->GetWorld() &&
        !Device->Covered(Device->Shot.Head,FShot::RadiusCm,false);
}
bool FGrapple::GripTargets(FVector& Left, FVector& Right, TOptional<FQuat>& Retained) const
{
    Retained.Reset();
    if (!Device) return false;
    Left = Device->Pose.TransformPosition(FFieldThrower::LeftGrip);
    Right = Device->Pose.TransformPosition(FFieldThrower::RightGrip);
    // MountOffset covers the catch itself, before the first mounted update.
    if (Device->MountOffset || Device->PoseFromMount)
        Retained=Device->Pose.GetRotation();
    return true;
}

bool FGrapple::InspectSeat(Line::State& Out, FHitResult& First, FSupport& Seat) const
{
    Out = {};
    First = FHitResult();
    Seat = {};
    FSupport Current;
    if (!IsInGameThread()) return false;
    const auto Held=Device;
    if (!Held || !Held->ReadSeat(Current) || Device!=Held) return false;
    Out = Held->Shot.Read();
    First = Held->First;
    Seat = Current;
    return true;
}

bool FGrapple::ClaimLine(const Line::Stamp& Expected, FLineUse Begin)
{
    if (!IsInGameThread() || !Device) return false;
    const auto Held = Device;
    FSupport Current;
    if (Held->Shot.InUse() || Held->Shot.Claimed() || Held->Shot.Read().Current.Tag!=Expected ||
        !Held->ReadSeat(Current) || Device!=Held) return false;
    const FVector Tip = Unreal(Held->Shot.Read().Current.A.WorldCm);
    const FVector Offset = Tip-Held->Owner->GetActorLocation();
    if (Offset.ContainsNaN() || Offset.SizeSquared()>150.*150. ||
        !Held->Shot.ClaimLine(Expected,Begin)) return false;
    Held->MountOffset = Cm(Offset);
    Held->Meter={};
    Held->Meter.Tag=Expected;
    Held->ToothRad=0.;
    Held->Pose.SetLocation(Tip);
    return true;
}

bool FGrapple::WithLine(const Line::Stamp& Expected, FLineUse Use)
{
    if (!IsInGameThread() || !Device) return false;
    // Deferred overlaps can clear the host from within the movement call.
    // Keep only this device alive until the borrow ends. Never reacquire it.
    const auto Held = Device;
    if (!Held->Shot.Claimed() || Held->Shot.InUse() || Held->Shot.Read().Current.Tag!=Expected) return false;
    if (!Held->LocalSeat()) { Held->Shot.Release(ECue::Lost); return false; }
    const bool Kept = Held->Shot.WithLine(Expected,Use);
    if (Held->Shot.Mode!=EStage::Ready)
        Held->Pose.SetLocation(Unreal(Held->Shot.Read().Current.A.WorldCm));
    return Kept;
}

void FGrapple::Indicate(const Line::Ledger& Accepted)
{
    using Response=Line::Response;
    if (!IsInGameThread() || !Device || Device->Shot.InUse() || !Device->Shot.Claimed() ||
        Device->Shot.Read().Current.Tag!=Accepted.Tag || Accepted.Tag.Step<=Device->Meter.Tag.Step ||
        !(Accepted.LoadFraction>=0. && Accepted.LoadFraction<=1.) ||
        !FMath::IsFinite(Accepted.PhaseRad) || !FMath::IsFinite(Accepted.RateRadS)) return;
    auto Moving=[](Response State){return State==Response::Winding || State==Response::Lowering;};
    const auto& Last=Device->Meter;
    // A single game frame can contain several accepted substeps. Use
    // integrated travel, never requested speed or input duration.
    constexpr double Tooth=2.*UE_DOUBLE_PI/12.;
    Device->ToothRad+=FMath::Abs(Accepted.PhaseRad-Last.PhaseRad);
    const bool Stop=!Moving(Accepted.Status) && (Moving(Last.Status) ||
        (Accepted.Status==Response::Stalled && Last.Status!=Response::Stalled));
    if (Stop || (Moving(Accepted.Status) && Device->ToothRad>=Tooth))
    {
        const double Rate=FMath::Min(1.,FMath::Abs(Accepted.RateRadS)/Device->Installed.Motor.FreeRadS);
        Device->Sound.Pulse(.82+.38*Rate-.18*Accepted.LoadFraction,Accepted.LoadFraction,Stop);
        Device->ToothRad=FMath::Fmod(Device->ToothRad,Tooth);
    }
    Device->Meter=Accepted;
}

bool FGrapple::Claimed() const { return Device && Device->Shot.Claimed(); }
const Ingenuity::Reel::Report* FGrapple::Assembly() const
{
    return Device ? &Device->Installed : nullptr;
}
bool FGrapple::JointPose(const Ingenuity::Reel::Mount& Mount, FTransform& World) const
{
    FTransform Local;
    if (!Device || !Device->Prop.Valid() || !FReelWorks::Seat(Device->Installed,Mount,Local)) return false;
    World=Mount.Place==Ingenuity::Reel::Socket::Head ?
        Device->Prop.Nose->GetComponentTransform() : Local*Device->Pose;
    return true;
}
}
