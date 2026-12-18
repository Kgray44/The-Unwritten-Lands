#if WITH_EDITOR
#include "HullV1.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"

namespace Confluence::Survey
{
// Read only. The ford points form a small test footprint around the player.
// The bottom is 12 cm below the waterline at the centre of the transect.
static bool Measure(UWorld& World,bool Dry)
{
    auto* PC=World.GetFirstPlayerController();
    APawn* Pawn=PC ? PC->GetPawn() : nullptr;
    TActorIterator<AIsland> It(&World);
    if (!It || !Pawn) return false;
    const AIsland& Island=**It;
    const FVector Here=Pawn->GetActorLocation();
    const auto Centre=At(Island,Here);
    if (Centre.Body!=(Dry ? EBody::Dry : EBody::Channel)) return false;
    const double Bottom=Centre.SurfaceM.Get(Centre.BedM)-.12;
    const HullV1::FColumn Columns[]={
        {{Here.X+24.,Here.Y,100.*Bottom},.3},{{Here.X-24.,Here.Y,100.*Bottom},.3},
        {{Here.X,Here.Y+12.,100.*Bottom},.3},{{Here.X,Here.Y-12.,100.*Bottom},.3}};
    HullV1::FBatch Set;
    if (!HullV1::Sample(Island,Centre.World,MakeArrayView(Columns),Set) || Set.Count!=4) return false;
    double DepthSum=0., Flow=0.;
    for (int32 I=0;I<Set.Count;++I)
    {
        const auto& Hit=Set.Points[I];
        if (Hit.Water.ServerSeconds!=Centre.ServerSeconds || Hit.Water.Body!=Centre.Body) return false;
        if (Dry && (Hit.ImmersedM!=0. || Hit.CentreZMetres.IsSet())) return false;
        if (!Dry && (!Hit.Water.CombinedParticleMps.IsSet() || !Hit.CentreZMetres.IsSet() ||
            Hit.ImmersedM<=0. || Hit.ImmersedM>Hit.Water.DepthM+1.e-8)) return false;
        DepthSum+=Hit.ImmersedM;
        if (!Dry) Flow+=Hit.Water.CombinedParticleMps->Size2D();
    }
    // A stale world must wipe any partial output before the caller can use it.
    if (HullV1::Sample(Island,FGuid(),MakeArrayView(Columns),Set) || Set.Count!=0) return false;
    UE_LOG(LogTemp,Display,TEXT("EXPEDITION_COLUMNS PASS dry=%d t=%.5f mean_m=%.5f mean_mps=%.5f"),
           int32(Dry),Centre.ServerSeconds,.25*DepthSum,.25*Flow);
    return true;
}

static void Read(const TArray<FString>& Args,UWorld* World)
{
    if (!World || World->WorldType!=EWorldType::PIE || World->GetNetMode()!=NM_Standalone ||
        !FParse::Param(FCommandLine::Get(),TEXT("unattended")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("HullSurvey"))) return;
    if (Args.Num()!=1 || (Args[0]!=TEXT("idle") && Args[0]!=TEXT("dry")) ||
        !Measure(*World,Args[0]==TEXT("dry")))
    {
        UE_LOG(LogTemp,Error,TEXT("EXPEDITION_COLUMNS FAIL"));
    }
}

static FAutoConsoleCommandWithWorldAndArgs Check(TEXT("Genesis.Columns"),TEXT("Probe matched ford surfaces in PIE"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Read));
}
#endif
