#include "Horizon.h"
#include "Aether/Riverbank.h"
#include "Character/ExplorerCrouch.h"
#include "Camera/FreeGazeCamera.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"

FIslandSample AIsland::SampleEnvironment(FVector WorldPosition) const
{
    return SampleContact(WorldPosition,nullptr);
}

FIslandSample AIsland::SampleContact(FVector WorldPosition,FVector* FloorNormal) const
{
    FIslandSample Result;
    double Height;
    if (!GetWorld()) return Result;
    const AGameStateBase* State=GetWorld()->GetGameState();
    if (!State && GetNetMode()==NM_Client) return Result;
    const double Time=State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
    if (!FMath::IsFinite(Time) || !SampleGround(WorldPosition,Height,Time,&Result.Water,&Result.CoastalDriftMps,FloorNormal)) return Result;
    Result.HasCoastalDrift=Result.Water.Valid && !Result.Water.IsCreek;
    Result.ServerSeconds=Time;
    FVector Local=GetActorTransform().InverseTransformPosition(WorldPosition);
    Local.Z=Height;
    Result.FloorZ=GetActorTransform().TransformPosition(Local).Z;
    Result.Wind=WindAt(Time);
    Result.Gust=GustAt(WorldPosition,Time);
    Result.Rain=RainAt(WorldPosition,Time);
    Result.Wetness=GroundWetness(Time);
    Result.Climate=ClimateAt(Time);
    Result.bValid=true;
    if (RiverLight) FirstLight::Wind(*this,WorldPosition,Result);
    return Result;
}

void AHorizonController::ReleaseMenuSprint()
{
    ExplorerCrouch::Cancel(GetCharacter());
    if (auto* Gaze=UFreeGazeCamera::Find(this)) Gaze->BeginModal();
    ReleaseOverlaySprint();
}

void AHorizonController::ReleaseOverlaySprint()
{
    if (IsLocalController() && Sprinting) StopSprint();
}
