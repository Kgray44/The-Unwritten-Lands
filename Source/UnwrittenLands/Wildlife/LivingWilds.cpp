#include "LivingWilds.h"
#include "WildEcology.h"
#include "WildSenses.h"
#include "WildClimb.h"
#include "WildRabbit.h"
#include "WildPerch.h"
#include "../ExpeditionMode.h"
#include "WildCoveUE.h"
#include "../Horizon.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

void UWildlifeWorld::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);
    if (!InWorld.IsGameWorld() || IsRunningCommandlet()) return;
    const TCHAR* Args=FCommandLine::Get();
    const ENetMode Net=InWorld.GetNetMode();
    const bool Isolated=FParse::Param(Args,TEXT("FiveFaces")) ||
        FParse::Param(Args,TEXT("ExplorerCourse")) || FParse::Param(Args,TEXT("Embodiment"));
    if (!Unwritten::Expedition::WildlifeHost(
        UGameplayStatics::GetCurrentLevelName(&InWorld,true)==TEXT("L_Windward"),
        Net!=NM_Client,Net==NM_Standalone || Net==NM_ListenServer,
        !WITH_EDITOR && UE_BUILD_DEVELOPMENT,Isolated,
        FParse::Param(Args,TEXT("LivingWilds")),FParse::Param(Args,TEXT("NoLivingWilds")))) return;
    Host=InWorld.SpawnActor<ALivingWilds>();
}

bool UWildlifeWorld::ReadWarrens(const AIsland& Land,TArray<Wilds::Warren::Mouth>& Out) const
{
    Out.Reset();
    return Host.IsValid() && Host->ReadWarrens(Land,Out);
}

bool ALivingWilds::ReadWarrens(const AIsland& Land,TArray<Wilds::Warren::Mouth>& Out) const
{
    Out.Reset();
    if (!HasAuthority() || Island.Get()!=&Land || !Land.Ready || !bUnderstory ||
        SurveyForestVersion!=2 || Land.Recipe.ForestVersion!=2 || !Census.World.IsValid() ||
        Land.WorldId!=Census.World || Land.Digest!=Census.Terrain || Land.Recipe.Version!=Census.Recipe ||
        Land.AuthoredRevision!=Census.Revision || !Land.ReadyCanopy() || !Wilds::AdmitsHabitat(Land)) return false;
    for (const auto& S:Census.Sites)
        if (S.Kind==Wilds::Rabbit && S.Den.Home.Id) Out.Add(S.Den.Home);
    return true;
}

uint64 UWildlifeWorld::PresentationFor(const FGuid& World) const
{
    const auto* Land=Source.Get();
    return World.IsValid() && Land && Land->Ready && Land->WorldId==World &&
        Wilds::AdmitsHabitat(*Land) && (Presented.IsEmpty() || Presented[0].World==World)
        ? PresentationSerial : 0;
}

TConstArrayView<FWildSubject> UWildlifeWorld::Subjects() const
{
    if (Presented.IsEmpty() || !PresentationFor(Presented[0].World)) return {};
    return Presented;
}

bool UWildlifeWorld::Observe(FVector Eye,FVector Direction,FWildSubject& Out) const
{
    return Observe(Eye,Direction,Out,FCollisionQueryParams::DefaultQueryParam);
}

bool UWildlifeWorld::Observe(FVector Eye,FVector Direction,FWildSubject& Out,const FCollisionQueryParams& Query) const
{
    Out={};
    if (Eye.ContainsNaN() || Direction.ContainsNaN() || !Direction.Normalize()) return false;
    double Best=25000.;
    const FWildSubject* Hit=nullptr;
    for (const FWildSubject& Candidate:Subjects())
    {
        const FVector Offset=Candidate.Center-Eye;
        const double Along=Offset|Direction;
        if (Along<=0. || Along>=Best ||
            (Offset-Along*Direction).SizeSquared()>FMath::Square(Candidate.RadiusCm)) continue;
        Hit=&Candidate;
        Best=Along;
    }
    if (!Hit || GetWorld()->LineTraceTestByChannel(Eye,Hit->Center,ECC_Visibility,Query)) return false;
    Out=*Hit;
    return true;
}

