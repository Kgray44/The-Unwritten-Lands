#pragma once
#include "CoreMinimal.h"
#include "ProvinceReceipt.h"
#include "SurveyPlace.h"

class FWayfinderSession;
class APlayerController;
class AIsland;
class SWidget;

namespace WayfinderII
{
// A north-up presentation raster from the exact retained generation draft.
// The ticket and receipt are private to the open sheet, never logged.
struct FWorldPreview
{
    uint64 Ticket=0;
    FString Title,Summary;
    int32 WidthMetres=2048;
    TArray<FColor> Pixels;
    TOptional<FVector2D> SpawnUV;
    TArray<int32> SkylineTenths; // optional ground profile at the confirmed landing
    ProvinceReceipt Receipt;
};

namespace ProvinceInk { struct Print; }
// Game thread, fresh ticket, checked against the still-retained draft.
// Landing is optional normalized map UV from Core's validated landing.
bool AttachProvince(FWorldPreview& Out,const ProvinceInk::Print& Image,uint64 Layout,uint64 Terrain,
    TOptional<FVector2D> Landing);

struct ProvincePreview;
namespace Detail
{
bool AttachSurvey(FWorldPreview& Out,const ProvincePreview& Survey,const ProvinceReceipt& Retained,
    TOptional<FVector2D> Landing);
}
using FTravelResult=TFunction<void(bool,FString)>;
using FPreviewReady=TFunction<void(FWorldPreview,FString)>;
struct FWorldActions
{
    // All callbacks run on the game thread. Cancel(0) stops this menu's
    // pending request. Cancel(ticket) releases a single completed draft.
    TFunction<void(FPreviewReady)> Request;
    TFunction<void(uint64)> Cancel;
    TFunction<void(uint64)> Start;
    TFunction<void()> Back;
    TFunction<void()> Saved;
    // Unset requests a fresh host seed. Zero is an explicit seed.
    TFunction<void(TOptional<uint32>,const TOptional<FSurveyPlace>&,FPreviewReady)> Survey;
    // Ownership transfers on call, including refusal. Host consumes or releases
    // the draft and completes exactly once. No save or travel during Survey.
    TFunction<void(uint64,ProvinceReceipt,FTravelResult)> Commit;
    TFunction<bool()> Current; // same owner, profile, menu and world
    bool NoSavedJourneys=false;
    TFunction<bool(uint64,ProvinceReceipt,APlayerController&,AIsland&,const TOptional<FSurveyPlace>&)> Walk;
    TFunction<TOptional<FSurveyPlace>(uint64,ProvinceReceipt)> Remember;
    TFunction<bool(FVector2D,FVector2D,FVector2D,float,bool,bool,bool,FString&)> Advance;
    TFunction<bool(bool)> Expedition;
    TFunction<void()> LeaveWalk;
    TFunction<bool(FString&,bool&)> PrepareWalk;
};

FWorldActions NewProvinceSurvey();
TSharedRef<SWidget> WorldPreview(TSharedRef<FWayfinderSession> Session,FWorldActions Actions);
}
