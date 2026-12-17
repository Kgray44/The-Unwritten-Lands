#include "Horizon.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"

FIslandSample AIsland::SampleEnvironment(FVector WorldPosition) const
{
    FIslandSample Result;
    double Height;
    if (!GetWorld() || !FloorAt(WorldPosition,Height)) return Result;
    const AGameStateBase* State=GetWorld()->GetGameState();
    if (!State && GetNetMode()==NM_Client) return Result;
    const double Time=State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
    if (!FMath::IsFinite(Time)) return Result;
    Result.ServerSeconds=Time;
    FVector Local=GetActorTransform().InverseTransformPosition(WorldPosition);
    Local.Z=Height;
    Result.FloorZ=GetActorTransform().TransformPosition(Local).Z;
    Result.Wind=WindAt(Time);
    Result.Gust=GustAt(WorldPosition,Time);
    Result.Rain=RainAt(WorldPosition,Time);
    Result.Wetness=GroundWetness(Time);
    Result.Water=WaterAt(WorldPosition,Time);
    Result.Climate=ClimateAt(Time);
    Result.bValid=true;
    return Result;
}

void AHorizonController::ReleaseMenuSprint()
{
    if (IsLocalController() && Sprinting) StopSprint();
}
