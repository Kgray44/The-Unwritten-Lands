#include "WindwardWorkshop.h"
#include "WalkInstall.h"
#include "../Aether/WorkshopTap.h"
#include "../Aether/WaterWorkshop.h"
#include "../Aether/RigImage.h"
#include "../Aether/Riverbank.h"
#include "../UI/WayfinderII/FieldDevice.h"
#include "../Camera/GazeInteraction.h"
#include "../Equipment/FieldAccess.h"
#include "WorkshopDrive.h"
#include "WorkshopOrbit.h"
#include "WorkshopSite.h"
#include "WorkshopArt.h"
#include "MeterArt.h"
#include "TouchRack.h"
#include "../Hydrology/WaterQuery.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Camera/PlayerCameraManager.h"
#endif
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace WindwardDrive
{
namespace S=Ingenuity::Forge::Spatial;
using Ingenuity::Forge::Vec;
using S::Reply;
using S::Reason;
using S::Result;
inline Reply Open() {return {Result::Available,Reason::None,"Workshop ready"};}
inline Reply No(const char* Why) {return {Result::Unavailable,Reason::NoStation,Why};}
inline FVector Unreal(Vec V) {return {V.X,V.Y,V.Z};}
inline FVector Eye(const FTransform& Pose) {return Pose.TransformPosition(FVector(-590.,0.,163.));}
inline uint64 Fresh()
{
    // Local transient editor identity. No seed, save or shared ID allocation.
    static uint64 Last=0;
    return ++Last;
}
inline bool Approach(const ACharacter& Walker,const FTransform& Pose,const AActor* Stand)
{
    const auto At=Pose.InverseTransformPosition(Walker.GetActorLocation());
    if (At.X> -110. || At.X< -405. || FMath::Abs(At.Y)>325. || FMath::Abs(At.Z-65.)>125.) return false;
    FCollisionQueryParams Filter;
    Filter.AddIgnoredActor(&Walker);
    Filter.AddIgnoredActor(Stand);
    return !Walker.GetWorld()->LineTraceTestByChannel(Walker.GetPawnViewLocation(),
        Pose.TransformPosition(FVector(-109.,FMath::Clamp(At.Y,-228.,228.),132.)),ECC_Visibility,Filter);
}
}

