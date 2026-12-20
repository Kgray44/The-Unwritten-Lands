#pragma once
#include "CoreMinimal.h"

class FWayfinderSession;
class SWidget;

namespace WayfinderII
{
// A north-up presentation raster from the exact retained generation draft.
// Ticket is opaque and local. No seed, terrain synthesis or save path here.
struct FWorldPreview
{
    uint64 Ticket=0;
    FString Title,Summary;
    int32 WidthMetres=2048;
    TArray<FColor> Pixels;
    TOptional<FVector2D> SpawnUV;
    TArray<int32> SkylineTenths; // optional ground profile at the confirmed landing
};

namespace ProvinceInk { struct Print; }
// Game thread, fresh ticket, checked against the still-retained draft.
// Landing is optional normalized map UV from Core's validated landing.
bool AttachProvince(FWorldPreview& Out,const ProvinceInk::Print& Image,uint64 Layout,uint64 Terrain,
    TOptional<FVector2D> Landing);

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
};

TSharedRef<SWidget> WorldPreview(TSharedRef<FWayfinderSession> Session,FWorldActions Actions);
}
