#include "../Horizon.h"
#include "GrappleGround.h"
#include "ReelStorage.h"
#include "../UI/WayfinderII/GrappleHint.h"
#if UE_BUILD_DEVELOPMENT
#include "GrappleAscent.h"
#include "../Tether/StemSightScene.h"
#include "../Verdant/Arbor/BowerBand.h"
#include "Materials/Material.h"
#if WITH_EDITOR
#include "../Camera/Tests/GazePier.h"
#include "InputKeyEventArgs.h"
#endif
#endif
#include "FieldAccess.h"
#include "../Engineering/WindwardWorkshop.h"
#include "../Character/ExplorerExpression.h"
#include "../Camera/FreeGazeCamera.h"
#include "../UI/WayfinderHUD.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInterface.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/App.h"
#include "SceneView.h"
#include "UnrealClient.h"


bool AHorizonController::GrappleTrial()
{
#if UE_BUILD_DEVELOPMENT
    static const bool Selected=FieldTrial() && (!WITH_EDITOR || FParse::Param(FCommandLine::Get(),TEXT("TetherTrial")));
    return Selected;
#else
    return false;
#endif
}

#if UE_BUILD_DEVELOPMENT
namespace FieldClamp=Tether::TreeGrip;
struct FGrappleHost
{
    TSharedPtr<FieldClamp::FAttachment> Grip;
    uint64 PaidShot=0;
    // Pin the original display for this draw. Re-resolve the actual instance
    // and live material every time without allocating asset paths per sweep.
    TWeakObjectPtr<UStaticMesh> ApprovedBower;
    TWeakObjectPtr<UMaterialInterface> ApprovedLeaves;
    TWeakObjectPtr<UMaterial> ApprovedParent;
    bool BoundBower=false;

