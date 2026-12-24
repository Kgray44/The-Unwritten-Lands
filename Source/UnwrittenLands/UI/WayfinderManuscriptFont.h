#pragma once

#include "CoreMinimal.h"
#include "../Compass/FolioTypography.h"
#include "Fonts/SlateFontInfo.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"

namespace Wayfinder::ManuscriptFont
{
// Use the real licensed, staged loose-font path already used by the
// gameplay inventory and crafting folios. Utility text (editable fields,
// precise numerals, compact controls) and high contrast retain Slate fonts.
using EFace=Compass::Folio::ReadingFace;
inline FSlateFontInfo Make(EFace Role,int32 Points,FName Weight,int32 Tracking,bool Contrast)
{
    const auto Fallback=[&](){
        auto Font=FCoreStyle::GetDefaultFontStyle(Weight,Points);
        Font.LetterSpacing=Tracking;
        return Font;
    };
    if(Contrast||Role==EFace::Utility)return Fallback();
    // Content is immutable for a running packaged game. Cache discovery per
    // face, not per row or paint; absent assets always give a readable fallback.
    struct FSource {
        FString Path;
        bool Available;
        TSharedPtr<const FCompositeFont> Composite;
        explicit FSource(const TCHAR* Name):Path(FPaths::ProjectContentDir()/TEXT("WayfinderFonts")/Name),Available(IFileManager::Get().FileExists(*Path)){
            if(Available)Composite=MakeShared<FCompositeFont>(NAME_None,Path,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
        }
    };
    static const FSource Book(TEXT("IMFellEnglish.ttf"));
    static const FSource Script(TEXT("Caveat.ttf"));
    const auto& Source=Role==EFace::Script?Script:Book;
    if(Compass::Folio::AdmittedFace(Role,Contrast,Book.Available,Script.Available)==EFace::Utility)return Fallback();
    FSlateFontInfo Font(Source.Composite,Points);
    Font.LetterSpacing=Role==EFace::Script?0:Tracking;
    return Font;
}
}
