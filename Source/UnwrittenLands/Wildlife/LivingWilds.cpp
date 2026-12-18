#include "LivingWilds.h"
#include "WildEcology.h"
#include "../ExpeditionMode.h"
#include "../Horizon.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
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
    return Wilds::Alarm{AlarmEpoch,Initial,bAlarm?1.:0.}.At(Time);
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
        Hash=Coast::Scramble(Hash^S.Key^GetTypeHash(S.AlarmEpoch)^uint32(S.bAlarm));
        for (int I=0;I<Wilds::Catalogue[S.Kind].Group;++I)
            Hash=Coast::Scramble(Hash^Wilds::Member(S.Key,I));
    }
    return Hash;
}
#endif

void ALivingWilds::Sense(double Now)
{
    // No camera or audio listener here. A listen server considers remote pawns too.
    TArray<FVector,TInlineAllocator<4>> Players;
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
        if (const auto* PC=It->Get())
            if (const APawn* Walker=PC->GetPawn()) Players.Add(Walker->GetActorLocation());
    for (FWildSite& Site:Census.Sites)
    {
        const double Radius=100.*Wilds::Catalogue[Site.Kind].AlertRadius*(Site.bAlarm?1.45:1.);
        const bool Near=Players.ContainsByPredicate([&](const FVector& P)
        {
            const double DistanceSq=FVector::DistSquared2D(P,Site.Origin);
            if (FMath::Abs(P.Z-Site.Origin.Z)>=400. || DistanceSq>=Radius*Radius) return false;
            // Very close footfalls, or a disturbance carried through the
            // channel, are sufficient. Farther away a rock can mask the walker.
            if (DistanceSq<Radius*Radius*.16 || Site.Kind==Wilds::Trout) return true;
            const FVector Eye=Site.Origin+FVector(0,0,Site.Kind==Wilds::Rabbit ? 17. : 42.);
            return !GetWorld()->LineTraceTestByObjectType(Eye,P+FVector(0,0,44),
                FCollisionObjectQueryParams(ECC_WorldStatic));
        });
        if (Near==Site.bAlarm) continue;
        Site.Turn=float(Wilds::ReturnTurn(Now,Site.AlarmEpoch,Site.Turn,Site.bAlarm));
        Site.Initial=float(Site.Alarm(Now));
        Site.AlarmEpoch=Now;
        Site.bAlarm=Near;
        ++Site.Serial;
        if (FParse::Param(FCommandLine::Get(),TEXT("WildsAudit")))
            UE_LOG(LogTemp,Display,TEXT("WILDS_ALARM kind=%d clock=%.3f target=%d from=%.3f"),
                   int32(Site.Kind),Now,int32(Near),Site.Initial);
        ForceNetUpdate();
    }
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