    bool Authorize(APawn& Pawn,const FieldClamp::FWitness& W,const FieldClamp::Forest::Observation& Seen,
                   const FieldClamp::Head& Head,FieldClamp::Permit& Permit)
    {
        namespace Band=Verdant::Arbor::BowerBand;
        const auto& Site=Seen.Site;
        auto* Group=Seen.Visible.Get();
        auto* Body=Walker.Get();
        if (!Body || Body!=&Pawn || !Current(*Body) || !Head.Fits(Parts) || Head.Instance!=Generation ||
            W.World!=World || W.Stem!=Site.Tree.Id || W.Population!=Seen.Address.Population ||
            W.Form!=202 || Site.Slot!=1 || Site.Slope || Seen.Address.Art.Revision ||
            !Group || !Seen.Model.IsValid()) return false;
        auto* Leaves=Group->GetMaterial(0);
        auto* Parent=IsValid(Leaves) ? Leaves->GetMaterial() : nullptr;
        if (!IsValid(Parent)) return false;
        if (BoundBower)
        {
            if (ApprovedBower.Get()!=Seen.Model.Get() || ApprovedLeaves.Get()!=Leaves ||
                ApprovedParent.Get()!=Parent) return false;
        }
        else if (Seen.Model->GetPathName()!=UTF8_TO_TCHAR(Band::Asset) ||
            Parent->GetPathName()!=TEXT("/Game/UnwrittenLands/Verdant/Bough/M_SunleafMaple.M_SunleafMaple"))
            return false;
        // The hidden carrier and drawn tree have different instance ordinals.
        // Bound their separation over the whole shank, including scale and tilt.
        FTransform Draw;
        if (!Group->GetInstanceTransform(int32(Site.Visual),Draw,true) || !Draw.IsValid()) return false;
        const double S=Site.Tree.Scale;
        const auto Difference=[&](double Z){
            const FVector Local(4.,-2.,Z);
            return (Draw.TransformPosition(Local)-W.Pose.TransformPosition(Local)).Size();
        };
        const double PoseError=FMath::Max(Difference(Band::Bottom),Difference(Band::Top))+
            18.*(Draw.GetScale3D()-FVector(S)).Size()+FMath::Abs(W.RadiusCm-16.*S);
        if (!FMath::IsFinite(PoseError) || PoseError>.05) return false;
        const auto Fit=Band::Measure(W.Form,Site.Slot,Site.Slope,S,W.Local.Z*S,.20+PoseError,1.);
        if (!Fit || Site.Ground.HoldM<.90 || Site.Ground.Grade>Site.Ground.Limit) return false;
        if (!BoundBower)
        {
            ApprovedBower=Seen.Model;
            ApprovedLeaves=Leaves;
            ApprovedParent=Parent;
            BoundBower=true;
        }
        // Gameplay calibration for an intact rooted Bower and dry lining.
        // Never lend this rating to terrain, loose wood, or a different form.
        const uint64 Stamp=uint64(Group->GetUniqueID())+1;
        Permit.Anchor={W.Stem,W.Population,Stamp,Tether::WildHold::ToPoint(W.Local),Tether::WildHold::ToPoint(W.Impact)};
        if (!PaidShot && FParse::Param(FCommandLine::Get(),TEXT("WoodGripReview")))
            UE_LOG(LogTemp,Display,TEXT("WOOD_MATCH stem=%llu item=%d z=%.4f inset=%.4f bulge=%.4f"),
                W.Stem,W.Item,W.Local.Z*S,Fit->InwardCm,Fit->OutwardCm);
        Permit.Wood={W.Stem,Stamp,.8,7200.,5600.,18000.,480.,true};
        Permit.Belt={Stamp,Fit->InwardCm,Fit->OutwardCm,true};
        return true;
    }
    void FitGrip(const TSharedPtr<FGrappleHost>& Self,AHorizonController& PC)
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("NoWoodlandGrip"))) return;
        namespace R=Ingenuity::Reel;
        const FieldClamp::Head Head{R::Fixed(Parts,R::Socket::Head),Parts.Revision,Generation,
            600000.,.006,.8,7500.,2600.,500.};
        const TWeakPtr<FGrappleHost> Weak(Self);
        const TWeakObjectPtr<AHorizonController> Controller(&PC);
        auto Approve=[Weak](APawn& P,const FieldClamp::FWitness& Hit,const FieldClamp::Forest::Observation& Seen,
                            const FieldClamp::Head& ToolHead,FieldClamp::Permit& Out)
        {
            const auto H=Weak.Pin();
            return H && H->Authorize(P,Hit,Seen,ToolHead,Out);
        };
        auto Spend=[Weak,Controller](APawn& P,const Ingenuity::LineV1::Key& Key,
                                    const FieldClamp::Head& ToolHead,double Work)
        {
            const auto H=Weak.Pin();
            auto* Owner=Controller.Get();
            if (!Owner || !H || Owner->Grapple!=H || Owner->GetCharacter()!=&P || !Owner->HasAuthority() ||
                Owner->GetNetMode()!=NM_Standalone || !H->Current(*Owner->GetCharacter()) ||
                Key.Generation!=H->Generation || ToolHead.Instance!=Key.Generation || Key.Line<=H->PaidShot ||
                Key.WorldHi!=((uint64(H->World.A)<<32)|H->World.B) ||
                Key.WorldLo!=((uint64(H->World.C)<<32)|H->World.D) || Key.WorldRevision!=H->Revision ||
                !ToolHead.Fits(H->Parts) || Work!=ToolHead.CockJ() || !Focus(*Owner)) return false;
            auto& Kit=Owner->ReelEquipment;
            if (Owner->Refit || Kit.OwnerId!=H->OwnerKey || Kit.Device!=H->Parts.Device ||
                Kit.Revision!=H->Parts.Revision || !FMath::IsFinite(Kit.EnergyJ) || Kit.EnergyJ<Work) return false;
            H->PaidShot=Key.Line;
            Kit.EnergyJ-=Work;
            UE_LOG(LogTemp,Display,TEXT("WOOD_GRIP paid=%.3f remaining=%.3f shot=%llu"),Work,Kit.EnergyJ,Key.Line);
            return true;
        };
        auto Candidate=MakeShared<FieldClamp::FAttachment>(Head,Approve,Spend);
        if (Tool.FitTreeGrip(Candidate)) Grip=MoveTemp(Candidate);
    }
    bool OnTree() const {return Grip && Grip->Active();}
    Tether::FGrapple Tool;
    Ingenuity::Reel::Report Parts{};
    uint64 OwnerKey=0;
    TWeakObjectPtr<ACharacter> Walker;
    TWeakObjectPtr<AIsland> Land;
    TWeakObjectPtr<UGenesisTerrain> Surface;
    FGuid World;
    uint64 Revision=0, Generation=0, LastCue=0;
    bool Neutral=false, FireDown=false, ForwardDown=false, AwaitingDeck=false;
    GrappleMovement::PullGesture Pull;
    GrappleMovement::FieldGesture Trip;
    bool TriedLanding=false;
    Tether::ECue LastFailure=Tether::ECue::None;
    double FailureUntil=0.;
    bool TryLanding(ACharacter& Body,TSharedPtr<FGrapplePier>& Pier)
    {
        auto* Island=Land.Get();
        if (Pier || !Island || !Island->Ready || !Island->IsWildwood()) return false;
        const double Distance2=FVector::DistSquared2D(Body.GetActorLocation(),Island->GetActorLocation());
        if (Distance2>30.*30.) {TriedLanding=false;return false;}
        if (TriedLanding || Tool.Stage()!=Tether::EStage::Ready ||
            !Body.GetCharacterMovement()->IsMovingOnGround() || !Body.GetVelocity().IsNearlyZero()) return false;
        TriedLanding=true;
        auto Site=MakeShared<FGrapplePier>();
        if (!Site->Build(Body,*Island,false)) return false;
        Pier=Site;
        UE_LOG(LogTemp,Display,TEXT("REEL_SITE base=%s low=0 field=1"),*Site->Base.ToString());
        return true;
    }
    bool Crossing() const {return AwaitingDeck || (Ascent && Ascent->OnEdge());}
    FVector Last=FVector::ZeroVector;
    TSharedPtr<GrappleMovement::FAscent> Ascent;
    TWeakObjectPtr<AHorizonController> Driver;
    void EndMotion()
    {
        if (auto* Body=Walker.Get())
            if (auto* PC=Driver.Get())
                Body->OnCharacterMovementUpdated.RemoveDynamic(PC,&AHorizonController::AdvanceReel);
        Driver.Reset();
        if (Ascent) Ascent->Restore();
        Ascent.Reset();
    }
    ~FGrappleHost()
    {
        EndMotion();
        Tool.Clear();
    }

    static uint64 Key(const AIsland& A) { return (uint64(A.Digest)<<32)|uint32(A.AuthoredRevision); }
    bool Current(ACharacter& Player) const
    {
        auto* A=Land.Get();
        return A && (A->Ready || A->FirstValley) && A->WorldId==World && Key(*A)==Revision &&
            Walker.Get()==&Player && A->GetWorld()==Player.GetWorld() &&
            (Surface.IsExplicitlyNull() || (Surface.IsValid() && Surface->IsRegistered() && Surface->GetOwner()==A)) &&
            FVector::DistSquared(Last,Player.GetActorLocation())<=400.*400.;
    }

    static bool Focus(AHorizonController& PC)
    {
        const auto* HUD=Cast<AWayfinderHUD>(PC.GetHUD());
        auto* Client=PC.GetWorld()->GetGameViewport();
        auto* Shop=PC.GetWorld()->GetSubsystem<UWindwardWorkshop>();
        return HUD && !HUD->IsFieldMenuOpen() && !HUD->IsGestureWheelOpen() &&
            !HUD->ConstructionActive() && !HUD->DeviceActive() && (!Shop || !Shop->Active(PC)) &&
            PC.GetViewTarget()==PC.GetCharacter() && !PC.IsPaused() && !PC.bShowMouseCursor &&
            !PC.IsMoveInputIgnored() && !PC.IsLookInputIgnored() &&
            (FApp::IsUnattended() || (Client && Client->Viewport && Client->Viewport->IsForegroundWindow()));
    }

    bool Frame(AHorizonController& PC,Tether::FFrame& F,bool Focused)
    {
        const auto& View=PC.PlayerCameraManager->GetCameraCacheView();
        F.Pawn=Walker.Get();
        F.Eye=View.Location;
        F.Forward=View.Rotation.Vector();
        F.WorldHi=(uint64(World.A)<<32)|World.B;
        F.WorldLo=(uint64(World.C)<<32)|World.D;
        F.WorldRevision=Revision;
        if (Parts.Device!=PC.ReelEquipment.Device || Parts.Revision!=PC.ReelEquipment.Revision ||
            OwnerKey!=PC.ReelEquipment.OwnerId || PC.Refit) return false;
        F.Player=OwnerKey;
        F.Assembly=&Parts;
        F.Generation=Generation;
        F.FirstPerson=PC.FirstPersonWalk();
        F.BodyGrip=true;
        F.Focused=Focused;
        return !F.Eye.ContainsNaN() && !F.Forward.ContainsNaN() && F.Forward.IsNormalized() &&
            FVector::DistSquared(F.Eye,F.Pawn->GetActorLocation())<1200.*1200. && Tether::FGrapple::Fit(F);
    }

    static bool RecallPressed(AHorizonController& PC)
    {
        return PC.WasInputKeyJustPressed(EKeys::Seven) || PC.WasInputKeyJustPressed(EKeys::Gamepad_DPad_Left);
    }

    void RecallHook()
    {
        CancelInput();
        const bool Claimed=Ascent.IsValid();
        EndMotion();
        if (!Tool.Loaded()) return;
        Tool.Release();
        // A fully wound hook can already be back in hand by the next
        // camera tick. Observe the outcome before advancing the tool.
        if (Claimed && FParse::Param(FCommandLine::Get(),TEXT("TetherRig")))
            UE_LOG(LogTemp,Display,TEXT("REEL_RECALL cue=%d stage=%d"),
                int(Tool.LastCue()),int(Tool.Stage()));
    }

    void CancelInput()
    {
        Pull.Cancel();
        Trip.Stop();
        if (Ascent) Ascent->Brake();
        Tool.Trigger(false);
        Tool.Raise(false);
        Neutral=false;
        FireDown=false;
    }
};
#endif

