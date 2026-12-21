#pragma once
#include "GrappleCapsule.h"
#include "TimerManager.h"
#include "GrapplePier.h"
#include "GrappleIntent.h"
#include "../Tether/TreeGripScene.h"

namespace GrappleMovement
{
// Owned by one host shot. Movement is driven solely by the character's
// movement update. The camera callback can submit intent but cannot move it.
class FAscent
{
    TSharedPtr<FGrapplePier> Pier;
    TSharedPtr<Tether::TreeGrip::FAttachment> Grip;
    TWeakObjectPtr<ACharacter> Walker;
    TWeakObjectPtr<AIsland> Island;
    bool Field=false,Arrived=false,Stopped=false;
    bool StartedLift=false,JumpSpent=false;
    double LastRiseM=0.;
    double AssistJ=Travel::ChargeJ,StopM=0.;
    FHitResult Contact;
    Clearance Seat;
    Transfer Rig;
    FVector Offset{};
    L::End Mount{};
    double RadiusCm=0.;
    double RestFeet=0.;
    bool OwnsMode=false;
    bool Stepping=false,ReachedDeckEdge=false;
    DeckGesture ForwardIntent;
    bool Obstructed=false;
    double StepEnd=0.;
    static FVector Vector(L::Point P) { return {P.X,P.Y,P.Z}; }
    bool Path(ACharacter& Player,const L::Stamp& Tag,const FVector& A,const L::End& B,const L::State& Cable,
              const Ingenuity::Reel::Report& Parts,bool Proposed) const
    {
        Tether::FSupport Support;
        if (!OwnsMode || Walker.Get()!=&Player || Tag.Identity!=Rig.Read().Tag.Identity ||
            Tag.Route!=Rig.Read().Tag.Route || B!=Seat.Anchor ||
            !A.Equals(Player.GetActorLocation()+Offset,.001)) return false;
        if (Grip)
        {
            if (!Contact.GetComponent() || !Island.IsValid() || Contact.GetComponent()!=Island->WildwoodCarrier() ||
                Contact.Item<0 || Cable.Current.B!=B) return false;
            const L::Point Tip{A.X,A.Y,A.Z};
            if (Proposed ? !Grip->Proposed(Player,Contact,Parts,Cable,Tag,Tip) :
                !Grip->Path(Player,Contact,Parts,Cable,Tag,Tip)) return false;
            Support.World=Vector(B.WorldCm);
        }
        else if ((Field ? !FGrappleGround::Fixed(&Player,Contact,Support) :
                    (!Pier || !Pier->Resolve(Player,Contact,Support))) ||
            Support.Body!=B.Body || Support.Component!=B.Component || Support.Generation!=B.Generation ||
            Support.RatingN<Seat.ContinuousN || !Support.Local.Equals(Vector(B.LocalCm),.001) ||
            !Support.World.Equals(Vector(B.WorldCm),.001)) return false;
        FHitResult Hit;
        const FCollisionQueryParams Q(SCENE_QUERY_STAT(ReelSpan),true,&Player);
        const auto Sphere=FCollisionShape::MakeSphere(float(RadiusCm));
        auto* Scene=Player.GetWorld();
        if (Scene->SweepSingleByChannel(Hit,Player.GetActorLocation()+FVector(0,0,38),A,
            FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(3.f),Q)) return false;
        return !Scene->SweepSingleByChannel(Hit,A,Support.World,FQuat::Identity,ECC_Visibility,Sphere,Q) ||
            (Hit.IsValidBlockingHit() && Hit.GetComponent()==Contact.GetComponent() &&
                (!Cast<UInstancedStaticMeshComponent>(Hit.GetComponent()) || Contact.Item==Hit.Item) &&
                FVector::DistSquared(Hit.ImpactPoint,Support.World)<=(Field ? 16. : 4.));
    }
    // Only a nearby fixed, walkable crown can turn the catch into
    // a vault. A bare wall or trunk stays on the line at the top.
    bool Vault(ACharacter& Player,UCharacterMovementComponent& Move,bool Ground=false,double Margin=0.)
    {
        auto* Body=Player.GetCapsuleComponent();
        auto* Scene=Player.GetWorld();
        const auto Start=Player.GetActorLocation();
        const FVector Hook=Vector(Seat.Anchor.WorldCm);
        const auto Across=(Hook-Start).GetSafeNormal2D();
        const double Radius=Body->GetScaledCapsuleRadius();
        const double Half=Body->GetScaledCapsuleHalfHeight();
        // A low bite in the side of a tree or stone needs room for
        // the body on the near side. Never send the capsule through it.
        const bool Beside=Margin>0.;
        const FVector Top=Beside ? Hook-Across*(Radius+Margin) : Ground ? Hook : Hook+Across*(Radius+8.);
        const FVector Up=FVector::UpVector;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(FieldVault),false,&Player);
        FHitResult Bed;
        if (!Scene->LineTraceSingleByChannel(Bed,Top+Up*65.,Top-Up*(Beside ? 155. : 30.),ECC_Pawn,Q) ||
            !Bed.IsValidBlockingHit() || !Move.IsWalkable(Bed) || !Bed.GetComponent() ||
            (!Beside && (Bed.GetComponent()!=Contact.GetComponent() || Bed.Item!=Contact.Item)) ||
            (Beside && (!Bed.GetActor() || Bed.GetActor()->IsA<APawn>() || !Bed.GetComponent()->IsRegistered() ||
                !Bed.GetComponent()->IsQueryCollisionEnabled() || (Bed.GetComponent()->Mobility==EComponentMobility::Movable &&
                Bed.GetActor()!=Island.Get()))) ||
            Bed.GetComponent()->IsSimulatingPhysics() || !Bed.GetComponent()->GetComponentVelocity().IsNearlyZero())
            return false;
        const FVector End=FVector(Bed.ImpactPoint)+Up*(Half+(Beside ? 12. : 5.));
        const double Gravity=-Move.GetGravityZ();
        const double Run=(End-Start).Size2D();
        const auto Arc=Ground ? Travel::Landing(End.Z-Start.Z,Run,Gravity) : Travel::Ledge(End.Z-Start.Z,Gravity);
        if (!Arc.Valid() || (!Ground && Run>220.)) return false;
        for (const FVector& D:{FVector::ZeroVector,FVector(Radius,0,0),FVector(-Radius,0,0),
            FVector(0,Radius,0),FVector(0,-Radius,0)})
        {
            FHitResult Foot;
            if (!Scene->LineTraceSingleByChannel(Foot,End+D,End+D-Up*(Half+(Ground ? 48. : 15.)),ECC_Pawn,Q) ||
                !Move.IsWalkable(Foot) || Foot.GetComponent()!=Bed.GetComponent() || Foot.Item!=Bed.Item ||
                (Ground ? FMath::Abs((Foot.ImpactPoint-Bed.ImpactPoint)|Bed.ImpactNormal)>(Beside ? 9. : 5.) :
                 FMath::Abs(Foot.ImpactPoint.Z-Bed.ImpactPoint.Z)>4.)) return false;
        }
        const FVector Velocity=FVector(End.X-Start.X,End.Y-Start.Y,0.)/Arc.Seconds+Up*Arc.Up;
        const double Cost=.5*Move.Mass*Velocity.SizeSquared()*.0001;
        if (!(Cost<=AssistJ)) return false;
        FVector From=Start;
        for (int I=1;I<=24;++I)
        {
            const double T=Arc.Seconds*I/24.;
            const FVector To=Start+Velocity*T-Up*(.5*Gravity*T*T);
            if (Scene->SweepTestByChannel(From,To,FQuat::Identity,ECC_Pawn,Body->GetCollisionShape(),Q)) return false;
            From=To;
        }
        // Normal walking drag also applies in the air on Wren. Give the
        // checked launch a ballistic coast only until contact, interruption
        // or timeout. No position updates and no forced steering.
        const float Drag=Move.BrakingFrictionFactor;
        const float Deceleration=Move.BrakingDecelerationFalling;
        const double Until=Scene->GetTimeSeconds()+Arc.Seconds+.08;
        const TWeakObjectPtr<UCharacterMovementComponent> TravelMove(&Move);
        const TWeakObjectPtr<AController> Rider(Player.GetController());
        const TWeakObjectPtr<UWorld> WeakScene(Scene);
        auto Timer=MakeShared<FTimerHandle>();
        Scene->GetTimerManager().SetTimer(*Timer,[TravelMove,Rider,WeakScene,Until,Drag,Deceleration,Timer,Hook]()
        {
            auto* World=WeakScene.Get();
            auto* Now=TravelMove.Get();
            if (!World) return;
            if (Now && Now->IsFalling() && Rider.IsValid() &&
                Rider->GetPawn()==Now->GetOwner() && World->GetTimeSeconds()<Until) return;
            World->GetTimerManager().ClearTimer(*Timer);
            if (!Now) return;
            if (Now->BrakingFrictionFactor==0.f) Now->BrakingFrictionFactor=Drag;
            if (Now->BrakingDecelerationFalling==0.f) Now->BrakingDecelerationFalling=Deceleration;
            if (Now->GetOwner())
                UE_LOG(LogTemp,Display,TEXT("REEL_COAST_END walking=%d distance_cm=%.2f"),
                    int(Now->IsMovingOnGround()),(Now->GetOwner()->GetActorLocation()-Hook).Size2D());
        },.016f,true);
        if (!Timer->IsValid()) return false;
        Move.BrakingFrictionFactor=0.f;
        Move.BrakingDecelerationFalling=0.f;
        // Restore() hands the launch velocity to normal falling physics.
        AssistJ-=Cost;
        Move.Velocity=Velocity;
        UE_LOG(LogTemp,Display,TEXT("REEL_VAULT rise_cm=%.2f seconds=%.4f landing=%d run_cm=%.2f"),End.Z-Start.Z,Arc.Seconds,int(Ground),Run);
        return true;
    }
    static bool InMode(const UCharacterMovementComponent& Move)
    {
        return Move.MovementMode==MOVE_Custom && Move.CustomMovementMode==FCapsuleOwner::ReelMode;
    }
    bool CheckLanding(ACharacter& Player,UCharacterMovementComponent& Move)
    {
        auto* Body=Player.GetCapsuleComponent();
        const auto Start=Player.GetActorLocation();
        const auto Local=Start-Pier->Base;
        const double Reach=Pier->Edge-Local.X;
        if (Location(Player)!=Approach::AtLip) return false;
        // Require a reachable edge, swept headroom and independent dry
        // walkable support under the entire destination capsule.
        const double Radius=Body->GetScaledCapsuleRadius();
        const auto End=Start+FVector(Reach+Radius+5.,0,0);
        auto* Scene=Player.GetWorld();
        FCollisionQueryParams Q(SCENE_QUERY_STAT(ReelLanding),false,&Player);
        if (Scene->SweepTestByChannel(Start,End,FQuat::Identity,ECC_Pawn,Body->GetCollisionShape(),Q))
            return false;
        for (const FVector& D:{FVector::ZeroVector,FVector(Radius,0,0),FVector(-Radius,0,0),
            FVector(0,Radius,0),FVector(0,-Radius,0)})
        {
            FHitResult Floor;
            if (!Scene->LineTraceSingleByChannel(Floor,End+D,End+D-FVector(0,0,Body->GetScaledCapsuleHalfHeight()+40.),
                ECC_Pawn,Q) || Floor.GetComponent()!=Pier->Deck.Get() || !Move.IsWalkable(Floor)) return false;
        }
        StepEnd=End.X;
        return true;
    }

public:
    ~FAscent() { Restore(); }
    void Restore()
    {
        if (!OwnsMode) return;
        OwnsMode=false;
        auto* Body=Walker.Get();
        auto* Move=Body ? Body->GetCharacterMovement() : nullptr;
        if (Move && InMode(*Move)) Move->SetMovementMode(MOVE_Falling);
    }
    static bool WithinLiftGeometry(const ACharacter& Player,const L::State& Cable)
    {
        const FVector Tip=Vector(Cable.Current.A.WorldCm);
        const FVector Anchor=Vector(Cable.Current.B.WorldCm);
        return (Tip-Player.GetActorLocation()).Size()<=150. && (Anchor-Tip).GetSafeNormal().Z>=.94;
    }
    static bool WithinTreeReach(const ACharacter& Player,const L::State& Cable)
    {
        const auto Tip=Vector(Cable.Current.A.WorldCm);
        const auto Delta=Vector(Cable.Current.B.WorldCm)-Tip;
        return (Tip-Player.GetActorLocation()).Size()<=150. && Delta.Size()>=52.;
    }
    bool Start(ACharacter& Player,Tether::FGrapple& Tool,const TSharedPtr<FGrapplePier>& Site,const FReelRecord& Gear,
               const TSharedPtr<Tether::TreeGrip::FAttachment>& Tree,AIsland& Region)
    {
        Tether::FSupport Support;
        L::State Cable;
        auto* Move=Player.GetCharacterMovement();
        if (!Move || !Move->IsMovingOnGround() || Player.bIsCrouched ||
            !Tool.InspectSeat(Cable,Contact,Support) || Player.IsPlayingRootMotion()) return false;
        Walker=&Player;
        const auto& Shot=Cable.Current;
        Offset=Vector(Shot.A.WorldCm)-Player.GetActorLocation();
        if (Tree && Tree->Active())
        {
            Grip=Tree;
            Island=Cast<AIsland>(Contact.GetActor());
            if (!Island.IsValid() || !Tool.Assembly() || !WithinTreeReach(Player,Cable) ||
                !Grip->Path(Player,Contact,*Tool.Assembly(),Cable,Shot.Tag,Shot.A.WorldCm)) return false;
            Seat={Shot.B,Support.RatingN,Grip->Read().CatchNs,true};
        }
        else if (!Site || Contact.GetComponent()!=Site->Beam.Get())
        {
            if (Region.GetWorld()!=Player.GetWorld() || !Region.HasAuthority() ||
                !FGrappleGround::Fasten(&Player,Contact,Support) || Offset.Size()>150.) return false;
            Island=&Region;
            Field=true;
            Seat={Shot.B,Support.RatingN,Ingenuity::Reel::Field().Chassis.CatchNs,true};
        }
        else
        {
            if (!Move->Velocity.IsZero() || Gear.EnergyJ<=0. || !Site->Resolve(Player,Contact,Support) || !Site->Current(Player) ||
                !WithinLiftGeometry(Player,Cable)) return false;
            Pier=Site;
            Seat={Shot.B,Support.RatingN,450.,true};
        }
        RestFeet=Player.GetActorLocation().Z-Player.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-Base().Z;
        const auto* Parts=Tool.Assembly();
        const double Weight=Move->Mass*FMath::Abs(Move->GetGravityZ())*.01;
        if (!Parts || !FMath::IsFinite(Weight) || Weight<=0. ||
            Parts->Device!=Gear.Device || Parts->Revision!=Gear.Revision ||
            Shot.A.Component!=Gear.Device || Shot.A.Generation!=Gear.Revision || Shot.A.Body!=Gear.OwnerId ||
            Parts->AllowedN<=Weight || Parts->Motor.BrakeN<Weight ||
            Parts->Motor.BrakeN>Seat.ContinuousN || Parts->Motor.CatchLimitNs>Seat.CatchNs) return false;
        Mount=Shot.A;
        RadiusCm=Parts->DiameterM*50.;
        const auto Drive=Assisted() ? Travel::Boost(Parts->Motor) : Parts->Motor;
        if (!Tool.ClaimLine(Shot.Tag,[&](L::Line& C){return Rig.Begin(C,Drive,Seat,Assisted());})) return false;
        StopM=Drive.MinimumM;
        if (Assisted()) Move->StopMovementImmediately();
        Move->SetMovementMode(MOVE_Custom,FCapsuleOwner::ReelMode);
        OwnsMode=InMode(*Move);
        if (!OwnsMode) { Tool.Release(); return false; }
        UE_LOG(LogTemp,Display,TEXT("REEL_CLAIM offset=%s anchor=%s speed=%.4f min=%.4f brake=%.4f rest=%.5f"),
            *Offset.ToString(),*(Vector(Shot.B.WorldCm)-Base()).ToString(),
            Drive.FreeRadS*Drive.RadiusM,Drive.MinimumM,Drive.BrakeN,RestFeet);
        UE_LOG(LogTemp,Display,TEXT("REEL_START mass=%.3f paid=%.4f slack=%.4f reserve=%.2f"),
            Move->Mass,Shot.PaidM,Cable.SlackM,Assisted() ? AssistJ : Gear.EnergyJ);
        return true;
    }
    FVector Base() const {return Pier ? Pier->Base : Island.IsValid() ? Island->GetActorLocation() : FVector::ZeroVector;}
    bool Assisted() const {return Field || Grip.IsValid();}
    bool AtHook() const {return Arrived;}
    bool StoppedShort() const {return Stopped && !Arrived;}
    double Remaining() const {return AssistJ;}
    bool FieldPull() const { return Field; }
    bool FinishedStep() const {return ReachedDeckEdge;}
    Approach Location(ACharacter& Player) const
    {
        if (Grip || Field) return Approach::Wind;
        if (!Pier || !Player.GetCharacterMovement() || !Player.GetCapsuleComponent()) return Approach::Blocked;
        const auto P=Player.GetActorLocation()-Pier->Base;
        return Position(P.Z-Player.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-Pier->Height,
            Pier->Edge-P.X,P.Y,Player.GetCharacterMovement()->Velocity.Size());
    }
    Approach Guidance(ACharacter& Player) const
    {
        const auto Where=Location(Player);
        return Obstructed && Where==Approach::AtLip ? Approach::Blocked : Where;
    }
    bool OnEdge() const {return Stepping && OwnsMode;}
    void Brake() {ForwardIntent.Cancel(); Rig.Input(false,false,false);}
    bool Update(ACharacter& Player,Tether::FGrapple& Tool,double Dt,bool Focus,bool Wind,bool Lower,bool Forward,bool ForwardHeld,bool Jump,FReelRecord& Gear)
    {
        auto* Move=Player.GetCharacterMovement();
        if (Mount.Component!=Gear.Device || Mount.Generation!=Gear.Revision || Mount.Body!=Gear.OwnerId ||
            !OwnsMode || !Move || !InMode(*Move) || Walker.Get()!=&Player || !Tool.Assembly() ||
            ((Grip || Field) ? !Island.IsValid() : (!Pier || !Pier->Current(Player))) || !L::Steps(Dt) ||
            Player.IsPlayingRootMotion()) return false;
        if (Stepping)
        {
            // Hand-off only after an explicit foot placement. Support
            // the short horizontal step on the edge, never tow through it.
            const FVector Start=Player.GetActorLocation();
            const double Dx=FMath::Clamp(StepEnd-Start.X,0.,170.*Dt);
            FHitResult Hit;
            Move->MoveUpdatedComponent(FVector(Dx,0,0),Player.GetActorQuat(),true,&Hit);
            if (Hit.bBlockingHit || Hit.bStartPenetrating ||
                !Player.GetActorLocation().Equals(Start+FVector(Dx,0,0),.01)) return false;
            if (Player.GetActorLocation().X<StepEnd-.01) return true;
            ReachedDeckEdge=true;
            UE_LOG(LogTemp,Display,TEXT("REEL_STEP finished=1"));
            return false;
        }
        if (!Tool.Claimed()) return false;
        const auto Where=Location(Player);
        if (Where!=Approach::AtLip) Obstructed=false;
        if (Pier && ForwardIntent.Consume(Focus,Forward,ForwardHeld,Lower,Where))
        {
            if (CheckLanding(Player,*Move))
            {
                Tool.Release();
                Stepping=true;
                Move->Velocity=FVector::ZeroVector;
                UE_LOG(LogTemp,Display,TEXT("REEL_HANDOFF clear=1"));
                return true;
            }
            Obstructed=true;
            UE_LOG(LogTemp,Display,TEXT("REEL_HANDOFF clear=0"));
        }
        if (Lower && Focus) {Arrived=false; Stopped=false;}
        if (!Wind) Stopped=false;
        Rig.Input(Focus,Wind && !Arrived,Lower);
        Outcome Result=Outcome::Invalid;
        const auto PriorStep=Rig.Read().Tag.Step;
        static const bool Review=FParse::Param(FCommandLine::Get(),TEXT("TetherReview"));
        const bool Kept=Tool.WithLine(Rig.Read().Tag,[&](L::Line& C){
            const auto* Parts=Tool.Assembly();
            if (!Parts) return false;
            auto Check=[this,&C,Parts](ACharacter& P,const L::Stamp& Tag,const FVector& A,const L::End& B)
                {return Path(P,Tag,A,B,C.Read(),*Parts,true);};
            if (Assisted() && Focus && !Lower && !Arrived)
            {
                const auto& S=C.Read().Current;
                const FVector Ray=Vector(S.B.WorldCm)-Vector(S.A.WorldCm);
                const bool NewGround=Stopped && (LastRiseM==0. || LastRiseM-S.PaidM>.45);
                const bool Shallow=Ray.Size2D()>220. && FMath::Abs(Ray.Z)<.48*Ray.Size2D();
                const bool Auto=Wind && ((Shallow && !StartedLift) || (NewGround && Ray.Size2D()>105.));
                if ((Jump || Auto) && S.PaidM>StopM+.25)
                {
                    FFindFloorResult Floor;
                    Move->FindFloor(Player.GetActorLocation(),Floor,false);
                    const bool Feet=Floor.IsWalkableFloor() && Floor.GetDistanceToFloor()<=(Stopped ? 12. : 5.);
                    const bool Manual=Jump && (Feet || !JumpSpent);
                    const auto Start=Player.GetActorLocation();
                    const auto V=Move->Velocity;
                    const auto Kick=Travel::Lift({Ray.X,Ray.Y,Ray.Z},{V.X,V.Y,V.Z},
                        Manual ? FMath::Clamp(double(Move->JumpZVelocity),350.,560.) : 345.);
                    const FVector Add=Vector(Kick);
                    const double Cost=.00005*Move->Mass*Add.SizeSquared();
                    // Only launch from support automatically. A fresh Space
                    // press also allows one sideways kick while suspended.
                    if ((Manual || (Auto && Feet)) && Add.Z>1. && Cost>0. && Cost<=AssistJ &&
                        !Player.GetWorld()->SweepTestByChannel(Start,Start+Add.GetSafeNormal()*24.,
                            FQuat::Identity,ECC_Pawn,Player.GetCapsuleComponent()->GetCollisionShape(),
                            FCollisionQueryParams(SCENE_QUERY_STAT(ReelLift),false,&Player)) &&
                        Path(Player,S.Tag,Vector(S.A.WorldCm),S.B,C.Read(),*Parts,false))
                    {
                        Move->Velocity=V+Add;
                        AssistJ-=Cost;
                        Stopped=false;
                        StartedLift=true;
                        LastRiseM=S.PaidM;
                        if (Manual) JumpSpent=true;
                        UE_LOG(LogTemp,Display,TEXT("REEL_LIFT jump=%d floor=%d paid=%.3f vz=%.2f"),
                            int(Manual),int(Feet),S.PaidM,Move->Velocity.Z);
                    }
                }
            }
            // At a physical stop retain only a still valid, unobstructed
            // hold. No new motor proposal until the player changes input.
            if (Stopped)
            {
                const auto& S=C.Read().Current;
                return Path(Player,S.Tag,Vector(S.A.WorldCm),S.B,C.Read(),*Parts,false);
            }
            FCapsuleOwner Owner(*Move,Player,Assisted() ? AssistJ : Gear.EnergyJ,Check,Seat.Anchor,Offset,(Grip || Field) ? Island.Get() : nullptr,Field);
            int Calls=0;
            Result=Rig.Interval(Dt,[&](double H){
                const auto Status=Owner.Advance(Rig,C,Seat,H);
                if (Review)
                {
                    ++Calls;
                    const double Used=Rig.ConsumedSeconds();
                    if (Status!=Outcome::Accepted || Calls==48 || (Used<1.e-5 && Calls<=7))
                        UE_LOG(LogTemp,Display,TEXT("REEL_INTERVAL f=%llu pass=%d offered=%.12g used=%.12g status=%d paid=%.10f slack=%.10f rate=%.9f"),
                            GFrameCounter,Calls,H,Used,int(Status),C.Read().Current.PaidM,C.Read().SlackM,Rig.Read().RateRadS);
                }
                return Status;
            });
            // Only a clear, still-current line may retain the brake after
            // rejecting a partial capsule sweep. Retry with brake input.
            if (Result==Outcome::Blocked)
            {
                Brake();
                const auto& S=C.Read().Current;
                if (!Path(Player,S.Tag,Vector(S.A.WorldCm),S.B,C.Read(),*Parts,false)) return false;
                if (Assisted())
                {
                    // Never suspend on a slack rope. At solid contact
                    // discard inward momentum, not the accepted line.
                    if (C.Read().SlackM>.02) return false;
                    Move->Velocity=FVector::ZeroVector;
                    Stopped=true;
                    UE_LOG(LogTemp,Display,TEXT("REEL_STOP step=%llu paid=%.4f gap=%.4f"),
                        S.Tag.Step,S.PaidM,C.Read().SlackM);
                }
                return true;
            }
            return Result==Outcome::Accepted;
        });
        // A later sweep can block after one or more accepted substeps.
        if (Kept && Rig.Read().Tag.Step>PriorStep) Tool.Indicate(Rig.Read());
        const double Feet=Player.GetActorLocation().Z-Player.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-Base().Z;
        if (Review) UE_LOG(LogTemp,Display,TEXT("REEL_STEP kept=%d result=%d focus=%d wind=%d lower=%d feet=%.4f vz=%.4f paid=%.5f force=%.4f input=%.5f reserve=%.5f"),
            int(Kept),int(Result),int(Focus),int(Wind),int(Lower),Feet,Move->Velocity.Z,Tool.PaidMetres(),
            Rig.Read().TensionN,Rig.Read().InputJ,Assisted() ? AssistJ : Gear.EnergyJ);
        if (Assisted() && Kept && Wind && Focus && !Lower && !Arrived)
        {
            const FVector ToHook=Vector(Seat.Anchor.WorldCm)-Player.GetActorLocation();
            const double RemainingCm=(ToHook-Offset).Size();
            const bool Near=RemainingCm<=StopM*100.+4.;
            // When aiming down, the muzzle cannot touch the ground
            // without putting the capsule below it. Finish on our feet.
            if (Field && ToHook.Z<0. && ToHook.Size2D()<80.)
            {
                FFindFloorResult Floor;
                Move->FindFloor(Player.GetActorLocation(),Floor,false);
                if (Floor.IsWalkableFloor() && Floor.GetDistanceToFloor()<=4.)
                {
                    Move->Velocity=FVector::ZeroVector;
                    UE_LOG(LogTemp,Display,TEXT("REEL_ARRIVE ground=1 distance=%.3f"),ToHook.Size2D());
                    return false;
                }
            }
            // No forced placement. Return to normal falling only after
            // checking a supported target and all 24 capsule chords.
            if (Field && Stopped && Result==Outcome::Blocked && ToHook.Z<0. && Move->IsWalkable(Contact) &&
                Vault(Player,*Move,true)) return false;
            if (Field && Stopped && Result==Outcome::Blocked && ToHook.Z<90. &&
                ToHook.Size2D()>85. && ToHook.Size2D()<410.)
            {
                // Try the closest foothold first. Leave more space when
                // spread roots or sloping ground obstruct the last step.
                for (const double Margin:{12.,25.,39.})
                    if (Vault(Player,*Move,true,Margin)) return false;
            }
            if (Near || (Stopped && ToHook.Size2D()<(Field ? 95. : 155.) && FMath::Abs(ToHook.Z)<180.))
            {
                Arrived=true;
                UE_LOG(LogTemp,Display,TEXT("REEL_ARRIVE ground=0 gap=%.3f used=%.2f"),RemainingCm,Travel::ChargeJ-AssistJ);
                if (Field && Vault(Player,*Move)) return false;
            }
        }
        if (!Kept) UE_LOG(LogTemp,Display,TEXT("REEL_LOST status=%d step=%llu paid=%.4f"),
            int(Result),PriorStep,Tool.PaidMetres());
        return Kept;
    }
};
}
