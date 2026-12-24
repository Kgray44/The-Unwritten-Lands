#include "WayfinderHUD.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "WayfinderMenu.h"
#include "CompassManual.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/HittestGrid.h"
#include "Layout/Children.h"
#include "Layout/WidgetPath.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Misc/Crc.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

// A disposable editor-game route: all transitions and changes are real Slate
// actions or the existing bound save/menu input. No direct owner setters,
// artificial arrival, synthetic save files, or access to a player's journeys.
bool AWayfinderHUD::CompassCreationReviewStep(float)
{
    const TCHAR* Args=FCommandLine::Get();FString Dir;
    const FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT"));
    const auto Fail=[&](const TCHAR* Why){UE_LOG(LogTemp,Error,TEXT("COMPASS_CREATION_REVIEW FAIL step=%d reason=%s"),ReviewIndex,Why);FPlatformMisc::RequestExitWithStatus(false,1);return false;};
    if(!GetWorld()||GetWorld()->WorldType!=EWorldType::Game||GetNetMode()!=NM_Standalone||Root.IsEmpty()||FPaths::IsRelative(Root)||!FApp::IsUnattended()||
       !FParse::Param(Args,TEXT("CompassCreationReview"))||!FParse::Param(Args,TEXT("WayfinderReview"))||!FParse::Param(Args,TEXT("WaymarkTest"))||
       !FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("SaveToUserDir"))||FParse::Param(Args,TEXT("LegacySettings"))||FParse::Param(Args,TEXT("CompassReview"))||
       !FParse::Value(Args,TEXT("UserDir="),Dir)||FPaths::IsRelative(Dir)||!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Compass-Creation-"))||
       !FPaths::IsSamePath(FPaths::GetPath(Dir),Root/TEXT("Tests"))||!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Dir))return Fail(TEXT("unsafe disposable route"));
    const double Now=FPlatformTime::Seconds();
    if(Now<ReviewAt||FScreenshotRequest::IsScreenshotRequested())return true;
    ReviewAt=Now+.70;
    const auto Wait=[&](const TCHAR* Why){return ++FileWaits<150?true:Fail(Why);};
    if(!Session||!Session->IsReady()||!Session->PC.IsValid()||!Session->Island())return Wait(TEXT("native world not ready"));
    auto& Slate=FSlateApplication::Get();auto* PC=Session->PC.Get();
    const FString SaveFolder=FPaths::ProjectSavedDir()/TEXT("SaveGames");
    const auto Saves=[&](){TArray<FString> Names;IFileManager::Get().FindFiles(Names,*(SaveFolder/TEXT("*.sav")),true,false);Names.Sort();return Names;};
    const auto Bytes=[&](const FString& Name,TArray<uint8>& Out){
        if(Name.IsEmpty()||FPaths::GetCleanFilename(Name)!=Name||!Name.StartsWith(TEXT("Probe_"))||!Name.EndsWith(TEXT(".sav")))return false;
        const FString Path=SaveFolder/Name;const int64 Count=IFileManager::Get().FileSize(*Path);
        return Count>0&&Count<=65536&&FFileHelper::LoadFileToArray(Out,*Path)&&Out.Num()==Count;};
    const auto OriginalIntact=[&](){TArray<uint8> Current;return Bytes(ReviewCreationBaselineFile,Current)&&Current==ReviewCreationBaseline;};
    const auto TwoSaves=[&](){const auto Names=Saves();TArray<uint8> New;return Names.Num()==2&&Names.Contains(ReviewCreationBaselineFile)&&Names.Contains(ReviewCreationArrivalFile)&&OriginalIntact()&&Bytes(ReviewCreationArrivalFile,New)&&New==ReviewCreationArrival;};
    const auto Shot=[&](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),true,false);};
    const auto Key=[&](FKey K){const FKeyEvent Event(K,FModifierKeysState(),0,false,0,0);Slate.ProcessKeyDownEvent(Event);Slate.ProcessKeyUpEvent(Event);};
    const auto Bound=[&](FKey K){PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(K),IE_Pressed,1.f));PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(K),IE_Released,0.f));};
    const auto Focus=[&](const FString& Name){
        if(!Menu)return false;const int32 I=Menu->Rows.IndexOfByPredicate([&](const FFieldRow& R){return R.Label==Name&&!!R.Execute;});
        if(I<0)return false;for(int32 N=0;Menu&&Menu->Focus!=I&&N<Menu->Rows.Num();++N)Key(EKeys::Down);
        return Menu&&Menu->Focus==I;};
    const auto Choose=[&](const FString& Name){if(!Focus(Name))return false;Key(EKeys::Enter);return true;};
    const auto Value=[&](const FString& Name){if(Menu)for(const auto& R:Menu->Rows)if(R.Label==Name)return R.Value;return FString();};
    const auto Enabled=[&](const FString& Name){return Menu&&Menu->Rows.ContainsByPredicate([&](const FFieldRow& R){return R.Label==Name&&!!R.Execute;});};
    const auto Panel=[&](){return Menu?Menu->ReviewCompassPanel():TSharedPtr<SCompassManual>{};};
    const auto ManualCategory=[&](const FString& Name){const auto P=Panel();if(!P)return false;for(int32 I=0;I<P->Categories.Num()&&P->Category!=Name;++I)Key(EKeys::PageDown);return P->Category==Name;};
    const auto ManualClick=[&](const TCHAR* Text){
        const auto P=Panel();if(!P)return false;
        const auto Contains=[&](auto&& Self,SWidget& W)->bool{
            if(W.GetType()==FName(TEXT("STextBlock"))&&static_cast<STextBlock&>(W).GetText().ToString()==Text)return true;
            if(auto* Children=W.GetChildren())for(int32 I=0;I<Children->Num();++I)if(Self(Self,Children->GetChildAt(I).Get()))return true;
            return false;};
        const auto Find=[&](auto&& Self,SWidget& W)->SWidget*{
            if(W.GetType()==FName(TEXT("SButton"))&&Contains(Contains,W)&&W.IsEnabled())return &W;
            if(auto* Children=W.GetChildren())for(int32 I=0;I<Children->Num();++I)if(auto* Hit=Self(Self,Children->GetChildAt(I).Get()))return Hit;
            return nullptr;};
        auto* Button=Find(Find,*P);if(!Button)return false;
        const auto Keep=Button->AsShared();const auto G=Button->GetCachedGeometry();if(G.GetLocalSize().X<5.||G.GetLocalSize().Y<5.)return false;
        const auto Position=G.GetAbsolutePositionAtCoordinates(FVector2D(.5,.5));const TSet<FKey> Left={EKeys::LeftMouseButton},None;
        const FPointerEvent Press(0,Position,Position,Left,EKeys::LeftMouseButton,0.f,FModifierKeysState());const auto Window=Slate.FindWidgetWindow(Keep);if(!Window)return false;
        auto Hits=Window->GetHittestGrid().GetBubblePath(Position,0.f,false,Press.GetUserIndex());if(!Hits.ContainsByPredicate([&](const FWidgetAndPointer& Hit){return Hit.Widget==Keep;}))return false;
        const FWidgetPath Path(MakeArrayView(Hits));const FPointerEvent Release(0,Position,Position,None,EKeys::LeftMouseButton,0.f,FModifierKeysState());
        const bool Down=Slate.RoutePointerDownEvent(Path,Press).IsEventHandled();const bool Up=Slate.RoutePointerUpEvent(Path,Release).IsEventHandled();return Down&&Up;};
    AIsland* Land=Session->Island();
    switch(ReviewIndex){
    case 0:
        if(!Menu||!Session->FrontDoor)return Wait(TEXT("actual title route not ready"));
        if(!Saves().IsEmpty()||!Land->WorldId.IsValid())return Fail(TEXT("fresh empty save profile required"));
        ReviewCreationOrigin=Land->WorldId;
        if(!Choose(TEXT("Enter Windward")))return Fail(TEXT("title Enter Windward"));
        break;
    case 1:
        if(Menu||Session->FrontDoor||PC->IsPaused())return Wait(TEXT("actual gameplay return"));
        Bound(EKeys::K);break;
    case 2:{
        const auto Names=Saves();if(Names.IsEmpty())return Wait(TEXT("ordinary bound save"));
        if(Names.Num()!=1||!Bytes(Names[0],ReviewCreationBaseline))return Fail(TEXT("one actual original save"));
        ReviewCreationBaselineFile=Names[0];
        const auto* Mark=Cast<UWaymark>(UGameplayStatics::LoadGameFromMemory(ReviewCreationBaseline));
        if(!Mark||Mark->WorldId!=ReviewCreationOrigin||Land->WorldId!=ReviewCreationOrigin)return Fail(TEXT("original save identity"));
        UE_LOG(LogTemp,Display,TEXT("COMPASS_CREATION_REVIEW baseline=%s bytes=%d crc=%08x world=%s"),*ReviewCreationBaselineFile,ReviewCreationBaseline.Num(),FCrc::MemCrc32(ReviewCreationBaseline.GetData(),ReviewCreationBaseline.Num()),*ReviewCreationOrigin.ToString());
        Shot(TEXT("CompassCreationBaseline"));break;}
    case 3:Bound(EKeys::F10);break;
    case 4:if(!Menu)return Wait(TEXT("actual pause menu"));if(!Choose(TEXT("Settings")))return Fail(TEXT("pause settings"));break;
    case 5:if(!ManualCategory(TEXT("World Creation")))return Fail(TEXT("actual creation category"));break;
    case 6:if(!Panel()||!ManualClick(TEXT("Open island creation")))return Fail(TEXT("native creation owner shortcut"));break;
    case 7:
        if(!Menu||Menu->Page!=EFieldPage::Creation||!Choose(TEXT("Generate terrain preview")))return Fail(TEXT("actual preview request"));
        break;
    case 8:
        if(!Enabled(TEXT("Create reviewed arrival")))return Wait(TEXT("actual initial preview did not complete"));
        if(!OriginalIntact()||Saves().Num()!=1||Land->WorldId!=ReviewCreationOrigin)return Fail(TEXT("preview changed world/save"));
        Shot(TEXT("CompassCreationCancelledPreview"));
        break;
    case 9:if(!Choose(TEXT("Create reviewed arrival")))return Fail(TEXT("review confirmation"));break;
    case 10:
        if(!Menu||Menu->Page!=EFieldPage::Confirm||!Choose(TEXT("Cancel")))return Fail(TEXT("native cancel confirmation"));break;
    case 11:
        if(!OriginalIntact()||Saves().Num()!=1||Land->WorldId!=ReviewCreationOrigin||!Choose(TEXT("Back")))return Fail(TEXT("cancel must preserve original and return"));break;
    case 12:
        if(!Panel()||!ManualClick(TEXT("Open island creation")))return Fail(TEXT("reopen creation"));break;
    case 13:
        if(!Focus(TEXT("Landscape preset")))return Fail(TEXT("actual preset focus"));
        for(int32 I=0;I<4&&Value(TEXT("Landscape preset"))!=TEXT("Small & gentle");++I)Key(EKeys::Right);
        if(Value(TEXT("Landscape preset"))!=TEXT("Small & gentle")||Value(TEXT("Island radius"))!=TEXT("256 m")||Value(TEXT("Island relief"))!=TEXT("40 m")||!Choose(TEXT("Island seed")))return Fail(TEXT("actual selected preset/seed"));
        break;
    case 14:
        if(!Menu||Menu->Page!=EFieldPage::CreationSeed||!Choose(TEXT("Clear seed"))||!Focus(TEXT("Controller increment")))return Fail(TEXT("real seed editor"));
        Key(EKeys::Right);if(Value(TEXT("Controller increment"))!=TEXT("10")||!Focus(TEXT("Adjust seed")))return Fail(TEXT("real seed increment"));
        for(int32 I=0;I<4;++I)Key(EKeys::Left);
        if(Value(TEXT("Adjust seed"))!=TEXT("-40")||!Focus(TEXT("Controller increment")))return Fail(TEXT("negative seed coarse entry"));
        Key(EKeys::Left);if(Value(TEXT("Controller increment"))!=TEXT("1")||!Focus(TEXT("Adjust seed")))return Fail(TEXT("fine seed increment"));
        Key(EKeys::Left);Key(EKeys::Left);if(Value(TEXT("Adjust seed"))!=TEXT("-42")||!Choose(TEXT("Use this seed")))return Fail(TEXT("exact signed seed"));
        break;
    case 15:
        if(Value(TEXT("Island seed"))!=TEXT("-42")||!Choose(TEXT("Generate terrain preview")))return Fail(TEXT("signed seed preview"));break;
    case 16:
        if(!Enabled(TEXT("Create reviewed arrival")))return Wait(TEXT("signed seed preview completion"));
        if(!Focus(TEXT("Island radius")))return Fail(TEXT("radius edit focus"));Key(EKeys::Right);
        if(!Focus(TEXT("Island relief")))return Fail(TEXT("relief edit focus"));Key(EKeys::Right);
        if(Enabled(TEXT("Create reviewed arrival"))||Value(TEXT("Island radius"))!=TEXT("320 m")||Value(TEXT("Island relief"))!=TEXT("50 m"))return Fail(TEXT("stale preview invalidation and exact recipe adjustments"));
        Shot(TEXT("CompassCreationDraft"));break;
    case 17:if(!Choose(TEXT("Generate terrain preview")))return Fail(TEXT("fresh adjusted preview request"));break;
    case 18:
        if(!Enabled(TEXT("Create reviewed arrival")))return Wait(TEXT("adjusted native preview completion"));
        if(!OriginalIntact()||Saves().Num()!=1||Land->WorldId!=ReviewCreationOrigin)return Fail(TEXT("edited preview changed original"));
        Shot(TEXT("CompassCreationReviewed"));
        break;
    case 19:if(!Choose(TEXT("Create reviewed arrival")))return Fail(TEXT("adjusted confirmation"));break;
    case 20:
        if(!Menu||Menu->Page!=EFieldPage::Confirm||!Enabled(TEXT("Create new island")))return Fail(TEXT("explicit create confirmation"));
        Shot(TEXT("CompassCreationConfirm"));break;
    case 21:if(!Choose(TEXT("Create new island")))return Fail(TEXT("explicit final native create"));break;
    case 22:{
        const auto Names=Saves();if(Names.Num()==1)return Wait(TEXT("actual new arrival save"));
        if(Names.Num()!=2||!OriginalIntact())return Fail(TEXT("exactly two saves, original unchanged"));
        ReviewCreationArrivalFile=Names[0]==ReviewCreationBaselineFile?Names[1]:Names[0];
        if(!Bytes(ReviewCreationArrivalFile,ReviewCreationArrival))return Fail(TEXT("native new arrival bytes"));
        const auto* Mark=Cast<UWaymark>(UGameplayStatics::LoadGameFromMemory(ReviewCreationArrival));
        if(!Mark||Mark->WorldId==ReviewCreationOrigin||!Mark->WorldId.IsValid()||Mark->Schema!=1||Mark->Recipe.Seed!=-42||Mark->Recipe.Radius!=320.f||Mark->Recipe.Relief!=50.f||
            Mark->Recipe.ForestVersion!=0||Mark->Recipe.BankEdition!=0||!Mark->TerrainDigest||AIsland::RecipeDigest(Mark->Recipe)!=Mark->TerrainDigest||
            !Mark->HomeData.IsEmpty()||!Mark->LocalPosition.IsZero())return Fail(TEXT("actual native saved recipe and arrival digest"));
        if(Land->WorldId!=Mark->WorldId||Land->Digest!=Mark->TerrainDigest||Land->Recipe.Seed!=-42||Land->Recipe.Radius!=320.f||Land->Recipe.Relief!=50.f)
            return Fail(TEXT("new arrival saved but native landing not verified"));
        ReviewCreationNewWorld=Mark->WorldId;ReviewCreationDigest=Mark->TerrainDigest;
        UE_LOG(LogTemp,Display,TEXT("COMPASS_CREATION_REVIEW arrival=%s bytes=%d crc=%08x world=%s seed=%d radius=%.0f relief=%.0f digest=%08x original_unchanged=1"),*ReviewCreationArrivalFile,ReviewCreationArrival.Num(),FCrc::MemCrc32(ReviewCreationArrival.GetData(),ReviewCreationArrival.Num()),*ReviewCreationNewWorld.ToString(),Mark->Recipe.Seed,Mark->Recipe.Radius,Mark->Recipe.Relief,Mark->TerrainDigest);
        Shot(TEXT("CompassCreationReceipt"));break;}
    case 23:
        if(!Menu||Menu->Page!=EFieldPage::Receipt||!Choose(TEXT("Try earlier waymark")))return Fail(TEXT("actual earlier world navigation"));break;
    case 24:if(!Menu||Menu->Page!=EFieldPage::Confirm||!Choose(TEXT("Travel")))return Fail(TEXT("earlier travel confirmation"));break;
    case 25:
        if(Land->WorldId!=ReviewCreationOrigin)return Wait(TEXT("original world return"));
        if(!TwoSaves()||!Menu||Menu->Page!=EFieldPage::Receipt||!Choose(TEXT("View journal")))return Fail(TEXT("original restored and journal entry"));break;
    case 26:{
        if(!Menu||Menu->Page!=EFieldPage::Journal)return Fail(TEXT("actual journal"));
        const auto* Row=Menu->Rows.FindByPredicate([](const FFieldRow& R){return R.Value==TEXT("Latest")&&!!R.Execute;});
        if(!Row)return Fail(TEXT("new saved journal item"));
        const FString Name=Row->Label;if(!Choose(Name))return Fail(TEXT("actual latest journey selection"));break;}
    case 27:if(!Menu||Menu->Page!=EFieldPage::Confirm||!Choose(TEXT("Travel")))return Fail(TEXT("reopen confirmation"));break;
    case 28:
        if(Land->WorldId!=ReviewCreationNewWorld)return Wait(TEXT("actual created world reentry"));
        if(Land->Digest!=ReviewCreationDigest||Land->Recipe.Seed!=-42||Land->Recipe.Radius!=320.f||Land->Recipe.Relief!=50.f||!TwoSaves())return Fail(TEXT("reopened exact recipe and two immutable save files"));
        Shot(TEXT("CompassCreationReentry"));break;
    case 29:
        UE_LOG(LogTemp,Display,TEXT("COMPASS_CREATION_REVIEW_LOCAL PASS seed=-42 radius=320 relief=50 digest=%08x original_unchanged=1 new_save_unchanged=1 reentry=1"),ReviewCreationDigest);
        FPlatformMisc::RequestExit(false);return false;
    default:return Fail(TEXT("unexpected private creation review step"));
    }
    FileWaits=0;UE_LOG(LogTemp,Display,TEXT("COMPASS_CREATION_REVIEW step=%d ok=1"),ReviewIndex++);return true;
}
#elif WITH_EDITOR
bool AWayfinderHUD::CompassCreationReviewStep(float){return false;}
#endif
