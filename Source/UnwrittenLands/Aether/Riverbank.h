#pragma once
#include "CoreMinimal.h"
class AIsland;
class ACharacter;
class UWaymark;
struct FIslandSample;
struct FRiverbank;
namespace FirstLight {
FString Enable(AIsland& Land,ACharacter& Player);
FString Page(const AIsland& Land);
FString Pack(const AIsland& Land);
struct FTrace {
    TArray<FVector2f> Supply,Load;
    FString Reading;
};
FTrace Scope(const AIsland& Land);
struct FTwig {
    uint64 World,Item,History,Revision,Tree;
    bool Protected,Selected;
};
TArray<FTwig> Twigs(const AIsland& Land);
FString Choose(AIsland& Land,FTwig Seen,bool Toggle);
FString Tune(AIsland& Land,FName Setting,int32 Direction=0);
bool Sketched(const AIsland& Land);
FString Share(const AIsland& Land);
FString Edit(AIsland& Land,const FString& Action,int Delta=0);
bool Active(const AIsland& Land);
void Step(AIsland& Land,double Time);
void Release(AIsland& Land);
void Interrupt(AIsland& Land);
bool Funded(const AIsland& Land,FGuid Id);
void Wind(const AIsland& Land,FVector Point,FIslandSample& Sample);
bool Capture(const AIsland& Land,UWaymark& Record);
bool Decode(const UWaymark& Record,TSharedPtr<FRiverbank>& Pending);
void Commit(AIsland& Land,TSharedPtr<FRiverbank> Pending);
}