ALivingWilds::ALivingWilds()
{
    bReplicates=true;
    bAlwaysRelevant=true;
    SetNetUpdateFrequency(5.f);
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickGroup=TG_PostUpdateWork;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Habitat")));
    if (IsRunningCommandlet() && FParse::Param(FCommandLine::Get(),TEXT("AuthorWilds"))) return;
    // Hard references make the assets cookable with the native class.
    static ConstructorHelpers::FObjectFinderOptional<UWildlifePalette> Style(
        TEXT("/Game/UnwrittenLands/Wildlife/DA_WindwardFauna.DA_WindwardFauna"));
    Palette=Style.Get();
}

void ALivingWilds::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ALivingWilds,Census);
}

double FWildSite::Alarm(double Time) const
{
    const auto Level=Wilds::Alarm{AlarmEpoch,Initial,bAlarm?1.:0.}.At(Time,Wilds::Species(Kind));
    return Kind==Wilds::Squirrel && bHold && !bAlarm ?
        Wilds::Bark::Listen(Key,AlarmEpoch,Time,Level) : Level;
}

#if WITH_EDITOR
TArray<FVector> ALivingWilds::ReviewSites(int32 Kind) const
{
    TArray<FVector> Result;
    if (!FParse::Param(FCommandLine::Get(),TEXT("WildsAudit")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("unattended")) ||
        !Island || !Island->Ready || !Census.World.IsValid() || Census.World!=Island->WorldId) return Result;
    for (const auto& S:Census.Sites)
        if (S.Kind==Kind) Result.Add(S.Origin);
    return Result;
}
int64 ALivingWilds::ReviewCensus() const
{
    if (ReviewSites(int32(Wilds::Gull)).IsEmpty()) return -1;
    uint32 Hash=GetTypeHash(Census.World)^Census.Terrain;
    for (const auto& S:Census.Sites)
    {
        Hash=Coast::Scramble(Hash^S.Key^GetTypeHash(S.AlarmEpoch)^uint32(S.bAlarm)^(uint32(S.bHold)<<1));
        if (S.Kind==Wilds::Rabbit && S.RabbitLeg.Num())
        {
            const auto& Leg=S.RabbitLeg[0];
            Hash=Coast::Scramble(Hash^S.Serial^GetTypeHash(Leg.Start)^GetTypeHash(Leg.To)^GetTypeHash(Leg.From));
        }
        if (S.Kind==Wilds::Deer || S.Kind==Wilds::Squirrel)
            Hash=Coast::Scramble(Hash^S.Serial);
        if (S.Kind==Wilds::Trout)
            for (const auto& D:S.TroutLeg)
                Hash=Coast::Scramble(Hash^S.Serial^D.Mode^GetTypeHash(D.Start)^GetTypeHash(D.ToX)^GetTypeHash(D.ToY));
        if (S.Kind==Wilds::Thrush)
            Hash=Coast::Scramble(Hash^S.Serial^GetTypeHash(S.Origin)^GetTypeHash(S.Landing)^GetTypeHash(S.Takeoff));
        for (int I=0;I<Wilds::Catalogue[S.Kind].Group;++I)
            Hash=Coast::Scramble(Hash^Wilds::Member(S.Key,I));
    }
    return Hash;
}
#endif