struct FWindwardRig
{
    Ingenuity::Forge::FWorkshopSite Site;
    Ingenuity::Forge::FWorkshopArt Art;
    Ingenuity::Forge::FBenchMeter Meter;
    Ingenuity::Forge::Spatial::Workbench Model;
    Ingenuity::FTouchRack Rack;
    Ingenuity::Forge::Spatial::Grant Access;
    Ingenuity::Forge::Spatial::WalkInstall Offered;
    Ingenuity::Forge::Spatial::WalkEnd LeadStart;
    void DropWire()
    {
        LeadStart={}; Ticket=0; Offered={};
        if (!Editing() && (Model.Previewed.Key.Sequence || Model.Previewed.Ghost || Model.Previewed.Lead)) Model.ClearDraft();
    }
    uint64 Outside=0,Ticket=0,Painted=0;
    bool AtHandle=false,Charged=false;
    Ingenuity::Flex::Point Wind{};
    TWeakObjectPtr<AIsland> Island;
    TWeakObjectPtr<ACharacter> Walker;
    TWeakObjectPtr<APlayerController> Driver;
    TWeakObjectPtr<AActor> Stand;
    TWeakObjectPtr<ACameraActor> Lens;
    Ingenuity::Forge::WorkshopOrbit Orbit;
    Ingenuity::Forge::Vec LocalEye() const
    {
        const auto P=Site.Pose.InverseTransformPosition(Lens->GetActorLocation());
        return {P.X,P.Y,P.Z};
    }
    TWeakObjectPtr<USceneComponent> Movement;
    FDelegateHandle Moved;
    FVector Entry=FVector::ZeroVector;
    double UntilAir=0.;
    bool HiddenHere=false;
#if !UE_BUILD_SHIPPING
    // Bounded evidence from the ordinary player route. This observer
    // issues no commands, takes no screenshots and owns no extra clock.
    bool LampSeen=false;
    int Contacted=0,Returned=0,Pairs=0;
    Ingenuity::Flex::Point Before[3]{};
    double Peak[3]{},Recovery[3]{};
    void ObserveLines(double Dt)
    {
        if (Returned==7) return;
        const auto& Set=Rack.Lines;
        Pairs|=Set.PairMask;
        for (int I=0;I<3;++I)
        {
            const int Bit=1<<I;
            const auto Tip=Set.Line[I].Nodes.back();
            if (Returned&Bit) continue;
            if (!(Contacted&Bit) && !(Set.BodyMask&Bit)) {Before[I]=Tip;continue;}
            Contacted|=Bit;
            const double Distance=(Tip-Before[I]).Size();
            Peak[I]=FMath::Max(Peak[I],Distance);
            if (!(Set.BodyMask&Bit) && Peak[I]>4. && Peak[I]-Distance>FMath::Max(2.,Peak[I]*.2))
                Recovery[I]+=FMath::Min(.05,Dt);
            else Recovery[I]=0.;
            if (Recovery[I]>=.2)
            {
                Returned|=Bit;
                UE_LOG(LogTemp,Display,TEXT("INGENUITY WINDWARD line=%d peak_cm=%.2f recovery_cm=%.2f player=%d peers=%d returned=%d"),
                    I,Peak[I],Peak[I]-Distance,Contacted,Pairs,Returned);
            }
        }
    }
#endif
    bool Editing() const {return Access.Binding!=0;}
    bool Valid() const
    {
        const auto* PC=Driver.Get();
        const auto* Actor=Stand.Get();
        return PC && PC->IsLocalController() && PC->GetNetMode()==NM_Standalone && PC->GetLocalPlayer() &&
            Actor && Walker.IsValid() && Walker.Get()==PC->GetPawn() && PC->GetWorld()==Actor->GetWorld() &&
            Actor->GetOwner()==PC && Island.IsValid() && Island->GetWorld()==Actor->GetWorld() &&
            Site.Valid(*Island.Get());
    }
    bool OpenFor(const APlayerController& PC) const
    {
        return Editing() && Driver.Get()==&PC && Valid() && Lens.IsValid() &&
            PC.GetViewTarget()==Lens.Get() && !PC.IsPaused() &&
            Walker->GetActorLocation().Equals(Entry,12.) && Walker->GetCharacterMovement()->IsMovingOnGround();
    }
    bool ClearPoint(Ingenuity::Forge::Vec P) const
    {
        using Ingenuity::Forge::FlexibleDetail::Finite;
        if (!Finite(P.X) || !Finite(P.Y) || !Finite(P.Z) || FMath::Abs(P.X)>130. ||
            FMath::Abs(P.Y)>270. || P.Z< -10. || P.Z>300.) return false;
        FCollisionQueryParams Filter;
        Filter.AddIgnoredActor(Stand.Get());
        Filter.AddIgnoredActor(Walker.Get());
        Filter.AddIgnoredActor(Lens.Get());
        return !Driver->GetWorld()->LineTraceTestByChannel(Lens->GetActorLocation(),
            Site.Pose.TransformPosition(WindwardDrive::Unreal(P)),ECC_Visibility,Filter);
    }
    bool CanWrite() const
    {
        return Driver.IsValid() && OpenFor(*Driver.Get()) &&
            WindwardDrive::Approach(*Walker.Get(),Site.Pose,Stand.Get());
    }
    bool InReach(APlayerController& PC) const
    {
        const auto* Host=Cast<AHorizonController>(&PC);
        return Host && !Host->GrappleInHand() && !Host->IsRefittingReel() && Outside && !Editing() &&
            Driver.Get()==&PC && Valid() && PC.HasAuthority() && !PC.IsPaused() &&
            PC.GetViewTarget()==Walker.Get() && Walker->GetCharacterMovement() &&
            Walker->GetCharacterMovement()->IsMovingOnGround() &&
            WindwardDrive::Approach(*Walker.Get(),Site.Pose,Stand.Get());
    }
    bool Path(FVector From,FVector To) const
    {
        FCollisionQueryParams Filter;
        Filter.AddIgnoredActor(Walker.Get());
        Filter.AddIgnoredActor(Stand.Get());
        const auto* World=Driver->GetWorld();
        return !World->LineTraceTestByChannel(From,To,ECC_Visibility,Filter) &&
               !World->LineTraceTestByChannel(From,To,ECC_Pawn,Filter);
    }
    Ingenuity::Forge::Spatial::Grant OutsideGrant() const
    {return {Access.Installation,Outside,Ingenuity::Forge::Spatial::Access::Edit};}
    Ingenuity::Forge::Spatial::WalkInstall AimControl(APlayerController& PC) const
    {
        using namespace WindwardDrive;
        if (!InReach(PC)) return {};
        FVector Camera,Direction;
        if (!GazeInteraction::Centre(PC,Camera,Direction)) return {};
        const auto EyePoint=Walker->GetPawnViewLocation();
        const auto Local=[](FVector V){return Vec{V.X,V.Y,V.Z};};
        const auto& Pose=Site.Pose;
        const auto Offer=S::WalkInstall::Aim(Model,OutsideGrant(),Local(Pose.InverseTransformPosition(EyePoint)),
            Local(Pose.InverseTransformPosition(Camera)),Local(Pose.InverseTransformVectorNoScale(Direction)),LeadStart);
        if (!Offer.Item) return {};
        const auto Target=Pose.TransformPosition(Unreal(Offer.Target));
        if (!Path(Camera,Target) || !Path(EyePoint,Target)) return {};
        if (LeadStart.Binding)
        {
            const auto First=Pose.TransformPosition(Unreal(LeadStart.At));
            if (!Path(Camera,First) || !Path(EyePoint,First)) return {};
        }
        return Offer;
    }
    void Step(double Dt)
    {
        if (AtHandle)
        {
            auto& Power=Model.C.Power;
            const int I=Model.C.Network.Root;
            if (!Power.Turning || Power.Braking || Power.Released) AtHandle=false;
            else
            {
                auto* Host=Cast<AHorizonController>(Driver.Get());
                bool Hold=Host && InReach(*Host) && !FFieldAccess::Read(*Host).Active() && I>=0 && I<Model.C.Built.Count;
                if (Hold)
                {
                    const auto& P=Model.C.Built.Parts[I];
                    const auto EyePoint=Walker->GetPawnViewLocation();
                    const auto Local=Site.Pose.InverseTransformPosition(EyePoint);
                    const auto Target=Site.Pose.TransformPosition(WindwardDrive::Unreal(P.Pos));
                    Hold=FVector::DistSquared(EyePoint,Target)<=FMath::Square(185.) && Path(EyePoint,Target) &&
                        Ingenuity::Forge::Spatial::WalkControl::Clear(Model.C.Built,{Local.X,Local.Y,Local.Z},
                            P.Pos,P.Id,Model.C.Network.Mount[I]);
                }
                if (!Hold) {Power.Released=true;AtHandle=false;}
            }
        }
        UntilAir-=Dt;
        const bool Sample=UntilAir<=0.;
        if (Sample)
        {
            const auto Weather=Confluence::At(*Island.Get(),Site.Pose.GetLocation());
            FVector Flow=FVector::ZeroVector;
            if (Weather.World==Island->WorldId && Weather.Body!=Confluence::EBody::Outside &&
                !Weather.WindMps.ContainsNaN() && FMath::IsFinite(Weather.Gust))
            {
                const auto Air=FVector(Weather.WindMps.X,Weather.WindMps.Y,0.);
                Flow=Site.Pose.InverseTransformVectorNoScale(Air.GetClampedToMaxSize(22.))*
                    (80.+20.*FMath::Clamp(Weather.Gust,0.,1.));
            }
            const Ingenuity::Flex::Point Next{Flow.X,Flow.Y,Flow.Z};
            if ((Next-Wind).Size()>3. || Next==Ingenuity::Flex::Point{}) Wind=Next;
            UntilAir=.16;
        }
        const double Travel=Model.Advance(Access,Dt);
        if (Meter.Case.IsValid())
        {
            const auto* PC=Cast<AHorizonController>(Driver.Get());
            if (!Editing() || !PC || PC->IsRefittingReel() || Model.Previewed.Key.Sequence || Model.Previewed.Ghost)
                Meter.Clear();
            else
            {
                const auto Reading=Meter.Contacts.Read(Access,Model.C,Model.Blade,Model.View.Seen);
                Meter.Present(Model.C.Built,Model.C.GeometryRevision,Reading,Dt,Wind);
            }
        }
        if (Model.Dirty || Art.Awake() || Sample)
        {
            const auto& P=Model.Previewed;
            // A blocked pose has a red, non-committable ghost until release.
            Art.Present(Model.C,Model.Blade,(P.Key.Sequence || P.Ghost) ? &P : nullptr,Dt,Travel,Wind,Access.Binding);
#if !UE_BUILD_SHIPPING
            const auto& C=Model.C;
            if (!LampSeen && C.Network.Valid && C.Power.OutputW>0.)
                for (int I=0;I<C.Built.Count;++I)
                    if (C.Built.Parts[I].Type==Ingenuity::Forge::Kind::Lamp)
                    {
                        const double Watts=C.Power.LightWatts(C.Network,I);
                        if (Watts<.5) continue;
                        UE_LOG(LogTemp,Display,TEXT("INGENUITY WINDWARD lamp_W=%.4f parts=%d leads=%d mechanical_input_J=%.4f"),
                            Watts,C.Built.Count,C.Built.Wires,C.Power.InputJ);
                        LampSeen=true;
                        break;
                    }
#endif
            Model.Dirty=false;
        }
        if (!Editing() && (Sample || Rack.Awake() || Rack.WakeForStep(Site.Pose)))
        {
            Rack.Update(*Stand.Get(),Dt,Wind);
#if !UE_BUILD_SHIPPING
            ObserveLines(Dt);
#endif
        }
    }
};

