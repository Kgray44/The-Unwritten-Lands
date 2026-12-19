#pragma once

#include "CoreMinimal.h"
#include "ExplorerIdentity.h"

class UTexture2D;
struct FStreamableHandle;

namespace Identity
{
// One cache per open creator. Load once with a weak Slate delegate. Retain
// while its brushes are on screen and release after detaching the brushes.
// Missing or pending cards return nullptr. Labels and swatches remain usable.
class FCreatorThumbnails final
{
public:
    FCreatorThumbnails()=default;
    ~FCreatorThumbnails();
    FCreatorThumbnails(const FCreatorThumbnails&)=delete;
    FCreatorThumbnails& operator=(const FCreatorThumbnails&)=delete;

    bool Load(FSimpleDelegate OnLoaded);
    UTexture2D* Preset(int Index) const;
    UTexture2D* Option(ESlot Slot,int Item) const;

private:
    TMap<int,FSoftObjectPath> Entries;
    TSharedPtr<FStreamableHandle> Batch;
    bool Requested=false;
    UTexture2D* Find(int Key) const;
};
}