namespace Wilds
{
// Called only by authority Sense. A quiet observer and a second offscreen
// pawn both count. Re-evaluate before the alarm transition shortcut.
static Cue GuideSchool(const AIsland& Land,FWildSite& S,double Now,
    TConstArrayView<Walker> Visitors,SenseWork& Work,bool Audit,bool& Updated)
{
    const auto Right=FVector(-S.Forward.Y,S.Forward.X,0.);
    TArray<Dart::Foot,TInlineAllocator<4>> Nearby;
    for (const auto& Visitor:Visitors)
    {
        const FVector Offset=Visitor.Feet-S.Origin;
        if (Offset.SizeSquared2D()>1350.*1350.) continue;
        Nearby.Add(Dart::Foot{Offset|S.Forward,Offset|Right,Visitor.Feet.Z,Visitor.Speed,Visitor.StillFor});
    }
    if (Nearby.IsEmpty() && S.TroutLeg.IsEmpty()) return Cue::None;
    const auto Wet=[&](double X,double Y,double Minimum)
    {
        ++Work.WaterTests;
        const auto Water=Confluence::At(Land,S.Origin+X*S.Forward+Y*Right);
        return Water.World==Land.WorldId && Water.Body==Confluence::EBody::Channel &&
            Water.SurfaceM.IsSet() && Water.DepthM>=Minimum;
    };
    Cue Result=Cue::None;
    bool Active=false;
    for (int I=0;I<Catalogue[Trout].Group;++I)
    {
        const auto Current=TroutTrip(S,I,Now);
        if (Nearby.IsEmpty() && (!S.TroutLeg.IsValidIndex(I) || !S.TroutLeg[I].Mode)) continue;
        {
            ++Work.Positions;
            const auto Fish=Motion(Land,S,I,Now,1.,0.,FVector::ZeroVector,&Current);
            // A shallow turn can invalidate the nose while the center
            // remains submerged. Keep guiding it. Only discard an invalid
            // leg out of range after checking the ordinary wet pose.
            if (!Fish.Valid && Nearby.IsEmpty())
            {
                const auto Normal=Swim(S.Key,I,Now,S.UpstreamCm,S.DownstreamCm);
                if (Wet(Normal.Along,Normal.Across,Dart::BodyM))
                {
                    const auto Saved=S.TroutLeg[I];
                    S.TroutLeg[I].Mode=0;
                    if (Motion(Land,S,I,Now,1.,0.,FVector::ZeroVector,&Normal).Valid)
                    {
                        Updated=true;
                        continue;
                    }
                    S.TroutLeg[I]=Saved;
                }
            }
            for (int J=0;J<Nearby.Num();++J)
                Nearby[J].Z-=Fish.Position.Z;
            FWildDart Move=S.TroutLeg.IsValidIndex(I) ? S.TroutLeg[I] : FWildDart{};
            const auto Change=Dart::Guide(Move,Now,Current,S.UpstreamCm,S.DownstreamCm,Nearby,S.bAlarm,
                Unit(Member(S.Key,I)),Wet,[&](double T){return Swim(S.Key,I,T,S.UpstreamCm,S.DownstreamCm);});
            for (auto& P:Nearby) P.Z+=Fish.Position.Z;
            if (Change.Alarm) Result=Cue::Water;
            if (Change.Updated)
            {
                if (S.TroutLeg.IsEmpty()) S.TroutLeg.SetNum(Catalogue[Trout].Group);
                Move.StartYaw=double(Fish.Facing.Yaw)-8.*FMath::Sin(Now*2.+Tau*Unit(Member(S.Key,I)))-12.*S.Alarm(Now);
                S.TroutLeg[I]=Move;
                Updated=true;
                if (Audit)
                    UE_LOG(LogTemp,Display,TEXT("WILDS_DART key=%u id=%u clock=%.4f mode=%d from=%.2f,%.2f to=%.2f,%.2f duration=%.4f alarm=%d"),
                        S.Key,Member(S.Key,I),Now,int(Move.Mode),Move.X,Move.Y,Move.ToX,Move.ToY,Move.Duration,int(Change.Alarm));
            }
            Active|=Move.Mode!=0;
        }
    }
    if (!Active && !S.TroutLeg.IsEmpty()) S.TroutLeg.Reset();
    if (Updated) ++S.Serial;
    return Result;
}
}