bool UWindwardWorkshop::ShouldCreateSubsystem(UObject* Outer) const
{
    const auto* World=Cast<UWorld>(Outer);
    return World && !IsRunningCommandlet() && (World->WorldType==EWorldType::Game ||
        World->WorldType==EWorldType::PIE) && Super::ShouldCreateSubsystem(Outer);
}

bool UWindwardWorkshop::IsTickable() const {return IsInitialized() && Rig.IsValid();}
bool UWindwardWorkshop::IsTickableWhenPaused() const {return Rig && Rig->Editing();}
TStatId UWindwardWorkshop::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UWindwardWorkshop,STATGROUP_Tickables);
}
void UWindwardWorkshop::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if (!Rig) return;
    if (!Rig->Valid()) {Retire();return;}
    if (Rig->Editing() && !Rig->OpenFor(*Rig->Driver.Get())) Leave();
    if (!Rig->Editing() && (Rig->LeadStart.Binding || Rig->Offered.Item) &&
        (!Rig->InReach(*Rig->Driver.Get()) || GFrameCounter-Rig->Painted>2 ||
         (Rig->LeadStart.Binding && !Rig->LeadStart.Current(Rig->Model,Rig->OutsideGrant()))))
        Rig->DropWire();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Rig && Rig->Art.Motion.Finish.IsValid())
    {
        const auto* PC=Cast<AHorizonController>(Rig->Driver.Get());
        if (!Rig->Editing() || !PC || PC->Refit || !Rig->Lens.IsValid() || Seconds<=0.f || PC->IsPaused() ||
            !PC->PlayerCameraManager || !Rig->Art.Motion.View(*GetWorld(),Rig->Lens->GetActorTransform(),
                PC->PlayerCameraManager->bGameCameraCutThisFrame))
            Rig->Art.SuspendVelocity();
    }
