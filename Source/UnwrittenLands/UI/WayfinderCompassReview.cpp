#include "WayfinderHUD.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "WayfinderMenu.h"
#include "CompassManual.h"
#include "CompassReviewPointer.h"
#include "../Compass/Settings.h"
#include "FieldVideo.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Fonts/FontMeasure.h"
#include "Input/HittestGrid.h"
#include "Layout/Children.h"
#include "Layout/WidgetPath.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"
#include "Misc/App.h"
#include "UnrealClient.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/GameViewportClient.h"
#include "InputKeyEventArgs.h"

// This private native qualification does not invoke setting setters or
// assign edit state. It uses real Slate keyboard/character/pointer routing;
// read-only friend observations verify the actual native owner and draft.
// Passing this narrow local settings route is not whole CP01-CP12 acceptance.
bool AWayfinderHUD::CompassReviewStep(float)
{
    const TCHAR* Args=FCommandLine::Get();FString Dir;
    const FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT"));
    const auto Refused=[&](){UE_LOG(LogTemp,Error,TEXT("COMPASS_REVIEW FAIL unsafe or unavailable private native route"));FPlatformMisc::RequestExit(false);return false;};
    if(!GetWorld()||GetWorld()->WorldType!=EWorldType::Game||GetNetMode()!=NM_Standalone||Root.IsEmpty()||FPaths::IsRelative(Root)||!FApp::IsUnattended()||
       !FParse::Param(Args,TEXT("CompassReview"))||!FParse::Param(Args,TEXT("WayfinderReview"))||!FParse::Param(Args,TEXT("WaymarkTest"))||
       !FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("SaveToUserDir"))||FParse::Param(Args,TEXT("LegacySettings"))||
       !FParse::Value(Args,TEXT("UserDir="),Dir)||FPaths::IsRelative(Dir)||!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Compass-"))||
       !FPaths::IsSamePath(FPaths::GetPath(Dir),Root/TEXT("Tests"))||!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Dir))return Refused();
    const double Now=FPlatformTime::Seconds();
    if(ReviewIndex<0){if(Now<ReviewAt||(FScreenshotRequest::IsScreenshotRequested()&&Now<ReviewAt+5.))return true;FPlatformMisc::RequestExitWithStatus(false,1);return false;}
    if(!Session||!Session->IsReady()||!Session->PC.IsValid())return ReviewIndex==0&&Now<ReviewAt+120. ? true:Refused();
    if(Now<ReviewAt||FScreenshotRequest::IsScreenshotRequested())return true;
    ReviewAt=Now+.85;
    const auto Fail=[&](const TCHAR* Why){UE_LOG(LogTemp,Error,TEXT("COMPASS_REVIEW FAIL step=%d reason=%s"),ReviewIndex,Why);FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/CompassRouteFailure.png"),true,false);ReviewIndex=-1;ReviewAt=Now+.35;return true;};
    const auto Wait=[&](const TCHAR* Why){return ++FileWaits<100?true:Fail(Why);};
    auto& Slate=FSlateApplication::Get();auto* PC=Session->PC.Get();
    const FModifierKeysState Ctrl(false,false,true,false,false,false,false,false,false);
    const auto Key=[&](FKey K,bool Control=false){const FKeyEvent E(K,Control?Ctrl:FModifierKeysState(),0,false,0,0);Slate.ProcessKeyDownEvent(E);Slate.ProcessKeyUpEvent(E);};
    const auto Go=[&](const FString& Label){if(!Menu)return false;Slate.SetKeyboardFocus(Menu.ToSharedRef(),EFocusCause::SetDirectly);if(!Menu->HasKeyboardFocus())return false;const int32 I=Menu->Rows.IndexOfByPredicate([&](const FFieldRow& Row){return Row.Label==Label&&!!Row.Execute;});if(I<0)return false;for(int32 N=0;Menu&&Menu->Focus!=I&&N<Menu->Rows.Num();++N)Key(EKeys::Down);if(!Menu||Menu->Focus!=I)return false;Key(EKeys::Enter);return true;};
    const auto Panel=[&](){return Menu?Menu->ReviewCompassPanel():TSharedPtr<SCompassManual>{};};
    const auto Shot=[&](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),true,false);};
    const auto Click=[&](const TCHAR* Text)->bool{
        const auto P=Panel();return P&&CompassReviewInput::Click(Slate,P.ToSharedRef(),Text);
    };
    const auto FindText=[&](const TCHAR* Query)->bool{
        auto P=Panel();if(!P||!P->SearchBox)return false;Key(EKeys::F,true);if(!P->SearchBox->HasKeyboardFocus())return false;
        Key(EKeys::A,true);for(TCHAR Letter:FString(Query))if(!Slate.ProcessKeyCharEvent(FCharacterEvent(Letter,FModifierKeysState(),0,false)))return false;
        Key(EKeys::Enter);return P->Search==Query;};
    const Compass::Id Bloom="Graphics.Image.Bloom";
    const auto FocusBloom=[&](){auto P=Panel();if(!P)return false;for(int32 I=0;I<P->Visible.Num()&&(!P->Selected.IsSet()||P->Selected.GetValue()!=Bloom);++I)Key(EKeys::Down);return P->Selected.IsSet()&&P->Selected.GetValue()==Bloom;};
    const auto DraftBloom=[&](int32 expected){auto P=Panel();if(!P||!P->Services||!P->Services->Read)return false;const auto R=P->Services->Read(Bloom);if(!R.Pending.IsSet())return false;const auto* v=std::get_if<std::string>(&R.Pending.GetValue());static constexpr const char* Names[]={"default","off","on"};return expected>=0&&expected<=2&&v&&*v==Names[expected];};
    const auto ActualBloom=[&](){return FieldVideo::Quality().Bloom;};
    // Additional qualified route uses actual focusable buttons and native
    // key dispatch; never invokes a solver or owner setter from the probe.
    const bool MotorRoute=FParse::Param(Args,TEXT("CompassMotorReview"));
    const bool BindingRoute=FParse::Param(Args,TEXT("CompassBindingCaptureReview"));
    const bool DisplayRoute=FParse::Param(Args,TEXT("CompassWindowedPreviewReview"));
    if(DisplayRoute&&(!BindingRoute||MotorRoute||!FParse::Param(Args,TEXT("Windowed"))))return Refused();
    const bool FocusSafetyRoute=FParse::Param(Args,TEXT("CompassFocusSafetyReview"));
    if(FocusSafetyRoute&&(!BindingRoute||!DisplayRoute||MotorRoute||!FParse::Param(Args,TEXT("Windowed"))))return Refused();
    const auto DisplaySurface=[&](){auto* Client=GetWorld()->GetGameViewport();return Client?Client->Viewport:nullptr;};
    const auto DisplaySettings=[&](){return GEngine?GEngine->GetGameUserSettings():nullptr;};
    const auto DisplayOpen=[&](){return Menu&&Menu->Page==EFieldPage::Display;};
    const auto DisplayPick=[&](FIntPoint Need,bool Smaller){
        if(!DisplayOpen()||Menu->ReviewDisplayMode()!=EWindowMode::Windowed)return false;
        Slate.SetKeyboardFocus(Menu.ToSharedRef(),EFocusCause::SetDirectly);
        const int32 I=Menu->Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label==TEXT("Resolution")&&!!R.Change;});
        if(I<0)return false;
        for(int32 N=0;Menu->Focus!=I&&N<Menu->Rows.Num();++N)Key(EKeys::Down);
        if(Menu->Focus!=I)return false;
        for(int32 N=0;N<40;++N){Key(Smaller?EKeys::Left:EKeys::Right);const FIntPoint Size=Menu->ReviewDisplayPending();
            if((Smaller&&Size.X>=960&&Size.Y>=540&&Size.X<1280&&Size.Y<720)||(!Smaller&&Size==Need))return true;}
        return false;
    };
    const Compass::Id ForwardBinding="Input.Binding.W",LeftBinding="Input.Binding.A";
    const auto DefaultKeys=[&]{return PC->BoundKey(EKeys::W)==EKeys::W&&PC->BoundKey(EKeys::A)==EKeys::A;};
    const auto FocusForward=[&](){auto P=Panel();if(!P)return false;for(int32 I=0;I<P->Visible.Num()&&(!P->Selected.IsSet()||P->Selected.GetValue()!=ForwardBinding);++I)Key(EKeys::Down);return P->Selected.IsSet()&&P->Selected.GetValue()==ForwardBinding;};
    const auto DraftKey=[&](const Compass::Id& Id,const char* expected){auto P=Panel();if(!P)return false;const auto R=P->Services->Read(Id);if(!R.Pending.IsSet())return false;const auto* B=std::get_if<Compass::Binding>(&R.Pending.GetValue());return B&&B->Primary==expected;};
    const auto OpenBindingReview=[&](){PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(EKeys::F10),IE_Pressed,1.f));PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(EKeys::F10),IE_Released,0.f));ReviewIndex=100;return true;};
    const auto CaptureMouse=[&](){
        const auto P=Panel();if(!P)return false;const TSharedRef<SWidget> RootWidget=P.ToSharedRef();const auto Window=Slate.FindWidgetWindow(RootWidget);if(!Window)return false;
        const FVector2D Position=P->GetCachedGeometry().GetAbsolutePositionAtCoordinates(FVector2D(.5,.5));
        const TSet<FKey> Empty,Pressed={EKeys::RightMouseButton};
        const FPointerEvent Move(0,Position,Position,Empty,EKeys::Invalid,0.f,FModifierKeysState());
        auto Hits=Window->GetHittestGrid().GetBubblePath(Position,0.f,false,Move.GetUserIndex());
        if(!Hits.ContainsByPredicate([&](const FWidgetAndPointer& H){return H.Widget==RootWidget;}))return false;
        const FWidgetPath Path(MakeArrayView(Hits));Slate.RoutePointerMoveEvent(Path,Move,false);
        const FPointerEvent Down(0,Position,Position,Pressed,EKeys::RightMouseButton,0.f,FModifierKeysState()),Up(0,Position,Position,Empty,EKeys::RightMouseButton,0.f,FModifierKeysState());
        const bool Handled=Slate.RoutePointerDownEvent(Path,Down).IsEventHandled();Slate.RoutePointerUpEvent(Path,Up);return Handled;
    };
    const auto Activate=[&](const TCHAR* Text)->bool {
        const auto P=Panel();if(!P)return false;
        const auto Contains=[&](auto&& Self,SWidget& W)->bool{
            if(W.GetType()==FName(TEXT("STextBlock"))&&static_cast<STextBlock&>(W).GetText().ToString()==Text)return true;
            if(auto* Children=W.GetChildren())for(int32 I=0;I<Children->Num();++I)if(Self(Self,Children->GetChildAt(I).Get()))return true;
            return false;};
        const auto Find=[&](auto&& Self,SWidget& W)->SWidget*{
            if(W.GetType()==FName(TEXT("SButton"))&&W.IsEnabled()&&Contains(Contains,W))return &W;
            if(auto* Children=W.GetChildren())for(int32 I=0;I<Children->Num();++I)if(auto* Hit=Self(Self,Children->GetChildAt(I).Get()))return Hit;
            return nullptr;};
        auto* Target=Find(Find,*P);if(!Target||!Target->SupportsKeyboardFocus())return false;
        const auto Keep=Target->AsShared();Slate.SetKeyboardFocus(Keep,EFocusCause::Navigation);
        if(!Target->HasKeyboardFocus())return false;
        Key(EKeys::Enter);return true;
    };
    const auto TextBlock=[&](const TCHAR* Prefix)->STextBlock* {
        const auto P=Panel();if(!P)return nullptr;
        const auto Find=[&](auto&& Self,SWidget& W)->STextBlock*{
            if(W.GetType()==FName(TEXT("STextBlock"))&&static_cast<STextBlock&>(W).GetText().ToString().StartsWith(Prefix))return &static_cast<STextBlock&>(W);
            if(auto* Children=W.GetChildren())for(int32 I=0;I<Children->Num();++I)if(auto* Hit=Self(Self,Children->GetChildAt(I).Get()))return Hit;
            return nullptr;};return Find(Find,*P);
    };
    const auto FontWitness=[&](const TCHAR* Label,const TCHAR* File)->bool{
        const auto* Block=TextBlock(Label);if(!Block||!Block->GetVisibility().IsVisible()||Block->GetCachedGeometry().GetLocalSize().X<=0.f)return false;
        const auto Font=Block->GetFont();const auto* Composite=Font.GetCompositeFont();
        if(!Composite||Composite->DefaultTypeface.Fonts.IsEmpty())return false;
        const FString Name=FPaths::GetCleanFilename(Composite->DefaultTypeface.Fonts[0].Font.GetFontFilename());
        if(Name!=File||!Slate.GetRenderer())return false;
        const FVector2f Extent(Slate.GetRenderer()->GetFontMeasureService()->Measure(Block->GetText(),Font));
        if(Extent.X<=0.f||Extent.Y<=0.f)return false;
        UE_LOG(LogTemp,Display,TEXT("COMPASS_MOTOR_FONT text=%s face=%s width=%.1f glyph_width=%.1f"),Label,*Name,Block->GetCachedGeometry().GetLocalSize().X,Extent.X);
        return true;
    };
    const auto Reading=[&](int32 Tick,const TCHAR* Name)->bool{
        const auto* Block=TextBlock(TEXT("Tick "));if(!Block)return false;
        FString Text=Block->GetText().ToString();
        if(!Text.StartsWith(FString::Printf(TEXT("Tick %d |"),Tick)))return false;
        Text.ReplaceInline(TEXT("\n"),TEXT(" / "));
        UE_LOG(LogTemp,Display,TEXT("COMPASS_MOTOR_READING stage=%s %s"),Name,*Text);return true;
    };
    const auto ThreeSteps=[&](){return Activate(TEXT("Step 1 s"))&&Activate(TEXT("Step 1 s"))&&Activate(TEXT("Step 1 s"));};
    switch(ReviewIndex){
    case 0:
        ReviewCompassBloomBaseline=ActualBloom();if(ReviewCompassBloomBaseline<0||ReviewCompassBloomBaseline>2)return Fail(TEXT("native bloom baseline"));
        if(!Menu||!Session->FrontDoor)return Wait(TEXT("actual title not ready"));
        if(!Go(TEXT("Settings")))return Fail(TEXT("title settings real row"));break;
    case 1:if(!Panel())return Wait(TEXT("actual manual not attached"));if(!Click(TEXT("Simple")))return Fail(TEXT("simple depth control"));break;
    case 2:if(!Panel()||Panel()->Depth!=Compass::Depth::Simple||ActualBloom()!=ReviewCompassBloomBaseline)return Fail(TEXT("simple depth readback"));Shot(TEXT("CompassSimple"));break;
    case 3:if(!Click(TEXT("Advanced")))return Fail(TEXT("advanced depth control"));break;
    case 4:if(!Panel()||Panel()->Depth!=Compass::Depth::Advanced||ActualBloom()!=ReviewCompassBloomBaseline)return Fail(TEXT("advanced depth readback"));Shot(TEXT("CompassAdvanced"));break;
    case 5:if(!Click(TEXT("Expert")))return Fail(TEXT("expert depth control"));break;
    case 6:if(!Panel()||Panel()->Depth!=Compass::Depth::Expert||ActualBloom()!=ReviewCompassBloomBaseline)return Fail(TEXT("expert depth readback"));Shot(TEXT("CompassExpert"));break;
    case 7:if(!FindText(TEXT("grass looks blurry")))return Fail(TEXT("real symptom search input"));break;
    case 8:{auto P=Panel();if(!P||P->Visible.IsEmpty()||!P->Visible.ContainsByPredicate([](const auto& R){return R.Id=="Camera.MotionBlur"||R.Id=="Graphics.Image.AA"||R.Id=="Graphics.Image.DepthOfField";}))return Fail(TEXT("actual symptom result"));Shot(TEXT("CompassSymptomSearch"));break;}
    case 9:if(!FindText(TEXT("Bloom"))||!FocusBloom())return Fail(TEXT("search and focus actual owner control"));break;
    case 10:if(!Panel()||Panel()->Value(Bloom).Pinned||!Click(TEXT("Pin")))return Fail(TEXT("fresh pin interaction"));break;
    case 11:if(!Panel()||!Panel()->Services->Read(Bloom).Pinned||!Click(TEXT("Bloom")))return Fail(TEXT("pin owner readback and refocus"));Key(EKeys::Right);break;
    case 12:if(!DraftBloom((ReviewCompassBloomBaseline+1)%3)||ActualBloom()!=ReviewCompassBloomBaseline)return Fail(TEXT("draft must not change native owner"));Shot(TEXT("CompassPending"));break;
    case 13:{const FKeyEvent Event(EKeys::C,FModifierKeysState(),0,false,0,0);Slate.ProcessKeyDownEvent(Event);break;}
    case 14:
        if(!Panel()||ActualBloom()!=ReviewCompassBloomBaseline)return Fail(TEXT("comparison cannot write saved owner"));
        if(Panel()->CompareId.IsSet()&&Panel()->Services->CompareActive&&Panel()->Services->CompareActive()){Shot(TEXT("CompassHeldCompare"));UE_LOG(LogTemp,Display,TEXT("COMPASS_REVIEW comparison active observed=1"));}
        else UE_LOG(LogTemp,Display,TEXT("COMPASS_REVIEW comparison NOT_RUN (native focus/view lease unavailable in private run; no visual claim)"));
        break;
    case 15:{const FKeyEvent Event(EKeys::C,FModifierKeysState(),0,false,0,0);Slate.ProcessKeyUpEvent(Event);break;}
    case 16:if(!Panel()||Panel()->CompareId.IsSet()||ActualBloom()!=ReviewCompassBloomBaseline||!Click(TEXT("Apply")))return Fail(TEXT("compare release and actual Apply"));break;
    case 17:if(!Panel()||Panel()->Pending()!=0||ActualBloom()!=(ReviewCompassBloomBaseline+1)%3)return Fail(TEXT("native owner apply readback"));Shot(TEXT("CompassApplied"));break;
    case 18:if(!FocusBloom())return Fail(TEXT("reselect exact field"));Key(EKeys::Left);break;
    case 19:if(!DraftBloom(ReviewCompassBloomBaseline)||!Click(TEXT("Apply")))return Fail(TEXT("restore original through same Apply"));break;
    case 20:if(ActualBloom()!=ReviewCompassBloomBaseline||!Panel()||Panel()->Pending()!=0)return Fail(TEXT("restored real owner"));Key(EKeys::Escape);break;
    case 21:if(Panel())Key(EKeys::Escape);break;
    case 22:if(Panel()||!Session->FrontDoor||!Go(TEXT("Enter Windward")))return Fail(TEXT("leave title naturally"));break;
    case 23:if(Menu||Session->FrontDoor)return Fail(TEXT("ordinary gameplay return"));PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(EKeys::F10),IE_Pressed,1.f));PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(EKeys::F10),IE_Released,0.f));break;
    case 24:if(!Menu||!Go(TEXT("Settings")))return Fail(TEXT("pause settings real route"));break;
    case 25:if(!Panel()||Panel()->Depth!=Compass::Depth::Expert||!Panel()->Services->Read(Bloom).Pinned||ActualBloom()!=ReviewCompassBloomBaseline)return Fail(TEXT("reopened annotation and native owner readback"));if(!FindText(TEXT("Bloom"))||!FocusBloom())return Fail(TEXT("pause search"));break;
    case 26:Key(EKeys::Right);break;
    case 27:if(!DraftBloom((ReviewCompassBloomBaseline+1)%3)||!Click(TEXT("Discard")))return Fail(TEXT("actual Discard"));break;
    case 28:if(!Panel()||Panel()->Pending()!=0||ActualBloom()!=ReviewCompassBloomBaseline)return Fail(TEXT("discard native readback"));Shot(TEXT("CompassPauseReturn"));Key(EKeys::Escape);break;
    case 29:if(Panel())Key(EKeys::Escape);break;
    case 30:if(Panel()||!Go(TEXT("Return to the world")))return Fail(TEXT("return from pause"));break;
    case 31:
        if(Menu||PC->IsPaused()||ActualBloom()!=ReviewCompassBloomBaseline)return Fail(TEXT("ordinary play owner stable"));
        UE_LOG(LogTemp,Display,TEXT("COMPASS_REVIEW_LOCAL PASS scopes=title_pause_depth_search_pin_draft_apply_discard_reopen native_owner=bloom restored=%d"),ReviewCompassBloomBaseline);
        if(!MotorRoute){if(BindingRoute)return OpenBindingReview();FPlatformMisc::RequestExit(false);return false;}
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(EKeys::F10),IE_Pressed,1.f));PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(EKeys::F10),IE_Released,0.f));break;
    case 32:if(!Menu||!Go(TEXT("Settings")))return Fail(TEXT("motor pause route"));break;
    case 33:
        if(!Panel()||!FontWitness(TEXT("The Field Manual"),TEXT("IMFellEnglish.ttf"))||!FontWitness(TEXT("Index"),TEXT("Caveat.ttf")))return Fail(TEXT("real manuscript typeface path"));
        Shot(TEXT("CompassManuscriptFaces"));break;
    case 34:if(!Activate(TEXT("Laboratory")))return Fail(TEXT("laboratory actual focus control"));break;
    case 35:if(!Panel()||Panel()->Category!=TEXT("Laboratory")||!Activate(TEXT("Workshop specimen")))return Fail(TEXT("motor specimen tab"));break;
    case 36:if(!TextBlock(TEXT("No specimen."))||!Activate(TEXT("Open free")))return Fail(TEXT("private free specimen"));break;
    case 37:if(!Reading(0,TEXT("free_open"))||!Activate(TEXT("Toggle crank")))return Fail(TEXT("free crank"));break;
    case 38:if(!ThreeSteps())return Fail(TEXT("free spin steps"));break;
    case 39:if(!Reading(360,TEXT("free_spin"))||!Activate(TEXT("Toggle contact")))return Fail(TEXT("free contact"));break;
    case 40:if(!ThreeSteps())return Fail(TEXT("free load steps"));break;
    case 41:if(!Reading(720,TEXT("free_loaded")))return Fail(TEXT("free solver output"));Shot(TEXT("CompassMotorFree"));break;
    case 42:if(!Activate(TEXT("Discard & reset specimen")))return Fail(TEXT("actual reset control"));break;
    case 43:if(!Reading(0,TEXT("reset"))||!Activate(TEXT("Discard & close specimen")))return Fail(TEXT("reset readback"));break;
    case 44:if(!TextBlock(TEXT("No specimen."))||!Activate(TEXT("Open brake")))return Fail(TEXT("brake specimen"));break;
    case 45:if(!Activate(TEXT("Toggle crank")))return Fail(TEXT("brake crank"));break;
    case 46:if(!ThreeSteps())return Fail(TEXT("brake spin steps"));break;
    case 47:if(!Activate(TEXT("Toggle contact")))return Fail(TEXT("brake contact"));break;
    case 48:if(!ThreeSteps())return Fail(TEXT("brake load steps"));break;
    case 49:if(!Reading(720,TEXT("brake_loaded")))return Fail(TEXT("brake solver output"));Shot(TEXT("CompassMotorBrake"));break;
    case 50:if(!Activate(TEXT("Discard & close specimen")))return Fail(TEXT("close brake"));break;
    case 51:if(!Activate(TEXT("Open reversed")))return Fail(TEXT("reverse specimen"));break;
    case 52:if(!Activate(TEXT("Toggle crank")))return Fail(TEXT("reverse crank"));break;
    case 53:if(!ThreeSteps())return Fail(TEXT("reverse spin steps"));break;
    case 54:if(!Activate(TEXT("Toggle contact")))return Fail(TEXT("reverse contact"));break;
    case 55:if(!ThreeSteps())return Fail(TEXT("reverse load steps"));break;
    case 56:if(!Reading(720,TEXT("reverse_loaded")))return Fail(TEXT("reverse solver output"));Shot(TEXT("CompassMotorReversed"));break;
    case 57:if(!Activate(TEXT("Gravity")))return Fail(TEXT("leave specimen without writing world"));break;
    case 58:if(!Activate(TEXT("Workshop specimen")))return Fail(TEXT("reopen fresh specimen tab"));break;
    case 59:if(!TextBlock(TEXT("No specimen."))||ActualBloom()!=ReviewCompassBloomBaseline)return Fail(TEXT("specimen disposal and owner preserved"));Shot(TEXT("CompassMotorDiscarded"));break;
    case 60:Key(EKeys::Escape);break;
    case 61:if(Panel())Key(EKeys::Escape);break;
    case 62:if(Panel()||!Go(TEXT("Return to the world")))return Fail(TEXT("return from actual specimen"));break;
    case 63:if(Menu||PC->IsPaused()||ActualBloom()!=ReviewCompassBloomBaseline)return Fail(TEXT("world owner not preserved"));
        UE_LOG(LogTemp,Display,TEXT("COMPASS_MOTOR_REVIEW PASS actual_focus_steps_reset_discard_restore=1"));if(BindingRoute)return OpenBindingReview();FPlatformMisc::RequestExit(false);return false;
    case 100:if(!Menu)return Wait(TEXT("binding pause owner not ready"));if(!DefaultKeys()||!Go(TEXT("Settings")))return Fail(TEXT("private keymap baseline or actual pause settings route"));break;
    case 101:if(!Panel()||!FindText(TEXT("Forward"))||!FocusForward())return Fail(TEXT("native binding search and focus"));Key(EKeys::Enter);break;
    case 102:{
        const auto P=Panel();
        UE_LOG(LogTemp,Display,TEXT("COMPASS_BINDING_ROUTE_FOCUS slate_active=%d app_focused=%d panel=%d manual_focused=%d descendant_focused=%d listening=%d keymap_restored=%d"),
            Slate.IsActive(),FApp::HasFocus(),P.IsValid(),P&&P->HasKeyboardFocus(),P&&P->HasFocusedDescendants(),P&&P->BindingListening,DefaultKeys());
        if(FocusSafetyRoute){
            if(Slate.IsActive()&&FApp::HasFocus())return Fail(TEXT("offscreen safety route unexpectedly has real foreground lease"));
            if(!P||P->BindingListening||P->BindingCaptureId.IsSet()||P->Pending()!=0||!DefaultKeys())return Fail(TEXT("unfocused binding capture was not cancelled without mutation"));
            UE_LOG(LogTemp,Display,TEXT("COMPASS_FOCUS_SAFETY binding_cancelled=1 no_draft=1 native_keymap_unchanged=1 slate_active=%d app_focused=%d positive_capture=NOT_RUN"),Slate.IsActive(),FApp::HasFocus());
            Shot(TEXT("CompassBindingUnfocused"));ReviewIndex=115;return true;
        }
        if(!P||!P->BindingListening||!P->BindingCaptureId.IsSet()||P->BindingCaptureId.GetValue()!=ForwardBinding||!DefaultKeys())return Fail(TEXT("actual native listening field; see binding lease witness"));
        Key(EKeys::F11);break;}
    case 103:if(!Panel()||!Panel()->BindingListening||Panel()->BindingReview.Ready||!DefaultKeys())return Fail(TEXT("reserved key accepted or listening lost"));Key(EKeys::A);break;
    case 104:if(!Panel()||Panel()->BindingListening||!Panel()->BindingReview.Ready||Panel()->Pending()!=0||!DefaultKeys())return Fail(TEXT("conflict review wrote early or missing swap"));Shot(TEXT("CompassBindingConflict"));Key(EKeys::Enter);break;
    case 105:if(!Panel()||Panel()->BindingCaptureId.IsSet()||Panel()->Pending()!=2||!DraftKey(ForwardBinding,"A")||!DraftKey(LeftBinding,"W")||!DefaultKeys()||!Click(TEXT("Apply")))return Fail(TEXT("reviewed reciprocal draft not atomic"));break;
    case 106:if(!Panel()||Panel()->Pending()!=0||PC->BoundKey(EKeys::W)!=EKeys::A||PC->BoundKey(EKeys::A)!=EKeys::W||!FocusForward())return Fail(TEXT("actual native swapped owner readback"));Key(EKeys::Enter);break;
    case 107:if(!Panel()||!Panel()->BindingListening)return Fail(TEXT("restore capture listening"));Key(EKeys::W);break;
    case 108:if(!Panel()||!Panel()->BindingReview.Ready||DefaultKeys())return Fail(TEXT("restore review changed live owner"));Key(EKeys::Enter);break;
    case 109:if(!Panel()||!DraftKey(ForwardBinding,"W")||!DraftKey(LeftBinding,"A")||!Click(TEXT("Apply")))return Fail(TEXT("restore exact reciprocal binding"));break;
    case 110:if(!Panel()||Panel()->Pending()!=0||!DefaultKeys()||!FocusForward())return Fail(TEXT("native keymap baseline restored"));Key(EKeys::Enter);break;
    case 111:if(!Panel()||!Panel()->BindingListening||!CaptureMouse())return Fail(TEXT("actual Slate mouse capture press"));break;
    case 112:if(!Panel()||Panel()->BindingListening||!Panel()->BindingReview.Ready||!DefaultKeys()||Panel()->Pending()!=0)return Fail(TEXT("mouse review must not write"));Shot(TEXT("CompassBindingMouse"));Key(EKeys::Escape);break;
    case 113:if(!Panel()||Panel()->BindingCaptureId.IsSet()||Panel()->Pending()!=0||!DefaultKeys()||!FocusForward())return Fail(TEXT("cancel left native owner changed"));Key(EKeys::Enter);break;
    case 114:if(!Panel()||!Panel()->BindingListening||!Menu)return Fail(TEXT("focus loss capture setup"));Slate.SetKeyboardFocus(Menu.ToSharedRef(),EFocusCause::Navigation);break;
    case 115:if(!Panel()||Panel()->BindingCaptureId.IsSet()||Panel()->Pending()!=0||!DefaultKeys())return Fail(TEXT("focus loss did not cancel capture"));Slate.SetKeyboardFocus(Panel().ToSharedRef(),EFocusCause::SetDirectly);Key(EKeys::Escape);break;
    case 116:if(Panel())Key(EKeys::Escape);break;
    case 117:if(Panel()||!Go(TEXT("Return to the world")))return Fail(TEXT("binding route return"));break;
    case 118:if(Menu||PC->IsPaused()||!DefaultKeys())return Fail(TEXT("binding owner final recovery"));
        if(FocusSafetyRoute){UE_LOG(LogTemp,Display,TEXT("COMPASS_FOCUS_SAFETY binding_return=1 native_keymap_unchanged=1"));}
        else{UE_LOG(LogTemp,Display,TEXT("COMPASS_BINDING_CAPTURE_REVIEW PASS actual_slate_keyboard_mouse_conflict_stage_apply_restore_focus_loss=1"));}
        if(!DisplayRoute){FPlatformMisc::RequestExit(false);return false;}
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(EKeys::F10),IE_Pressed,1.f));PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(EKeys::F10),IE_Released,0.f));break;
    case 119:if(!Menu||!Go(TEXT("Settings")))return Fail(TEXT("windowed review reopen settings"));break;
    case 120:if(!Panel()||!Activate(TEXT("Display calibration / recovery")))return Fail(TEXT("real display owner shortcut"));break;
    case 121:{
        const auto* S=DisplaySettings();const auto* V=DisplaySurface();
        if(!DisplayOpen()||!S||!V||V->GetWindowMode()!=EWindowMode::Windowed||V->GetSizeXY()!=FIntPoint(1280,720)||Menu->ReviewDisplayMode()!=EWindowMode::Windowed||FieldVideo::Previewing())return Fail(TEXT("safe windowed baseline unavailable"));
        ReviewDisplaySaved=S->GetScreenResolution();ReviewDisplayConfirmed=S->GetLastConfirmedScreenResolution();
        if(!DisplayPick({},true))return Fail(TEXT("actual smaller windowed option"));
        ReviewDisplayTarget=Menu->ReviewDisplayPending();
        UE_LOG(LogTemp,Display,TEXT("COMPASS_WINDOWED stage=draft baseline=1280x720 target=%dx%d saved=%dx%d confirmed=%dx%d"),ReviewDisplayTarget.X,ReviewDisplayTarget.Y,ReviewDisplaySaved.X,ReviewDisplaySaved.Y,ReviewDisplayConfirmed.X,ReviewDisplayConfirmed.Y);
        if(FocusSafetyRoute&&FApp::HasFocus())return Fail(TEXT("negative windowed test unexpectedly has real foreground lease"));
        if(!Go(TEXT("Apply")))return Fail(TEXT("display owner Apply"));break;}
    case 122:{
        const auto* S=DisplaySettings();const auto* V=DisplaySurface();
        if(!S||!V||V->GetWindowMode()!=EWindowMode::Windowed||S->GetScreenResolution()!=ReviewDisplaySaved||S->GetLastConfirmedScreenResolution()!=ReviewDisplayConfirmed)return Fail(TEXT("preview prematurely saved or changed mode"));
        if(!Menu->ReviewDisplayLease()){
            if(V->GetSizeXY()!=FIntPoint(1280,720)||FieldVideo::Previewing())return Fail(TEXT("unadmitted display changed output"));
            if(FocusSafetyRoute){
                if(FApp::HasFocus()||Menu->ReviewDisplayPending()!=FIntPoint(1280,720))return Fail(TEXT("negative windowed test no longer unfocused or owner draft not reset"));
                UE_LOG(LogTemp,Display,TEXT("COMPASS_FOCUS_SAFETY windowed_denied=1 actual=1280x720 saved=%dx%d confirmed=%dx%d preview_active=0 owner_draft_reset=1 slate_active=%d app_focused=%d"),ReviewDisplaySaved.X,ReviewDisplaySaved.Y,ReviewDisplayConfirmed.X,ReviewDisplayConfirmed.Y,Slate.IsActive(),FApp::HasFocus());
                Shot(TEXT("CompassDisplayUnfocused"));ReviewIndex=131;return true;
            }
            UE_LOG(LogTemp,Display,TEXT("COMPASS_WINDOWED NOT_RUN foreground_or_monitor_lease_unavailable=1 actual_windowed_unchanged=1"));
            FPlatformMisc::RequestExit(false);return false;}
        // Never continue to timed preview/Keep in an explicitly negative route.
        if(FocusSafetyRoute){
            // An OS focus race is a failed negative test, never an opportunity
            // to Keep. Use the real Revert row, then observe the owner/watchdog.
            ReviewDisplayDeadline=Menu->ReviewDisplayEnds();const bool RevertRequested=Go(TEXT("Revert"));
            UE_LOG(LogTemp,Display,TEXT("COMPASS_FOCUS_SAFETY unexpected_preview=1 revert_requested=%d keep=0"),RevertRequested);
            ReviewIndex=132;return true;
        }
        ReviewDisplayDeadline=Menu->ReviewDisplayEnds();
        if(ReviewDisplayDeadline<=Now||ReviewDisplayDeadline>Now+15.||!FieldVideo::Previewing())return Fail(TEXT("actual display deadline missing"));
        UE_LOG(LogTemp,Display,TEXT("COMPASS_WINDOWED stage=lease expiry=%.6f"),ReviewDisplayDeadline);break;}
    case 123:{
        const auto* S=DisplaySettings();const auto* V=DisplaySurface();
        if(!S||!V||S->GetScreenResolution()!=ReviewDisplaySaved||S->GetLastConfirmedScreenResolution()!=ReviewDisplayConfirmed||V->GetWindowMode()!=EWindowMode::Windowed)return Fail(TEXT("timeout preview committed unexpectedly"));
        if(Menu->ReviewDisplayLease()){
            if(Now>ReviewDisplayDeadline+2.)return Fail(TEXT("windowed timeout watchdog did not release"));
            return true;}
        if(FieldVideo::Previewing()||V->GetSizeXY()!=FIntPoint(1280,720)){if(Now<ReviewDisplayDeadline+5.)return true;return Fail(TEXT("windowed rollback actual readback"));}
        if(Now<ReviewDisplayDeadline){
            UE_LOG(LogTemp,Display,TEXT("COMPASS_WINDOWED NOT_RUN early_watchdog_revert=1 actual_windowed_unchanged=1"));
            FPlatformMisc::RequestExit(false);return false;}
        UE_LOG(LogTemp,Display,TEXT("COMPASS_WINDOWED stage=timeout restored=1280x720 saved_unchanged=1 elapsed_deadline=1"));break;}
    case 124:if(!Menu||!Go(TEXT("Display")))return Fail(TEXT("reopen actual display after timeout"));break;
    case 125:if(!DisplayPick({},true)||Menu->ReviewDisplayPending()!=ReviewDisplayTarget||!Go(TEXT("Apply")))return Fail(TEXT("second reviewed windowed draft"));break;
    case 126:{
        if(!Menu->ReviewDisplayLease())return Fail(TEXT("second windowed lease lost"));
        if(!CompassNative::DisplayPreview::CanKeep(Menu->ReviewDisplayObservation()))return Wait(TEXT("actual output Keep unavailable"));
        const auto* V=DisplaySurface();if(!V||V->GetSizeXY()!=ReviewDisplayTarget||V->GetWindowMode()!=EWindowMode::Windowed)return Fail(TEXT("actual windowed changed readback"));
        if(!Go(TEXT("Keep changes")))return Fail(TEXT("actual Keep changes button"));break;}
    case 127:{
        const auto* S=DisplaySettings();const auto* V=DisplaySurface();
        if(!S||!V||FieldVideo::Previewing()||Menu->ReviewDisplayLease()||S->GetScreenResolution()!=ReviewDisplayTarget||S->GetLastConfirmedScreenResolution()!=ReviewDisplayTarget||V->GetSizeXY()!=ReviewDisplayTarget||V->GetWindowMode()!=EWindowMode::Windowed)return Fail(TEXT("keep confirmed native windowed readback"));
        UE_LOG(LogTemp,Display,TEXT("COMPASS_WINDOWED stage=keep confirmed=%dx%d"),ReviewDisplayTarget.X,ReviewDisplayTarget.Y);
        if(!Go(TEXT("Display")))return Fail(TEXT("reopen for restore"));break;}
    case 128:if(!DisplayPick(FIntPoint(1280,720),false)||!Go(TEXT("Apply")))return Fail(TEXT("windowed restoration draft"));break;
    case 129:if(!Menu->ReviewDisplayLease())return Fail(TEXT("restoration lease lost"));if(!CompassNative::DisplayPreview::CanKeep(Menu->ReviewDisplayObservation()))return Wait(TEXT("restoration actual Keep unavailable"));if(!Go(TEXT("Keep changes")))return Fail(TEXT("restore via real Keep"));break;
    case 130:{
        const auto* S=DisplaySettings();const auto* V=DisplaySurface();
        if(!S||!V||FieldVideo::Previewing()||Menu->ReviewDisplayLease()||V->GetWindowMode()!=EWindowMode::Windowed||V->GetSizeXY()!=FIntPoint(1280,720)||S->GetLastConfirmedScreenResolution()!=FIntPoint(1280,720)||S->GetScreenResolution()!=FIntPoint(1280,720)||!DefaultKeys())return Fail(TEXT("final private windowed owner restoration"));
        UE_LOG(LogTemp,Display,TEXT("COMPASS_WINDOWED PASS actual_timeout_keep_restore=1 physical_focus_loss=NOT_RUN hdr=NOT_RUN"));
        FPlatformMisc::RequestExit(false);return false;}
    case 131:{
        const auto* S=DisplaySettings();const auto* V=DisplaySurface();
        if(!FocusSafetyRoute||!Menu||!S||!V||Menu->ReviewDisplayLease()||FieldVideo::Previewing()||V->GetWindowMode()!=EWindowMode::Windowed||V->GetSizeXY()!=FIntPoint(1280,720)||S->GetScreenResolution()!=ReviewDisplaySaved||S->GetLastConfirmedScreenResolution()!=ReviewDisplayConfirmed||!DefaultKeys())return Fail(TEXT("negative owner safety state did not remain restored"));
        UE_LOG(LogTemp,Display,TEXT("COMPASS_FOCUS_SAFETY PASS actual_offscreen_denial=1 native_keymap_unchanged=1 saved_confirmed_unchanged=1 positive_capture=NOT_RUN timeout=NOT_RUN keep=NOT_RUN physical_focus_loss=NOT_RUN hdr=NOT_RUN"));
        FPlatformMisc::RequestExit(false);return false;}
    case 132:{
        const auto* S=DisplaySettings();const auto* V=DisplaySurface();
        if(!FocusSafetyRoute||!S||!V||S->GetScreenResolution()!=ReviewDisplaySaved||S->GetLastConfirmedScreenResolution()!=ReviewDisplayConfirmed)return Fail(TEXT("unexpected preview changed saved output"));
        if(!Menu||Menu->ReviewDisplayLease()||FieldVideo::Previewing()||V->GetWindowMode()!=EWindowMode::Windowed||V->GetSizeXY()!=FIntPoint(1280,720)){
            if(Now<ReviewDisplayDeadline+5.)return true;return Fail(TEXT("unexpected preview owner rollback not observed"));}
        return Fail(TEXT("negative windowed test unexpectedly admitted a preview; real Revert restored; no Keep"));}
    default:return Fail(TEXT("unexpected private step"));
    }
    FileWaits=0;UE_LOG(LogTemp,Display,TEXT("COMPASS_REVIEW step=%d ok=1"),ReviewIndex++);return true;
}
#elif WITH_EDITOR
bool AWayfinderHUD::CompassReviewStep(float){return false;}
#endif