void ALivingWilds::Sense(double Now)
{
    // No camera or audio listener here. A listen server considers remote pawns too.
    static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("WildsAudit"));
    TRACE_CPUPROFILER_EVENT_SCOPE_CONDITIONAL(Wilds_Sense,Audit);
    const double Start=Audit ? FPlatformTime::Seconds() : 0.;
    Wilds::SenseWork Work;
    TArray<Wilds::Walker,TInlineAllocator<4>> Players;
    decltype(Visitors) Present;
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
    {
        const auto* PC=It->Get();
        APawn* Walker=PC ? PC->GetPawn() : nullptr;
        if (!IsValid(Walker)) continue;
        const FVector Feet=Walker->GetNavAgentLocation();
        const double Speed=Walker->GetVelocity().Size2D()*.01;
        const auto* Previous=Visitors.FindByPredicate([Walker](const FWildVisitor& Player)
        {
            return Player.Pawn.Get()==Walker;
        });
        const bool Still=Previous && Now>=Previous->Since &&
            Wilds::StillAtAnchor(Speed,.0001*FVector::DistSquared(Previous->Anchor,Feet));
        const auto& Visit=Present.Add_GetRef(Still ? *Previous : FWildVisitor{Walker,Feet,Now});
        const auto* Person=Cast<ACharacter>(Walker);
        const auto* Capsule=Person && Person->bIsCrouched ? Person->GetCapsuleComponent() : nullptr;
        const double Sight=Capsule ? Wilds::SightHeightCm(true,Capsule->GetScaledCapsuleHalfHeight(),
                                                         Person->CrouchedEyeHeight) : Wilds::StandingSightCm;
        Players.Add(Wilds::Walker{Feet,Speed,Now-Visit.Since,Sight});
    }
    Visitors=MoveTemp(Present);
    for (FWildSite& Site:Census.Sites)
    {
        if (Site.Kind==Wilds::Deer)
        {
            if (Wilds::GuideDeer(*GetWorld(),*Island,Site,Now,Players,Work,Audit,bUnderstory)) ForceNetUpdate();
            continue;
        }
        if (Site.Kind==Wilds::Rabbit)
        {
            if (Wilds::GuideRabbit(*GetWorld(),*Island,Site,Now,Players,Work,Audit)) ForceNetUpdate();
            continue;
        }
        if (Site.Kind==Wilds::Thrush && Wilds::LandThrush(Site,Now)) ForceNetUpdate();
        bool Moved=false;
        FVector Away=FVector::ZeroVector;
        const auto Response=Site.Kind==Wilds::Trout ?
            Wilds::GuideSchool(*Island,Site,Now,Players,Work,Audit,Moved) :
            Wilds::PlayerCue(*GetWorld(),*Island,Site,Now,Players,Work,Away,Audit);
        if (Moved) ForceNetUpdate();
        const bool Near=Response!=Wilds::Cue::None;
        // Losing sight behind the trunk is different from being safe
        // to feed. Keep the sampled scramble, including a fresh threat
        // that interrupts this rest through GuideClimber's NewThreat.
        if (Site.Kind==Wilds::Squirrel && Site.bAlarm && !Near &&
            bUnderstory && SurveyForestVersion==2 && Site.Climb.Num()==1 && !Site.Excursion.Num())
        {
            const auto& GripLeg=Site.Climb[0];
            Site.bHold=GripLeg.bSharedTrunk && GripLeg.To.Y>=98. && Wilds::Bark::Clear(Wilds::Grip(GripLeg.To));
            if (Site.bHold)
                Site.NextForage=FMath::Max(Site.NextForage,Wilds::Bark::WatchUntil(Site.Key,Now));
        }
        if (Site.Kind==Wilds::Squirrel && Site.Climb.Num() &&
            (Site.Excursion.Num() || Near || Now>=Site.NextForage))
        {
            const auto Sky=Island->ClimateAt(Now);
            const FVector Here=Wilds::SquirrelPoint(Site,Now);
            const double Active=Wilds::Activity(Wilds::Squirrel,Sky.Elevation,Island->RainAt(Here,Now),
                Island->WindAt(Now).Size()+Island->GustAt(Here,Now),Site.Shelter);
            if (Wilds::GuideSquirrel(*GetWorld(),*Island,Site,Now,Near,Away,Active,bUnderstory,
                                     SurveyForestVersion==2,Players,Audit,Work))
            {
                ForceNetUpdate();
                const auto& Leg=Site.Climb[0];
                if (Audit && !Site.Excursion.Num() && Leg.Start==Now)
                    UE_LOG(LogTemp,Display,TEXT("WILDS_CLIMB key=%u clock=%.3f threat=%d from=%.3f,%.3f to=%.3f,%.3f duration=%.3f"),
                        Site.Key,Now,int32(Near),Leg.From.X,Leg.From.Y,Leg.To.X,Leg.To.Y,Leg.Duration);
            }
        }
        if (Site.Kind==Wilds::Thrush && Wilds::FlushThrush(*GetWorld(),*Island,Site,Now,Players,Near))
        {
            ForceNetUpdate();
            if (Audit)
                UE_LOG(LogTemp,Display,TEXT("WILDS_FLIGHT id=%u from=%s to=%s seconds=%.3f threat=%d"),
                    Site.Key,*Site.Origin.ToString(),*Site.Landing.ToString(),Site.FlightTime,int(Near));
        }
        if (Near==Site.bAlarm) continue;
        Site.Turn=float(Wilds::ReturnTurn(Now,Site.AlarmEpoch,Site.Turn,Site.bAlarm));
        Site.Initial=float(Site.Alarm(Now));
        if (Near && Site.Kind==Wilds::Squirrel) Site.bHold=false;
        Site.AlarmEpoch=Now;
        Site.bAlarm=Near;
        ++Site.Serial;
        if (Audit)
            UE_LOG(LogTemp,Display,TEXT("WILDS_ALARM kind=%d clock=%.3f target=%d from=%.3f cue=%d x=%.1f y=%.1f players=%d hold=%d key=%u"),
                   int32(Site.Kind),Now,int32(Near),Site.Initial,int32(Response),
                   Site.Origin.X,Site.Origin.Y,Players.Num(),int32(Site.bHold),Site.Key);
        ForceNetUpdate();
    }
    if (Audit)
        UE_LOG(LogTemp,Display,TEXT("WILDS_SENSE clock=%.3f ms=%.4f players=%d poses=%d rays=%d corridor_queries=%d deer_sweeps=%d squirrel_plans=%d squirrel_probes=%d squirrel_sweeps=%d"),
               Now,1000.*(FPlatformTime::Seconds()-Start),Players.Num(),Work.Positions,Work.Traces,Work.WaterTests,Work.DeerSweeps,
               Work.SquirrelPlans,Work.SquirrelProbes,Work.SquirrelSweeps);
}

