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
    if (Choice==TEXT("camera"))
    {
        auto* Eyes=Pawn->FindComponentByClass<UExplorerEyesTrial>();
        if (!Eyes) return;
        if (Args.Num()==2 && Args[1].Equals(TEXT("reset"),ESearchCase::IgnoreCase))
            Eyes->RestoreCamera();
        else if ((Args.Num()==3 || (Args.Num()==4 && Args[3].Equals(TEXT("steady"),ESearchCase::IgnoreCase))) &&
                 Args[1].IsNumeric() && Args[2].IsNumeric())
            Eyes->PreviewCamera(FCString::Atof(*Args[1]),FCString::Atof(*Args[2]),Args.Num()==4);
        return;
    }
    FExplorerAppearance Look=Wardrobe->Appearance;
    const bool bStyle=Choice==TEXT("style");
    if (bStyle || Choice==TEXT("cut"))
    {
        // Parse into a local copy. A bad final field must leave the live
        // palette and physics settings untouched.
        const int32 FirstNumber=bStyle ? 4 : 1;
        if (Args.Num()!=FirstNumber+3) return;
        if (bStyle && (!Swatch(Args[1],Look.SkinTone) || !Swatch(Args[2],Look.IrisColor) ||
                       !Swatch(Args[3],Look.HairColor))) return;
        float Values[3];
        constexpr float Low[]={-1.f,0.f,0.f}, High[]={2.f,1.f,2.f};
        for (int32 I=0;I<3;++I)
        {
            const FString& Arg=Args[FirstNumber+I];
            bool HasDigit=false;
            for (TCHAR C : Arg) HasDigit |= FChar::IsDigit(C);
            if (!HasDigit || !Arg.IsNumeric() || !LexTryParseString(Values[I],*Arg) ||
                !FMath::IsFinite(Values[I]) || Values[I]<Low[I] || Values[I]>High[I]) return;
        }
        Look.TipLengthCm=Values[0];
        Look.RainClumping=Values[1];
        Look.HairResponse=Values[2];
        Wardrobe->SetAppearance(Look);
        return;
    }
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
    if (Choice==TEXT("portrait") || Choice==TEXT("detail") || Choice==TEXT("follow"))
    {
        if (auto* Eyes=Pawn->FindComponentByClass<UExplorerEyesTrial>())
            Eyes->SetPortrait(Choice!=TEXT("follow"),Choice==TEXT("detail"));
        return;
    }
    if (Choice==TEXT("reset"))
    {
        const auto* Clothes=Pawn->FindComponentByClass<UExplorerAttire>();
        Wardrobe->ApplyFitting(Clothes ? Clothes->Fitting() : FExplorerFitting{});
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
        if (Choice==TEXT("pose")) Expression->PerformGesture(PC,EExplorerGesture::Portrait);
        else if (Choice==TEXT("wave")) Expression->PerformGesture(PC,EExplorerGesture::Wave);
        else if (Choice==TEXT("point")) Expression->PerformGesture(PC,EExplorerGesture::Point);
        else if (Choice==TEXT("look")) Expression->PerformGesture(PC,EExplorerGesture::Look);
        else if (Choice==TEXT("rest")) Expression->PerformGesture(PC,EExplorerGesture::Rest);
        else if (Choice==TEXT("read") || Choice==TEXT("abortread"))
            Expression->PreviewReading(Choice==TEXT("abortread"));
        else if (Choice==TEXT("sit")) Expression->PerformGesture(PC,EExplorerGesture::Sit);
        else if (Choice==TEXT("stand") && Expression->Expression.Gesture==EExplorerGesture::Sit)
            Expression->CancelExpression(PC,Expression->Expression.Ticket);
    }
}

static FAutoConsoleCommandWithWorldAndArgs FittingCommand(
    TEXT("Wanderer"),
    TEXT("Solo editor preview. portrait|detail|follow with ExplorerBody, camera distance shoulder [steady] or camera reset, skin|eyes|hair RRGGBB, cut tipCm rainClumping windResponse, style skinHex irisHex hairHex tipCm rainClumping windResponse, restore with reset, wear base|road|outfit, try pose|wave|point|look|rest|sit|read|abortread|stand."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&TryOn));

} // namespace ExplorerPreview
#endif