#endif
    if (Rig && Seconds>0.f && !Rig->Driver->IsPaused()) Rig->Step(Seconds);
}

Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::CanBegin(APlayerController& PC) const
{
    using namespace WindwardDrive;
    if (GetWorld()!=PC.GetWorld() || PC.GetNetMode()!=NM_Standalone || !PC.IsLocalController() ||
        !PC.GetLocalPlayer() || !PC.HasAuthority()) return No("Solo workshop only");
    const auto* Host=Cast<AHorizonController>(&PC);
    if (!Host || !IsValid(PC.GetCharacter())) return No("Enter Windward first");
    const auto Here=Host->LocalWalkState();
    if (!Here.bReady || Here.bShowcase || Here.CooldownSeconds>0.f) return No("Finish arriving in Windward");
    if (Rig && Rig->Editing()) return No("Workshop already open");
    auto* Walker=PC.GetCharacter();
    if (PC.GetViewTarget()!=Walker || !Walker->GetCharacterMovement() ||
        !Walker->GetCharacterMovement()->IsMovingOnGround()) return No("Stand on dry, open ground");
    if (Rig && (!Rig->Valid() || Rig->Driver.Get()!=&PC ||
        !Approach(*Walker,Rig->Site.Pose,Rig->Stand.Get()))) return No("Return to the front of the workbench");
    return Open();
}

Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::Begin(APlayerController& PC)
{
    using namespace WindwardDrive;
    const auto Gate=CanBegin(PC);
    if (Gate.Status!=Result::Available) return Gate;
    if (PC.IsPaused()) return No("Close the menu first");
    auto* World=GetWorld();
    auto* Pawn=PC.GetCharacter();
    FActorSpawnParameters Spawn;
    Spawn.Owner=&PC;
    Spawn.ObjectFlags|=RF_Transient;
    Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const bool Installing=!Rig;
    Aether::RigImage* Saved=nullptr;
    if (Installing)
    {
        TActorIterator<AIsland> It(World);
        if (!It) return No("Windward is not ready");
        AIsland* Island=*It;
        ++It;
        if (It) return No("Wait for world travel to finish");
        auto R=MakeShared<FWindwardRig>();
        Saved=FirstLight::StoredRig(*Island);
        if (Saved)
        {
            const FVector At=Island->GetActorLocation()+FVector(Saved->x,Saved->y,Saved->z)*.1;
            if (FVector::DistSquared(At,Pawn->GetActorLocation())>550.*550.)
                return No("Walk back to the saved workshop. Check the Grimoire for its location.");
            if (!R->Site.Find(*Island,*Pawn,Saved->yaw*.001,&At))
                return No("Saved workshop site blocked. Check footing and approach.");
        }
        else if (!R->Site.Find(*Island,*Pawn,PC.GetControlRotation().Yaw)) return No(R->Site.Why);
        auto* Finish=LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Game/UnwrittenLands/Equipment/M_FieldFinish.M_FieldFinish"));
        if (!Finish) return No("Workshop finish unavailable");
        const auto& Pose=R->Site.Pose;
        auto* Bench=World->SpawnActor<AActor>(AActor::StaticClass(),Pose,Spawn);
        if (!Bench) return No("Unable to mount workshop");
        auto* Root=NewObject<USceneComponent>(Bench);
        Bench->SetRootComponent(Root);
        Root->SetWorldTransform(Pose);
        Root->RegisterComponent();
        if (!Root->IsRegistered() || !R->Site.Build(*Bench,Finish) ||
            !R->Art.Build(*Bench,Finish) || !R->Rack.Build(*Bench,*Pawn))
        {
            Bench->Destroy();
            return No("Workshop installation failed");
        }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        R->Art.Motion.Arm(*World);
#endif
        R->Stand=Bench;
        R->Meter.Finish=Finish;
        R->Driver=&PC;
        R->Island=Island;
        R->Walker=Pawn;
        R->Access.Installation=Saved?Saved->key.Installation:Fresh();
        R->Movement=Pawn->GetRootComponent();
        R->Moved=R->Movement->TransformUpdated.AddWeakLambda(this,
            [this](USceneComponent*,EUpdateTransformFlags,ETeleportType How)
            {
                if (Rig && How!=ETeleportType::None) Rig->Rack.Lines.BreakSweep();
            });
        Rig=R;
    }
    FCollisionQueryParams Filter;
    Filter.AddIgnoredActor(Pawn);
    Filter.AddIgnoredActor(Rig->Stand.Get());
    const auto Pose=Rig->Site.Pose;
    const auto Location=Eye(Pose);
    const auto Target=Pose.TransformPosition(FVector(0.,0.,140.));
    if (!Rig->Valid() || !Approach(*Pawn,Pose,Rig->Stand.Get()) ||
        World->LineTraceTestByChannel(Location,Target,ECC_Visibility,Filter))
    {
        if (Installing) Retire();
        return No("The workbench is obstructed");
    }
    auto* Lens=World->SpawnActor<ACameraActor>(Location,(Target-Location).Rotation(),Spawn);
    if (!Lens)
    {
        if (Installing) Retire();
        return No("Workshop view unavailable");
    }
    Lens->GetCameraComponent()->SetConstraintAspectRatio(false);
    Lens->GetCameraComponent()->SetFieldOfView(66.f);
    Rig->Lens=Lens;
    Rig->Orbit={};
    Rig->Rack.Show(false);
    if (Rig->AtHandle) {Rig->Model.C.Power.Released=true;Rig->AtHandle=false;}
    Rig->DropWire();
    Rig->Outside=Rig->Ticket=0;
    Rig->Access.Binding=Fresh();
    Rig->Access.Mode=S::Access::Edit;
    Rig->Model.Refresh(Rig->Access);
    if (Saved)
    {
        // A cold process may allocate the previous transient binding
        // first. Rotate it once. Do not consume until the site, actor,
        // view, grant and fully rebuilt installation have all passed.
        if (!Saved->mount(Rig->Model,Rig->Access))
        {
            Rig->Access.Binding=Fresh();
            Rig->Model.Refresh(Rig->Access);
            if (!Saved->mount(Rig->Model,Rig->Access))
            {
                // No input locks were taken. Leave() would pop somebody
                // else's locks if we let it see an active editor binding.
                Rig->Access.Binding=0;
                Lens->Destroy();
                Rig->Lens.Reset();
                Retire();
                return No("Could not restore this machine. Original record kept.");
            }
        }
        Rig->Charged=true;
    }
    Rig->HiddenHere=!PC.HiddenActors.Contains(Pawn);
    if (Rig->HiddenHere) PC.HiddenActors.Add(Pawn);
    Pawn->GetCharacterMovement()->StopMovementImmediately();
    Rig->Entry=Pawn->GetActorLocation();
    PC.SetIgnoreMoveInput(true);
    PC.SetIgnoreLookInput(true);
    PC.SetViewTarget(Lens);
    if (!Active(PC))
    {
        Leave();
        if (Installing) Retire();
        return No("The field view changed");
    }
    return Open();
}

USceneComponent* UWindwardWorkshop::RefitRoot(const APlayerController& PC,uint64 Binding) const
{
    if (!Active(PC) || Rig->Access.Binding!=Binding || Rig->Model.Previewed.Key.Sequence ||
        !Rig->CanWrite() || Read().Write.Status!=Ingenuity::Forge::Spatial::Result::Available) return nullptr;
    return Rig->Stand->GetRootComponent();
}

void UWindwardWorkshop::Leave()
{
    if (!Rig || !Rig->Editing()) return;
    auto& R=*Rig;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    R.Art.SuspendVelocity();
#endif
    if (auto* PC=Cast<AHorizonController>(R.Driver.Get())) PC->Refit.Reset();
    R.Access.Binding=0;
    R.Outside=WindwardDrive::Fresh();
    R.Ticket=0;
    R.Access.Mode=Ingenuity::Forge::Spatial::Access::Absent;
    R.Model.Release();
    R.Meter.Clear();
    auto* Lens=R.Lens.Get();
    if (auto* PC=R.Driver.Get())
    {
        if (R.HiddenHere && R.Walker.IsValid()) PC->HiddenActors.Remove(R.Walker.Get());
        PC->SetIgnoreLookInput(false);
        PC->SetIgnoreMoveInput(false);
        if (Lens && PC->GetViewTarget()==Lens && IsValid(PC->GetPawn()))
        {
            PC->SetViewTarget(PC->GetPawn());
            // Face the actual surveyed cabinet so a right strafe tracks
            // the free ends even if the original sight line was blocked.
            if (R.Walker.Get()==PC->GetPawn() && !PC->IsPaused() && R.Valid())
                PC->SetControlRotation(FRotator(-4.,R.Site.Pose.Rotator().Yaw,0.));
        }
    }
    R.HiddenHere=false;
    if (Lens) Lens->Destroy();
    R.Lens.Reset();
    if (R.Stand.IsValid())
    {
        R.Rack.Show(true);
#if !UE_BUILD_SHIPPING
        R.Contacted=R.Returned=R.Pairs=0;
        for (int I=0;I<3;++I)
        {
            R.Before[I]=R.Rack.Lines.Line[I].Nodes.back();
            R.Peak[I]=R.Recovery[I]=0.;
        }
#endif
    }
}

uint64 UWindwardWorkshop::WireBinding(const APlayerController& PC) const
{
    return Rig && Rig->Driver.Get()==&PC ? Rig->LeadStart.Binding : 0;
}
void UWindwardWorkshop::RetireCharged()
{
    if (Rig && Rig->Charged) Retire();
}

