#include "WayfinderMenu.h"
#include "../RunningBuild.h"
#include "../Kestrel/KestrelPractice.h"
#include "../Quartermaster/QuartermasterPracticeBank.h"
#include "../Quartermaster/PracticeResume.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"
#include "UObject/UnrealType.h"
#include "../Character/ExplorerPresence.h"
#include "GameFramework/Pawn.h"

void SWayfinderMenu::Reopen(FString Message)
{
    Feedback = MoveTemp(Message);
    Show(Page, Focus);
}

void SWayfinderMenu::Developer()
{
#if !UE_BUILD_SHIPPING
    Kicker = TEXT("DEVELOPER     /     TEMPORARY");
    auto* Island = Session->Island();
    const bool Authority = Island && Island->Ready && Island->HasAuthority() && Session->PC->HasAuthority();
    if (Page == EFieldPage::Inspect)
    {
        Inspect();
        return;
    }
    if (Page == EFieldPage::Developer)
    {
        Title = Genesis::RunningBuild::Title;
        Detail = Authority ? TEXT("Weather affects everyone here. Developer tools are hidden in Shipping builds.")
                           : TEXT("Only the host can change the environment. View tools stay local.");
        if (Authority)
        {
            const bool Solo = Island->GetNetMode()==NM_Standalone;
            const TCHAR* Scope = Solo ? TEXT("Solo session") : TEXT("Host");
            Add(TEXT("Weather controls"), [this]{ Feedback.Reset(); Show(EFieldPage::Weather); }, Scope);
            Rows.Last().Hint=Solo ? TEXT("Change wind and rain for this visit. Weather changes as time passes in the world.")
                : TEXT("Change wind and rain for everyone in this session. The world keeps moving.");
            Add(TEXT("Five Faces"), [this]{ Feedback.Reset(); Show(EFieldPage::Faces); }, Scope);
            Rows.Last().Hint=TEXT("Choose a weather and light profile for the whole island. Reload to restore ordinary daylight.");
            Add(TEXT("Wading depth"), [this]{
                const auto* Current=Session->Island();
                if (!Current || !Current->HasAuthority() || !Current->Ready) return;
                const float Next=Current->WadeLimit<90.f ? 90.f : Current->WadeLimit<120.f ? 120.f :
                    Current->WadeLimit<145.f ? 145.f : Current->WadeLimit<155.f ? 155.f : 58.f;
                Ask(FString::Printf(TEXT("Set the limit to %.0f cm for everyone this session? Deeper walkers will return to shore. Default is 145 cm."),Next),
                    TEXT("Set wading depth"),[this,Next]{
                        AIsland* Target=Session->Island();
                        if (Target && Target->Ready && Target->HasAuthority() && Session->PC.IsValid() &&
                            Session->PC->IsLocalController() && Session->PC->HasAuthority())
                        {
                            Target->WadeLimit=Next;
                            Target->ForceNetUpdate();
                        }
                        Show(EFieldPage::Developer,ReturnRow);
                    });
            }, FString::Printf(TEXT("%.0f cm"),Island->WadeLimit));
            Rows.Last().Hint=TEXT("Review the next depth limit before applying it. Anyone beyond the new limit returns to shore.");
        }
        else
        {
            Add(TEXT("Weather controls"), nullptr, TEXT("Host only"));
            Add(TEXT("Five Faces"), nullptr, TEXT("Host only"));
            Add(TEXT("Wading depth"), nullptr, TEXT("Host only"));
        }
        if (Island && Island->IsShowcase())
            Add(TEXT("Next reference view"), [this]{
                Session->PC->NextReferenceView();
                Session->HUD->CloseFieldMenu();
            }, TEXT("Showcase"));
        if (Authority && Island->GetNetMode() == NM_Standalone)
        {
            if(auto* Player=Session->PC->GetCharacter()){
                if(auto* Existing=AQuartermasterPracticeBank::Find(*Player)){
                    if(Existing->HasLight()){
                        Add(TEXT("Grimoire · First Light"),[this,Weak=TWeakObjectPtr<AQuartermasterPracticeBank>(Existing)]{
                            if(Weak.IsValid())Reopen(Weak->LightPage());
                        },TEXT("Field notes"));
                        Rows.Last().Hint=Existing->LightPage();
                        const TWeakObjectPtr<AQuartermasterPracticeBank> Book=Existing;
                        Choice(TEXT("Practice actions"),[this,Book](int32 D){
                            if(Book.IsValid())Reopen(Book->EditLight(8,D));
                        },Existing->LightSetting(8));
                        Rows.Last().Hint=Existing->LightSetting(8)==TEXT("Scribe mill")?
                            TEXT("Face the brass cup with your staff. Repeat Guide ink. Open both leaves together. Cover to pause the light."):
                            TEXT("Lift shop · make the coils before Slipway. Slipway alone supplies a kit. Walkable deck supplies the whole craft.");
                        const auto Record=Existing->LightSetting(9);
                        if(!Record.IsEmpty()){
                            Choice(TEXT("Lift shop · trace a part"),[this,Book](int32 D){
                                if(Book.IsValid())Reopen(Book->EditLight(9,D));
                            },TEXT("Inspect"));
                            Rows.Last().Hint=Record;
                        }
                        const TCHAR* Labels[]={TEXT("Light power"),TEXT("Lantern duration"),TEXT("Autumn radius"),
                            TEXT("Sweep time"),TEXT("Spin"),TEXT("Practice rules")};
                        for(int32 Field=0;Field<6;++Field){
                            Choice(Labels[Field],[this,Book,Field](int32 D){
                                if(Book.IsValid())Reopen(Book->EditLight(Field,D));
                            },Existing->LightSetting(Field));
                            Rows.Last().Hint=Field==5?TEXT("Solo host only. Applies at a safe step. Natural suspends the lamp. Select Awakening to reset."):
                                TEXT("Change a discovered pattern. Existing lanterns retain the edition they received.");
                        }
                        Add(TEXT("Bookmark both patterns"),[this,Book]{if(Book.IsValid())Reopen(Book->EditLight(6,0));});
                        Add(TEXT("Recall bookmark"),[this,Book]{if(Book.IsValid())Reopen(Book->EditLight(7,0));});
                        Add(TEXT("Save First Light"),[this,Weak=TWeakObjectPtr<AQuartermasterPracticeBank>(Existing)]{
                            Reopen(Weak.IsValid()&&Weak->SaveLight()?TEXT("Practice journal verified."):TEXT("Stow, land, leave the deck and step off. Check the journal if saving still fails."));
                        },TEXT("Solo journal"));
                    }
                }else for(bool Resume:{false,true}){
                    Add(Resume?TEXT("Resume First Light"):TEXT("First Light at the bank"),[this,Resume]{
                        auto* Walker=Session->PC->GetCharacter();auto* Land=Session->Island();
                        if(!Walker||!Land)return;
                        if(AQuartermasterPracticeBank::CreateLight(*Walker,*Land,Resume)){Session->HUD->CloseFieldMenu();return;}
                        Reopen(Resume?TEXT("Stand 2–4 m from the saved bank with equipment stowed. Check journal and clear ground."):
                            TEXT("Check clear level dry ground and stow equipment."));
                    },TEXT("Solo practice"));
                }
            }
            Add(TEXT("Material history workshop"), [this]{ Feedback.Reset(); MaterialHistoryReturn=EFieldPage::Developer; Show(EFieldPage::MaterialPractice); },TEXT("Solo trial"));
            Rows.Last().Hint=TEXT("Inspect individual material history and craft a basket using the actual Artisan and Quartermaster systems.");
            Add(TEXT("Quartermaster delivery bank"),[this]{
                auto* Walker=Session->PC.IsValid()?Session->PC->GetCharacter():nullptr;auto* Land=Session->Island();if(!Walker||!Land)return;
                if(auto* Bank=AQuartermasterPracticeBank::Find(*Walker)){
                    if(!Bank->CanPackLight()){Reopen(TEXT("Land, release the helm and step off the deck first."));return;}
                    Bank->Destroy();Reopen(TEXT("Practice bank packed away."));return;
                }
                if(AQuartermasterPracticeBank::Create(*Walker,*Land)){Session->HUD->CloseFieldMenu();return;}
                Reopen(TEXT("Stand on level dry ground, with clear space ahead and other equipment stowed."));
            },TEXT("Solo physical trial"));
            Rows.Last().Hint=TEXT("Place a temporary delivery bank in front of you. Aim and use E to carry the crate, place it on the bench, build the rail, hang the coil, and store the fitting. Same authoritative custody, no world save changes.");
            if(auto* Walker=Session->PC.IsValid()?Session->PC->GetCharacter():nullptr){
                if(auto* Bank=AQuartermasterPracticeBank::Find(*Walker)){
                    const TWeakObjectPtr<AQuartermasterPracticeBank> Current=Bank;
                    if(!Bank->HasLight())Add(TEXT("Save delivery practice"),[this,Current]{Reopen(Current.IsValid()&&Current->SavePractice()?TEXT("Delivery practice saved with exact custody and receipts."):TEXT("Could not save a valid practice record; previous receipts retained."));},TEXT("Separate journal"));
                }else{
                    const auto DeliveryNames=AQuartermasterPracticeBank::PracticeReceiptNames();
                    if(!DeliveryNames.IsEmpty()||!DeliveryReceiptSelection.IsEmpty()){
                        if(DeliveryReceiptSelection.IsEmpty())DeliveryReceiptSelection=DeliveryNames[0];
                        const int32 Index=DeliveryNames.IndexOfByPredicate([this](const FString& Name){return Name.Equals(DeliveryReceiptSelection,ESearchCase::CaseSensitive);});
                        uint64 Revision=0;Quartermaster::State Saved;
                        const bool Valid=Index!=INDEX_NONE&&AQuartermasterPracticeBank::PreviewPracticeReceipt(DeliveryReceiptSelection,Revision,&Saved);
                        FString Value=TEXT("Selected receipt missing");
                        if(Index!=INDEX_NONE){
                            const int64 Tick=FCString::Atoi64(*DeliveryReceiptSelection.Left(19));
                            const FString When=Tick>=0&&Tick<=FDateTime::MaxValue().GetTicks()?FDateTime(Tick).ToString():TEXT("Unknown date");
                            Value=FString::Printf(TEXT("%d/%d | %s | %s"),Index+1,DeliveryNames.Num(),Valid?*FString::Printf(TEXT("Revision %llu"),Revision):TEXT("Invalid receipt"),*When);
                        }
                        Choice(TEXT("Delivery practice journal"),[this](int32 D){
                            const auto Current=AQuartermasterPracticeBank::PracticeReceiptNames();
                            if(!Current.IsEmpty())DeliveryReceiptSelection=Cycle(Current,DeliveryReceiptSelection,D);
                            DeliveryHistoryPage=0;
                            Show(Page,Focus);
                        },Value);
                        Rows.Last().Hint=TEXT("Newest first. Choose an immutable receipt; preview its exact custody revision before restoring.");
                        if(Valid){
                            using Quartermaster::Support;using Quartermaster::Operation;
                            const auto SupportName=[](Support S)->const TCHAR*{
                                switch(S){case Support::Pad:return TEXT("pad");case Support::Hands:return TEXT("hands");case Support::Bench:return TEXT("bench");case Support::Crate:return TEXT("crate");case Support::Drawer:return TEXT("drawer");case Support::Belt:return TEXT("belt");case Support::Rail:return TEXT("rail");}
                                return TEXT("unknown");
                            };
                            const auto ActionName=[](Operation A)->const TCHAR*{
                                switch(A){case Operation::PickUp:return TEXT("Pick up crate");case Operation::Deliver:return TEXT("Set crate on bench");case Operation::BuildRail:return TEXT("Build peg rail");case Operation::HangLine:return TEXT("Hang coil");case Operation::PutAway:return TEXT("Stow fitting");case Operation::TakeLine:return TEXT("Reclaim coil");}
                                return TEXT("unknown");
                            };
                            const auto Custody=Quartermaster::DeliveryDisplay(Saved);
                            Add(TEXT("Saved custody"),nullptr,FString::Printf(TEXT("Crate: %s | Coil: %s | Fitting: %s"),SupportName(Custody.Crate),SupportName(Custody.Line),SupportName(Custody.Spare)));
                            Add(TEXT("Saved assembly"),nullptr,FString::Printf(TEXT("Rail: %s | Crate: %s | Contents: %d"),Custody.RailInstalled?TEXT("installed"):TEXT("unbuilt"),Custody.Sealed?TEXT("sealed"):TEXT("open"),Custody.CrateContents));
                            const auto History=Quartermaster::PracticeReceiptTimeline(Saved);
                            if(History.Valid){
                                Add(TEXT("Retained accepted events"),nullptr,FString::Printf(TEXT("%d | %llu earlier omitted"),int32(History.Count),History.Omitted));
                                const int32 Pages=FMath::Max(1,(int32(History.Count)+4)/5);
                                DeliveryHistoryPage=FMath::Clamp(DeliveryHistoryPage,0,Pages-1);
                                if(Pages>1)Choice(TEXT("Delivery history page"),[this,Pages](int32 D){DeliveryHistoryPage=(DeliveryHistoryPage+D+Pages)%Pages;Show(Page,Focus);},FString::Printf(TEXT("%d/%d"),DeliveryHistoryPage+1,Pages));
                                for(int32 J=DeliveryHistoryPage*5;J<FMath::Min(int32(History.Count),(DeliveryHistoryPage+1)*5);++J){
                                    const auto& Event=History.Events[J];
                                    Add(FString::Printf(TEXT("Saved event %llu"),Event.Expected+1),nullptr,FString::Printf(TEXT("%s | Command #%llu"),ActionName(Event.Action),Event.Id));
                                }
                            }
                        }
                        TFunction<void()> ResumeAction;
                        if(Valid)ResumeAction=[this,Selected=DeliveryReceiptSelection]{
                            auto* Player=Session->PC.IsValid()?Session->PC->GetCharacter():nullptr;auto* Land=Session->Island();
                            if(Player&&Land&&AQuartermasterPracticeBank::Create(*Player,*Land,true,Selected)){Session->HUD->CloseFieldMenu();return;}
                            Reopen(TEXT("Selected receipt invalid or no clear dry placement. No other receipt was substituted."));
                        };
                        Add(TEXT("Resume saved delivery practice"),MoveTemp(ResumeAction),Valid?TEXT("Restore selected custody"):TEXT("Unavailable"));
                    }
                }
            }
            Add(TEXT("World tuning"), [this]{ TuningGroup=-1; Show(EFieldPage::Tuning); }, TEXT("Solo session"));
            Rows.Last().Hint=TEXT("Tune waves, wind, light, sound and the field book. Restore each group separately during this visit.");
        }
        Add(TEXT("Gust comparison"), [this]{
            Session->HUD->ShowGusts = !Session->HUD->ShowGusts;
            if (Session->HUD->ShowGusts) Session->HUD->CleanView = false;
            Show(Page,Focus);
        }, Session->HUD->ShowGusts ? TEXT("On") : TEXT("Off"));
        Rows.Last().Hint=TEXT("Compare gusts at your feet with readings 15 metres upwind and downwind. This overlay is local.");
        if (Session->OffersPerformance())
        {
            Add(TEXT("Performance"),[this]{ PerformanceReport=false; Show(EFieldPage::Performance); },TEXT("Local"));
            Rows.Last().Hint=TEXT("Check frame times and review performance on this device.");
        }
        Add(TEXT("Inspect live properties"), [this]{ PropertyPage=0; Show(EFieldPage::Inspect); }, TEXT("Read only"));
        Rows.Last().Hint=TEXT("Read the current player, island and interface values. Use Unreal Details to edit assets and generation.");
        Add(TEXT("Back"), [this]{ Back(); });
        return;
    }
    if (!Authority)
    {
        Title = TEXT("Weather");
        Detail = TEXT("Host controls unavailable.");
    }
    else if (Page == EFieldPage::Faces)
    {
        Title = TEXT("Five Faces");
        Detail = TEXT("Selecting a face takes over daylight for this session. Reload to restore ordinary daylight.");
        for (int32 I=0; I<Island->Faces.Num(); ++I)
            Add(Island->Faces[I].Title, [this,I]{
                Ask(TEXT("Apply this profile to the whole world for this session?"), TEXT("Apply profile"), [this,I]{
                    auto* Current = Session->Island();
                    Feedback = Current && Current->HasAuthority() && Current->Ready && Current->SelectFace(I) ?
                        TEXT("Transition started.") : TEXT("The world rejected the profile.");
                    Show(EFieldPage::Faces, ReturnRow);
                });
            }, FString::Printf(TEXT("%02d"), I+1));
    }
    else
    {
        Title = TEXT("Weather");
        Detail = FString::Printf(TEXT("Rain target %.0f%%. %s"),Island->RainTarget()*100.f,Session->PC->IsPaused()
            ? TEXT("Resume play to see the transition.") : TEXT("The weather changes as you watch."));
        auto Command = [this](FString Label, TFunction<bool(AIsland*)> Action, FString Value = {}){
            Add(Label, [this,Action]{
                auto* Target = Session->Island();
                const bool Applied = Target && Target->Ready && Target->HasAuthority() && Action(Target);
                Reopen(!Applied ? TEXT("Control unavailable in this world.") : Session->PC->IsPaused()
                    ? TEXT("Change requested. Resume to see it in motion.") : TEXT("Change requested. The world is running."));
            }, Value);
        };
        if (!Island->HasFace())
        {
            Command(TEXT("Reverse daylight"), [](AIsland* A){ return !A->HasFace() && A->ReverseDaylight(); });
            Command(TEXT("Raise or ease wind"), [](AIsland* A){ return !A->HasFace() && A->TurnWind(); });
        }
        else
        {
            Command(TEXT("Calm or restore wind"), [](AIsland* A){
                return A->SetFaceWind(A->FaceWindTarget() > .001f ? 0.f : A->DefaultFaceWind());
            }, FString::Printf(TEXT("%.1f m/s"),Island->FaceWindTarget()));
            Command(TEXT("Increase wind"), [](AIsland* A){ return A->SetFaceWind(A->FaceWindTarget()+2.f); }, TEXT("+2 m/s"));
            Command(TEXT("Decrease wind"), [](AIsland* A){ return A->SetFaceWind(A->FaceWindTarget()-2.f); }, TEXT("âˆ’2 m/s"));
        }
        Choice(TEXT("Rain target"), [this](int32 D){
            auto* Current = Session->Island();
            if (!Current || !Current->Ready || !Current->HasAuthority()) return;
            Current->SetRainIntensity(FMath::Clamp(Current->RainTarget()+D*.05f,0.f,1.f));
            Reopen({});
        },FString::Printf(TEXT("%.0f%%"),Island->RainTarget()*100.f));
        Command(TEXT("Clear rain"), [](AIsland* A){ return A->SetRainIntensity(0.f); });
        Command(TEXT("Passing showers"), [](AIsland* A){ return A->SetRainIntensity(.52f); });
        Command(TEXT("Heavy rain"), [](AIsland* A){ return A->SetRainIntensity(1.f); });
    }
    if (!Feedback.IsEmpty()) Detail = Feedback;
    Add(TEXT("Back"), [this]{ Back(); });
#endif
}

