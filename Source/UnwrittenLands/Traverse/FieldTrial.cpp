#include "../Character/ExplorerHands.h"

#if UE_BUILD_DEVELOPMENT
#include "WindfallUE.h"
#include "../Horizon.h"
#include "../Equipment/FieldAccess.h"
#include "../UI/WayfinderHUD.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Development only, -TraverseWindfall. No new input component, pawn, map,
// save data or default binding. The optional props are transient collision
// witnesses, not world edits or grants of inventory.
struct FTraverseFieldTrial
{
    using Action=Traverse::Action;
    TWeakObjectPtr<AIsland> Island;
    TWeakObjectPtr<AHorizonController> Controller;
    TWeakObjectPtr<UExplorerExpression> Pose;
    FGuid World;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Course;
    TWeakObjectPtr<UStaticMeshComponent> Lantern, Rock;
    TWeakObjectPtr<USceneComponent> Handle;
    TWeakObjectPtr<UPointLightComponent> Glow;
    Traverse::Crossing Crossing;
    TUniquePtr<Traverse::FWindfallBody> Driver;
    uint64 Serial=0;
    Traverse::Press Keys[4];
    FKey WaveKey=EKeys::NumPadOne;
    bool HadFocus=false, WasGrounded=false;
    bool MeasuringJump=false;
    double PeakZ=0., GroundZ=0.;

    FTraverseFieldTrial(AIsland& Land,AHorizonController& PC,UExplorerExpression& State)
        :Island(&Land),Controller(&PC),Pose(&State),World(Land.WorldId)
    {
        FString Name;
        if (FParse::Value(FCommandLine::Get(),TEXT("TraverseWave="),Name))
        {
            const FKey Candidate{FName(*Name)};
            if (Candidate==EKeys::NumPadSeven || Candidate==EKeys::NumPadEight ||
                Candidate==EKeys::NumPadNine) WaveKey=Candidate;
        }
    }

    void Stow()
    {
        if (Glow.IsValid()) Glow->DestroyComponent();
        if (Lantern.IsValid()) Lantern->DestroyComponent();
        if (Handle.IsValid()) Handle->DestroyComponent();
        Handle.Reset();
        Glow.Reset();
        Lantern.Reset();
    }

    void Close()
    {
        if (Driver) Driver->Release();
        Driver.Reset();
        Stow();
        for (auto& Part : Course) if (Part.IsValid()) Part->DestroyComponent();
        Course.Reset();
    }

    static UStaticMeshComponent* Block(AActor& Owner,FVector Size)
    {
        auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        if (!Cube) return nullptr;
        auto* Part=NewObject<UStaticMeshComponent>(&Owner,NAME_None,RF_Transient);
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetStaticMesh(Cube);
        Part->SetWorldScale3D(Size/100.);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        return Part;
    }

    void ToggleLantern(ACharacter& Walker,UExplorerExpression& State)
    {
        if (Lantern.IsValid()) { Stow(); return; }
        if (State.OccupiedHands() || State.Expression.Gesture!=EExplorerGesture::Idle ||
            !Walker.GetMesh() || !Walker.GetMesh()->DoesSocketExist(TEXT("hand_r"))) return;
        auto* Prop=Block(Walker,{12.,12.,21.});
        if (!Prop) return;
        // Keep the hanging offset vertical as the wrist turns.
        auto* Pivot=NewObject<USceneComponent>(&Walker,NAME_None,RF_Transient);
        Pivot->SetupAttachment(Walker.GetMesh(),TEXT("hand_r"));
        Pivot->SetAbsolute(false,true,true);
        Pivot->RegisterComponent();
        Handle=Pivot;
        Prop->SetupAttachment(Pivot);
        Prop->SetRelativeLocation({0.,0.,-13.});
        Prop->RegisterComponent();
        Lantern=Prop;
        auto* Light=NewObject<UPointLightComponent>(&Walker,NAME_None,RF_Transient);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetupAttachment(Prop);
        Light->SetCastShadows(false);
        Light->SetLightColor(FLinearColor(1.f,.51f,.13f));
        Light->SetIntensity(180.f);
        Light->SetAttenuationRadius(240.f);
        Light->RegisterComponent();
        Glow=Light;
    }