bool UWindwardWorkshop::CaptureCharged(const AIsland& Land,uint64 WorldKey,uint64 HostKey,Aether::RigImage& Image)
{
    if (!Rig || !Rig->Charged) return true;
    if (!Rig->Valid() || Rig->Island.Get()!=&Land || Rig->Editing() || !Rig->Outside ||
        Rig->LeadStart.Binding || Rig->AtHandle || Image.pending()) return false;
    const auto Position=Rig->Site.Pose.GetLocation()-Land.GetActorLocation();
    if (Position.ContainsNaN() || Position.GetAbsMax()>2000000.) return false;
    Image.x=FMath::RoundToInt(Position.X*10.);
    Image.y=FMath::RoundToInt(Position.Y*10.);
    Image.z=FMath::RoundToInt(Position.Z*10.);
    Image.yaw=FMath::RoundToInt(Rig->Site.Pose.Rotator().Yaw*1000.);
    const auto Right=Rig->OutsideGrant();
    auto& Board=Rig->Model;
    Board.Refresh(Right);
    const bool Captured=Image.capture(Board,Right,{WorldKey,HostKey,Right.Installation,WindwardDrive::Fresh()});
    Board.Refresh(Rig->Access);
    return Captured;
}

Ingenuity::Forge::Spatial::Stamp UWindwardWorkshop::MillPost(APlayerController& PC,AIsland& Land,FVector Intake) const
{
    using namespace Ingenuity::Forge::Spatial;
    if (!Rig || Rig->Island.Get()!=&Land || Rig->LeadStart.Binding || !Rig->InReach(PC) ||
        Land.GetNetMode()!=NM_Standalone || Intake.ContainsNaN()) return {};
    const auto Base=Rig->Site.Pose.GetLocation();
    if (FVector::DistSquared(Base,Intake)>400.*400. || FMath::Abs(Base.Z-Intake.Z)>40. ||
        !Rig->Path(Intake+FVector(0,0,35),Base+FVector(0,0,35))) return {};
    const auto Post=Rig->AimControl(PC);
    if (Post.Mode!=WalkInstall::Tool::Start || Post.Source || Post.Pin!=0 ||
        Post.Gate.Status!=Ingenuity::Forge::Spatial::Result::Available ||
        !Post.Item || Post.Item!=Rig->Model.C.Power.CellId) return {};
    return Post.Seen;
}

bool UWindwardWorkshop::DriveMill(APlayerController& PC,AIsland& Land,FVector Intake,FSeen Seen,
    uint64 Revision,Aether::Session& Trip)
{
    if (!Seen.Binding || MillPost(PC,Land,Intake)!=Seen) return false;
    auto& Board=Rig->Model;
    const auto Grant=Rig->OutsideGrant();
    Board.Refresh(Grant);
    const bool Applied=Aether::WaterWorkshop::turn(Board,Grant,Seen,Revision,Trip);
    Board.Refresh(Rig->Access);
    if (Applied) Rig->Charged=true;
    return Applied;
}

const char* UWindwardWorkshop::ChargeStaff(APlayerController& PC,AIsland& Land,Aether::WorkshopTap& Tap,Aether::Session& Trip)
{
    if (!Rig || Rig->Island.Get()!=&Land || Rig->LeadStart.Binding || !Rig->InReach(PC))
    {
        Tap.reset();
        return "Stand at your closed workshop and put the wire down.";
    }
    const auto Now=Rig->AimControl(PC);
    const double Before=Rig->Model.C.Power.ExportedJ;
    const auto* Reply=Tap.hold(Rig->Model,Rig->OutsideGrant(),Now,Trip,GetWorld()->GetTimeSeconds());
    if (Rig->Model.C.Power.ExportedJ>Before) Rig->Charged=true;
    if (Rig->Model.C.Revision!=Now.Seen.Revision && Now.Item)
    {
        Rig->Ticket=0;
        Rig->Offered={};
        Rig->Model.Refresh(Rig->Access);
    }
    return Reply;
}
bool UWindwardWorkshop::CancelWire(APlayerController& PC,uint64 Binding)
{
    if (!Binding || WireBinding(PC)!=Binding) return false;
    Rig->DropWire();
    return true;
}