// Enumerate only the project's explicitly editable fields, never raw UObject
// state. In particular, never export a recipe, save, arbitrary struct or path.
void SWayfinderMenu::Inspect()
{
#if !UE_BUILD_SHIPPING
    TArray<TPair<FString, FString>> Values;
    auto InspectObject = [&Values](UObject* Target, UClass* Owner){
        if (!Target) return;
        for (TFieldIterator<FProperty> It(Owner,EFieldIteratorFlags::ExcludeSuper); It; ++It)
        {
            const FProperty* P = *It;
            if (!P->HasAnyPropertyFlags(CPF_Edit) || P->HasAnyPropertyFlags(CPF_Transient)) continue;
            const auto* Data = P->ContainerPtrToValuePtr<void>(Target);
            FString Value;
            if (const auto* Number = CastField<FNumericProperty>(P))
                Value = Number->IsFloatingPoint() ? FString::SanitizeFloat(Number->GetFloatingPointPropertyValue(Data))
                    : LexToString(Number->GetSignedIntPropertyValue(Data));
            else if (const auto* Flag = CastField<FBoolProperty>(P)) Value = Flag->GetPropertyValue(Data) ? TEXT("On") : TEXT("Off");
            else if (const auto* Object = CastField<FObjectPropertyBase>(P))
                Value = GetNameSafe(Object->GetObjectPropertyValue(Data)).Left(22);
            else if (const auto* Array = CastField<FArrayProperty>(P))
                Value = FString::Printf(TEXT("%d entries"), FScriptArrayHelper(Array,Data).Num());
            else if (P->GetFName() == TEXT("WindVelocity") && Owner == AIsland::StaticClass())
                Value = FString::Printf(TEXT("%.1f m/s"), CastChecked<AIsland>(Target)->WindVelocity.Size());
            else if (const auto* Struct = CastField<FStructProperty>(P);
                     Struct && Struct->Struct == TBaseStructure<FLinearColor>::Get())
                Value = TEXT("#")+static_cast<const FLinearColor*>(Data)->ToFColorSRGB().ToHex().Left(6);
            else Value = TEXT("Editor");
            const FName Key = P->GetFName();
            if (Key==TEXT("WalkSpeed") || Key==TEXT("SprintSpeed")) Value+=TEXT(" cm/s");
            else if (Key==TEXT("WadeLimit") || Key==TEXT("GrassWindClearance") || Key==TEXT("FollowDistance"))
                Value+=TEXT(" cm");
            else if (Key==TEXT("MeadowRange") || Key==TEXT("ShoreDetailDepth") || Key==TEXT("CanopyMotionDistance"))
                Value+=TEXT(" m");
            else if (Key==TEXT("InspectFov") || Key==TEXT("EveningTurn") || Key==TEXT("MoonBearing") ||
                     Key==TEXT("MoonElevation") || Key==TEXT("EveningElevation")) Value+=TEXT(" deg");
            else if (Key==TEXT("SprayOnset")) Value+=TEXT(" m/s");
            FString Label = FName::NameToDisplayString(P->GetName(),false);
            if (Key==TEXT("InspectFov")) Label=TEXT("Inspect FOV");
            Values.Emplace(MoveTemp(Label),MoveTemp(Value));
        }
    };
    InspectObject(Session->PC.Get(), AHorizonController::StaticClass());
    const int32 WalkerStart = Values.Num();
    if (APawn* Pawn = Session->PC->GetPawn())
        if (const auto* Presence = Pawn->FindComponentByClass<UExplorerPresence>())
        {
            const auto& P = Presence->Response;
            Values.Emplace(TEXT("Acceleration"),FString::Printf(TEXT("%.0f cm/s^2"),P.Acceleration));
            Values.Emplace(TEXT("Deceleration"),FString::Printf(TEXT("%.0f cm/s^2"),P.Deceleration));
            Values.Emplace(TEXT("Steering friction"),FString::SanitizeFloat(P.SteeringFriction));
            Values.Emplace(TEXT("Braking drag"),FString::SanitizeFloat(P.BrakingDrag));
            Values.Emplace(TEXT("Turn speed"),FString::Printf(TEXT("%.0f deg/s"),P.TurnDegreesPerSecond));
        }
    const int32 WorldStart = Values.Num();
    if (const auto* Island = Session->Island())
    {
        Values.Emplace(TEXT("Island radius"),FString::Printf(TEXT("%.0f m"),Island->Recipe.Radius));
        Values.Emplace(TEXT("Relief"),FString::Printf(TEXT("%.0f m"),Island->Recipe.Relief));
    }
    InspectObject(Session->Island(), AIsland::StaticClass());
    const int32 InkStart = Values.Num();
    InspectObject(Session->HUD.Get(), AWayfinderHUD::StaticClass());
    // Keep sections distinct, even when a character or optional component
    // is missing. Page turns continue through the whole inspection list.
    struct FSheet { int32 First, End, Group, InGroup, Total; const TCHAR* Name; };
    const TCHAR* NamesOfGroups[]={TEXT("Player"),TEXT("Movement"),TEXT("Island"),TEXT("Interface")};
    const int32 Starts[]={0,WalkerStart,WorldStart,InkStart,Values.Num()};
    TArray<FSheet> Sheets;
    TArray<int32> FirstPages;
    for (int32 Group=0; Group<int32(UE_ARRAY_COUNT(NamesOfGroups)); ++Group)
    {
        const int32 Count=Starts[Group+1]-Starts[Group];
        if (Count<=0) continue;
        FirstPages.Add(Sheets.Num());
        const int32 Total=FMath::DivideAndRoundUp(Count,6);
        for (int32 N=0; N<Total; ++N)
        {
            const int32 First=Starts[Group]+N*6;
            Sheets.Add(FSheet{First,FMath::Min(First+6,Starts[Group+1]),FirstPages.Num()-1,N+1,Total,NamesOfGroups[Group]});
        }
    }
    Title=TEXT("Live properties");
    if (Sheets.IsEmpty())
    {
        Detail=TEXT("No live properties are available.");
        Add(TEXT("Back"),[this]{ Back(); });
        return;
    }
    PropertyPage=FMath::Clamp(PropertyPage,0,Sheets.Num()-1);
    const auto& Sheet=Sheets[PropertyPage];
    Detail=TEXT("Read only. Jump to a section with the arrows. Use World tuning for live adjustments.");
    Choice(TEXT("Section"),[this,FirstPages,Selected=Sheet.Group](int32 D){
        PropertyPage=FirstPages[(Selected+D+FirstPages.Num())%FirstPages.Num()];
        Show(Page);
    },FString::Printf(TEXT("%s    |    %d / %d"),Sheet.Name,Sheet.InGroup,Sheet.Total));
    for (int32 I=Sheet.First; I<Sheet.End; ++I)
        Add(Values[I].Key,nullptr,Values[I].Value);
    if (PropertyPage+1<Sheets.Num()) Add(TEXT("Next page"),[this]{ ++PropertyPage; Show(Page); });
    if (PropertyPage>0) Add(TEXT("Previous page"),[this]{ --PropertyPage; Show(Page); });
    Add(TEXT("Back"), [this]{ Back(); });
#endif
}
