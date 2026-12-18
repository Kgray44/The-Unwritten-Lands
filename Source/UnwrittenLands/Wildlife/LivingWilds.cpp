#include "LivingWilds.h"
#include "WildEcology.h"
#include "WildSenses.h"
#include "WildRabbit.h"
#include "WildPerch.h"
#include "../ExpeditionMode.h"
#include "../Horizon.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "GameFramework/Pawn.h"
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
    InWorld.SpawnActor<ALivingWilds>();
}

TConstArrayView<FWildSubject> UWildlifeWorld::Subjects() const
{
    if (Presented.IsEmpty() || !Source.IsValid() || !Source->Ready ||
        !Unwritten::Expedition::HasHabitat(Source->Recipe.Version) ||
        Source->WorldId!=Presented[0].World) return {};
    return Presented;
}

bool UWildlifeWorld::Observe(FVector Eye,FVector Direction,FWildSubject& Out) const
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
    if (!Hit || GetWorld()->LineTraceTestByChannel(Eye,Hit->Center,ECC_Visibility)) return false;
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
    return Wilds::Alarm{AlarmEpoch,Initial,bAlarm?1.:0.}.At(Time,Wilds::Species(Kind));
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
        if (S.Kind==Wilds::Thrush)
            Hash=Coast::Scramble(Hash^S.Serial^GetTypeHash(S.Origin)^GetTypeHash(S.Landing)^GetTypeHash(S.Takeoff));
        for (int I=0;I<Wilds::Catalogue[S.Kind].Group;++I)
            Hash=Coast::Scramble(Hash^Wilds::Member(S.Key,I));
    }
    return Hash;
}
#endif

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
        Players.Add(Wilds::Walker{Feet,Speed,Now-Visit.Since});
    }
    Visitors=MoveTemp(Present);
    for (FWildSite& Site:Census.Sites)
    {
        if (Site.Kind==Wilds::Rabbit)
        {
            if (Wilds::GuideRabbit(*GetWorld(),*Island,Site,Now,Players,Work,Audit)) ForceNetUpdate();
            continue;
        }
        if (Site.Kind==Wilds::Thrush && Wilds::LandThrush(Site,Now)) ForceNetUpdate();
        const auto Response=Wilds::PlayerCue(*GetWorld(),*Island,Site,Now,Players,Work);
        const bool Near=Response!=Wilds::Cue::None;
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
        Site.AlarmEpoch=Now;
        Site.bAlarm=Near;
        ++Site.Serial;
        if (Audit)
            UE_LOG(LogTemp,Display,TEXT("WILDS_ALARM kind=%d clock=%.3f target=%d from=%.3f cue=%d x=%.1f y=%.1f players=%d hold=%d"),
                   int32(Site.Kind),Now,int32(Near),Site.Initial,int32(Response),
                   Site.Origin.X,Site.Origin.Y,Players.Num(),int32(Site.bHold));
        ForceNetUpdate();
    }
    if (Audit)
        UE_LOG(LogTemp,Display,TEXT("WILDS_SENSE clock=%.3f ms=%.4f players=%d poses=%d rays=%d"),
               Now,1000.*(FPlatformTime::Seconds()-Start),Players.Num(),Work.Positions,Work.Traces);
}

void ALivingWilds::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!IsValid(Island))
    {
        TActorIterator<AIsland> It(GetWorld());
        Island=It ? *It : nullptr;
    }
    const auto* Clock=GetWorld()->GetGameState();
    if (!Clock || !Island || !Island->Ready || !Island->WorldId.IsValid())
    {
        if (Presentation) Release();
        return;
    }
    if (!Unwritten::Expedition::HasHabitat(Island->Recipe.Version))
    {
        if (Presentation) Release();
        if (HasAuthority() && Census.World.IsValid())
        {
            Census={};
            ForceNetUpdate();
        }
        return;
    }
    const double Now=Clock->GetServerWorldTimeSeconds();
    if (HasAuthority())
    {
        if (Census.World!=Island->WorldId || Census.Terrain!=Island->Digest || Census.Revision!=Island->AuthoredRevision || Census.Recipe!=Island->Recipe.Version)
        {
            Release();
            Visitors.Reset();
            Survey(Now);
            NextSense=Now;
            ForceNetUpdate();
        }
        if (Now>=NextSense)
        {
            Sense(Now);
            NextSense=Now+.1;
        }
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
}

void ALivingWilds::EndPlay(const EEndPlayReason::Type Reason)
{
    Release();
    Super::EndPlay(Reason);
}