bool UWindwardWorkshop::OfferControl(APlayerController& PC,WayfinderII::FDeviceView& Offer)
{
    using namespace WindwardDrive;
    if (!Rig || Rig->Driver.Get()!=&PC) return false;
    Rig->Ticket=0;
    if (Rig->Editing()) return false;
    auto& W=Rig->Model;
    const auto& Start=Rig->LeadStart;
    if (Start.Binding && (!Rig->InReach(PC) || !Start.Current(W,Rig->OutsideGrant())))
    {Rig->DropWire();return false;}
    auto Hit=Rig->AimControl(PC);
    if (Hit.Item && Hit.Installing() && Hit.Gate.Status==S::Result::Available)
    {
        // AimControl rechecked visibility, reach and the edit gate on this frame.
        if (Rig->Offered.PreviewRefused && Hit.SameDraft(Rig->Offered))
            Hit=Rig->Offered;
        else if (!Hit.Same(Rig->Offered) || !W.Previewed.Key.Sequence)
            Hit.Preview(W,Rig->OutsideGrant(),Start);
    }
    else if (W.Previewed.Key.Sequence || W.Previewed.Ghost || W.Previewed.Lead) W.ClearDraft();
    if (!Hit.Item && !Start.Binding) {Rig->Offered={};return false;}
    Rig->Offered=Hit;
    Rig->Painted=GFrameCounter;
    Offer={};
    Offer.Relevant=true;
    Offer.Binding=Start.Binding ? Start.Binding : Rig->Outside;
    if (Start.Binding)
    {
        Offer.Phase=WayfinderII::EDevicePhase::Wire;
        Offer.OriginCm=Rig->Site.Pose.TransformPosition(Unreal(Start.At));
    }
    Offer.Revision=Rig->Model.C.Revision;
    Offer.Ticket=Rig->Ticket=Fresh();
    Offer.Pin=-3;
    Offer.RollerSeat=Hit.Installing();
    Offer.Subject=Hit.Item;
    Offer.AimCm=Rig->Site.Pose.TransformPosition(Unreal(Hit.Target));
    if (!Hit.Item)
    {
        Offer.AimCm=Offer.OriginCm.GetValue();
        Offer.Part=TEXT("Workshop wire");
        Offer.Reason=TEXT("Aim at another visible post within reach");
        return true;
    }
    if (Hit.Pin>=0)
    {
        const auto& P=W.C.Built.Parts[W.C.Built.Index(Hit.Item)];
        Offer.Part=FString::Printf(TEXT("%s  %d"),UTF8_TO_TCHAR(Ingenuity::Forge::Name(P.Type)),Hit.Pin);
    }
    else if (Hit.Installing()) Offer.Part=TEXT("Normally closed roller");
    else Offer.Part=Hit.Op==S::Operation::Crank ? TEXT("Workshop crank") : TEXT("Workshop switch");
    Offer.Allowed=Hit.Gate.Status==S::Result::Available;
    if (Offer.Allowed) Offer.Verb=UTF8_TO_TCHAR(Hit.Verb());
    else Offer.Reason=UTF8_TO_TCHAR(Hit.Gate.Detail);
    return true;
}

Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::UseControl(APlayerController& PC,const WayfinderII::FDeviceView& Seen)
{
    using namespace WindwardDrive;
    if (!Rig || Rig->Driver.Get()!=&PC || !Rig->Ticket || Rig->Ticket!=Seen.Ticket)
        return No("Aim at the control again");
    Rig->Ticket=0;
    auto* Host=Cast<AHorizonController>(&PC);
    if (!Host || FFieldAccess::Read(*Host).BlocksNewInteraction() || GFrameCounter-Rig->Painted>1 ||
        !Seen.Allowed || !Seen.Relevant || Seen.Pin!=-3 ||
        Seen.Phase!=(Rig->LeadStart.Binding ? WayfinderII::EDevicePhase::Wire : WayfinderII::EDevicePhase::Idle) ||
        Seen.Binding!=(Rig->LeadStart.Binding ? Rig->LeadStart.Binding : Rig->Outside) ||
        Seen.OriginCm.IsSet()!=(Rig->LeadStart.Binding!=0) ||
        (Seen.OriginCm.IsSet() && !Seen.OriginCm.GetValue().Equals(
            Rig->Site.Pose.TransformPosition(Unreal(Rig->LeadStart.At)),.01)) ||
        Seen.Revision!=Rig->Model.C.Revision ||
        Seen.Subject!=Rig->Offered.Item || Seen.Verb!=UTF8_TO_TCHAR(Rig->Offered.Verb()) ||
        !Seen.AimCm.Equals(Rig->Site.Pose.TransformPosition(Unreal(Rig->Offered.Target)),.01))
        return No("Workshop control changed");
    const auto Now=Rig->AimControl(PC);
    if (!Rig->Offered.Same(Now)) return No("Workshop control moved or blocked");
    const auto Right=Rig->OutsideGrant();
    auto& W=Rig->Model;
    const auto Key=Now.Mode==S::WalkInstall::Tool::Start ? (Fresh() | (uint64(1)<<63)) : 0;
    const auto ResultNow=Now.Use(W,Right,Rig->LeadStart,Key);
    Rig->Offered={};
    if (ResultNow.Status==S::Result::Committed && Now.Op==S::Operation::Crank)
        Rig->AtHandle=!Now.WasTurning;
    W.Refresh(Rig->Access);
    return ResultNow;
}

void UWindwardWorkshop::RecheckSite()
{
    // A visit can commit while paused. The stationary rack won't tick
    // again until gameplay resumes, but its old terrain is already gone.
    if (!Rig || Rig->Valid()) return;
    Retire();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    UE_LOG(LogTemp,Display,TEXT("WORKSHOP_SITE retired=1 reason=visit"));
#endif
}

void UWindwardWorkshop::Retire()
{
    if (!Rig) return;
    Leave();
    if (auto* Root=Rig->Movement.Get()) Root->TransformUpdated.Remove(Rig->Moved);
    if (auto* Stand=Rig->Stand.Get())
    {
        Stand->SetActorEnableCollision(false);
        Rig->Art.Clear();
        Stand->Destroy();
    }
    Rig.Reset();
}
void UWindwardWorkshop::Deinitialize() {Retire();Super::Deinitialize();}
void UWindwardWorkshop::OnWorldEndPlay(UWorld& InWorld) {Retire();Super::OnWorldEndPlay(InWorld);}
bool UWindwardWorkshop::OwnsView(const APlayerController& PC) const
{
    return Rig && Rig->Editing() && Rig->Driver.Get()==&PC && Rig->Lens.IsValid() &&
        PC.GetViewTarget()==Rig->Lens.Get();
}
bool UWindwardWorkshop::Active(const APlayerController& PC) const {return Rig && Rig->OpenFor(PC);}
FTransform UWindwardWorkshop::Frame() const {return Rig ? Rig->Site.Pose : FTransform::Identity;}
const Ingenuity::Forge::Spatial::Snapshot& UWindwardWorkshop::Read() const
{
    static const Ingenuity::Forge::Spatial::Snapshot Empty{};
    return Rig && Rig->Driver.IsValid() && Rig->OpenFor(*Rig->Driver.Get()) ? Rig->Model.View : Empty;
}
bool UWindwardWorkshop::AdjustView(uint64 Binding,FVector2D Turn,FVector2D Pan,double Zoom,FPointCm Anchor,bool Reset)
{
    if (!BoardAvailable() || Rig->Access.Binding!=Binding || Turn.ContainsNaN() || Pan.ContainsNaN() ||
        !FMath::IsFinite(Zoom) || !FMath::IsFinite(Anchor.Norm())) return false;
    auto Next=Rig->Orbit;
    if (Reset) Next={};
    else
    {
        Next.Turn(Turn.X,Turn.Y);
        Next.Slide(Pan.X*Next.Distance,Pan.Y*Next.Distance);
        if (Zoom!=0.) Next.Zoom(Zoom,Anchor);
    }
    const auto& Pose=Rig->Site.Pose;
    const auto Eye=Pose.TransformPosition(WindwardDrive::Unreal(Next.Eye()));
    const auto Target=Pose.TransformPosition(WindwardDrive::Unreal(Next.Pivot));
    auto* Lens=Rig->Lens.Get();
    const auto Start=Lens->GetActorLocation();
    FCollisionQueryParams Filter;
    Filter.AddIgnoredActor(Rig->Walker.Get());
    Filter.AddIgnoredActor(Rig->Stand.Get());
    Filter.AddIgnoredActor(Lens);
    // A reset returns directly to the inspected station eye. During an
    // orbit the near plane must also clear the entire intervening segment.
    auto& Scene=*GetWorld();
    const auto Guard=FCollisionShape::MakeSphere(12.f);
    if (Scene.OverlapBlockingTestByChannel(Eye,FQuat::Identity,ECC_Camera,Guard,Filter) ||
        (!Reset && !Start.Equals(Eye,.01) &&
         Scene.SweepTestByChannel(Start,Eye,FQuat::Identity,ECC_Camera,Guard,Filter)) ||
        Scene.LineTraceTestByChannel(Eye,Target,ECC_Visibility,Filter)) return false;
    if (!Lens->SetActorLocationAndRotation(Eye,(Target-Eye).Rotation())) return false;
    Rig->Orbit=Next;
    return true;
}

