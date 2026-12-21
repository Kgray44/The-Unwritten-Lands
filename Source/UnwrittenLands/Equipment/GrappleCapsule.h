#pragma once
#include "GrappleTransfer.h"
#include "GrappleGround.h"
#include "../Tether/GroundEdge.h"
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
    bool Tree=false,Field=false;
    bool Resting=false;
    FVector StartNormal{},StartImpact{};
    bool StartSphere=false;
    struct FEdge
    {
        Tether::GroundEdge::Face From,To;
        Tether::GroundEdge::Crossing Path;
        FVector Origin;
        L::Stamp Stamp;
    };
    std::optional<FEdge> Edge;

    // Query the actual character floor. A cached floor can refer to the
    // last walking frame before the custom movement mode took over.
    bool WoodFloor(FVector& Normal,FVector& Impact,bool& Sphere) const
    {
        Sphere=false;
        auto* Land=GroundOwner.Get();
        auto* Surface=Land ? FGrappleGround::FloorMesh(*Land) : nullptr;
        if (!Land || !Land->HasAuthority() || (!Land->Ready && !Land->FirstValley) ||
            Land->GetWorld()!=Walker.GetWorld()) return false;
        FFindFloorResult Floor;
        Move.FindFloor(Walker.GetActorLocation(),Floor,false);
        const auto& Hit=Floor.HitResult;
        // The standing player may be on rock or a different registered
        // terrain section. Keep the exact generated-floor rule for clamps.
        auto* Base=Hit.GetComponent();
        if (!IsValid(Base) || !Base->IsRegistered() || !Base->IsQueryCollisionEnabled() ||
            Base->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block || Base->IsSimulatingPhysics() ||
            !Base->GetComponentVelocity().IsNearlyZero() || !IsValid(Hit.GetActor()) ||
            Hit.GetActor()->IsA<APawn>() || (!Field && (Base!=Surface || Hit.GetActor()!=Land))) return false;
        const double Gap=Floor.GetDistanceToFloor();
        if (!Floor.IsWalkableFloor() || !(Gap>=0. && Gap<=3.) || !Hit.IsValidBlockingHit() ||
            Hit.ImpactNormal.ContainsNaN() || !Hit.ImpactNormal.IsNormalized()) return false;
        Impact=Hit.ImpactPoint;
        if (Impact.ContainsNaN()) return false;
        Normal=FVector(Hit.ImpactNormal).GetSafeNormal();
        // A line fallback can mix an earlier sweep point with a new normal.
        Sphere=!Floor.bLineTrace && !Move.bUseFlatBaseForFloorChecks &&
            Hit.Normal.Equals(Normal,1.e-5);
        return Normal.Z>0.;
    }

    static FVector Vector(L::Point P) {return {P.X,P.Y,P.Z};}
    static L::Point Point(const FVector& P) {return {P.X,P.Y,P.Z};}
    // One physical query per side, only on a possible crease. A Chaos
    // ordinal is useful only if its actual triangle contains this contact.
    bool ReadFace(const FVector& At,const FVector& Normal,Tether::GroundEdge::Face& Out) const
    {
        auto* Land=GroundOwner.Get();
        auto* Mesh=Land ? FGrappleGround::FloorMesh(*Land) : nullptr;
        if (!IsValid(Mesh) || Mesh->GetNumSections()!=1 || !Mesh->IsRegistered() ||
            Mesh->GetOwner()!=Land || Mesh->GetWorld()!=Walker.GetWorld()) return false;
        const auto* S=Mesh->GetProcMeshSection(0);
        if (!S || !S->bEnableCollision) return false;
        FHitResult Hit;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(ReelEdge),true,&Walker);
        Q.bReturnFaceIndex=true;
        const FVector Height(0.,0.,4.);
        if (!Mesh->GetWorld()->LineTraceSingleByChannel(Hit,At+Height,At-Height,ECC_Visibility,Q) ||
            !Hit.IsValidBlockingHit() || Hit.GetActor()!=Land || Hit.GetComponent()!=Mesh ||
            !Hit.ImpactPoint.Equals(At,.01) || !Hit.ImpactNormal.Equals(Normal,1.e-5) ||
            Hit.FaceIndex<0 || Hit.FaceIndex>=S->ProcIndexBuffer.Num()/3) return false;
        Out.Surface=uint64(Mesh->GetUniqueID())+1;
        Out.Index=uint64(Hit.FaceIndex)+1;
        Out.Normal=Point(Normal);
        for (int32 I=0;I<3;++I)
        {
            const int32 K=int32(S->ProcIndexBuffer[3*Hit.FaceIndex+I]);
            if (!S->ProcVertexBuffer.IsValidIndex(K)) return false;
            Out.Keys[I]=uint64(K)+1;
            Out.Corners[I]=Point(Mesh->GetComponentTransform().TransformPosition(S->ProcVertexBuffer[K].Position));
        }
        return Out.Contains(Point(At),0.);
    }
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
        bool Complete=false,Committed=false,Candidate=false;
        FVector Start{},EndNormal{},EndImpact{};
        double Loss=0.,FirstCm=0.,SecondCm=0.;

        bool Sweep(USceneComponent& Part,const FVector& Centre,bool ExactLeg)
        {
            const FVector Here=Part.GetComponentLocation();
            const FVector Delta=Centre-Here;
            if (Delta.ContainsNaN()) return false;
            FHitResult Hit;
            Host.Move.MoveUpdatedComponent(Delta,Part.GetComponentQuat(),true,&Hit);
            if (Hit.bStartPenetrating || Hit.bBlockingHit ||
                (!Part.GetComponentLocation().Equals(Centre,1.e-6) &&
                 !(!ExactLeg && Delta.SizeSquared()<=SweepFloor*SweepFloor && Part.GetComponentLocation()==Here)))
            {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                if (FParse::Param(FCommandLine::Get(),TEXT("TetherReview")))
                    UE_LOG(LogTemp,Display,TEXT("REEL_SWEEP delta=%.10f achieved=%.10f miss=%.10f block=%d start=%d part=%s"),
                        Delta.Size(),(Part.GetComponentLocation()-Here).Size(),
                        (Part.GetComponentLocation()-Centre).Size(),int(Hit.bBlockingHit),
                        int(Hit.bStartPenetrating),*GetNameSafe(Hit.GetComponent()));
#endif
                return false;
            }
            return true;
        }

        bool OnFace(const Tether::GroundEdge::Face& Face,const FVector& Normal,const FVector& Impact) const
        {
            return Vector(Face.Normal).Equals(Normal,1.e-5) && Face.Contains(Point(Impact),0.);
        }
        FStep(FCapsuleOwner& Owner,const L::Proposal& P,L::Point Travel,L::Point Speed)
            :Host(Owner),Scope(Owner.Move.UpdatedComponent.Get(),EScopedUpdate::DeferredUpdates),
             FinalVelocity(Vector(Speed)),Debit(P.InputJ)
        {
            if (!Scope.IsDeferringUpdates() || !Host.Eligible() || !(Host.Joules>=Debit) ||
                !FMath::IsFinite(Host.Joules) || FinalVelocity.ContainsNaN()) return;
            auto* Capsule=Host.Walker.GetCapsuleComponent();
            Start=Capsule->GetComponentLocation();
            const FVector TargetMount=Vector(P.A.WorldCm)+Vector(Travel);
            const bool Joined=P.A.JoinImpactNs!=L::Point{};
            if (Joined!=Host.Edge.has_value()) return;
            if (Joined)
            {
                const auto& Proof=*Host.Edge;
                const FVector JoinMount=Vector(P.A.WorldCm)+Vector(P.A.JoinTravelM)*100.;
                const FVector JoinCentre=JoinMount-Host.MountOffset;
                FVector Normal{},Impact{};
                bool Sphere=false;
                if (Proof.Stamp!=P.Tag || !Proof.Origin.Equals(Start,1.e-6) ||
                    !Proof.Path.Fits(Proof.To,P) || !Host.WoodFloor(Normal,Impact,Sphere) || !Sphere ||
                    !OnFace(Proof.From,Normal,Impact) || !Sweep(*Capsule,JoinCentre,true) ||
                    !Host.WoodFloor(Normal,Impact,Sphere) || !Sphere ||
                    !(OnFace(Proof.From,Normal,Impact) || OnFace(Proof.To,Normal,Impact)) ||
                    !Host.Revalidate(Host.Walker,P.Tag,JoinMount,Host.Fixed) || !Host.Eligible()) return;
                Loss=P.ImpactJ;
                FirstCm=(JoinCentre-Start).Size();
                SecondCm=(TargetMount-JoinMount).Size();
            }
            const auto Target=TargetMount-Host.MountOffset;
            if (!Sweep(*Capsule,Target,Joined)) return;

            // No translated foot contact is proposed during slack take-up.
            // Re-sampling a different triangle at an identical point must
            // not discard an already checked stationary floor.
            const bool OnPlane=Host.Tree && P.A.GroundNs!=L::Point{};
            bool Sphere=false;
            const bool Found=OnPlane && Host.WoodFloor(EndNormal,EndImpact,Sphere);
            const bool Same=Found && EndNormal.Equals(Host.StartNormal,1.e-5) &&
                FMath::Abs((EndImpact-Host.StartImpact)|Host.StartNormal)<=.01;
            const bool Support=Joined ? Found && Sphere && OnFace(Host.Edge->To,EndNormal,EndImpact) : Same;
            const bool FloorOk=!OnPlane || (Support && FMath::Abs(FinalVelocity|EndNormal)<=1.e-5);
            Candidate=!Joined && !Host.Resting && Found && Sphere && Host.StartSphere &&
                !EndNormal.Equals(Host.StartNormal,1.e-5);
            Complete=FloorOk && Host.Revalidate(Host.Walker,P.Tag,TargetMount,Host.Fixed) &&
                Host.Eligible() && FMath::IsFinite(Host.Joules) && Host.Joules>=Debit;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            static const bool ReviewFloor=FParse::Param(FCommandLine::Get(),TEXT("WoodGripReview"));
            if (Host.Tree && ReviewFloor)
                UE_LOG(LogTemp,Display,TEXT("WOOD_FLOOR step=%llu rest=%d on=%d ok=%d start=%s end=%s groundNs=%.6f speed=%.5f"),
                    P.Tag.Step,int(Host.Resting),int(OnPlane),int(FloorOk),*Host.StartNormal.ToString(),
                    *EndNormal.ToString(),P.A.GroundNs.Size(),FinalVelocity.Size());
            if (!Complete && !Candidate && FParse::Param(FCommandLine::Get(),TEXT("TetherReview")))
                UE_LOG(LogTemp,Display,TEXT("REEL_PATH refused moved=%.9f"),(Target-Start).Size());
#endif
        }

        L::FloorJoin Crossing(const L::Frame& F,const L::Proposal& Trial)
        {
            if (!Candidate || Host.Edge || !Host.Eligible() || !Host.GroundOwner.IsValid()) return {};
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            static const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("WoodKeepCreaseStop"));
            if (Legacy) return {};