void ALivingWilds::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (Shelters && (!HasAuthority() || !IsValid(Island))) DropShelters();
    if (!IsValid(Island))
    {
        TActorIterator<AIsland> It(GetWorld());
        Island=It ? *It : nullptr;
    }
    const auto* Clock=GetWorld()->GetGameState();
    if (!Clock || !IsValid(Island) || !Island->Ready || !Island->WorldId.IsValid())
    {
        if (Shelters) DropShelters();
        if (Presentation) Release();
        return;
    }
    if (!Wilds::AdmitsHabitat(*Island))
    {
        if (Shelters) DropShelters();
        if (Presentation) Release();
        if (HasAuthority() && Census.World.IsValid())
        {
            Census={};
            ForceNetUpdate();
        }
        return;
    }
    const double Now=Clock->GetServerWorldTimeSeconds();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    int32 CheckSite=INDEX_NONE;
    const TCHAR* CheckView=nullptr;
#endif
    if (HasAuthority())
    {
        if (Census.World!=Island->WorldId || Census.Terrain!=Island->Digest ||
            Census.Revision!=Island->AuthoredRevision || Census.Recipe!=Island->Recipe.Version ||
            SurveyForestVersion!=Island->Recipe.ForestVersion)
        {
            if (Island->Recipe.Version==8 && PendingCove==Island->WorldId && Now<NextSense) return;
            Release();
            DropShelters();
            Visitors.Reset();
            Survey(Now);
            if (!Census.World.IsValid())
            {
                PendingCove=Island->WorldId;
                NextSense=Now+.5;
                return;
            }
            PendingCove.Invalidate();
            NextSense=Now;
            ForceNetUpdate();
        }
        if (Shelters) ValidateShelters(Now);
        if (Now>=NextSense)
        {
            Sense(Now);
            NextSense=Now+.1;
        }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (WalkCase) WalkShelter(Now,CheckSite,CheckView);
#endif
    }
    if (GetNetMode()==NM_DedicatedServer) return;
    if (Census.World!=Island->WorldId || Census.Terrain!=Island->Digest || Census.Revision!=Island->AuthoredRevision || Census.Recipe!=Island->Recipe.Version)
    {
        if (Presentation) Release();
        return;
    }
    if (DisplayWorld!=Census.World) Release();
    DisplayWorld=Census.World;
    Draw(Now);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (CheckView && WalkCase && FParse::Param(FCommandLine::Get(),TEXT("WarrenObserve")))
        InspectWalkSubject(Now,CheckSite,CheckView);
#endif
}

void ALivingWilds::EndPlay(const EEndPlayReason::Type Reason)
{
    DropShelters();
    Release();
    Super::EndPlay(Reason);
}