    void SetCourse(ACharacter& Walker)
    {
        if (Course.Num() || !Walker.GetCharacterMovement()->IsMovingOnGround()) return;
        const FVector Forward=Walker.GetActorForwardVector().GetSafeNormal2D();
        const FVector Start=Walker.GetCharacterMovement()->CurrentFloor.HitResult.ImpactPoint;
        const FQuat Bearing=Forward.Rotation().Quaternion();
        struct Station { double Distance,Bottom; FVector Size; };
        const Station Places[]={{220.,-2.,{22.,200.,20.}}, {600.,-2.,{48.,200.,72.}},
            {690.,-2.,{30.,48.,38.}}, {1050.,151.,{115.,200.,22.}}};
        FVector Locations[4];
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(TraverseCourse),false,&Walker);
        UWorld* Scene=Walker.GetWorld();
        for (int I=0; I<4; ++I)
        {
            const auto& S=Places[I];
            const FVector Foot=Start+Forward*S.Distance;
            const FVector Up=FVector::UpVector;
            FHitResult Hit;
            if (!Scene->LineTraceSingleByChannel(Hit,Foot+Up*70.,Foot-Up*70.,ECC_Pawn,Query) ||
                !Walker.GetCharacterMovement()->IsWalkable(Hit) ||
                Hit.GetComponent()!=Walker.GetCharacterMovement()->CurrentFloor.HitResult.GetComponent() ||
                FMath::Abs(Hit.ImpactPoint.Z-Start.Z)>12.) return;
            Locations[I]=Hit.ImpactPoint+Up*(S.Bottom+.5*S.Size.Z);
            if (Scene->OverlapBlockingTestByChannel(Locations[I]+Up*5.,Bearing,ECC_Pawn,
                FCollisionShape::MakeBox(S.Size*.5),Query)) return;
        }
        for (int I=0; I<4; ++I)
        {
            auto* Part=Block(*Island.Get(),Places[I].Size);
            if (!Part) { Close(); return; }
            Part->SetWorldLocationAndRotation(Locations[I],Bearing);
            Part->SetCollisionObjectType(ECC_WorldStatic);
            Part->SetCollisionResponseToAllChannels(ECR_Block);
            if (I==1) Part->ComponentTags.Add(TEXT("Traverse.Windfall"));
            if (I==2) { Rock=Part; Part->SetVisibility(false); }
            else Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Part->RegisterComponent();
            Course.Add(Part);
        }
        UE_LOG(LogTemp,Display,TEXT("TRAVERSE fixture branch=%s trunk=%s arch=%s"),
            *Locations[0].ToString(),*Locations[1].ToString(),*Locations[3].ToString());
    }

    void Update(ACharacter& Walker,UExplorerHands& Hands,float Dt)
    {
        auto& PC=*Controller.Get();
        auto& State=*Pose.Get();
        auto* Move=Walker.GetCharacterMovement();
        auto* HUD=Cast<AWayfinderHUD>(PC.GetHUD());
        const bool Focus=HUD && Island->Ready && !Island->IsShowcase() && PC.GetViewTarget()==&Walker &&
            !PC.IsPaused() && !PC.IsMoveInputIgnored() && !PC.bShowMouseCursor && Walker.InputEnabled() &&
            !HUD->IsFieldMenuOpen() && !HUD->IsGestureWheelOpen() && !HUD->ConstructionActive() &&
            !HUD->DeviceActive() && !PC.IsRefittingReel();
        const bool Open=HadFocus && Focus;
        HadFocus=Focus;
        const auto FreeKey=[&](FKey Key)
        {
            for (const auto& Row : PC.Bindings()) if (PC.BoundKey(Row.Original)==Key) return false;
            return true;
        };
        // Capture/inspect may coexist with a crossing or a dismissal. Only
        // new actions yield to the equipped camera and the device owner.
        const auto CanStart=[&]()
        {
            const auto Kit=FFieldAccess::Read(PC);
            return Open && Kit.Local && !Kit.Active() && !Kit.InspectReserved && !Kit.CommandDown;
        };
        const auto Pressed=[&](FKey Key)
        {
            return PC.WasInputKeyJustPressed(Key) && FreeKey(Key) && CanStart();
        };
        const auto DownNow=[&](FKey Key){return PC.IsInputKeyDown(Key) || PC.WasInputKeyJustPressed(Key);};
        const FKey Keyboard[]={WaveKey,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour};
        const FKey Pad[]={EKeys::Gamepad_FaceButton_Top,EKeys::Gamepad_DPad_Down,
            EKeys::Gamepad_LeftShoulder,EKeys::Gamepad_FaceButton_Right};
        const Action Commands[]={Action::Wave,Action::Sit,Action::Vault,Action::Cancel};
        Action Edge=Action::None;
        for (int I=0; I<4; ++I)
        {
            const bool Down=DownNow(Pad[I]) ||
                (DownNow(Keyboard[I]) && FreeKey(Keyboard[I]));
            const auto Request=Keys[I].Update(Commands[I],Down,Open);
            if (Request!=Action::None) Edge=Request;
        }
        if (Edge!=Action::None)
            UE_LOG(LogTemp,Display,TEXT("TRAVERSE press=%d t=%.4f dt=%.4f at=%s speed=%.2f ground=%d first=%d"),
                int(Edge),Walker.GetWorld()->GetTimeSeconds(),Dt,*Walker.GetActorTransform().ToString(),
                Move->Velocity.Size2D(),int(Move->IsMovingOnGround()),int(PC.FirstPersonWalk()));

        if (Crossing.Active())
        {
            Driver->Permitted=Focus;
            const FVector Before=Walker.GetActorLocation();
            const auto End=Crossing.Advance(Dt,Edge==Action::Cancel,*Driver);
            if (Crossing.Active() && Dt>0.f && FMath::IsFinite(Dt))
            {
                // ExplorerMotion samples signed local velocity. Custom mode
                // already moved via the component, never integrate it twice.
                Move->Velocity=(Walker.GetActorLocation()-Before)/Dt;
                Move->UpdateComponentVelocity();
            }
            if (!Crossing.Active())
            {
                UE_LOG(LogTemp,Display,TEXT("TRAVERSE exit=%d t=%.4f at=%s grounded=%d first=%d can_jump=%d"),
                    int(End),Walker.GetWorld()->GetTimeSeconds(),*Walker.GetActorTransform().ToString(),
                    int(Move->IsMovingOnGround()),int(PC.FirstPersonWalk()),int(Walker.CanJump()));
                Driver.Reset();
            }
            return;
        }
        const bool Ground=Move->IsMovingOnGround();
        if (WasGrounded && Move->IsFalling())
        {
            MeasuringJump=true;
            PeakZ=GroundZ;
        }
        if (MeasuringJump && Move->IsFalling()) PeakZ=FMath::Max(PeakZ,Walker.GetActorLocation().Z);
        if (MeasuringJump && Ground && PeakZ>GroundZ)
        {
            UE_LOG(LogTemp,Display,TEXT("TRAVERSE jump observed rise_cm=%.2f landing=%s"),
                PeakZ-GroundZ,*Walker.GetActorTransform().ToString());
        }
        if (!Move->IsFalling()) MeasuringJump=false;
        if (Ground) GroundZ=Walker.GetActorLocation().Z;
        WasGrounded=Ground;
        if (Pressed(EKeys::NumPadZero)) SetCourse(Walker);
        if (Pressed(EKeys::NumPadFive)) ToggleLantern(Walker,State);
        if (Pressed(EKeys::NumPadSix) && Rock.IsValid() &&
            FVector::Dist2D(Walker.GetActorLocation(),Rock->GetComponentLocation())>115.)
        {
            const bool Show=!Rock->IsVisible();
            Rock->SetVisibility(Show);
            Rock->SetCollisionEnabled(Show ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
        }
        if (Edge==Action::None) return;
        if (Edge!=Action::Cancel && !CanStart()) return;
        if (Edge==Action::Vault)
        {
            Driver=MakeUnique<Traverse::FWindfallBody>(Walker,PC,*Island.Get(),State);
            Driver->Permitted=Focus;
            const auto Look=Driver->Measure();
            auto Choice=Traverse::Select(Look,Edge);
            if (Choice==Traverse::Result::Ready)
                Choice=Crossing.Commit(++Serial,Edge,Look.Seen,*Driver);
            UE_LOG(LogTemp,Display,TEXT("TRAVERSE decision=%d rise=%.2f depth=%.2f exit_z=%.2f slope_z=%.3f"),
                int(Choice),Look.Rise,Look.Thickness,Look.ExitHeight,Look.ExitNormalZ);
            if (!Crossing.Active()) Driver.Reset();
            return;
        }
        const EExplorerGesture Want=Edge==Action::Wave ? EExplorerGesture::Wave :
            Edge==Action::Sit ? EExplorerGesture::Sit : EExplorerGesture::Idle;
        const bool Sent=Hands.QuickSolo(Want,State.Expression.Ticket);
        UE_LOG(LogTemp,Display,TEXT("TRAVERSE sent=%d observed=%d left=%d busy=%d t=%.4f grounded=%d can_jump=%d"),
            int(Sent),int(State.Expression.Gesture),int(State.Expression.bWaveLeft),int(State.OccupiedHands()),
            Walker.GetWorld()->GetTimeSeconds(),int(Ground),int(Walker.CanJump()));
    }
};

