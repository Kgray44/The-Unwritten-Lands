#pragma once
#include "CoreMinimal.h"
#include "Hash/Blake3.h"
#include <atomic>

struct FFieldPrint;

// Private projections of the selected Wayfinder entry. Never serialize either
// type into a shared save, discovery, structure or replicated component.
namespace FieldAtlas
{
struct FPin
{
    FGuid PhotoId;
    FVector Position; // world cm at the lens, not a teleport or subject
    float Bearing;
    FDateTime Utc;
};

// Print comes from ReadDetails or OnFieldPrint. Leaf and Hash describe the
// currently selected image. The caller owns the read-only survey predicate.
TOptional<FPin> Pin(const FFieldPrint& Print,const FString& Leaf,const FBlake3Hash& Hash,
                    const FGuid& World,TFunctionRef<bool(const FVector&)> Explored);

// Survey in island-relative metres. Subtract in double precision before
// changing units. Keep the pin in world centimetres for existing consumers.
TOptional<FPin> SurveyedPin(const FFieldPrint& Print,const FString& Leaf,const FBlake3Hash& Hash,
    const FGuid& World,const FVector& IslandOriginCm,TFunctionRef<bool(const FVector&)> ExploredMetres);

struct FFrame
{
    FIntPoint Size;
    TArray64<uint8> BGRA; // opaque sRGB, original proportions, no private metadata
};
constexpr int32 MaxEdge=512;

// Image identity from a single bounded read. A quick photo has no receipt.
// Metadata, pins and wall frames still require their own verified match.
struct FPreview
{
    FFrame Frame;
    FIntPoint OriginalSize;
    FBlake3Hash Hash;
};

// Same worker and selection rules as LoadFrame. Only a numeric screenshot
// leaf under the current local album is accepted.
TOptional<FPreview> LoadPreview(const FString& Leaf,const std::atomic<bool>* Cancel=nullptr);
#define FIELD_ATLAS_PREVIEW 1

// Worker only, one outstanding decode per local viewer. Caller checks selection
// and generation again on the game thread before uploading or displaying.
TOptional<FFrame> LoadFrame(const FFieldPrint& Print,const FString& Leaf,const FBlake3Hash& Hash,
                            const std::atomic<bool>* Cancel=nullptr);
}
