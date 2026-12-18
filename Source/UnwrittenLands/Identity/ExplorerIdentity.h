#pragma once

#include "CoreMinimal.h"
#include "FittingIds.h"
#include "../Character/ExplorerWardrobe.h"

namespace Identity
{
// IDs are permanent. Append to the catalogue, never reuse a retired number.
// The payload is independent of mesh names, active weather and local preferences.

struct FOption
{
    const TCHAR* Label;
    FLinearColor Tint = FLinearColor::White;
    float Fit = 1.f;
    float Density = 1.f;
};

TConstArrayView<FOption> Options(ESlot Slot);
struct FLook
{
    uint8 Id[Count] = {};
    bool operator==(const FLook&) const = default;
    uint32 Pack() const;
    static bool Unpack(uint32 Code, FLook& Out);
    FExplorerAppearance Appearance(const FExplorerAppearance& Base) const;
    uint8 Layers() const;
    void Step(ESlot Slot, int Direction);
    void Shuffle();
    void Dress(const FLook& Other);
    static FLook Preset(int Index);
};

struct FOutfit
{
    FString Name;
    FLook Clothes;
};

struct FProfile
{
    static constexpr int Capacity = 6;
    FGuid Player;
    FLook Active;
    TOptional<FLook> Previous;
    TArray<FOutfit> Outfits;

    bool NameAvailable(const FString& Name, int Except = INDEX_NONE) const;
    void Remember(const FLook& Old);
    FString Encode() const;
    static bool Decode(const FString& Text, FProfile& Out);
    static bool Load(const FString& Path, FProfile& Out, FString& Original);
    bool Store(const FString& Path, FString& Original) const;
};
}
