#if WITH_EDITOR

#include "../ExplorerExpression.h"
#include "../ExplorerWardrobe.h"
#include "../ExplorerPresence.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

// A fitting-room command for the solo editor trial. No menu, key, save
// writes, client transport or way to address a second character.
namespace ExplorerPreview
{
static bool Swatch(const FString& Text, FLinearColor& Out)
{
    if (Text.Len()!=6) return false;
    for (TCHAR C : Text)
        if (!FChar::IsHexDigit(C)) return false;
    Out=FLinearColor::FromSRGBColor(FColor::FromHex(Text));
    return true;
}

static void TryOn(const TArray<FString>& Args, UWorld* World)
{
    if (!World || !World->IsGameWorld() || World->GetNetMode()!=NM_Standalone ||
        !FParse::Param(FCommandLine::Get(), TEXT("Embodiment")) ||
        !FParse::Param(FCommandLine::Get(), TEXT("ExplorerOutfit"))) return;
    auto* PC=World->GetFirstPlayerController();
    if (!PC || !PC->IsLocalController()) return;
    APawn* Pawn=PC->GetPawn();
    if (!Pawn || PC->GetViewTarget()!=Pawn) return;
    auto* Wardrobe=Pawn->FindComponentByClass<UExplorerWardrobe>();
    if (!Wardrobe || Args.IsEmpty()) return;
    const FString Choice=Args[0].ToLower();
    FExplorerAppearance Look=Wardrobe->Appearance;
    if (Args.Num()==2)
    {
        FLinearColor Color;
        if (!Swatch(Args[1],Color)) return;
        if (Choice==TEXT("hair")) Look.HairColor=Color;
        else if (Choice==TEXT("skin")) Look.SkinTone=Color;
        else if (Choice==TEXT("eyes")) Look.IrisColor=Color;
        else return;
        Wardrobe->SetAppearance(Look);
        return;
    }
    if (Args.Num()!=1) return;
    if (Choice==TEXT("portrait") || Choice==TEXT("follow"))
    {
        if (auto* Eyes=Pawn->FindComponentByClass<UExplorerEyesTrial>())
            Eyes->SetPortrait(Choice==TEXT("portrait"));
        return;
    }
    if (Choice==TEXT("reset"))
    {
        Wardrobe->SetAppearance(FExplorerAppearance{});
        return;
    }
    if (Choice==TEXT("base") || Choice==TEXT("road") || Choice==TEXT("outfit"))
    {
        const bool Dressed=Choice!=TEXT("base");
        if (auto* Clothes=Pawn->FindComponentByClass<UExplorerAttire>())
            Clothes->Wear(PC,Dressed,Dressed,Choice==TEXT("outfit"));
        return;
    }
    if (auto* Expression=Pawn->FindComponentByClass<UExplorerExpression>())
    {
        if (Choice==TEXT("wave")) Expression->PerformGesture(PC,EExplorerGesture::Wave);
        else if (Choice==TEXT("point")) Expression->PerformGesture(PC,EExplorerGesture::Point);
        else if (Choice==TEXT("look")) Expression->PerformGesture(PC,EExplorerGesture::Look);
        else if (Choice==TEXT("rest")) Expression->PerformGesture(PC,EExplorerGesture::Rest);
    }
}

static FAutoConsoleCommandWithWorldAndArgs FittingCommand(
    TEXT("Wanderer"),
    TEXT("Solo editor preview. portrait|follow with ExplorerBody, skin|eyes|hair RRGGBB, reset colors with reset, wear base|road|outfit, try wave|point|look|rest."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&TryOn));

} // namespace ExplorerPreview
#endif
