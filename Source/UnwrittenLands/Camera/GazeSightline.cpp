#include "GazeSightline.h"
#include "../Horizon.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "ProfilingDebugging/CsvProfiler.h"

namespace
{
const FName GazeOrigin(TEXT("GazeOrigin"));
const FName GazeSubject(TEXT("GazeSubject"));
}

void FGazeSightline::Clear()
{
    if (Active)
    {
        if (auto* Target=Instance.Get(); Target && Target->IsCollectionValid())
            Target->SetVectorParameterValue(GazeOrigin,FLinearColor::Transparent);
        Active=false;
    }
}

void FGazeSightline::Update(APlayerController& PC, FVector Eye, FVector Subject, double Strength)
{
    // No camera traces, transform edits or per-frame material reassignment.
    // The field lens and split-screen worlds retain the original canopy.
    if (!(Strength>0.) || !FMath::IsFinite(Strength) || PC.GetNetMode()!=NM_Standalone ||
        Eye.ContainsNaN() || Subject.ContainsNaN())
    {
        Clear();
        return;
    }
    const auto* Game=PC.GetGameInstance();
    const auto* HUD=Cast<AWaymarkHUD>(PC.GetHUD());
    if (!Game || Game->GetNumLocalPlayers()!=1 || !PC.IsLocalController() ||
        (HUD && (HUD->CaptureFrame==GFrameCounter || HUD->CleanView)))
    {
        Clear();
        return;
    }
    CSV_SCOPED_TIMING_STAT_GLOBAL(GazeSightline);
    UWorld* World=PC.GetWorld();
    auto* Target=Instance.Get();
    if (BoundWorld.Get()!=World || (Target && !Target->IsCollectionValid()))
    {
        Clear();
        Instance.Reset();
        BoundWorld=World;
        RetryFrame=0;
        Target=nullptr;
    }
    if (!Target)
    {
        if (!World || GFrameCounter<RetryFrame) return;
        // A level with the ordinary fir must never load new art on a camera tick.
        RetryFrame=GFrameCounter+120;
        auto* Collection=FindObject<UMaterialParameterCollection>(nullptr,
            TEXT("/Game/UnwrittenLands/Camera/MPC_FirSightline.MPC_FirSightline"));
        if (!Collection || Collection->HasAnyFlags(RF_NeedLoad|RF_NeedPostLoad)) return;
        Target=World->GetParameterCollectionInstance(Collection);
        if (!Target || !Target->IsCollectionValid()) return;
        Instance=Target;
    }

    // Collection changes are deferred by the engine. Equal values are a no-op.
    const FLinearColor End{float(Subject.X),float(Subject.Y),float(Subject.Z),1.f};
    const FLinearColor Start{float(Eye.X),float(Eye.Y),float(Eye.Z),float(Strength)};
    if (!Target->SetVectorParameterValue(GazeSubject,End) ||
        !Target->SetVectorParameterValue(GazeOrigin,Start))
    {
        Clear();
        return;
    }
    Active=true;
}
