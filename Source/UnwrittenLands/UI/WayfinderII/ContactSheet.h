#pragma once

#include "../WayfinderMenu.h"
#include "../../Equipment/FieldAtlas.h"
#include "Async/Async.h"
#include "Brushes/SlateImageBrush.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "FieldInk.h"
#include "PrintGuard.h"

namespace WayfinderII
{
// A thumbnail is a view of the original PNG only. No caption, metadata,
// new sidecar or disk cache. The full viewer verifies the selected original
// and its lens record separately before offering filing and export.
inline TOptional<FieldAtlas::FFrame> DecodePhoto(const FString& Path,const std::atomic<bool>& Stop,
    FBlake3Hash* OriginalHash=nullptr)
{
    auto File=TUniquePtr<FArchive>(IFileManager::Get().CreateFileReader(*Path));
    if (!File || File->TotalSize()<45 || File->TotalSize()>PrintSize::MaxBytes || Stop.load()) return {};
    TArray<uint8> Bytes;
    Bytes.SetNumUninitialized(int32(File->TotalSize()));
    File->Serialize(Bytes.GetData(),Bytes.Num());
    if (File->IsError() || Stop.load()) return {};
    const auto [X,Y]=PrintSize::Inspect(Bytes.GetData(),Bytes.Num());
    if (!X || !Y) return {};
    FImage Source;
    if (!FImageUtils::DecompressImage(Bytes.GetData(),Bytes.Num(),Source) || Stop.load() ||
        Source.Format!=ERawImageFormat::BGRA8 || Source.SizeX!=int32(X) || Source.SizeY!=int32(Y) ||
        Source.RawData.Num()!=int64(X)*Y*4) return {};
    if (OriginalHash)
    {
        *OriginalHash=FBlake3::HashBuffer(Bytes.GetData(),Bytes.Num());
        if (Stop.load()) return {};
        FieldAtlas::FFrame Full;
        Full.Size=FIntPoint(Source.SizeX,Source.SizeY);
        Full.BGRA=MoveTemp(Source.RawData);
        for (int64 I=3;I<Full.BGRA.Num();I+=4) Full.BGRA[I]=255;
        return Full;
    }
    const double Factor=FMath::Min(1.,320./FMath::Max(X,Y));
    const int W=FMath::Max(1,int(X*Factor)),H=FMath::Max(1,int(Y*Factor));
    FieldAtlas::FFrame Small;
    Small.Size=FIntPoint(W,H);
    Small.BGRA.SetNumUninitialized(W*H*4);
    const TArrayView<const FColor> From(reinterpret_cast<const FColor*>(Source.RawData.GetData()),int32(X*Y));
    TArrayView<FColor> To(reinterpret_cast<FColor*>(Small.BGRA.GetData()),W*H);
    FImageUtils::ImageResize(X,Y,From,W,H,To,true);
    for (auto& Pixel:To) Pixel.A=255;
    return Small;
}

inline TSharedPtr<SWidget> ContactImage(const FieldAtlas::FFrame& Frame, bool Fill=false)
{
    auto* Texture=UTexture2D::CreateTransient(Frame.Size.X,Frame.Size.Y,PF_B8G8R8A8,NAME_None,Frame.BGRA);
    if (!Texture) return {};
    if (!Texture->GetResource()) Texture->UpdateResource();
    auto Brush=MakeShared<FSlateImageBrush>(Texture,FVector2D(Frame.Size.X,Frame.Size.Y));
    auto Keep=TStrongObjectPtr<UTexture2D>(Texture);
    return SNew(SScaleBox).Stretch(Fill ? EStretch::ScaleToFill : EStretch::ScaleToFit)
        [ SNew(SImage).Image_Lambda([Brush,Keep]() -> const FSlateBrush*{
            return Keep.IsValid() ? &Brush.Get() : nullptr;
        }) ];
}
}
