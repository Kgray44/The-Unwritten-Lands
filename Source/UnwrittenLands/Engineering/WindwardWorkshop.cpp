#include "WindwardWorkshop.h"
#include "WorkshopDrive.h"
#include "WorkshopSite.h"
#include "WorkshopArt.h"
#include "TouchRack.h"
#include "../Hydrology/WaterQuery.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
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
    Ingenuity::Forge::Spatial::Workbench Model;
    Ingenuity::FTouchRack Rack;
    Ingenuity::Forge::Spatial::Grant Access;
    Ingenuity::Flex::Point Wind{};
    TWeakObjectPtr<AIsland> Island;
    TWeakObjectPtr<ACharacter> Walker;
    TWeakObjectPtr<APlayerController> Driver;
    TWeakObjectPtr<AActor> Stand;
    TWeakObjectPtr<ACameraActor> Lens;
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
        return !Driver->GetWorld()->LineTraceTestByChannel(WindwardDrive::Eye(Site.Pose),
            Site.Pose.TransformPosition(WindwardDrive::Unreal(P)),ECC_Visibility,Filter);
    }
    bool CanWrite() const
    {
        return Driver.IsValid() && OpenFor(*Driver.Get()) &&
            WindwardDrive::Approach(*Walker.Get(),Site.Pose,Stand.Get());
    }
    void Step(double Dt)
    {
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
        if (Model.Dirty || Art.Awake() || Sample)
        {
            const auto& P=Model.Previewed;
            // Rejected proposals have no cancellation token. Wayfinder
            // draws their explanatory outline until its own drag ends.
            Art.Present(Model.C,Model.Blade,P.Key.Sequence ? &P : nullptr,Dt,Travel,Wind);
#if !UE_BUILD_SHIPPING
            const auto& C=Model.C;
            if (!LampSeen && C.Network.Valid && C.Power.OutputW>0. && C.Network.Generator>0.)
                for (int I=0;I<C.Built.Count;++I)
                    if (C.Built.Parts[I].Type==Ingenuity::Forge::Kind::Lamp && C.Network.Lamps[I]>0.)
                    {
                        const double Watts=C.Power.OutputW*C.Network.Lamps[I]/C.Network.Generator;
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
    if (Installing)
    {
        TActorIterator<AIsland> It(World);
        if (!It) return No("Windward is not ready");
        AIsland* Island=*It;
        ++It;
        if (It) return No("Wait for world travel to finish");
        auto R=MakeShared<FWindwardRig>();
        if (!R->Site.Find(*Island,*Pawn,PC.GetControlRotation().Yaw))
            return No(R->Site.Why);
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
        R->Stand=Bench;
        R->Driver=&PC;
        R->Island=Island;
        R->Walker=Pawn;
        R->Access.Installation=Fresh();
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
    Rig->Rack.Show(false);
    Rig->Access.Binding=Fresh();
    Rig->Access.Mode=S::Access::Edit;
    Rig->Model.Refresh(Rig->Access);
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
    if (auto* PC=Cast<AHorizonController>(R.Driver.Get())) PC->Refit.Reset();
    R.Access.Binding=0;
    R.Access.Mode=Ingenuity::Forge::Spatial::Access::Absent;
    R.Model.Release();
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
bool UWindwardWorkshop::Active(const APlayerController& PC) const {return Rig && Rig->OpenFor(PC);}
FTransform UWindwardWorkshop::Frame() const {return Rig ? Rig->Site.Pose : FTransform::Identity;}
const Ingenuity::Forge::Spatial::Snapshot& UWindwardWorkshop::Read() const
{
    static const Ingenuity::Forge::Spatial::Snapshot Empty{};
    return Rig && Rig->Driver.IsValid() && Rig->OpenFor(*Rig->Driver.Get()) ? Rig->Model.View : Empty;
}
bool UWindwardWorkshop::Clear(FPointCm LocalPoint) const
{
    if (!Rig || !Rig->CanWrite() || !Rig->ClearPoint(LocalPoint)) return false;
    const FPointCm Eye{-590.,0.,163.};
    const auto Delta=LocalPoint-Eye;
    const double Depth=Delta.Norm();
    if (!(Depth>0.)) return false;
    const auto& L=Rig->Model.C.Built;
    for (int I=0;I<L.Count;++I)
    {
        const auto& P=L.Parts[I];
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
    const FPointCm Eye{-590.,0.,163.};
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
    const FPointCm Eye{-590.,0.,163.};
    if (!((Origin-Eye).Norm()<100. && Direction.X>0.)) return 0;
    const auto Picked=Ingenuity::Forge::Spatial::Nearest(Rig->Model.C.Built,Origin,Direction);
    if (!Picked.Item || !Rig->ClearPoint(Origin+Direction*(Picked.Distance/Direction.Norm()))) return 0;
    Pin=Picked.Pin;
    return Picked.Item;
}
Ingenuity::Forge::Spatial::Proposal UWindwardWorkshop::Preview(FSeen Seen,const Ingenuity::Forge::Spatial::Request& Request)
{
    if (!Rig || !Rig->CanWrite()) return {};
    return Rig->Model.Preview(Rig->Access,Seen,Request);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::Submit(FToken Token)
{
    if (!Rig || !Rig->CanWrite()) return {};
    const auto& P=Rig->Model.Previewed;
    if (P.Ghost && !Rig->ClearPoint(P.Ghost->Pos))
        return Ingenuity::Forge::Spatial::Reject(Ingenuity::Forge::Spatial::Reason::Clearance,"View obstructed");
    return Rig->Model.Submit(Rig->Access,Token);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::Cancel(FToken Token)
{
    if (!Rig || !Rig->Editing()) return {};
    return Rig->Model.Cancel(Token);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::CanStarter(FSeen Seen) const
{
    if (!Rig || !Rig->CanWrite()) return {};
    return Rig->Model.Can(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Starter);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::Starter(FSeen Seen)
{
    if (!Rig || !Rig->CanWrite()) return {};
    return Rig->Model.Act(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Starter);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::CanUndo(FSeen Seen) const
{
    if (!Rig || !Rig->CanWrite()) return {};
    return Rig->Model.Can(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Undo);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::Undo(FSeen Seen)
{
    if (!Rig || !Rig->CanWrite()) return {};
    return Rig->Model.Act(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Undo);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::CanRemove(FSeen Seen,FKeyId Item) const
{
    if (!Rig || !Rig->CanWrite()) return {};
    return Rig->Model.Can(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Remove,Item);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::Remove(FSeen Seen,FKeyId Item)
{
    if (!Rig || !Rig->CanWrite()) return {};
    return Rig->Model.Act(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Remove,Item);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::CanCrank(FSeen Seen) const
{
    if (!Rig || !Rig->CanWrite()) return {};
    return Rig->Model.Can(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Crank);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::Crank(FSeen Seen)
{
    if (!Rig || !Rig->CanWrite()) return {};
    return Rig->Model.Act(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Crank);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::CanSwitch(FSeen Seen,FKeyId Item) const
{
    if (!Rig || !Rig->CanWrite()) return {};
    return Rig->Model.Can(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Switch,Item);
}
Ingenuity::Forge::Spatial::Reply UWindwardWorkshop::Switch(FSeen Seen,FKeyId Item)
{
    if (!Rig || !Rig->CanWrite()) return {};
    return Rig->Model.Act(Rig->Access,Seen,Ingenuity::Forge::Spatial::Operation::Switch,Item);
}
