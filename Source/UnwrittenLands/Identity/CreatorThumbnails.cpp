#include "CreatorThumbnails.h"
#include "CreatorCardRecipe.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture2D.h"
#include "Misc/PackageName.h"

namespace Identity
{
FCreatorThumbnails::~FCreatorThumbnails()
{
    if (Batch) Batch->CancelHandle();
}

bool FCreatorThumbnails::Load(FSimpleDelegate OnLoaded)
{
    if (Requested || !UAssetManager::IsInitialized()) return false;
    Requested=true;
    TArray<FSoftObjectPath> Queue;
    Cards::Visit([&](int Id,ESlot Slot,int Item)
    {
        const FString Package=Cards::FRecipe(Slot,Item).Package();
        if (!FPackageName::DoesPackageExist(Package)) return;
        const FSoftObjectPath Path(Package+TEXT(".")+FPackageName::GetShortName(Package));
        Queue.Add(Path);
        Entries.Add(Id,Path);
    });
    if (Queue.IsEmpty()) return false;
    Batch=UAssetManager::GetStreamableManager().RequestAsyncLoad(MoveTemp(Queue),
        FStreamableDelegate::CreateLambda([Ready=MoveTemp(OnLoaded)]{Ready.ExecuteIfBound();}));
    return Batch.IsValid();
}

UTexture2D* FCreatorThumbnails::Find(int Key) const
{
    if (!Batch || !Batch->HasLoadCompleted()) return nullptr;
    const auto* Path=Entries.Find(Key);
    auto* Texture=Path ? Cast<UTexture2D>(Path->ResolveObject()) : nullptr;
    return IsValid(Texture) && Texture->GetSizeX()==Cards::Pixels && Texture->GetSizeY()==Cards::Pixels ?
        Texture : nullptr;
}

UTexture2D* FCreatorThumbnails::Preset(int Index) const
{
    return Find(Cards::Key(Count,Index));
}

UTexture2D* FCreatorThumbnails::Option(ESlot Slot,int Item) const
{
    return Slot==Count ? nullptr : Find(Cards::Key(Slot,Item));
}
}
