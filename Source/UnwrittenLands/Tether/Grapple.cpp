#include "Grapple.h"

#include "Shot.h"
#include "FieldThrower.h"
#include "Ratchet.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"

namespace Tether
{
namespace
{
Point Cm(FVector P) { return {P.X,P.Y,P.Z}; }
FVector Unreal(Point P) { return {P.X,P.Y,P.Z}; }

bool LocalOwner(const FFrame& F)
{
    return IsValid(F.Pawn) && F.Pawn->HasAuthority() && F.Pawn->IsLocallyControlled() &&
        IsValid(F.Pawn->GetWorld()) && F.Pawn->GetWorld()->GetNetMode()==NM_Standalone &&
        (F.WorldHi || F.WorldLo) && F.WorldRevision && F.Player && F.Generation;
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
    // FirstPersonWalk changes on the input edge, before Free Gaze brings
    // the eye in along the arm. Never put the muzzle on that distant arm.
    const FVector EyeOffset = F.Eye-F.Pawn->GetPawnViewLocation();
    const double Close = F.FirstPerson ? 1.-FMath::SmoothStep(40.,86.,EyeOffset.Size()) : 0.;
    const FVector NearTip = F.Eye + F.Aim.RotateVector({48.,10.5,-8.5});
    if (Close>=1.) F.Muzzle = NearTip;
    else if (F.BodyGrip)
    {
        // The paired pose follows these targets. No bone reads on this
        // path, including while the camera is travelling along the arm.
        const FVector Chest = F.Pawn->GetActorLocation()+FVector(0.,0.,F.Pawn->BaseEyeHeight-20.);
        const FVector Palm = Chest+F.Aim.RotateVector({26.,18.,0.});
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
    FShot Shot;
    FFieldThrower Prop;
    FRatchet Sound;
    FHitResult First;
    Line::Key Grant{};
    Id Player = 0;
    FTransform Pose;
    double Lift = 0.;
#if UE_BUILD_DEVELOPMENT
    const bool Review = FParse::Param(FCommandLine::Get(),TEXT("TetherReview"));
    const TCHAR* Refusal = nullptr;
#endif

    void Rejected(const TCHAR* Reason, const FHitResult& Hit) const
    {
#if UE_BUILD_DEVELOPMENT
        if (!Review) return;
        UE_LOG(LogTemp,Display,TEXT("TETHER_REFUSAL reason=%s actor=%s component=%s face=%d penetration=%d from=%s to=%s centre=%s impact=%s normal=%s approach=%.4f"),
            Reason,*GetNameSafe(Hit.GetActor()),*GetNameSafe(Hit.GetComponent()),Hit.FaceIndex,
            int(Hit.bStartPenetrating),*Hit.TraceStart.ToString(),*Hit.TraceEnd.ToString(),
            *Hit.Location.ToString(),*Hit.ImpactPoint.ToString(),*Hit.ImpactNormal.ToString(),
            -Shot.Facing.Dot(Cm(Hit.ImpactNormal)));
#endif
    }

    ~FDevice()
    {
        Shot.Reset();
        Sound.Clear();
        Prop.Clear();
    }

    bool Owns(const FFrame& F) const
    {
        return F.Pawn == Owner.Get() && F.Player == Player && Grant.WorldHi==F.WorldHi &&
            Grant.WorldLo==F.WorldLo && Grant.WorldRevision==F.WorldRevision &&
            Grant.Generation==F.Generation && ValidFrame(F);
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
        if (Owner->GetWorld()->LineTraceSingleByChannel(Hit,Unreal(Eye),Unreal(Far),ECC_Visibility,Query()))
            return Cm(Hit.ImpactPoint);
        return Far;
    }
    bool CastBall(FHitResult& Hit, Point A, Point B, double Radius) const
    {
        return Owner->GetWorld()->SweepSingleByChannel(Hit,Unreal(A),Unreal(B),FQuat::Identity,
            ECC_Visibility,FCollisionShape::MakeSphere(float(Radius)),Query());
    }
    bool Covered(Point Muzzle, double Radius) const
    {
        // A shoulder camera may be clear while the entire barrel protrudes
        // through cover. Start inside the pawn's collision capsule.
        const FVector Chest = Owner->GetActorLocation()+FVector(0,0,38);
        FHitResult Cover;
        if (!CastBall(Cover,Cm(Chest),Muzzle,Radius)) return false;
        Rejected(TEXT("muzzle"),Cover);
        return true;
    }
    bool Sweep(Point From, Point To, double Radius, FImpact& Impact)
    {
        if (!CastBall(First,From,To,Radius)) return false;
        Impact = {Cm(First.Location),Cm(First.ImpactPoint),Cm(First.ImpactNormal),!!First.bStartPenetrating};
        return true;
    }
    bool Resolve(End& Out)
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
        if (!ResolveHit(Owner.Get(),First,Seat)) return Reject(TEXT("support-declined"));
        if (!FMath::IsFinite(Seat.RatingN) || Seat.RatingN<=0. ||
            Seat.World.ContainsNaN() || Seat.Local.ContainsNaN() ||
            !Seat.World.Equals(First.ImpactPoint,1.)) return Reject(TEXT("support-read"));
#if UE_BUILD_DEVELOPMENT
        Refusal = TEXT("mount-or-route");
#endif
        Out = {Seat.Body,Seat.Component,Seat.Generation,Cm(Seat.Local),Cm(Seat.World)};
        return true;
    }
    bool ClearPath(Point A, Point B, bool Seated) const
    {
        FHitResult Hit;
        if (!CastBall(Hit,A,B,.52)) return true;
        // Accept only the terminal skin on the original support. A closer
        // face of the very same terrain mesh is still an obstruction.
        if ((Seated || Shot.Mode==EStage::Recall) && !Hit.bStartPenetrating &&
            Hit.GetComponent()==First.GetComponent() && (Cm(Hit.ImpactPoint)-B).Size()<=4.) return true;
        Rejected(Seated ? TEXT("seat-path") : Shot.Mode==EStage::Recall ?
            TEXT("return-path") : TEXT("flight-path"),Hit);
        return false;
    }

    bool Update(const FFrame& F, double Dt)
    {
#if UE_BUILD_DEVELOPMENT
        const uint64 Before = Shot.Serial;
        Refusal = nullptr;
#endif
        Shot.SetFocus(F.Focused);
        Lift = FMath::FInterpConstantTo(Lift, Shot.Up ? 1. : 0., Dt, 7.5);
        if (Shot.Pending) Lift = 1.;
        const double Low = 1.-Lift*Lift*(3.-2.*Lift);
        const FQuat Rotation = F.Aim*FRotator(-23.*Low,0.,-9.*Low).Quaternion();
        const FVector Grip = F.Muzzle+F.Aim.RotateVector(FFieldThrower::RightGrip);
        const FVector Tip = Grip-Rotation.RotateVector(FFieldThrower::RightGrip);
        Pose = FTransform(Rotation,Tip);
        if (Shot.Pending)
        {
            First = FHitResult();
            // A host-monotonic serial across equip lifetimes. The world
            // and equipment generation guard against a previous journey.
            static Id Sequence = 0;
            Grant.Line = ++Sequence;
            Shot.Launch(*this,Grant,{Player,Player,Grant.Generation,{},Cm(Tip)},Cm(F.Eye),
                Cm(F.Forward),F.Pawn->GetWorld()->GetGravityZ());
        }
        Shot.Advance(*this,Cm(Tip),Dt);
#if UE_BUILD_DEVELOPMENT
        if (Review && Before!=Shot.Serial &&
            (Shot.Cue==ECue::Glanced || Shot.Cue==ECue::Lost || Shot.Cue==ECue::Blocked))
        {
            if (First.bBlockingHit) Rejected(Refusal ? Refusal : TEXT("contact"),First);
            UE_LOG(LogTemp,Display,TEXT("TETHER_FAILED_SHOT cue=%d first=%d muzzle=%s head=%s view=%s forward=%s"),
                int(Shot.Cue),int(F.FirstPerson),*Tip.ToString(),*Unreal(Shot.Head).ToString(),
                *F.Eye.ToString(),*F.Forward.ToString());
        }
#endif
        if (Shot.Mode==EStage::Ready) First = FHitResult();
        Sound.Update(Shot.Cue,Shot.Serial,Dt);
        return Prop.Present(Pose,Shot.Read(),Unreal(Shot.Head),Unreal(Shot.Facing),Shot.Mode,Dt);
    }
};

FGrapple::FGrapple() = default;
FGrapple::~FGrapple() = default;

bool FGrapple::Equip(const FFrame& F, FResolve Resolve, UMaterialInterface* Material)
{
    if (Device || !Resolve || !ValidFrame(F) || !F.Focused || !IsValid(Material)) return false;
    auto* Root = F.Pawn->GetRootComponent();
    if (!IsValid(Root) || !Root->IsRegistered()) return false;
    auto D = MakeUnique<FDevice>();
    D->Owner = F.Pawn;
    D->ResolveHit = Resolve;
    D->Player = F.Player;
    D->Grant = {F.WorldHi,F.WorldLo,F.WorldRevision,0,F.Generation};
    if (!D->Prop.Build(Root,Material) || !D->Update(F,0.)) return false;
    D->Sound.Build(Root);
    Device = MoveTemp(D);
    return true;
}

void FGrapple::Tick(const FFrame& F, double Seconds)
{
    if (!Device) return;
    if (!Device->Owns(F) || !FMath::IsFinite(Seconds) || Seconds<0. ||
        !Device->Update(F,Seconds)) Clear();
}
void FGrapple::Raise(bool Up) { if (Device) Device->Shot.Raise(Up); }
bool FGrapple::Trigger(bool Down) { return Device && Device->Shot.Trigger(Down); }
void FGrapple::Release() { if (Device) Device->Shot.Release(); }
bool FGrapple::Stow()
{
    if (Loaded()) return false;
    Clear();
    return true;
}
void FGrapple::Clear() { Device.Reset(); }
bool FGrapple::Equipped() const { return !!Device; }
bool FGrapple::Raised() const { return Device && Device->Shot.Up; }
bool FGrapple::Loaded() const { return Device && Device->Shot.Loaded(); }
EStage FGrapple::Stage() const { return Device ? Device->Shot.Mode : EStage::Stowed; }
ECue FGrapple::LastCue() const { return Device ? Device->Shot.Cue : ECue::None; }
uint64 FGrapple::CueSerial() const { return Device ? Device->Shot.Serial : 0; }
double FGrapple::PaidMetres() const { return Device ? Device->Shot.Read().Current.PaidM : 0.; }
double FGrapple::SlackMetres() const { return Device ? Device->Shot.Read().SlackM : 0.; }
FVector FGrapple::HeadLocation() const { return Device ? Unreal(Device->Shot.Head) : FVector::ZeroVector; }
bool FGrapple::GripTargets(FVector& Left, FVector& Right) const
{
    if (!Device) return false;
    Left = Device->Pose.TransformPosition(FFieldThrower::LeftGrip);
    Right = Device->Pose.TransformPosition(FFieldThrower::RightGrip);
    return true;
}
}