bool AHorizonController::GrappleGrip(FVector& Left,FVector& Right,TOptional<FQuat>& Retained) const
{
#if UE_BUILD_DEVELOPMENT
    return Grapple && Grapple->Walker.Get()==GetPawn() && Grapple->Tool.GripTargets(Left,Right,Retained);
#else
    return false;
#endif
}

bool AHorizonController::GrappleSight(bool& Seated) const
{
    Seated=false;
#if UE_BUILD_DEVELOPMENT
    if (!Grapple || !Grapple->Tool.Raised() || GetViewTarget()!=GetPawn()) return false;
    Seated=Grapple->Tool.Stage()==Tether::EStage::Seated;
    return true;
#else
    return false;
#endif
}

bool AHorizonController::ReadGrappleHint(FGrappleHint& Out) const
{
#if UE_BUILD_DEVELOPMENT
    if (!GrappleTrial() || !IsLocalController() || GetNetMode()!=NM_Standalone || !GetCharacter()) return false;
    Out={};
    if (!Grapple)
    {
        const auto* Body=GetCharacter();
        const auto* Foot=Cast<UPrimitiveComponent>(Body->GetMovementBaseObject());
        const auto* Land=Foot ? Cast<AIsland>(Foot->GetOwner()) : nullptr;
        if (!Land || !Land->Ready || !Land->IsWildwood() || Land->IsShowcase() ||
            !Land->ReadyValley() || Land->Recipe.ForestVersion!=2 || Land->AuthoredRevision!=1 ||
            CoveDestination || ReturningForest || Refit || !Body->GetCharacterMovement()->IsMovingOnGround()) return false;
        if (TrainingPier) return TrainingPier->Walker.Get()==Body &&
            FVector::DistSquared(Body->GetActorLocation(),TrainingPier->Base)<400.*400.;
        return Foot==Land->Surface.Get() && FVector::DistSquared2D(Body->GetActorLocation(),Land->GetActorLocation())<=30.*30.;
    }
    const auto& H=*Grapple;
    if (!H.Current(*GetCharacter())) return false;
    Out.Stage=H.Tool.Stage();
    Out.Neutral=H.Neutral;
    Out.Raised=H.Tool.Raised();
    Out.Tree=H.OnTree();
    Out.AtBeam=Out.Stage==Tether::EStage::Ready && TrainingPier &&
        TrainingPier->Walker.Get()==GetCharacter() &&
        FVector::DistSquared2D(GetCharacter()->GetActorLocation(),TrainingPier->Base)<=30.*30.;
    if ((Out.Stage==Tether::EStage::Ready || Out.Stage==Tether::EStage::Recall) && !H.Crossing())
    {
        if (GetWorld()->GetTimeSeconds()<H.FailureUntil)
            Out.Reason=H.LastFailure==Tether::ECue::Glanced ? TEXT("Hook glanced off. No secure catch.") :
                H.LastFailure==Tether::ECue::Missed ? TEXT("No catch within reach.") : TEXT("Hook path blocked.");
        if (Out.Stage==Tether::EStage::Ready && PlayerCameraManager && Out.Neutral && Out.Raised)
        {
            // The sight is guidance only. Flight must still sweep the
            // barrel, low arc and line against the live first obstruction.
            const auto& View=PlayerCameraManager->GetCameraCacheView();
            const FVector Tip=H.Tool.HeadLocation();
            const double Range=100.*H.Parts.ReachM;
            FCollisionQueryParams Q(SCENE_QUERY_STAT(FieldSight),true,GetCharacter());
            FHitResult Hit;
            const FVector Far=View.Location+View.Rotation.Vector()*(Range+(View.Location-Tip).Size());
            Tether::FSupport Support;
            if (!GetWorld()->LineTraceSingleByChannel(Hit,View.Location,Far,ECC_Visibility,Q))
                Out.Landing=TEXT("Aim at a solid surface within reach");
            else if (!FGrappleGround::Fixed(GetCharacter(),Hit,Support))
                Out.Landing=TEXT("Aim at a fixed surface");
            else
            {
                const double Cm=FVector::Distance(Tip,Hit.ImpactPoint);
                Out.InRange=Cm>=35. && Cm<=Range;
                Out.Landing=FString::Printf(TEXT("%s   %.1f m"),Cm<35. ? TEXT("Step back") :
                    Cm>Range ? TEXT("Out of reach") : TEXT("Solid target"),Cm*.01);
            }
        }
    }
    Out.Claimed=H.Tool.Claimed();
    if (Out.AtBeam && Out.Raised && TrainingPier->Beam.IsValid())
    {
        // Mark a point on the actual underside. No change to the sight ray,
        // impact, authority or hand position. The raised shoulder is offset.
        const auto* Beam=TrainingPier->Beam.Get();
        Out.PracticePoint=Beam->GetComponentLocation()+FVector(1.,FirstPersonWalk() ? 4. : 18.,-10.);
    }
    Out.Crossing=H.Crossing();
    Out.PaidM=H.Tool.PaidMetres();
    Out.ReachM=H.Parts.ReachM;
    Out.EnergyJ=Out.AtBeam ? ReelEquipment.EnergyJ : GrappleMovement::Travel::ChargeJ;
    Out.WindingPending=H.Pull.Waiting();
    Out.Winding=H.Trip.Winding();
    if (H.Ascent && Out.Claimed && !Out.Crossing)
    {
        Out.Field=H.Ascent->FieldPull();
        if (H.Ascent->Assisted())
        {
            Out.EnergyJ=H.Ascent->Remaining();
            Out.AtHook=H.Ascent->AtHook();
            Out.Obstructed=H.Ascent->StoppedShort();
        }
        Out.Approach=H.Ascent->Guidance(*GetCharacter());
    }
    if (Out.Stage==Tether::EStage::Seated && !Out.Claimed)
    {
        Ingenuity::LineV1::State Line;
        FHitResult Hit;
        Tether::FSupport Seat;
        const auto* Move=GetCharacter()->GetCharacterMovement();
        const bool Seated=H.Tool.InspectSeat(Line,Hit,Seat);
        Out.Field=Seated && !Out.Tree && (!TrainingPier || Hit.GetComponent()!=TrainingPier->Beam.Get());
        if (Seated && !Out.Tree && !Out.Field) Out.EnergyJ=ReelEquipment.EnergyJ;
        if (!Seated) Out.Reason=TEXT("Contact lost. Recall the hook.");
        else if (!Out.Tree && !Out.Field && Out.EnergyJ<=0.) Out.Reason=TEXT("Reel depleted");
        else if (!Move || !Move->IsMovingOnGround() || (!Out.Tree && !Out.Field && !Move->Velocity.IsZero()))
            Out.Reason=TEXT("Stand still to start the pull");
        else if (GetCharacter()->bIsCrouched) Out.Reason=TEXT("Stand up to use the reel");
        else if (Out.Tree && !GrappleMovement::FAscent::WithinTreeReach(*GetCharacter(),Line))
            Out.Reason=TEXT("Too close. Step back and fire again.");
        else if (!Out.Tree && !Out.Field && !GrappleMovement::FAscent::WithinLiftGeometry(*GetCharacter(),Line))
            Out.Reason=TEXT("Recall the hook and aim straight up beneath the beam.");
        else if (H.Parts.Motor.BrakeN>Seat.RatingN) Out.Reason=TEXT("This reel exceeds the anchor rating");
        else Out.CanWind=true;
    }
    return true;
#else
    return false;
#endif
}