bool UWindwardWorkshop::BoardAvailable() const
{
    if (!Rig || !Rig->CanWrite()) return false;
    const auto* PC=Cast<AHorizonController>(Rig->Driver.Get());
    return PC && !PC->Refit;
}
bool UWindwardWorkshop::Clear(FPointCm LocalPoint) const {return Clear(LocalPoint,0);}
bool UWindwardWorkshop::Clear(FPointCm LocalPoint,FKeyId Moving) const
{
    return Rig && Rig->CanWrite() && ClearAfterAccess(LocalPoint,Moving);
}
// Synchronous only. The caller checks reach and authority once for this pick.
bool UWindwardWorkshop::ClearAfterAccess(FPointCm LocalPoint,FKeyId Moving) const
{
    if (!Rig->ClearPoint(LocalPoint)) return false;
    const FPointCm Eye=Rig->LocalEye();
    const auto Delta=LocalPoint-Eye;
    const double Depth=Delta.Norm();
    if (!(Depth>0.)) return false;
    const auto& L=Rig->Model.C.Built;
    for (int I=0;I<L.Count;++I)
    {
        const auto& P=L.Parts[I];
        if (P.Id==Moving) continue;
        if (P.Terminal() && ((P.Post(0)-LocalPoint).Norm()<.01 || (P.Post(1)-LocalPoint).Norm()<.01)) continue;
        const double T=Ingenuity::Forge::Spatial::SurfaceHit(Eye,Delta*(1./Depth),P);
        if (T>0. && T<Depth-.1) return false;
    }
    return true;
}
bool UWindwardWorkshop::Visible(FKeyId Part) const
{
    if (!Rig || !Rig->CanWrite()) return false;
    const auto& L=Rig->Model.C.Built;
    const int I=L.Index(Part);
    if (I<0) return false;
    const auto& P=L.Parts[I];
    const FPointCm Eye=Rig->LocalEye();
    // Test the rim too. A generator can obscure the hub of a pulley.
    for (const auto& Offset:{FPointCm{},P.Up(),P.Side(),P.Up()*-1.,P.Side()*-1.})
    {
        const auto Aim=P.Pos+Offset*(.94*P.Radius);
        if (Ingenuity::Forge::Spatial::Nearest(L,Eye,Aim-Eye).Item==Part && Rig->ClearPoint(Aim)) return true;
    }
    return false;
}
UWindwardWorkshop::FKeyId UWindwardWorkshop::Hit(FPointCm Origin,FPointCm Direction,int& Pin) const
{
    Pin=-1;
    if (!Rig || !Rig->CanWrite()) return 0;
    const FPointCm Eye=Rig->LocalEye();
    if (!((Origin-Eye).Norm()<100. && Direction.X>0.)) return 0;
    const auto Picked=Ingenuity::Forge::Spatial::Nearest(Rig->Model.C.Built,Origin,Direction);
    if (!Picked.Item || !Rig->ClearPoint(Origin+Direction*(Picked.Distance/Direction.Norm()))) return 0;
    Pin=Picked.Pin;
    return Picked.Item;
}
UWindwardWorkshop::FKeyId UWindwardWorkshop::LeadHit(FPointCm Eye,FPointCm Direction,int Cycle,int* Overlaps) const
{
    if (Overlaps) *Overlaps=0;
    if (Cycle<0 || !BoardAvailable() || Rig->Model.Previewed.Key.Sequence || Rig->Model.Previewed.Ghost)
        return 0;
    const double Length=Direction.Norm();
    const auto& C=Rig->Model.C;
    const auto& L=C.Built;
    if (!L.Wires || !((Eye-Rig->LocalEye()).Norm()<100. && Direction.X>0.) ||
        !Ingenuity::Forge::FlexibleDetail::Finite(Length) || Length<1.e-7 ||
        Ingenuity::Forge::Spatial::Nearest(L,Eye,Direction).Item) return 0;
    const auto Unit=Direction*(1./Length);
    Ingenuity::Forge::Spatial::LeadPicks Picks;
    Ingenuity::Forge::Spatial::Polyline Points{};
    for (int I=0;I<L.Wires;++I)
        if (Rig->Art.ReadLead(C,I,Points))
            Picks.Offer(L.Cables[I].Id,Points,Eye,Unit,[&](FPointCm P){return ClearAfterAccess(P,0);},
                Ingenuity::Forge::Copper::StockFor(L.Cables[I].Stock).RadiusCm());
    if (Overlaps) *Overlaps=Picks.Count;
    return Picks.Pick(Cycle);
}
Ingenuity::Forge::Spatial::Conductor UWindwardWorkshop::TraceLead(FSeen Seen,FKeyId Item) const
{
    if (!BoardAvailable()) return {};
    const auto& M=Rig->Model;
    namespace Cable=Ingenuity::Forge::Spatial;
    return Cable::MeasureLeadWith(Rig->Access,M.C,M.Blade,Seen,Item,
        [&](int Slot,Cable::Polyline& Points,double& Slack)->Cable::Reply
        {
            if (!Rig->Art.ReadLead(M.C,Slot,Points,&Slack))
                return {Cable::Result::Pending,Cable::Reason::Busy,"Updating wire"};
            return {Cable::Result::Available,Cable::Reason::None,"Installed lead"};
        });
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::CanAdjustLead(FSeen Seen,FKeyId Item,int Steps) const
{
    if (!BoardAvailable()) return {};
    Ingenuity::Forge::Layout Next;
    return Rig->Model.CheckLead(Rig->Access,Seen,Item,Steps,Next);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::AdjustLead(FSeen Seen,FKeyId Item,int Steps)
{
    if (!BoardAvailable()) return {};
    return Rig->Model.AdjustLead(Rig->Access,Seen,Item,Steps);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::CanGauge(FSeen Seen,FKeyId Item,int Steps) const
{
    if (!BoardAvailable()) return {};
    Ingenuity::Forge::Layout Next;
    return Rig->Model.CheckLead(Rig->Access,Seen,Item,Steps,Next,true);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::Gauge(FSeen Seen,FKeyId Item,int Steps)
{
    if (!BoardAvailable()) return {};
    return Rig->Model.AdjustLead(Rig->Access,Seen,Item,Steps,true);
}
Ingenuity::Forge::Spatial::Proposal UWindwardWorkshop::Preview(FSeen Seen,const Ingenuity::Forge::Spatial::Request& Request)
{
    if (!BoardAvailable()) return {};
    auto Proposal=Rig->Model.Preview(Rig->Access,Seen,Request);
    if (Proposal.Key.Sequence && Proposal.Lead &&
        (!Clear(Proposal.Lead->P[1]) || !Clear(Proposal.Lead->P[4])))
    {
        Rig->Model.Cancel(Proposal.Key);
        Proposal={};
        Proposal.State=Ingenuity::Forge::Spatial::Reject(Ingenuity::Forge::Spatial::Reason::Clearance,"Post is hidden");
    }
    return Proposal;
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::Submit(FToken Token)
{
    if (!BoardAvailable()) return {};
    const auto& P=Rig->Model.Previewed;
    if (P.Key==Token && Token.Sequence && ((P.Ghost && !Rig->ClearPoint(P.Ghost->Pos)) ||
        (P.Lead && (!Clear(P.Lead->P[1]) || !Clear(P.Lead->P[4])))))
    {
        Rig->Model.Cancel(Token);
        return Ingenuity::Forge::Spatial::Reject(Ingenuity::Forge::Spatial::Reason::Clearance,"View obstructed");
    }
    return Rig->Model.Submit(Rig->Access,Token);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::Cancel(FToken Token)
{
    if (!Rig || !Rig->Editing()) return {};
    return Rig->Model.Cancel(Token);
}
void UWindwardWorkshop::ClearRejected(FSeen Seen)
{
    if (Rig && Rig->Editing() && Rig->Model.View.Seen==Seen &&
        !Rig->Model.Previewed.Key.Sequence && Rig->Model.Previewed.Ghost)
        Rig->Model.ClearDraft();
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::CanStarter(FSeen Seen) const
{
    if (!BoardAvailable()) return {};
    return Rig->Model.Can(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Starter);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::Starter(FSeen Seen)
{
    if (!BoardAvailable()) return {};
    return Rig->Model.Act(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Starter);
}
void UWindwardWorkshop::ReadRail(FSeen Seen,FReply& DriveGate,FReply& UndoGate) const
{
    DriveGate={};
    UndoGate={};
    if (!BoardAvailable()) return;
    using Op=Ingenuity::Forge::Spatial::Operation;
    DriveGate=Rig->Model.Can(Rig->Access,Seen,Op::Crank);
    UndoGate=Rig->Model.Can(Rig->Access,Seen,Op::Undo);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::CanUndo(FSeen Seen) const
{
    if (!BoardAvailable()) return {};
    return Rig->Model.Can(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Undo);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::Undo(FSeen Seen)
{
    if (!BoardAvailable()) return {};
    return Rig->Model.Act(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Undo);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::CanRedo(FSeen Seen) const
{
    if (!BoardAvailable()) return {};
    return Rig->Model.Can(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Redo);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::Redo(FSeen Seen)
{
    if (!BoardAvailable()) return {};
    return Rig->Model.Act(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Redo);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::CanRemove(FSeen Seen,FKeyId Item) const
{
    if (!BoardAvailable()) return {};
    return Rig->Model.Can(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Remove,Item);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::Remove(FSeen Seen,FKeyId Item)
{
    if (!BoardAvailable()) return {};
    return Rig->Model.Act(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Remove,Item);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::CanCrank(FSeen Seen) const
{
    if (!BoardAvailable()) return {};
    return Rig->Model.Can(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Crank);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::Crank(FSeen Seen)
{
    if (!BoardAvailable()) return {};
    return Rig->Model.Act(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Crank);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::CanSwitch(FSeen Seen,FKeyId Item) const
{
    if (!BoardAvailable()) return {};
    return Rig->Model.Can(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Switch,Item);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::Switch(FSeen Seen,FKeyId Item)
{
    if (!BoardAvailable()) return {};
    return Rig->Model.Act(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Switch,Item);
}

Ingenuity::Forge::Spatial::ProbeSample UWindwardWorkshop::ReadProbes(FSeen Seen)
{
    if (!BoardAvailable()) return {};
    auto& W=Rig->Model;
    if (W.Previewed.Key.Sequence || W.Previewed.Ghost || W.View.Seen!=Seen) return {};
    if (!Rig->Meter.Open(Rig->Stand->GetRootComponent())) return {};
    return Rig->Meter.Contacts.Read(Rig->Access,W.C,W.Blade,Seen);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::PlaceProbe(FSeen Seen,
    Ingenuity::Forge::Spatial::ProbeSide Side,FKeyId Item,int Pin)
{
    using namespace WindwardDrive;
    if (!BoardAvailable()) return No("Workshop unavailable");
    auto& W=Rig->Model;
    if (W.View.Seen!=Seen) return S::Reject(Reason::Stale,"Read the current workshop");
    if (W.Previewed.Key.Sequence || W.Previewed.Ghost) return No("Finish the current edit");
    const auto& L=W.C.Built;
    const int I=L.Index(Item);
    if (!Item || I<0 || Pin<0 || Pin>1 || !L.Parts[I].Terminal() ||
        !ClearAfterAccess(L.Parts[I].Post(Pin),0))
        return S::Reject(Reason::BadPost,"Choose a visible post");
    if (!Rig->Meter.Open(Rig->Stand->GetRootComponent())) return No("Meter unavailable");
    return Rig->Meter.Contacts.Place(Rig->Access,W.C,W.Blade,Seen,Side,Item,Pin);
}
void UWindwardWorkshop::LiftProbe(Ingenuity::Forge::Spatial::ProbeSide Side)
{
    if (Rig) Rig->Meter.Contacts.Lift(Side);
}
void UWindwardWorkshop::ClearProbes()
{
    if (Rig) Rig->Meter.Clear();
}
