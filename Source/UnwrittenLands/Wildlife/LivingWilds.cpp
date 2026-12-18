#include "LivingWilds.h"
#include "WildEcology.h"
#include "../Horizon.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

void UWildlifeWorld::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);
    if (!InWorld.IsGameWorld() || InWorld.GetNetMode()==NM_Client ||
        !InWorld.GetMapName().EndsWith(TEXT("L_Windward")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("LivingWilds"))) return;
    InWorld.SpawnActor<ALivingWilds>();
}

TConstArrayView<FWildSubject> UWildlifeWorld::Subjects() const
{
    if (Presented.IsEmpty() || !Source.IsValid() || !Source->Ready ||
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
    static ConstructorHelpers::FObjectFinderOptional<UMaterialInterface> Coat(TEXT("/Game/UnwrittenLands/Wildlife/M_WildPlumage.M_WildPlumage"));
    static ConstructorHelpers::FObjectFinderOptional<USoundBase> Sea(TEXT("/Game/UnwrittenLands/Wildlife/SW_Gull.SW_Gull"));
    static ConstructorHelpers::FObjectFinderOptional<USoundBase> Wood(TEXT("/Game/UnwrittenLands/Wildlife/SW_Thrush.SW_Thrush"));
    Plumage=Coat.Get();
    GullCall=Sea.Get();
    ThrushCall=Wood.Get();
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
            return FMath::Abs(P.Z-Site.Origin.Z)<400. &&
                   FVector::DistSquared2D(P,Site.Origin)<Radius*Radius;
        });
        if (Near==Site.bAlarm) continue;
        Site.Initial=float(Site.Alarm(Now));
        Site.AlarmEpoch=Now;
        Site.bAlarm=Near;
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