void AHorizonController::FlushPressedKeys()
{
#if UE_BUILD_DEVELOPMENT
    HandDrawHeld=true;
    if (Grapple) Grapple->CancelInput();
#endif
    if (auto* FieldHUD=Cast<AWayfinderHUD>(GetHUD())) FieldHUD->CancelDevice();
    Super::FlushPressedKeys();
}

void AHorizonController::UpdateCameraManager(float Dt)
{
    Super::UpdateCameraManager(Dt);
    // Resolve the last displayed offer only after the final POV is cached.
    if (IsLocalController())
        if (auto* FieldHUD=Cast<AWayfinderHUD>(GetHUD())) FieldHUD->DispatchDevices();
#if UE_BUILD_DEVELOPMENT
    if (!GrappleTrial() || !IsLocalController()) return;
    const bool Draw=!HandDrawHeld && (WasInputKeyJustPressed(EKeys::Six) || WasInputKeyJustPressed(EKeys::Gamepad_LeftThumbstick));
    HandDrawHeld=IsInputKeyDown(EKeys::Six) || IsInputKeyDown(EKeys::Gamepad_LeftThumbstick);
    if (TrainingPier && (!GetCharacter() || !TrainingPier->Island.IsValid() ||
        TrainingPier->World!=TrainingPier->Island.Get()->WorldId ||
        TrainingPier->Walker.Get()!=GetCharacter())) TrainingPier.Reset();
#if WITH_EDITOR
    if (TrainingPier) GazePier::Sample(*this,*TrainingPier);
#endif
    if (!Grapple && !Draw) return;
    auto* WalkerPawn=GetCharacter();
    auto* Move=IsValid(WalkerPawn) ? WalkerPawn->GetCharacterMovement() : nullptr;
    auto* Expression=IsValid(WalkerPawn) ? WalkerPawn->FindComponentByClass<UExplorerExpression>() : nullptr;
    if (!HasAuthority() || GetNetMode()!=NM_Standalone || !Move || !IsValid(PlayerCameraManager) ||
        WalkerPawn->GetController()!=this || CoveDestination || ReturningForest || !WalkerPawn->InputEnabled() ||
        Move->IsSwimming() || Move->MovementMode==MOVE_None || !Expression ||
        Expression->Expression.Gesture!=EExplorerGesture::Idle || (Grapple && !Grapple->Current(*WalkerPawn)))
    {
        Grapple.Reset();
        return;
    }
    const bool Focus=FGrappleHost::Focus(*this);
    if (!Focus && Grapple) Grapple->CancelInput();
    const auto Pressed=[&](FKey K){return IsInputKeyDown(K) || WasInputKeyJustPressed(K) || WasInputKeyJustReleased(K);};
    const bool Recall=FGrappleHost::RecallPressed(*this);
    // The rope has already been released on a supported step. Consume
    // further equipment edges until the foot lands or the sweep fails.
    if (Grapple && Grapple->AwaitingDeck)
    {
        // The sweep completed above the deck. Gravity and normal locomotion
        // own the final drop. Disarm the tool only during that short gap.
        const bool PierCurrent=TrainingPier && TrainingPier->Current(*WalkerPawn);
        const bool Landed=PierCurrent && Move->IsMovingOnGround() && Move->CurrentFloor.IsWalkableFloor() &&
            Move->CurrentFloor.HitResult.GetComponent()==TrainingPier->Deck.Get();
        const bool Above=PierCurrent && WalkerPawn->GetActorLocation().Z-
            WalkerPawn->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()>=TrainingPier->Base.Z+TrainingPier->Height-1.;
        Grapple->AwaitingDeck=!Landed && Above && Move->IsFalling() && Move->Velocity.Z<=0.;
        if (FParse::Param(FCommandLine::Get(),TEXT("TetherReview")) && (Draw || !Grapple->AwaitingDeck))
            UE_LOG(LogTemp,Display,TEXT("REEL_LANDING pending=%d draw=%d deck=%d"),
                int(Grapple->AwaitingDeck),int(Draw),int(Landed));
    }
    const bool Crossing=Grapple && Grapple->Crossing();
    if (Crossing) Grapple->CancelInput();
    if (!Crossing && Grapple && Recall && Focus) Grapple->RecallHook();
    if (!Crossing && Grapple && Draw && Focus && !Recall)
    {
        if (Grapple->Tool.Stow())
        {
            UE_LOG(LogTemp,Display,TEXT("TETHER_STOW generation=%llu"),HandGeneration);
            Grapple.Reset();
            return;
        }
        // A denied stow still owes the shot this frame's sweep and release.
        Notify(FString::Printf(TEXT("Release the hook with %s before stowing."),*KeyLabel(EKeys::Seven)));
    }
    if (!Focus && !Grapple) return;
    const bool Aim=IsInputKeyDown(EKeys::RightMouseButton) || IsInputKeyDown(EKeys::Gamepad_LeftTrigger);
    const bool Fire=IsInputKeyDown(EKeys::LeftMouseButton) || IsInputKeyDown(EKeys::Gamepad_RightTrigger);
    const bool Shot=!Draw && (WasInputKeyJustPressed(EKeys::LeftMouseButton) || WasInputKeyJustPressed(EKeys::Gamepad_RightTrigger));
    const bool Trying=!Grapple || Shot;
    if (Trying && Focus)
    {
        auto* GazeRig=UFreeGazeCamera::Find(this);
        FSceneViewProjectionData Projection;
        FGazeIntent Intent;
        if (!GazeRig || !GazeRig->ReadIntent(Intent,Projection) || Intent.bCut || Intent.bEquipment ||
            Pressed(EKeys::LeftAlt) || Pressed(EKeys::O))
        {
            if (!Grapple) return;
            Grapple->CancelInput();
        }
    }
    if (!Grapple)
    {
        const auto Lens=FFieldAccess::Read(*this);
        if (Recall || !Move->IsMovingOnGround() || Lens.BlocksNewInteraction() || !Lens.InputAllowed || Lens.Saving) return;
        TActorIterator<AIsland> It(GetWorld());
        if (!It || (!It->Ready && !It->FirstValley) || !It->WorldId.IsValid() ||
            It->IsShowcase() || !It->HasAuthority()) return;
        auto Pending=MakeShared<FGrappleHost>();
        ReelHost::Kit Kit;
        if (Refit || !EnsureReel() || !ReelHost::Unpack(ReelEquipment,Kit)) return;
        Pending->Parts=Ingenuity::Reel::Inspect(Ingenuity::Reel::Field(),Kit.Installed);
        Pending->OwnerKey=ReelEquipment.OwnerId;
        Pending->Land=*It;
        Pending->Surface=It->Surface.Get();
        Pending->Walker=WalkerPawn;
        Pending->Last=WalkerPawn->GetActorLocation();
        Pending->World=It->WorldId;
        Pending->Revision=FGrappleHost::Key(**It);
        Pending->Generation=++HandGeneration;
        Tether::FFrame Start;
        if (!Pending->Current(*WalkerPawn) || !Pending->Frame(*this,Start,true)) return;
        auto* Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/UnwrittenLands/Equipment/M_FieldFinish.M_FieldFinish"));
        if (!Finish || !Pending->Tool.Equip(Start,&FGrappleGround::Fasten,Finish)) return;
        UE_LOG(LogTemp,Display,TEXT("REEL_DRAW device=%llu revision=%llu reach=%.4f diameter=%.5f reduction=%.3f energy=%.4f"),
            ReelEquipment.Device,ReelEquipment.Revision,Pending->Parts.ReachM,Pending->Parts.DiameterM,
            Pending->Parts.Reduction,ReelEquipment.EnergyJ);
        if (It->Ready && It->IsWildwood() && It->ReadyValley()) Pending->FitGrip(Pending,*this);
        Grapple=MoveTemp(Pending);
        Grapple->TryLanding(*WalkerPawn,TrainingPier);
        UE_LOG(LogTemp,Display,TEXT("TETHER_DRAW generation=%llu digest=%08x first=%d"),HandGeneration,It->Digest,int(Start.FirstPerson));
        return;
    }
    auto& H=*Grapple;
    H.Last=WalkerPawn->GetActorLocation();
    if (!Focus || Recall || Pressed(EKeys::O) || Pressed(EKeys::LeftAlt)) H.CancelInput();
    if (!Focus && GetViewTarget()!=WalkerPawn) { Grapple.Reset(); return; }
    if (Focus && !Crossing && !Aim && !Fire && !Shot && !Recall && !Pressed(EKeys::LeftAlt) && !Pressed(EKeys::O)
        && (!H.Ascent || !Pressed(EKeys::S))
        ) H.Neutral=true;
    Tether::FFrame F;
    if (!H.Frame(*this,F,Focus && H.Neutral)) { Grapple.Reset(); return; }
    if (F.Focused)
    {
        H.Tool.Raise(Aim || Fire || Shot || (H.Trip.Winding() && H.Tool.Stage()==Tether::EStage::Flight));
        const bool Click=Shot && !H.FireDown;
        const bool Down=Pressed(EKeys::S);
        if (Down) H.Trip.Stop();
        const auto Stage=H.Tool.Stage();
        const bool HeldPull=H.Pull.Consume(Stage,Fire && !Draw && !Down &&
            !WasInputKeyJustReleased(EKeys::LeftMouseButton) &&
            !WasInputKeyJustReleased(EKeys::Gamepad_RightTrigger),Dt);
        if (H.Ascent)
        {
            if (Click && !Down && H.Ascent->Assisted()) H.Trip.Toggle();
        }
        else if (Stage==Tether::EStage::Seated && !Down && (Click || HeldPull || H.Trip.Winding()))
        {
            // Resolve practice and field anchors by the actual hit, even
            // when both are visible from the same stretch of shoreline.
            Ingenuity::LineV1::State Cable;
            FHitResult Contact;
            Tether::FSupport Support;
            const bool Beam=TrainingPier && H.Tool.InspectSeat(Cable,Contact,Support) &&
                Contact.GetComponent()==TrainingPier->Beam.Get();
            if (Beam) H.Trip.Stop();
            else if (Click) H.Trip.Fire(true);
            if ((Beam && (HeldPull || Click)) || H.Trip.Winding())
            {
                auto Trial=MakeShared<GrappleMovement::FAscent>();
                if (Trial->Start(*WalkerPawn,H.Tool,TrainingPier,ReelEquipment,H.Grip,*H.Land.Get()))
                {
                    H.Driver=this;
                    H.Ascent=Trial;
                    H.Pull.Cancel();
                    H.ForwardDown=IsInputKeyDown(EKeys::W);
                    WalkerPawn->OnCharacterMovementUpdated.AddUniqueDynamic(this,&AHorizonController::AdvanceReel);
                    UE_LOG(LogTemp,Display,TEXT("REEL_INPUT held=%d travel=%d"),int(HeldPull),int(Trial->Assisted()));
                }
                else
                {
                    H.Trip.Stop();
                    UE_LOG(LogTemp,Display,TEXT("REEL_REFUSED claim"));
                }
            }
        }
        else if (Click && Stage==Tether::EStage::Ready)
        {
            const bool Fired=H.Tool.Trigger(true);
            H.Trip.Fire(Fired && !Down);
            H.Pull.Start(Fired && Fire && !Down);
        }
        if (!Fire && (H.FireDown || Shot)) H.Tool.Trigger(false);
        H.FireDown=Fire;
    }
    // Re-entering the arrival spot no longer requires stowing and drawing
    // again. Never add a structure during a shot, ascent or an unfocused view.
    if (F.Focused && !Shot && !Fire && !H.Ascent && !H.Crossing())
        H.TryLanding(*WalkerPawn,TrainingPier);
    H.Tool.Tick(F,Dt);
    if (!H.Tool.Loaded()) H.Trip.Stop();
    if (H.LastCue!=H.Tool.CueSerial())
    {
        H.LastCue=H.Tool.CueSerial();
        const auto Cue=H.Tool.LastCue();
        if (Cue==Tether::ECue::Fired) H.FailureUntil=0.;
        if (Cue==Tether::ECue::Glanced || Cue==Tether::ECue::Missed || Cue==Tether::ECue::Blocked)
        {
            H.LastFailure=Cue;
            H.FailureUntil=GetWorld()->GetTimeSeconds()+2.;
        }
        UE_LOG(LogTemp,Display,TEXT("TETHER_CUE generation=%llu seq=%llu cue=%d stage=%d paid=%.4f slack=%.4f head=%s first=%d"),
            HandGeneration,H.LastCue,int(H.Tool.LastCue()),int(H.Tool.Stage()),H.Tool.PaidMetres(),H.Tool.SlackMetres(),
            *H.Tool.HeadLocation().ToString(),int(F.FirstPerson));
    }
    if (!H.Tool.Equipped()) Grapple.Reset();
#endif
}

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
bool AHorizonController::InspectPier(AIsland& Island,const FString& Command)
{
    auto* Walker=GetCharacter();
    if (!Walker || !FParse::Param(FCommandLine::Get(),TEXT("TetherRig")) ||
        !FApp::IsUnattended() || !GrappleTrial() || !HasAuthority() || GetNetMode()!=NM_Standalone ||
        !Island.Ready || !Island.IsWildwood() || GetViewTarget()!=Walker || !PlayerCameraManager) return false;
    if (Command==TEXT("HookPier") || Command==TEXT("HookPierLow"))
    {
        if (Grapple || TrainingPier) return false;
        auto Site=MakeShared<FGrapplePier>();
        if (!Site->Build(*Walker,Island,Command.EndsWith(TEXT("Low")))) return false;
        TrainingPier=Site;
        UE_LOG(LogTemp,Display,TEXT("REEL_SITE base=%s low=%d"),*Site->Base.ToString(),int(Command.EndsWith(TEXT("Low"))));
        return true;
    }
    // Review the ordinary carrier. Only set the initial mark before draw.
    // The normal equipment, visibility and body sweeps own every contact.
    const bool Woods=Command.StartsWith(TEXT("HookPierWood")) &&
        FParse::Param(FCommandLine::Get(),TEXT("WoodGripReview"));
    if (Woods)
    {
        const auto Origin=Island.GetActorTransform();
        if (Command==TEXT("HookPierWoodStart"))
        {
            if (Grapple || TrainingPier || !Island.WildwoodCarrier()) return false;
            auto* Capsule=Walker->GetCapsuleComponent();
            auto* Movement=Walker->GetCharacterMovement();
            if (!Capsule || !Movement || !Movement->IsMovingOnGround()) return false;
            const FVector Mark=Origin.TransformPosition(FVector(5626.5694,-341.6769,608.23));
            FHitResult Ground;
            FCollisionQueryParams Q(SCENE_QUERY_STAT(WoodStart),false,Walker);
            if (!GetWorld()->LineTraceSingleByChannel(Ground,Mark+FVector(0,0,175),Mark-FVector(0,0,175),
                    ECC_Pawn,Q) || !Ground.IsValidBlockingHit() || Ground.GetComponent()!=Island.Surface.Get() ||
                    !Movement->IsWalkable(Ground)) return false;
            const auto Place=FVector(Ground.ImpactPoint)+FVector(0,0,Capsule->GetScaledCapsuleHalfHeight()+4.);
            auto Water=Island.SampleEnvironment(Place);
            const FRotator Yaw(0.,Origin.Rotator().Yaw-90.,0.);
            if (!Water.bValid || Water.Water.Valid ||
                GetWorld()->OverlapBlockingTestByChannel(Place,FQuat::Identity,ECC_Pawn,Capsule->GetCollisionShape(),Q) ||
                !Walker->TeleportTo(Place,Yaw,false,false) || !Walker->GetActorLocation().Equals(Place,1.)) return false;
            SetControlRotation(Yaw);
            UE_LOG(LogTemp,Display,TEXT("WOOD_START at=%s"),*Place.ToString());
            return true;
        }
        if (Command==TEXT("HookPierWoodAim") || Command==TEXT("HookPierWoodLow"))
        {
            const double Z=Command.EndsWith(TEXT("Low")) ? 100. : 222.;
            const FVector To=Origin.TransformPosition(FVector(5626.5694,-532.5953,608.23+Z))-
                PlayerCameraManager->GetCameraCacheView().Location;
            SetControlRotation(To.Rotation());
            return true;
        }
        if (Command==TEXT("HookPierWoodRead"))
        {
            const FVector Here=Origin.InverseTransformPosition(Walker->GetActorLocation());
            UE_LOG(LogTemp,Display,TEXT("WOOD_READ x=%.4f y=%.4f z=%.4f ground=%d attached=%d stage=%d paid=%.6f energy=%.6f"),
                Here.X,Here.Y,Here.Z,int(Walker->GetCharacterMovement()->IsMovingOnGround()),
                int(Grapple && Grapple->Tool.Claimed()),Grapple && Grapple->Grip ? int(Grapple->Grip->Stage()) : -1,
                Grapple ? Grapple->Tool.PaidMetres() : -1.,ReelEquipment.EnergyJ);
            return true;
        }
        return false;
    }
    const bool WoodKeys=!TrainingPier && Grapple && Grapple->Grip &&
        FParse::Param(FCommandLine::Get(),TEXT("WoodGripReview")) &&
        Command.StartsWith(TEXT("HookPierKey")) && !Command.Contains(TEXT("Step")) &&
        Grapple->Land.Get()==&Island && Grapple->Current(*Walker);
    if (!WoodKeys && (!TrainingPier || !TrainingPier->Current(*Walker) || TrainingPier->Island.Get()!=&Island)) return false;
    // Forced console keys inject a press every tick and releasing one
    // flushes every other key. Exercise genuine overlapping edge lifetimes.
    if (Command.StartsWith(TEXT("HookPierKey")))
    {
        const bool Down=Command.EndsWith(TEXT("Down"));
        if ((!Down && !Command.EndsWith(TEXT("Up"))) || !IsLocalController() ||
            !FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest"))) return false;
        const FString Name=Command.LeftChop(Down ? 4 : 2);
        const FKey Button=Name==TEXT("HookPierKeyAim") ? EKeys::RightMouseButton :
            Name==TEXT("HookPierKeyWind") ? EKeys::LeftMouseButton :
            Name==TEXT("HookPierKeyStep") ? EKeys::W : EKeys::Invalid;
        if (!Button.IsValid() || IsInputKeyDown(Button)==Down) return false;
        InputKey(FInputKeyEventArgs::CreateSimulated(BoundKey(Button),Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
        UE_LOG(LogTemp,Display,TEXT("REEL_KEY %s"),*Command);
        return true;
    }
    if (Command==TEXT("HookPierAim"))
    {
        const FVector Eye=PlayerCameraManager->GetCameraCacheView().Location;
        // The shoulder moves with yaw. Correct pitch in its vertical plane,
        // otherwise each new sample moves the target sideways again.
        const FVector Target=TrainingPier->Base+FVector(17.,4.,440.);
        FVector ToBeam=Target-Eye;
        if (!FirstPersonWalk()) ToBeam.Y=0.;
        UE_LOG(LogTemp,Display,TEXT("REEL_AIM first=%d eye=%s angle=%s"),
            int(FirstPersonWalk()),*(Eye-TrainingPier->Base).ToString(),*ToBeam.Rotation().ToString());
        SetControlRotation(ToBeam.Rotation());
        return true;
    }
    if (Command==TEXT("HookPierDown")) { SetControlRotation(FRotator(-52,0,0)); return true; }
    if (Command==TEXT("HookPierFront")) { SetControlRotation(FRotator(-40,0,0)); return true; }
    if (Command!=TEXT("HookPierRead")) return false;
    auto* Move=Walker->GetCharacterMovement();
    FFindFloorResult Floor;
    Move->FindFloor(Walker->GetActorLocation(),Floor,false);
    UE_LOG(LogTemp,Display,TEXT("REEL_FOOT walkable=%d island=%d gap=%.4f vz=%.3f"),
        int(Floor.IsWalkableFloor()),int(Floor.HitResult.GetActor()==&Island),Floor.GetDistanceToFloor(),Move->Velocity.Z);
    UE_LOG(LogTemp,Display,TEXT("REEL_READ grounded=%d deck=%d claimed=%d relative=%s"),
        int(Move->IsMovingOnGround()),int(Floor.IsWalkableFloor() && Floor.HitResult.GetComponent()==TrainingPier->Deck.Get()),
        int(Grapple && Grapple->Tool.Claimed()),*(Walker->GetActorLocation()-TrainingPier->Base).ToString());
    return true;
}
#endif

void AHorizonController::AdvanceReel(float Seconds,FVector Before,FVector VelocityBefore)
{
#if UE_BUILD_DEVELOPMENT
    const auto Held=Grapple;
    if (!Held || !Held->Ascent) return;
    const auto Motion=Held->Ascent;
    auto* Walker=GetCharacter();
    // Movement may run before the camera consumes this same input edge.
    // Recall wins over winding, lowering and a newly requested step.
    // A supported step already in progress has released its line.
    const bool Focused=FGrappleHost::Focus(*this);
    if (Focused && !Held->Crossing() && FGrappleHost::RecallPressed(*this))
    {
        Held->RecallHook();
        return;
    }
    const bool Focus=Held->Neutral && Focused;
    const bool Lower=IsInputKeyDown(EKeys::S);
    if (Lower || !Focus) Held->Trip.Stop();
    const bool Wind=Motion->Assisted() ? Held->Trip.Winding() :
        (IsInputKeyDown(EKeys::LeftMouseButton) || IsInputKeyDown(EKeys::Gamepad_RightTrigger));
    const bool ForwardHeld=IsInputKeyDown(EKeys::W);
    const bool StepPressed=!Held->ForwardDown && WasInputKeyJustPressed(EKeys::W);
    Held->ForwardDown=ForwardHeld;
    if (Walker && Held->Current(*Walker) && !ReturningForest && !CoveDestination &&
        GetNetMode()==NM_Standalone && HasAuthority() &&
        Walker->GetActorLocation().Equals(Before,.01) &&
        Motion->Update(*Walker,Held->Tool,GrappleMovement::Transfer::FrameSeconds(Seconds),
            Focus,Wind,Lower,StepPressed,ForwardHeld,
            !RisePress && WasInputKeyJustPressed(EKeys::SpaceBar),ReelEquipment)) return;
    Held->Trip.Stop();
    Held->AwaitingDeck=Motion->FinishedStep();
    UE_LOG(LogTemp,Display,TEXT("REEL_END travel=%d seconds=%.6f paid=%.4f location=%s"),
        int(Motion->Assisted()),Seconds,Held->Tool.PaidMetres(),Walker ? *Walker->GetActorLocation().ToString() : TEXT("lost"));
    Held->Tool.Release();
    Held->EndMotion();
#endif
}