#endif
            auto* Body=Host.Walker.GetCapsuleComponent();
            if (!Body->GetUpVector().Equals(FVector::UpVector,1.e-6) ||
                !Host.Move.GetGravityDirection().Equals(-FVector::UpVector,1.e-6) ||
                !(Vector(Trial.A.WorldCm)-Host.MountOffset).Equals(Start,1.e-6)) return {};
            Tether::GroundEdge::Face Old{},Next{};
            if (!Host.ReadFace(Host.StartImpact,Host.StartNormal,Old) ||
                !Host.ReadFace(EndImpact,EndNormal,Next)) return {};
            const double R=Body->GetScaledCapsuleRadius();
            const auto Sphere=Start-FVector(0.,0.,Body->GetScaledCapsuleHalfHeight()-R);
            const auto Meet=Tether::GroundEdge::Find(Old,Next,Point(Sphere),R,F,Trial);
            if (!Meet) return {};
            Host.Edge=FEdge{Old,Next,*Meet,Start,Trial.Tag};
            return Meet->Split;
        }
        ~FStep() { if (!Committed) Scope.RevertMove(); }
        bool Exact() const { return Complete; }
        void Accept()
        {
            Host.Move.Velocity=FinalVelocity;
            Host.Joules-=Debit;
            Committed=true;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Host.Edge && FParse::Param(FCommandLine::Get(),TEXT("WoodGripReview")))
                UE_LOG(LogTemp,Display,TEXT("WOOD_JOIN step=%llu split=%.10f firstCm=%.6f secondCm=%.6f lossJ=%.8f debitJ=%.8f"),
                    Host.Edge->Stamp.Step,Host.Edge->Path.Split.Seconds,FirstCm,SecondCm,Loss,Debit);
#endif
        }
    };
    const L::End Fixed;
    const FVector MountOffset;
public:
    FCapsuleOwner(UCharacterMovementComponent& Movement,ACharacter& Body,double& ReservedJ,
        FCheck Check,const L::End& Anchor,FVector OffsetCm,AIsland* Terrain=nullptr,bool FieldHead=false)
        :Move(Movement),Walker(Body),Joules(ReservedJ),Revalidate(MoveTemp(Check)),
         GroundOwner(Terrain),Tree(Terrain!=nullptr),Field(FieldHead),Fixed(Anchor),MountOffset(OffsetCm) {}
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
            Edge.reset();
            if (WoodFloor(StartNormal,StartImpact,StartSphere))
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
