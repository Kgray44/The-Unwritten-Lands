#pragma once
#include "GrappleTransfer.h"
#include "GrappleGround.h"
#include "Components/CapsuleComponent.h"
#include "Engine/ScopedMovementUpdate.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace GrappleMovement
{
// A single substep in a movement-owned custom physics interval. This
// adapter never takes over Walking or Falling. No device tick calls it.
class FCapsuleOwner
{
public:
    using FCheck=TFunction<bool(ACharacter&,const L::Stamp&,const FVector&,const L::End&)>;
    static constexpr uint8 ReelMode=1;
private:
    UCharacterMovementComponent& Move;
    ACharacter& Walker;
    double& Joules;
    FCheck Revalidate;
    TWeakObjectPtr<AIsland> GroundOwner;
    bool Tree=false;
    bool Resting=false;
    FVector StartNormal{},StartImpact{};

    // Query the actual character floor. A cached floor can refer to the
    // last walking frame before the custom movement mode took over.
    bool WoodFloor(FVector& Normal,FVector& Impact) const
    {
        auto* Land=GroundOwner.Get();
        auto* Surface=Land ? FGrappleGround::FloorMesh(*Land) : nullptr;
        if (!Land || !Land->HasAuthority() || !Land->Ready || Land->GetWorld()!=Walker.GetWorld() ||
            !IsValid(Surface) || !Surface->IsRegistered() ||
            Surface->GetOwner()!=Land || Surface->IsSimulatingPhysics() ||
            !Surface->IsQueryCollisionEnabled() ||
            Surface->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block) return false;
        FFindFloorResult Floor;
        Move.FindFloor(Walker.GetActorLocation(),Floor,false);
        const auto& Hit=Floor.HitResult;
        const double Gap=Floor.GetDistanceToFloor();
        if (!Floor.IsWalkableFloor() || !(Gap>=0. && Gap<=3.) || !Hit.IsValidBlockingHit() ||
            Hit.GetComponent()!=Surface || Hit.GetActor()!=Land ||
            Hit.ImpactNormal.ContainsNaN() || !Hit.ImpactNormal.IsNormalized()) return false;
        Impact=Hit.ImpactPoint;
        if (Impact.ContainsNaN()) return false;
        Normal=FVector(Hit.ImpactNormal).GetSafeNormal();
        return Normal.Z>0.;
    }

    static FVector Vector(L::Point P) {return {P.X,P.Y,P.Z};}
    bool Eligible() const
    {
        return IsInGameThread() && Walker.HasAuthority() && Walker.GetNetMode()==NM_Standalone &&
            Walker.IsPlayerControlled() && !Walker.IsPlayingRootMotion() &&
            Move.MovementMode==MOVE_Custom && Move.CustomMovementMode==ReelMode &&
            IsValid(Walker.GetCapsuleComponent()) && Move.UpdatedComponent==Walker.GetCapsuleComponent() &&
            Walker.GetCharacterMovement()==&Move && Walker.GetCapsuleComponent()->IsQueryCollisionEnabled() &&
            !Walker.GetCapsuleComponent()->IsSimulatingPhysics() && Revalidate;
    }
    // UPrimitiveComponent skips swept deltas up to four KINDA_SMALL_NUMBER.
    // Keep the committed mount exact and sweep any outstanding displacement
    // with the next proposal. Never accumulate an unbounded position error.
    static constexpr double SweepFloor=4.*UE_KINDA_SMALL_NUMBER;
    struct FStep
    {
        FCapsuleOwner& Host;
        FScopedMovementUpdate Scope;
        FVector FinalVelocity;
        double Debit;
        bool Complete=false,Committed=false;
        FStep(FCapsuleOwner& Owner,const L::Proposal& P,L::Point Travel,L::Point Speed)
            :Host(Owner),Scope(Owner.Move.UpdatedComponent.Get(),EScopedUpdate::DeferredUpdates),
             FinalVelocity(Vector(Speed)),Debit(P.InputJ)
        {
            if (!Scope.IsDeferringUpdates() || !Host.Eligible() || !(Host.Joules>=Debit) ||
                !FMath::IsFinite(Host.Joules) || FinalVelocity.ContainsNaN()) return;
            auto* Capsule=Host.Walker.GetCapsuleComponent();
            const FVector Start=Capsule->GetComponentLocation();
            const FVector TargetMount=Vector(P.A.WorldCm)+Vector(Travel);
            const FVector Delta=TargetMount-(Start+Host.MountOffset);
            if (Delta.ContainsNaN()) return;
            FHitResult Hit;
            Host.Move.MoveUpdatedComponent(Delta,Capsule->GetComponentQuat(),true,&Hit);
            if (Hit.bStartPenetrating || Hit.bBlockingHit ||
                (!Capsule->GetComponentLocation().Equals(Start+Delta,1.e-6) &&
                 !(Delta.SizeSquared()<=SweepFloor*SweepFloor && Capsule->GetComponentLocation()==Start)))
            {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                if (FParse::Param(FCommandLine::Get(),TEXT("TetherReview")))
                    UE_LOG(LogTemp,Display,TEXT("REEL_SWEEP delta=%.10f achieved=%.10f miss=%.10f block=%d start=%d part=%s"),
                        Delta.Size(),(Capsule->GetComponentLocation()-Start).Size(),
                        (Capsule->GetComponentLocation()-Start-Delta).Size(),int(Hit.bBlockingHit),
                        int(Hit.bStartPenetrating),*GetNameSafe(Hit.GetComponent()));
#endif
                return;
            }
            // Recheck both the actual resolved anchor and final direct
            // path after the sweep while the movement can still roll back.
            // Keep a floor-supported step only if support is still real at
            // its swept endpoint. Loss or a crease cannot create a bridge.
            FVector EndNormal{},EndImpact{};
            const bool OnPlane=Host.Tree && (Host.Resting || P.A.GroundNs!=L::Point{});
            const bool FloorOk=!OnPlane || (Host.WoodFloor(EndNormal,EndImpact) &&
                FMath::Abs((EndImpact-Host.StartImpact)|Host.StartNormal)<=.01 &&
                EndNormal.Equals(Host.StartNormal,1.e-5) &&
                FMath::Abs(FinalVelocity|EndNormal)<=1.e-5);
            Complete=FloorOk && Host.Revalidate(Host.Walker,P.Tag,TargetMount,Host.Fixed) &&
                Host.Eligible() && FMath::IsFinite(Host.Joules) && Host.Joules>=Debit;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            static const bool ReviewFloor=FParse::Param(FCommandLine::Get(),TEXT("WoodGripReview"));
            if (Host.Tree && ReviewFloor)
                UE_LOG(LogTemp,Display,TEXT("WOOD_FLOOR step=%llu rest=%d on=%d ok=%d start=%s end=%s groundNs=%.6f speed=%.5f"),
                    P.Tag.Step,int(Host.Resting),int(OnPlane),int(FloorOk),*Host.StartNormal.ToString(),
                    *EndNormal.ToString(),P.A.GroundNs.Size(),FinalVelocity.Size());
            if (!Complete && FParse::Param(FCommandLine::Get(),TEXT("TetherReview")))
                UE_LOG(LogTemp,Display,TEXT("REEL_PATH refused moved=%.9f"),Delta.Size());
#endif
        }
        ~FStep() { if (!Committed) Scope.RevertMove(); }
        bool Exact() const { return Complete; }
        void Accept()
        {
            Host.Move.Velocity=FinalVelocity;
            Host.Joules-=Debit;
            Committed=true;
        }
    };
    const L::End Fixed;
    const FVector MountOffset;
public:
    FCapsuleOwner(UCharacterMovementComponent& Movement,ACharacter& Body,double& ReservedJ,
        FCheck Check,const L::End& Anchor,FVector OffsetCm,AIsland* Terrain=nullptr)
        :Move(Movement),Walker(Body),Joules(ReservedJ),Revalidate(MoveTemp(Check)),
         GroundOwner(Terrain),Tree(Terrain!=nullptr),Fixed(Anchor),MountOffset(OffsetCm) {}
    FStep Stage(const L::Proposal& P,L::Point Travel,L::Point Speed)
    {
        return FStep(*this,P,Travel,Speed);
    }

    // From a fresh support sample, never from camera position or hand IK.
    Outcome Advance(Transfer& Rig,L::Line& Rope,const Clearance& Seat,double Seconds)
    {
        if (!Eligible() || !FMath::IsFinite(Move.Mass) || Move.Mass<=0.f || !FMath::IsFinite(Joules) ||
            Joules<0. || L::Steps(Seconds)!=1) return Outcome::Invalid;
        const auto& State=Rope.Read().Current;
        const FVector V=Move.Velocity;
        const FVector Offset=Vector(State.A.WorldCm)-Walker.GetCapsuleComponent()->GetComponentLocation();
        L::Frame F;
        F.Tag=State.Tag;
        ++F.Tag.Step;
        F.A.Motion=L::Mobility::Free;
        F.A.Mount=State.A;
        F.A.InverseKg=1./Move.Mass;
        F.A.OffsetM={Offset.X*.01,Offset.Y*.01,Offset.Z*.01};
        F.A.VelocityMs={V.X*.01,V.Y*.01,V.Z*.01};
        F.A.AccelerationMs2={0.,0.,Move.GetGravityZ()*.01};
        if (Tree)
        {
            if (!GroundOwner.IsValid()) return Outcome::Invalid;
            StartNormal=FVector::ZeroVector;
            Resting=false;
            if (WoodFloor(StartNormal,StartImpact))
            {
                Resting=V.IsZero() && Rope.Read().SlackM>1.e-9;
                if (Resting) Transfer::RestOnFloor(F,Rope.Read(),true);
                else if (FMath::Abs(V|StartNormal)<=1.e-5)
                    F.GroundNormal={StartNormal.X,StartNormal.Y,StartNormal.Z};
            }
        }
        else if (V.IsZero() && Rope.Read().SlackM>1.e-9)
        {
            FFindFloorResult Floor;
            Move.FindFloor(Walker.GetActorLocation(),Floor,false);
            Transfer::RestOnFloor(F,Rope.Read(),Floor.IsWalkableFloor() &&
                Floor.GetDistanceToFloor()>=0. && Floor.GetDistanceToFloor()<=3. &&
                Floor.HitResult.GetComponent() && !Floor.HitResult.GetComponent()->IsSimulatingPhysics());
        }
        F.B.Motion=L::Mobility::Fixed;
        F.B.Mount=Fixed;
        F.Seconds=Seconds;
        F.AvailableJ=Joules;
        F.PathClear=(Offset-MountOffset).Size()<=SweepFloor+1.e-6 && Offset.SizeSquared()<=150.*150. &&
            Revalidate(Walker,F.Tag,Vector(State.A.WorldCm),Fixed);
        return Rig.Step(Rope,F,Seat,*this);
    }
};
}
