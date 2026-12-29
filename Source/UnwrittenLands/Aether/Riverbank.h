#pragma once
#include "CoreMinimal.h"
class AActor;
class AIsland;
class ACharacter;
class ADugout;
class UWaymark;
struct FIslandSample;
struct FRiverbank;
namespace Aether {struct CherryDelivery;struct RigImage;}
namespace Verdant::Arbor {struct StandingCut;}
namespace Kestrel {struct FrameInput;struct MovementProposal;}
namespace FirstLight {
float MantleRain(const AIsland& Land,const AActor* Wearer,float Rain);
double HarnessKg(AIsland& Land,ACharacter& Player);
FVector WingAssist(AIsland& Land,ACharacter& Player,const Kestrel::MovementProposal& Accepted,
    const Kestrel::FrameInput& Input,double MassKg,double Rain);
void CutWing(AIsland& Land,ACharacter& Player);
Aether::RigImage* StoredRig(AIsland& Land);
FString Enable(AIsland& Land,ACharacter& Player);
FString Page(const AIsland& Land);
FString FieldLeaves(const AIsland& Land);
FString Pack(const AIsland& Land);
struct FCoreCard {
    uint64 World,Host,Stock,Revision,Staff;
    int32 Joules;
    bool Seated;
};
TOptional<FCoreCard> ReadCore(const AIsland& Land);
FString MoveCore(AIsland& Land,FCoreCard Seen);
bool SettleCherry(AIsland& Land,FGuid World,uint32 Terrain,Verdant::Arbor::StandingCut& Source,
    uint64 Lease,const Aether::CherryDelivery& Delivery,
    TFunctionRef<bool(const Verdant::Arbor::StandingCut&,const TArray<uint8>&)> Publish);
struct FTrace {
    FString WatchPage;
    bool WatchBound=false,WatchHeld=false,WatchPaired=false,WatchLearned=false;
    int32 WatchBright=0,WatchLow=0,WatchLead[2]{-1,-1};
    bool SharedCradle=false,GripService=false;
    TArray<FVector2f> Supply,Load;
    FString Reading,RibbonPage,RibbonLabels[3],Lesson;
    bool HasRoute=false,CanStudy=false,HasStaff=false,HasSketch=false,HasCore=false;
    int32 DryFit=0,TrialTicks=0,FirstWatts=0;
    int32 Fuel[3]{};
    int32 RibbonSlot=0,RibbonKinds[3]{},Editing=1;
    FString Browsing;
    bool WaterStudy=false;
    int32 EchoMJ[3]{};
    int32 RootDoses=0;
    int32 StarCursor=1,StarMask=0,StarPulse=-1;
    int32 PoolDepth[9]{};
    bool HasStudy=false;
    int32 StudyDose[9]{},StudyDepth[9]{};
    bool HasPool=false;
    bool KnowsPath=false;
    float FanCm=0,SpireCm=0,SpringJ=0;
    int32 FlowMl=0;
    TArray<FVector2f> Petals;
    TArray<FVector2f> ScoreLanes;
    enum class EMark : uint8 { Rest, Spire, Fan, Bell, Leaf };
    TArray<EMark> ScoreWater;
    FString ScoreCode;
    int32 ScoreSpan=0,ScoreCursor=-1;
    int32 GuidingPetal=-1,Departure=-1;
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
double Stern(AIsland& Land,ADugout& Boat,double Now,double Dt,bool Wet);
void Step(AIsland& Land,double Time);
void Release(AIsland& Land);
void Interrupt(AIsland& Land);
bool Funded(const AIsland& Land,FGuid Id,bool Structural);
bool VerifySave(const UWaymark& Source,const TArray<uint8>& Bytes);
void Wind(const AIsland& Land,FVector Point,FIslandSample& Sample);
bool Capture(const AIsland& Land,UWaymark& Record);
bool Decode(const UWaymark& Record,TSharedPtr<FRiverbank>& Pending);
void Commit(AIsland& Land,TSharedPtr<FRiverbank> Pending);
}
