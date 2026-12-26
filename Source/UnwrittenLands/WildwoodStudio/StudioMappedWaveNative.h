#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "StudioHanamiPreview02Native.h"
#include "StudioMappedWaveCorridor.h"
#include "Engine/World.h"
namespace WildwoodStudio::MappedWaveNative {
inline bool Requested(){return HanamiPreview02MappedWaveArm()!=0;}
inline bool Steady(){return HanamiPreview02MappedWaveArm()==2;}
inline bool Scope(const UWorld* World,bool Authority){
    return Requested()&&World&&World->IsGameWorld()&&World->GetNetMode()==NM_Standalone&&Authority&&
        World->URL.HasOption(HanamiPreview02Option)&&FApp::IsUnattended()&&!IsRunningCommandlet();
}
struct FState{
    TWeakObjectPtr<UWorld> World;MappedWaveCorridor::Plan Plan;
    FVector Eye=FVector::ZeroVector,Center=FVector::ZeroVector,Origin=FVector::ZeroVector,GustOrigin=FVector::ZeroVector;
    std::array<FVector,3> Stations{};double FirstAtlas=-1.;bool Ready=false,Enabled=false;
};
inline FState State;
inline bool Configure(UWorld* World,const FTransform& Transform,const MappedWaveCorridor::Plan& Plan){
    if(!Scope(World,true)||!Plan.Valid||State.Ready)return false;
    // Current prescribed world wind is (3,1). Reject rotated/scaled/tilted
    // local islands rather than silently changing the actual shared direction.
    if(!Transform.GetRotation().Equals(FQuat::Identity,.0001)||!Transform.GetScale3D().Equals(FVector::OneVector,.0001))return false;
    State.World=World;State.Plan=Plan;
    const auto ToWorld=[&](MappedWaveCorridor::Point P){return Transform.TransformPosition(FVector(P.X,P.Y,P.Z)*100.);};
    State.Eye=ToWorld(Plan.Eye);State.Center=ToWorld(Plan.Center);State.Origin=ToWorld({Plan.OriginX,Plan.OriginY,Plan.Center.Z});
    State.GustOrigin=ToWorld(Plan.GustOrigin);for(unsigned I=0;I<3;++I)State.Stations[I]=ToWorld(Plan.WetStations[I]);
    State.Ready=true;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_MAPPED_WAVE_PLAN origin_m=%.6f,%.6f center_m=%.6f,%.6f eye_cm=%.6f,%.6f,%.6f stage_cm=%.6f wet_cells=%u same_native_terrain=1 native_seat_pending=1 release=0"),
        State.Origin.X*.01,State.Origin.Y*.01,State.Center.X*.01,State.Center.Y*.01,State.Eye.X,State.Eye.Y,State.Eye.Z,State.Center.Z,Plan.WetCells);
    return true;
}
inline bool Prepared(const UWorld* World){return State.Ready&&State.World.Get()==World;}
inline double Spinup(double Now){return State.FirstAtlas>=0.?Now-State.FirstAtlas:-1.;}
}
#endif