void UExplorerHands::TickComponent(float Delta,ELevelTick Type,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Delta,Type,Tick);
    auto* Walker=Cast<ACharacter>(GetOwner());
    auto* PC=Walker ? Cast<AHorizonController>(Walker->GetController()) : nullptr;
    if (TraverseTrial && (!PC || TraverseTrial->Controller.Get()!=PC || !TraverseTrial->Island.IsValid() ||
        !TraverseTrial->Pose.IsValid() || TraverseTrial->Island->WorldId!=TraverseTrial->World))
    {
        TraverseTrial->Close();
        TraverseTrial.Reset();
    }
    if (!PC || !PC->IsLocalController() || !Walker->HasAuthority() || Walker->GetNetMode()!=NM_Standalone ||
        PC->GetPawn()!=Walker || !Walker->GetCharacterMovement()) return;
    if (!TraverseTrial)
    {
        auto* State=Walker->FindComponentByClass<UExplorerExpression>();
        TActorIterator<AIsland> Land(GetWorld());
        if (!Land || !Land->Ready || !Land->WorldId.IsValid() || !State) return;
        TraverseTrial=MakeShared<FTraverseFieldTrial>(**Land,*PC,*State);
    }
    TraverseTrial->Update(*Walker,*this,Delta);
}

void UExplorerHands::EndPlay(const EEndPlayReason::Type Reason)
{
    if (TraverseTrial) TraverseTrial->Close();
    TraverseTrial.Reset();
    Super::EndPlay(Reason);
}
#endif
