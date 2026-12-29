#include "WayfinderMenu.h"
#include "../Aether/Riverbank.h"
#include "../Integration/FoundrySession.h"
#include "../Horizon.h"
#include "../Integration/MaterialPractice.h"
#include "../Integration/MaterialJournalOrder.h"
#include "../Artisan/ArtisanBasketPreview.h"
#include "../Quartermaster/QuartermasterPracticeBank.h"
#include "GameFramework/Character.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace
{
    FString JournalFolder(){
#if UE_BUILD_DEVELOPMENT
        if (FoundrySession::Running(TEXT("Material"))) return FPaths::ProjectSavedDir()/TEXT("FoundryJournal");
#endif
        return FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("MaterialPractice"));}
    enum class EJournalLoad { Missing, Loaded, Invalid };
    TArray<FString> JournalFiles(const FString& Folder)
    {
        TArray<FString> Files;IFileManager::Get().FindFiles(Files,*FPaths::Combine(Folder,TEXT("*.practice")),true,false);
        Files.RemoveAll([](const FString& Name){
            if(Name.Len()!=61||Name[19]!=TEXT('-')||!Name.EndsWith(TEXT(".practice")))return true;
            for(int32 I=0;I<19;++I)if(!FChar::IsDigit(Name[I]))return true;
            for(int32 I=20;I<52;++I)if(!FChar::IsHexDigit(Name[I]))return true;
            return false;
        });Files.Sort([](const FString& A,const FString& B){return A>B;});return Files;
    }
    EJournalLoad LoadNamedJournal(const FString& Folder,const FString& Name,FMaterialPracticeState& Trial)
    {
        if(Name.IsEmpty()||Name!=FPaths::GetCleanFilename(Name))return EJournalLoad::Missing;
        const FString Path=FPaths::Combine(Folder,Name);
        const int64 Size=IFileManager::Get().FileSize(*Path);
        constexpr int64 MaxBytes=13+5*(1+Quartermaster::ItemHistoryBytes);
        TArray<uint8> Bytes;
        if(Size<13||Size>MaxBytes||!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.Num()!=Size||
           !FMaterialPracticeState::Decode({Bytes.GetData(),std::size_t(Bytes.Num())},Trial))return EJournalLoad::Invalid;
        return EJournalLoad::Loaded;
    }
    EJournalLoad LoadJournal(FMaterialPracticeState& Trial)
    {
        const FString Folder=JournalFolder();const auto Files=JournalFiles(Folder);
        return Files.IsEmpty()?EJournalLoad::Missing:LoadNamedJournal(Folder,Files[0],Trial);
    }
    FText JournalLabel(const FString& Name,int32 Index,int32 Count)
    {
        int64 Ticks=FCString::Atoi64(*Name.Left(19));
        FString Date=Ticks>=0&&Ticks<=FDateTime::MaxValue().GetTicks()?FDateTime(Ticks).ToString(TEXT("%m/%d %H:%M UTC")):TEXT("Unknown time");
        return FText::FromString(FString::Printf(TEXT("%d/%d  |  %s"),Index+1,Count,*Date));
    }
    bool SaveJournalTo(const FString& Folder,const FMaterialPracticeState& Trial,int64 RequestedTick=-1)
    {
        const auto Data=Trial.Encode();if(Data.empty())return false;
        auto& Platform=FPlatformFileManager::Get().GetPlatformFile();
        if(!Platform.CreateDirectoryTree(*Folder))return false;
        // Unreal's UTC clock can return the identical timestamp for consecutive
        // writes. The GUID is unique but not ordered. Persist a monotonic
        // timestamp prefix from the newest existing immutable receipt.
        const auto Existing=JournalFiles(Folder);
        const int64 Last=Existing.IsEmpty()?-1:FCString::Atoi64(*Existing[0].Left(19));
        std::int64_t Tick=0;
        if(!MaterialJournal::NextTick(RequestedTick<0?FDateTime::UtcNow().GetTicks():RequestedTick,Last,FDateTime::MaxValue().GetTicks(),Tick))return false;
        const FString Name=FString::Printf(TEXT("%019lld-%s"),int64(Tick),*FGuid::NewGuid().ToString(EGuidFormats::Digits));
        const FString Partial=FPaths::Combine(Folder,Name+TEXT(".partial"));
        const FString Final=FPaths::Combine(Folder,Name+TEXT(".practice"));
        TArray<uint8> Bytes;Bytes.Append(Data.data(),int32(Data.size()));
        // New immutable receipt, same-directory rename. Never replace an existing receipt.
        return !Platform.FileExists(*Final)&&FFileHelper::SaveArrayToFile(Bytes,*Partial)&&Platform.MoveFile(*Final,*Partial);
    }
    bool SaveJournal(const FMaterialPracticeState& Trial){return SaveJournalTo(JournalFolder(),Trial);}
}

bool SWayfinderMenu::EnsureMaterialPractice()
{
    if(!Session->Solo()||!Session->PC.IsValid())return false;
    if(!Session->MaterialPracticeState)
    {
        Session->MaterialPracticeState=MakeShared<FMaterialPracticeState>();
        const auto Restored=LoadJournal(*Session->MaterialPracticeState);
        if(Restored==EJournalLoad::Loaded)Feedback=TEXT("Field journal restored with exact material history.");
        else if(Restored==EJournalLoad::Invalid)Feedback=TEXT("Field journal could not be validated. Its files were not changed.");
    }
    return true;
}
void SWayfinderMenu::GameplayMaterials()
{
    const bool IsCraft=Page==EFieldPage::FieldCrafting;
    Kicker=IsCraft?TEXT("ARTISAN     /     FIELD WORKBENCH"):TEXT("QUARTERMASTER     /     EXPLORER'S FIELD PACK");
    Title=IsCraft?TEXT("Weaving bench"):TEXT("Field inventory");
    GameplaySummary.Reset();GameplaySelection.Reset();
    if(!EnsureMaterialPractice()){Detail=TEXT("The field kit is available in solo Windward.");Add(TEXT("Back"),[this]{Back();});return;}
    auto& Trial=*Session->MaterialPracticeState;
    auto* Player=Session->PC->GetCharacter();auto* Island=Session->Island();
    auto* Bank=Player?AQuartermasterPracticeBank::Find(*Player):nullptr;
    const bool Near=Player&&Bank&&Bank->CanUseCrafting(*Player);
    auto& FiberPicks=Session->FieldFiberSelection;
    FiberPicks.RemoveAll([&](uint64 ID){
        for(std::size_t I=0;I<Trial.Fiber.Count;++I)if(Trial.Fiber.Members[I].Ref.Item==ID)
            return !Trial.CanChooseRecordedFiber(Trial.Fiber.Members[I].Ref);
        return true;
    });
    const auto Available=Quartermaster::SummarizeMembers(Trial.Twigs,true);
    GameplaySummary=FString::Printf(TEXT("%d TWIGS  /  %d FIBERS  /  %d WOVEN OBJECTS"),int32(Trial.Twigs.Count),int32(Trial.Fiber.Count),int32(Trial.Next));
    const auto* Twig=Trial.Inspect();
    GameplaySelection=Twig?FString::Printf(TEXT("Twig #%llu | Tree #%llu | Place #%llu\n%llu mm | %llu g | %.1f%% moisture"),Twig->Item,Twig->NaturalSource,Twig->Place,Twig->Facts.LengthMm,Twig->Facts.MassGrams,Twig->Facts.MoisturePpm/10000.):TEXT("No available twig selected.");
    Detail=IsCraft?TEXT("Stand at the actual weaving tray to craft. Each recipe consumes the exact selected members of the field kit."):
        TEXT("Physical supply bank and individual materials. This solo field kit keeps a separate journal; it does not modify your world save.");
    if(!Feedback.IsEmpty())Detail+=TEXT("\n")+Feedback;
    if(IsCraft){
        Add(TEXT("Open field inventory"),[this]{Show(EFieldPage::FieldInventory);},TEXT("Select exact ingredients"));
        if(!Bank)Add(TEXT("Place physical workbench"),[this]{
            auto* C=Session->PC.IsValid()?Session->PC->GetCharacter():nullptr;auto* Land=Session->Island();
            if(C&&Land&&AQuartermasterPracticeBank::Create(*C,*Land)){Session->HUD->CloseFieldMenu();return;}
            Feedback=TEXT("Find clear, level, dry ground and stow other equipment.");Show(Page,Focus);
        },TEXT("Place on ground"));
        else Add(TEXT("Workbench status"),nullptr,Near?TEXT("Within reach"):TEXT("Approach the actual tray"));
        GameplayTileStart=Rows.Num();
        Add(TEXT("Twig | frame"),[this]{GameplayMaterialCategory=0;Show(EFieldPage::FieldInventory);},Twig?FString::Printf(TEXT("#%llu • %llu mm"),Twig->Item,Twig->Facts.LengthMm):TEXT("Choose twig"));
        for(int32 I=0;I<2;++I)Add(FString::Printf(TEXT("Fiber | binding %d"),I+1),[this]{GameplayMaterialCategory=1;Show(EFieldPage::FieldInventory);},FiberPicks.IsValidIndex(I)?FString::Printf(TEXT("#%llu"),FiberPicks[I]):TEXT("Unselected"));
        Add(TEXT("Woven basket | output"),nullptr,TEXT("1 twig + 2 fibers"));
        GameplayTileEnd=Rows.Num();
        const auto Craft=[this](bool Random){
            auto* C=Session->PC.IsValid()?Session->PC->GetCharacter():nullptr;
            auto* Work=C?AQuartermasterPracticeBank::Find(*C):nullptr;
            if(!C||!Work||!Work->CanUseCrafting(*C)){Feedback=TEXT("The physical workbench is not within reach.");Show(Page,Focus);return;}
            auto& S=*Session->MaterialPracticeState;auto& Pick=Session->FieldFiberSelection;
            if(!Random&&Pick.Num()!=2){Feedback=TEXT("Choose two exact fibers or use the random recipe.");Show(Page,Focus);return;}
            const std::array<std::uint64_t,2> Fibers=Random?std::array<std::uint64_t,2>{}:std::array<std::uint64_t,2>{Pick[0],Pick[1]};
            if(S.CraftAtFieldBench(Work->CanUseCrafting(*C),Random,Fibers)){
                Pick.Reset();const auto* Basket=S.InspectBasket();
                const bool Visible=Basket&&AArtisanBasketPreview::ShowOnBench(*C,*Work,*Basket,{S.Archive.data(),S.Count});
                Feedback=Visible?TEXT("Woven basket recorded and placed visibly on the bench."):TEXT("Basket woven; exact history retained. Display it from inventory.");
            }else Feedback=TEXT("Recipe blocked: select available materials and verify stock.");
            Show(Page,Focus);
        };
        const bool ExactReady=Near&&Twig&&Trial.AvailableRecordedMember(Trial.Twigs,{Twig->Item,Twig->History})&&FiberPicks.Num()==2&&Trial.Fiber.Count>=2;
        Add(TEXT("Weave selected materials"),ExactReady?TFunction<void()>([Craft]{Craft(false);}):nullptr,TEXT("Exact individual recipe"));
        Add(TEXT("Weave random available materials"),Near&&Available.Valid&&Available.Available>0&&Trial.Fiber.Count>=2?TFunction<void()>([Craft]{Craft(true);}):nullptr,TEXT("Recorded member selection"));
        if(Trial.Next)Add(TEXT("View crafted objects"),[this]{GameplayMaterialCategory=2;Show(EFieldPage::FieldInventory);});
        Add(TEXT("Save field journal"),[this]{Feedback=SaveJournal(*Session->MaterialPracticeState)?TEXT("Field journal saved."):TEXT("Journal not saved.");Show(Page,Focus);},TEXT("Immutable receipt"));
    }else{
        if(Island&&FirstLight::Active(*Island)){
            if(const auto Core=FirstLight::ReadCore(*Island);Core.IsSet()){
                Add(Core->Seated?TEXT("Detach crystal from staff"):TEXT("Seat crystal in staff"),
                    [this,Seen=Core.GetValue()]{
                        if(auto* Land=Session->Island())Feedback=FirstLight::MoveCore(*Land,Seen);
                        Show(Page,Focus);
                    },FString::Printf(TEXT("#41 · %d / 600 J"),Core->Joules));
                Rows.Last().Hint=TEXT("Charge stays with the removable crystal.");
            }
            const auto Members=FirstLight::Twigs(*Island);
            if(!Members.IsEmpty()){
                const auto Act=[this](FirstLight::FTwig Seen,bool Toggle){
                    if(auto* Land=Session->Island())Feedback=FirstLight::Choose(*Land,Seen,Toggle);
                    Show(Page,Focus);
                };
                for(const auto& Member:Members){
                    const TCHAR* Grain=Member.Item==101?TEXT("scarred"):Member.Item==102?TEXT("smooth"):TEXT("cut");
                    Add(FString::Printf(TEXT("Cherry · %s #%llu"),Grain,Member.Item),
                        [Act,Member]{Act(Member,false);},Member.Selected?TEXT("Selected"):TEXT("Choose for staff"));
                    Rows.Last().Hint=FString::Printf(TEXT("Source %llu · history %llu · stack of %d"),
                        Member.Tree,Member.History,Members.Num());
                    Add(Member.Protected?TEXT("Release keepsake"):TEXT("Keep this branch"),
                        [Act,Member]{Act(Member,true);},FString::Printf(TEXT("#%llu"),Member.Item));
                }
            }
            Add(TEXT("Riverbank · staff and crystal"),[this]{
                LeafMessage.Reset();Show(EFieldPage::Grimoire);
            },TEXT("World stock"));
            Rows.Last().Hint=FirstLight::Pack(*Island);
        }
        const TCHAR* Categories[]={TEXT("Twigs"),TEXT("Fibers"),TEXT("Woven baskets")};
        Choice(TEXT("Pack section"),[this](int32 D){GameplayMaterialCategory=(GameplayMaterialCategory+D+3)%3;GameplayMaterialPage=0;Show(Page,Focus);},Categories[GameplayMaterialCategory]);
        const int32 Count=GameplayMaterialCategory==0?int32(Trial.Twigs.Count):GameplayMaterialCategory==1?int32(Trial.Fiber.Count):int32(Trial.Next);
        const int32 Pages=FMath::Max(1,(Count+7)/8);GameplayMaterialPage=FMath::Clamp(GameplayMaterialPage,0,Pages-1);
        Choice(TEXT("Pack page"),[this,Pages](int32 D){GameplayMaterialPage=(GameplayMaterialPage+D+Pages)%Pages;Show(Page,Focus);},FString::Printf(TEXT("%d / %d"),GameplayMaterialPage+1,Pages));
        GameplayTileStart=Rows.Num();
        for(int32 I=GameplayMaterialPage*8;I<FMath::Min(Count,(GameplayMaterialPage+1)*8);++I){
            if(GameplayMaterialCategory==0){
                const auto M=Trial.Twigs.Members[I];const auto* H=Trial.HistoryFor(M.Ref);if(!H)continue;
                const FString Status=M.Reserved?TEXT("Reserved"):M.Protected?TEXT("Protected"):Trial.Selected==M.Ref.Item?TEXT("Selected"):TEXT("Available");
                Add(FString::Printf(TEXT("Twig #%llu"),M.Ref.Item),[this,Ref=M.Ref]{
                    auto& S=*Session->MaterialPracticeState;
                    if(S.ChooseRecordedTwig(Ref))Feedback=TEXT("Exact twig selected for weaving.");
                    else if(const auto* LiveMember=S.MemberById(Ref.Item);LiveMember&&LiveMember->Ref==Ref&&S.ChooseMember(Ref.Item,false))Feedback=TEXT("Inspect only: this member cannot be consumed.");
                    else Feedback=TEXT("That member is no longer in the pack.");
                    Show(Page,Focus);
                },FString::Printf(TEXT("%llu mm | %s"),H->Facts.LengthMm,*Status));
            }else if(GameplayMaterialCategory==1){
                const auto M=Trial.Fiber.Members[I];const auto* H=Trial.HistoryFor(M.Ref);if(!H)continue;
                Add(FString::Printf(TEXT("Fiber #%llu"),M.Ref.Item),[this,Ref=M.Ref]{
                    auto& S=*Session->MaterialPracticeState;auto& Pick=Session->FieldFiberSelection;GameplayInspectedFiber=Ref.Item;
                    if(Pick.Contains(Ref.Item))Pick.Remove(Ref.Item);
                    else if(Pick.Num()<2&&S.CanChooseRecordedFiber(Ref))Pick.Add(Ref.Item);
                    else Feedback=TEXT("Choose two available fibers for the recipe.");
                    Show(Page,Focus);
                },FiberPicks.Contains(M.Ref.Item)?TEXT("Selected binding"):M.Reserved?TEXT("Reserved"):M.Protected?TEXT("Protected"):TEXT("Available"));
            }else{
                const auto& H=Trial.Archive[110+I];
                Add(FString::Printf(TEXT("Basket #%llu"),H.Item),[this,I]{Session->MaterialPracticeState->BasketFocus=std::size_t(I);Show(Page,Focus);},Trial.BasketFocus==std::size_t(I)?TEXT("Selected woven object"):TEXT("Woven object"));
            }
        }
        GameplayTileEnd=Rows.Num();
        if(GameplayMaterialCategory==1){
            for(std::size_t I=0;I<Trial.Fiber.Count;++I)if(Trial.Fiber.Members[I].Ref.Item==GameplayInspectedFiber)if(const auto* H=Trial.HistoryFor(Trial.Fiber.Members[I].Ref))
                GameplaySelection=FString::Printf(TEXT("Fiber #%llu | Source #%llu | Place #%llu\n%llu g of binding material"),H->Item,H->NaturalSource,H->Place,H->Facts.MassGrams);
            Add(TEXT("Clear fiber selection"),[this]{Session->FieldFiberSelection.Reset();Show(Page,Focus);},FString::Printf(TEXT("%d/2 selected"),FiberPicks.Num()));
        }
        if(GameplayMaterialCategory==2)if(const auto* B=Trial.InspectBasket()){
            GameplaySelection=FString::Printf(TEXT("Basket #%llu | Three exact original members\nTwig #%llu • Fibers #%llu and #%llu"),B->Item,B->Parents[0].Item,B->Parents[1].Item,B->Parents[2].Item);
            Add(TEXT("Display selected object in world"),[this]{
                auto* C=Session->PC->GetCharacter();auto* Land=Session->Island();auto& S=*Session->MaterialPracticeState;const auto* SelectedBasket=S.InspectBasket();
                if(C&&Land&&SelectedBasket&&AArtisanBasketPreview::Show(*C,*Land,*SelectedBasket,{S.Archive.data(),S.Count})){Session->HUD->CloseFieldMenu();return;}
                Feedback=TEXT("Find clear, dry ground to display the basket.");Show(Page,Focus);
            },TEXT("Exact physical study"));
        }
        if(Bank){
            const auto V=Bank->InventoryCustody();
            const auto SupportText=[](Quartermaster::Support S)->const TCHAR*{using Quartermaster::Support;switch(S){case Support::Pad:return TEXT("pad");case Support::Hands:return TEXT("hands");case Support::Bench:return TEXT("bench");case Support::Crate:return TEXT("crate");case Support::Drawer:return TEXT("drawer");case Support::Belt:return TEXT("belt");case Support::Rail:return TEXT("rail");}return TEXT("unknown");};
            Add(TEXT("Physical supply custody"),nullptr,FString::Printf(TEXT("Crate %s • coil %s • fitting %s"),SupportText(V.Crate),SupportText(V.Line),SupportText(V.Spare)));
            Add(TEXT("Store physical bank"),[this]{auto* C=Session->PC->GetCharacter();auto* B=C?AQuartermasterPracticeBank::Find(*C):nullptr;
                if(B&&B->SavePractice()){AArtisanBasketPreview::ClearForPlayer(*C);B->Destroy();Feedback=TEXT("Supply bank saved and packed away.");}else Feedback=TEXT("Could not preserve physical custody; bank remains placed.");Show(Page,Focus);},TEXT("Save custody first"));
        }else{
            Add(TEXT("Place new supply bank"),[this]{auto* C=Session->PC->GetCharacter();auto* Land=Session->Island();if(C&&Land&&AQuartermasterPracticeBank::Create(*C,*Land)){Session->HUD->CloseFieldMenu();return;}Feedback=TEXT("Clear level dry ground required; saved custody retained.");Show(Page,Focus);},TEXT("Physical crate, rail and coil"));
            const auto DeliveryNames=AQuartermasterPracticeBank::PracticeReceiptNames();
            if(!DeliveryNames.IsEmpty()){
                if(DeliveryReceiptSelection.IsEmpty())DeliveryReceiptSelection=DeliveryNames[0];
                uint64 Revision=0;const bool Valid=AQuartermasterPracticeBank::PreviewPracticeReceipt(DeliveryReceiptSelection,Revision);
                const int32 Index=DeliveryNames.IndexOfByKey(DeliveryReceiptSelection);
                Choice(TEXT("Saved supply bank"),[this](int32 D){const auto Current=AQuartermasterPracticeBank::PracticeReceiptNames();if(!Current.IsEmpty())DeliveryReceiptSelection=Cycle(Current,DeliveryReceiptSelection,D);Show(Page,Focus);},Valid?FString::Printf(TEXT("%d/%d | Revision %llu"),Index+1,DeliveryNames.Num(),Revision):TEXT("Unavailable"));
                TFunction<void()> RestoreAction;
                if(Valid)RestoreAction=[this,Exact=DeliveryReceiptSelection]{auto* C=Session->PC->GetCharacter();auto* Land=Session->Island();if(C&&Land&&AQuartermasterPracticeBank::Create(*C,*Land,true,Exact)){Session->HUD->CloseFieldMenu();return;}Feedback=TEXT("Selected custody could not be placed or restored; no substitution.");Show(Page,Focus);};
                Add(TEXT("Resume selected supply bank"),MoveTemp(RestoreAction),TEXT("Exact saved custody"));
            }
        }
        Add(TEXT("Open crafting"),[this]{Show(EFieldPage::FieldCrafting);},TEXT("Weaving bench"));
        Add(TEXT("Material provenance journal"),[this]{MaterialHistoryReturn=EFieldPage::FieldInventory;Show(EFieldPage::MaterialPractice);},TEXT("Trace exact materials"));
    }
    Add(TEXT("Return to exploration"),[this]{Session->HUD->CloseFieldMenu();});
}
void SWayfinderMenu::MaterialPractice()
{
    Kicker=TEXT("FIELD WORKSHOP     /     PRACTICE");
    Title=TEXT("Threads of origin");
    if(!EnsureMaterialPractice()){Detail=TEXT("Return to a solo session to use this practice workshop.");Add(TEXT("Back"),[this]{Back();});return;}
    auto& Trial=*Session->MaterialPracticeState;
    Detail=FString::Printf(TEXT("Each twig is an individual object. %d twigs and %d fibers remain. This separate workshop does not modify your world inventory or saves. Save a practice journal to inspect exact provenance after restart."),int32(Trial.Twigs.Count),int32(Trial.Fiber.Count));
    if(!Feedback.IsEmpty())Detail+=TEXT("\n")+Feedback;
    using Order=FMaterialPracticeState::BrowseOrder;
    const auto Summary=Quartermaster::SummarizeMembers(Trial.Twigs,true);
    if(Summary.Valid)Add(TEXT("Twig stock"),nullptr,FString::Printf(TEXT("%d available | %d protected | %d reserved"),int32(Summary.Available),int32(Summary.Protected),int32(Summary.Reserved)));
    const TCHAR* Orders[]={TEXT("Identity"),TEXT("Driest first"),TEXT("Longest first"),TEXT("Best condition first")};
    Choice(TEXT("Browse order"),[this](int32 D){MaterialBrowseOrder=(MaterialBrowseOrder+4+(D<0?-1:1))%4;MaterialBrowsePage=0;Show(Page,Focus);},Orders[MaterialBrowseOrder]);
    Add(TEXT("Available twigs only"),[this]{MaterialAvailableOnly=!MaterialAvailableOnly;MaterialBrowsePage=0;auto& State=*Session->MaterialPracticeState;
        if(MaterialAvailableOnly){const auto* Member=State.SelectedMember();if(!Member||Member->Protected||Member->Reserved)State.StepOrdered(1,static_cast<Order>(MaterialBrowseOrder),true);}Show(Page,Focus);},MaterialAvailableOnly?TEXT("On"):TEXT("Off"));
    Add(MaterialBrowseOpen?TEXT("Hide individual twigs"):TEXT("Browse individual twigs"),[this]{MaterialBrowseOpen=!MaterialBrowseOpen;Show(Page,Focus);},TEXT("Measured stock"));
    if(MaterialBrowseOpen){
        const auto List=Trial.BrowsePage(static_cast<Order>(MaterialBrowseOrder),MaterialAvailableOnly,std::size_t(FMath::Max(0,MaterialBrowsePage)));
        MaterialBrowsePage=int32(List.Page);
        if(List.Pages>0)Choice(TEXT("Stock page"),[this](int32 D){auto& State=*Session->MaterialPracticeState;const auto PageView=State.BrowsePage(static_cast<Order>(MaterialBrowseOrder),MaterialAvailableOnly,std::size_t(FMath::Max(0,MaterialBrowsePage)));
            if(PageView.Pages)MaterialBrowsePage=(int32(PageView.Page)+int32(PageView.Pages)+(D<0?-1:1))%int32(PageView.Pages);Show(Page,Focus);},FString::Printf(TEXT("%d of %d"),int32(List.Page+1),int32(List.Pages)));
        else Add(TEXT("No matching twigs"),nullptr);
        for(const auto Item:List.Items){
            const auto* Row=Trial.MemberById(Item);const auto* H=Row?Trial.HistoryFor(Row->Ref):nullptr;if(!H)continue;
            const FString RowStatus=Row->Reserved?TEXT("Reserved"):Row->Protected?TEXT("Protected"):TEXT("Available");
            const FString Length=(H->Facts.Known&Quartermaster::KnownLength)?FString::Printf(TEXT("%llu mm"),H->Facts.LengthMm):TEXT("unknown length");
            const FString Moisture=(H->Facts.Known&Quartermaster::KnownMoisture)?FString::Printf(TEXT("%.1f%% moisture"),H->Facts.MoisturePpm/10000.):TEXT("unknown moisture");
            const FString Label=FString::Printf(TEXT("%sTwig #%llu | %s"),Item==Trial.Selected?TEXT("* "):TEXT(""),Item,*Length);
            Add(Label,[this,Item]{
                if(Session->MaterialPracticeState->ChooseMember(Item,MaterialAvailableOnly)){MaterialBrowseOpen=false;Feedback=FString::Printf(TEXT("Selected individual twig #%llu."),Item);}
                else Feedback=TEXT("The selected twig is no longer available in this view.");
                Show(Page,Focus);
            },FString::Printf(TEXT("%s | %s"),*Moisture,*RowStatus));
        }
    }
    const auto* Member=Trial.SelectedMember();
    const FString Status=!Member?TEXT("Missing"):Member->Reserved?TEXT("Reserved"):Member->Protected?TEXT("Protected"):TEXT("Available");
    Choice(TEXT("Inspect twig"),[this](int32 D){Session->MaterialPracticeState->StepOrdered(D,static_cast<Order>(MaterialBrowseOrder),MaterialAvailableOnly);Show(Page,Focus);},FString::Printf(TEXT("#%llu | %s"),Trial.Selected,*Status));
    if(const auto* H=Trial.Inspect())
    {
        Add(TEXT("Natural source"),nullptr,FString::Printf(TEXT("Tree #%llu | place #%llu"),H->NaturalSource,H->Place));
        Add(TEXT("Measured mass and length"),nullptr,FString::Printf(TEXT("%llu g | %llu mm"),H->Facts.MassGrams,H->Facts.LengthMm));
        Add(TEXT("Moisture and condition"),nullptr,FString::Printf(TEXT("%.2f%% | %.1f%%"),H->Facts.MoisturePpm/10000.,H->Facts.ConditionPpm/10000.));
    }
    Add(MaterialFiberOpen?TEXT("Hide individual fibers"):TEXT("Choose individual fibers"),[this]{MaterialFiberOpen=!MaterialFiberOpen;Show(Page,Focus);},
        MaterialFiberPick.IsEmpty()?FString(TEXT("Random pair")):MaterialFiberPick.Num()==1?FString::Printf(TEXT("#%llu | choose one more"),MaterialFiberPick[0]):FString::Printf(TEXT("#%llu + #%llu"),MaterialFiberPick[0],MaterialFiberPick[1]));
    if(MaterialFiberOpen){
        Add(TEXT("Use random fiber pair"),[this]{MaterialFiberPick.Reset();Show(Page,Focus);},TEXT("Recorded seed"));
        for(std::size_t I=0;I<Trial.Fiber.Count;++I){
            const auto& F=Trial.Fiber.Members[I];const auto* H=Trial.HistoryFor(F.Ref);if(!H)continue;
            const uint64 Item=F.Ref.Item;const bool Picked=MaterialFiberPick.Contains(Item);
            TFunction<void()> Action;
            if(!F.Reserved&&!F.Protected&&(Picked||MaterialFiberPick.Num()<2))
                Action=[this,Item]{if(MaterialFiberPick.Contains(Item))MaterialFiberPick.Remove(Item);else if(MaterialFiberPick.Num()<2)MaterialFiberPick.Add(Item);Show(Page,Focus);};
            Add(FString::Printf(TEXT("%sFiber #%llu"),Picked?TEXT("* "):TEXT(""),Item),MoveTemp(Action),
                FString::Printf(TEXT("Source #%llu | place #%llu"),H->NaturalSource,H->Place));
        }
    }
    const bool FiberReady=MaterialFiberPick.IsEmpty()||MaterialFiberPick.Num()==2;
    const auto Craft=[this](bool Random)
    {
        if(MaterialFiberPick.Num()==1){Feedback=TEXT("Choose a second fiber or use a random pair.");Show(Page,Focus);return;}
        const std::array<std::uint64_t,2> Fibers=MaterialFiberPick.Num()==2?std::array<std::uint64_t,2>{MaterialFiberPick[0],MaterialFiberPick[1]}:std::array<std::uint64_t,2>{};
        const bool Made=Session->MaterialPracticeState->Craft(Random,Fibers);
        if(Made){MaterialFiberPick.Reset();MaterialFiberOpen=false;}
        Feedback=Made?TEXT("Basket woven. Exact member identities preserved."):TEXT("One or more selected materials are unavailable, protected, reserved, or insufficient.");
        Show(Page,Focus);
    };
    if(MaterialHistoryReturn==EFieldPage::Developer){
        if(FiberReady&&Member&&!Member->Protected&&!Member->Reserved)Add(TEXT("Weave a basket from selected twig"),[Craft]{Craft(false);},TEXT("1 twig + 2 fibers"));
        else Add(TEXT("Weave a basket from selected twig"),nullptr,FiberReady?TEXT("Choose an available twig"):TEXT("Choose two fibers or random pair"));
        if(FiberReady)Add(TEXT("Weave a basket from random twig"),[Craft]{Craft(true);},TEXT("Recorded seed"));
        else Add(TEXT("Weave a basket from random twig"),nullptr,TEXT("Choose two fibers or random pair"));
    }else Add(TEXT("Return to physical workbench"),[this]{Show(EFieldPage::FieldCrafting);},TEXT("Craft only at a placed bench"));
    Add(MaterialCatalogOpen?TEXT("Hide material history catalog"):TEXT("Browse all material history"),[this]{MaterialCatalogOpen=!MaterialCatalogOpen;Show(Page,Focus);},
        TEXT("Exact items, gathered origins and crafted outcomes"));
    const auto FollowExact=[this](uint64 Item,uint64 Event){
        MaterialCatalogOpen=true;MaterialCatalogSource=0;MaterialCatalogRootItem=Item;MaterialCatalogRootEvent=Event;
        MaterialCatalogType=MaterialCatalogState=MaterialCatalogPage=0;MaterialCatalogItem=MaterialCatalogEvent=0;Show(Page,Focus);
    };
    if(MaterialCatalogOpen){
        const TCHAR* Types[]={TEXT("All material types"),TEXT("Twigs"),TEXT("Fibers"),TEXT("Baskets")};
        const uint64 Materials[]={0,70,71,80};
        const TCHAR* States[]={TEXT("All custody states"),TEXT("Available"),TEXT("Protected"),TEXT("Reserved"),TEXT("Historical (outside these stock views)")};
        const auto Query=[this,Materials]{
            Quartermaster::CatalogQuery Q;Q.Material=Materials[MaterialCatalogType];Q.State=static_cast<Quartermaster::CatalogState>(MaterialCatalogState);
            Q.Source=MaterialCatalogSource;Q.DescendantOf={MaterialCatalogRootItem,MaterialCatalogRootEvent};Q.Page=std::size_t(FMath::Max(0,MaterialCatalogPage));return Q;
        };
        Choice(TEXT("History material type"),[this](int32 D){MaterialCatalogType=(MaterialCatalogType+4+(D<0?-1:1))%4;MaterialCatalogPage=0;MaterialCatalogItem=MaterialCatalogEvent=0;Show(Page,Focus);},Types[MaterialCatalogType]);
        Choice(TEXT("History custody filter"),[this](int32 D){MaterialCatalogState=(MaterialCatalogState+5+(D<0?-1:1))%5;MaterialCatalogPage=0;MaterialCatalogItem=MaterialCatalogEvent=0;Show(Page,Focus);},States[MaterialCatalogState]);
        if(MaterialCatalogSource)Add(TEXT("Clear natural source filter"),[this]{MaterialCatalogSource=0;MaterialCatalogPage=0;MaterialCatalogItem=MaterialCatalogEvent=0;Show(Page,Focus);},FString::Printf(TEXT("Source #%llu"),MaterialCatalogSource));
        if(MaterialCatalogRootItem)Add(TEXT("Clear exact item lineage filter"),[this]{MaterialCatalogRootItem=MaterialCatalogRootEvent=0;MaterialCatalogPage=0;MaterialCatalogItem=MaterialCatalogEvent=0;Show(Page,Focus);},FString::Printf(TEXT("Item #%llu | event #%llu"),MaterialCatalogRootItem,MaterialCatalogRootEvent));
        const auto Catalog=Trial.HistoryCatalog(Query(),true);
        if(Catalog.Status!=Quartermaster::HistoryStatus::Complete)Add(TEXT("History catalog unavailable"),nullptr,TEXT("Incomplete, invalid or inaccessible records are never inferred."));
        else{
            MaterialCatalogPage=int32(Catalog.Page);
            Add(TEXT("Matching exact records"),nullptr,FString::Printf(TEXT("%d records"),int32(Catalog.Total)));
            if(Catalog.Pages)Choice(TEXT("History catalog page"),[this,Query](int32 D){const auto Current=Session->MaterialPracticeState->HistoryCatalog(Query(),true);
                if(Current.Pages)MaterialCatalogPage=(int32(Current.Page)+int32(Current.Pages)+(D<0?-1:1))%int32(Current.Pages);
                MaterialCatalogItem=MaterialCatalogEvent=0;Show(Page,Focus);},FString::Printf(TEXT("%d of %d"),int32(Catalog.Page+1),int32(Catalog.Pages)));
            for(const auto& Row:Catalog.Rows){
                const auto& H=Row.Event;const auto Kind=H.Material==70?TEXT("Twig"):H.Material==71?TEXT("Fiber"):H.Material==80?TEXT("Basket"):TEXT("Material");
                const FString Label=FString::Printf(TEXT("History: %s #%llu"),Kind,H.Item);
                const FString Info=FString::Printf(TEXT("%s | event #%llu | %d gathered origins"),States[static_cast<unsigned>(Row.State)],H.History,int32(Row.Origins.size()));
                Add(Label,[this,Item=H.Item,Event=H.History]{MaterialCatalogItem=Item;MaterialCatalogEvent=Event;Show(Page,Focus);},Info);
                if(MaterialCatalogItem==H.Item&&MaterialCatalogEvent==H.History){
                    Add(TEXT("Recorded event"),nullptr,FString::Printf(TEXT("Sequence #%llu | place #%llu | actor #%llu"),H.Sequence,H.Place,H.Actor));
                    const Quartermaster::ItemRef Ref{H.Item,H.History};
                    if(H.Material==70&&Row.State==Quartermaster::CatalogState::Available&&Trial.AvailableRecordedMember(Trial.Twigs,Ref))
                        Add(TEXT("Select this exact twig for weaving"),[this,Ref]{
                            if(Session->MaterialPracticeState->ChooseRecordedTwig(Ref)){
                                MaterialCatalogOpen=false;MaterialBrowseOpen=false;
                                Feedback=FString::Printf(TEXT("Selected twig #%llu, exact event #%llu."),Ref.Item,Ref.History);
                            }else Feedback=TEXT("This exact twig is no longer available.");
                            Show(Page,Focus);
                        },TEXT("Rechecks the live member and recorded event"));
                    if(H.Material==71&&Row.State==Quartermaster::CatalogState::Available&&Trial.CanChooseRecordedFiber(Ref)){
                        const bool Picked=MaterialFiberPick.Contains(Ref.Item);
                        if(Picked||MaterialFiberPick.Num()<2)
                            Add(Picked?TEXT("Remove this exact fiber from recipe"):TEXT("Choose this exact fiber for weaving"),[this,Ref]{
                                if(!Session->MaterialPracticeState->CanChooseRecordedFiber(Ref))Feedback=TEXT("This exact fiber is no longer available.");
                                else if(MaterialFiberPick.Contains(Ref.Item)){MaterialFiberPick.Remove(Ref.Item);Feedback=TEXT("Fiber removed from selection.");}
                                else if(MaterialFiberPick.Num()<2){MaterialFiberPick.Add(Ref.Item);Feedback=FString::Printf(TEXT("Selected fiber #%llu, exact event #%llu."),Ref.Item,Ref.History);}
                                Show(Page,Focus);
                            },TEXT("Choose two available fibers, or use random pair"));
                    }
                    Add(TEXT("Follow this event and later uses"),[FollowExact,Item=H.Item,Event=H.History]{FollowExact(Item,Event);},TEXT("Exact identity, not all similar materials"));
                    for(const auto& Origin:Row.Origins){
                        Add(TEXT("Exact origin record"),nullptr,FString::Printf(TEXT("Item #%llu | event #%llu | source #%llu | place #%llu"),Origin.Item,Origin.History,Origin.NaturalSource,Origin.Place));
                        const FString Mass=(Origin.Facts.Known&Quartermaster::KnownMass)?FString::Printf(TEXT("%llu g"),Origin.Facts.MassGrams):TEXT("unknown mass");
                        const FString Length=(Origin.Facts.Known&Quartermaster::KnownLength)?FString::Printf(TEXT("%llu mm"),Origin.Facts.LengthMm):TEXT("unknown length");
                        Add(TEXT("Measurements at gathering"),nullptr,Mass+TEXT(" | ")+Length);
                        Add(FString::Printf(TEXT("Follow exact item #%llu"),Origin.Item),[FollowExact,Item=Origin.Item,Event=Origin.History]{FollowExact(Item,Event);},TEXT("Only this individual and its later uses"));
                        Add(FString::Printf(TEXT("Find all records from source #%llu"),Origin.NaturalSource),[this,Source=Origin.NaturalSource]{MaterialCatalogSource=Source;MaterialCatalogRootItem=MaterialCatalogRootEvent=0;MaterialCatalogType=MaterialCatalogState=MaterialCatalogPage=0;MaterialCatalogItem=MaterialCatalogEvent=0;Show(Page,Focus);});
                    }
                }
            }
        }
    }
    const auto Consumed=Trial.ConsumedOrigins();
    if(!Consumed.empty()){
        Add(MaterialTraceOpen?TEXT("Hide used material history"):TEXT("Follow used material history"),[this]{MaterialTraceOpen=!MaterialTraceOpen;Show(Page,Focus);},FString::Printf(TEXT("%d individual materials"),int32(Consumed.size())));
        if(MaterialTraceOpen){
            if(std::find(Consumed.begin(),Consumed.end(),MaterialTraceItem)==Consumed.end())MaterialTraceItem=Consumed.front();
            const auto Trace=Trial.TraceSource(MaterialTraceItem);
            const auto Label=Trace.Status==Quartermaster::HistoryStatus::Complete&&!Trace.Events.empty()&&Trace.Events.front().Material==70?TEXT("Twig"):TEXT("Fiber");
            Choice(TEXT("Follow individual material"),[this](int32 D){
                const auto Used=Session->MaterialPracticeState->ConsumedOrigins();if(Used.empty())return;
                const auto It=std::find(Used.begin(),Used.end(),MaterialTraceItem);
                const auto N=Used.size(),I=It==Used.end()?std::size_t(0):static_cast<std::size_t>(It-Used.begin());
                MaterialTraceItem=Used[D<0?(I+N-1)%N:(I+1)%N];Show(Page,Focus);
            },FString::Printf(TEXT("%s #%llu"),Label,MaterialTraceItem));
            if(Trace.Status!=Quartermaster::HistoryStatus::Complete||Trace.Events.empty())Add(TEXT("History unavailable"),nullptr,TEXT("No assumptions made about missing records"));
            else{
                const auto& Origin=Trace.Events.front();
                Add(TEXT("Original gathered material"),nullptr,FString::Printf(TEXT("#%llu | source #%llu | place #%llu"),Origin.Item,Origin.NaturalSource,Origin.Place));
                if(Origin.Facts.Known&Quartermaster::KnownLength)Add(TEXT("Original length"),nullptr,FString::Printf(TEXT("%llu mm"),Origin.Facts.LengthMm));
                Add(FString::Printf(TEXT("Follow exact item #%llu"),Origin.Item),[FollowExact,Item=Origin.Item,Event=Origin.History]{FollowExact(Item,Event);},TEXT("Only this individual and its later uses"));
                Add(FString::Printf(TEXT("Find all records from source #%llu"),Origin.NaturalSource),[this,Source=Origin.NaturalSource]{MaterialCatalogOpen=true;MaterialCatalogSource=Source;MaterialCatalogRootItem=MaterialCatalogRootEvent=0;MaterialCatalogType=MaterialCatalogState=MaterialCatalogPage=0;MaterialCatalogItem=MaterialCatalogEvent=0;Show(Page,Focus);},TEXT("Includes exact gathered record and descendant craft"));
                for(std::size_t I=1;I<Trace.Events.size();++I){
                    const auto& H=Trace.Events[I];
                    if(H.Kind==Quartermaster::HistoryKind::Crafted&&H.Material==80){
                        Add(FString::Printf(TEXT("Used in basket #%llu"),H.Item),[this,Item=H.Item]{
                            auto& State=*Session->MaterialPracticeState;for(std::size_t J=0;J<State.Next;++J)if(State.Archive[110+J].Item==Item){State.BasketFocus=J;break;}
                            Feedback=FString::Printf(TEXT("Selected woven basket #%llu, with its original materials."),Item);Show(Page,Focus);
                        },FString::Printf(TEXT("Event #%llu | place #%llu"),H.History,H.Place));
                    }else Add(TEXT("Later material record"),nullptr,FString::Printf(TEXT("Item #%llu | event #%llu"),H.Item,H.History));
                }
            }
        }
    }else MaterialTraceOpen=false;
    if(const auto* Basket=Trial.InspectBasket())
    {
        Choice(TEXT("Inspect woven basket"),[this](int32 D){Session->MaterialPracticeState->StepBasket(D);Show(Page,Focus);},
            FString::Printf(TEXT("%d of %d | #%llu"),int32(Trial.BasketFocus+1),int32(Trial.Next),Basket->Item));
        const auto Trace=Quartermaster::TraceHistory(*Basket,{Trial.Archive.data(),Trial.Count},true);
        Add(TEXT("Display selected woven basket in field"),[this]{auto& State=*Session->MaterialPracticeState;const auto* Selected=State.InspectBasket();auto* Player=Session->PC.IsValid()?Session->PC->GetCharacter():nullptr;auto* Island=Session->Island();
            if(Selected&&Player&&Island&&AArtisanBasketPreview::Show(*Player,*Island,*Selected,{State.Archive.data(),State.Count})){Session->HUD->CloseFieldMenu();return;}
            Feedback=TEXT("Stand on clear dry ground to display the selected basket study. No stock is changed.");Show(Page,Focus);},TEXT("Temporary field study; use V for a close first-person view"));
        if(Trace.Status==Quartermaster::HistoryStatus::Complete)
            for(const auto& H:Trace.Events)
                Add(H.Kind==Quartermaster::HistoryKind::Gathered?TEXT("Gathered material"):TEXT("Woven basket"),nullptr,
                    H.Kind==Quartermaster::HistoryKind::Gathered?FString::Printf(TEXT("#%llu | source #%llu"),H.Item,H.NaturalSource):
                        FString::Printf(TEXT("#%llu | %d exact inputs"),H.Item,int32(H.Count)));
    }
    Add(TEXT("Save practice journal"),[this]{PracticeJournalIndex=0;Feedback=SaveJournal(*Session->MaterialPracticeState)?TEXT("Practice journal saved. Reopen this workshop after restarting to restore it."):TEXT("Could not save a valid journal; previous receipts are intact.");Show(Page,Focus);});
    Add(TEXT("Restore latest practice journal"),[this]{const auto Loaded=LoadJournal(*Session->MaterialPracticeState);if(Loaded==EJournalLoad::Loaded)MaterialFiberPick.Reset();Feedback=Loaded==EJournalLoad::Loaded?TEXT("Restored exact stock and basket history."):TEXT("No valid current journal; your practice stock is unchanged.");Show(Page,Focus);});
    const auto Files=JournalFiles(JournalFolder());
    if(!Files.IsEmpty()){
        PracticeJournalIndex=FMath::Clamp(PracticeJournalIndex,0,Files.Num()-1);
        Choice(TEXT("Browse saved practice journals"),[this](int32 D){const auto Count=JournalFiles(JournalFolder()).Num();if(Count)PracticeJournalIndex=(PracticeJournalIndex+Count+(D<0?-1:1))%Count;Show(Page,Focus);},
            JournalLabel(Files[PracticeJournalIndex],PracticeJournalIndex,Files.Num()).ToString());
        const FString SelectedReceipt=Files[PracticeJournalIndex];
        Add(TEXT("Restore selected journal"),[this,SelectedReceipt]{const auto Loaded=LoadNamedJournal(JournalFolder(),SelectedReceipt,*Session->MaterialPracticeState);if(Loaded==EJournalLoad::Loaded)MaterialFiberPick.Reset();Feedback=Loaded==EJournalLoad::Loaded?TEXT("Restored the selected immutable journal. Other archives were retained."):TEXT("This journal is invalid or missing. No stock or archives were changed; choose an earlier journal.");Show(Page,Focus);});
    }
    if(MaterialHistoryReturn==EFieldPage::Developer)Add(TEXT("Reset practice stock"),[this]{Session->MaterialPracticeState->Reset();MaterialFiberPick.Reset();Session->FieldFiberSelection.Reset();Feedback.Reset();Show(Page,Focus);});
    Add(TEXT("Back"),[this]{Back();});
}

#if UE_BUILD_DEVELOPMENT
bool RunMaterialPracticePackageProbe()
{
    FString Mode,UserDir;const TCHAR* Args=FCommandLine::Get();
    if (FoundrySession::Running(TEXT("Material"))) Mode=FoundrySession::Reading()?TEXT("Read"):TEXT("Write");
    else if(!FParse::Value(Args,TEXT("GenesisMaterialJournal="),Mode))return false;
    const FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT"));
    const FString Signal=FPlatformMisc::GetEnvironmentVariable(FoundrySession::Running(TEXT("Material")) ? TEXT("UNWRITTEN_REVIEW_YIELD") : TEXT("UNWRITTEN_SMOKE_SIGNAL"));
    const FString Folder=FPaths::ConvertRelativePathToFull(JournalFolder());
    TArray<FString> Leases;
    if(!FApp::IsUnattended()||!FParse::Param(Args,TEXT("GenesisPackageSmoke"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||
       !FParse::Param(Args,TEXT("SaveToUserDir"))||!FParse::Value(Args,TEXT("UserDir="),UserDir)||(!FoundrySession::Running(TEXT("Material"))&&!FPaths::GetCleanFilename(UserDir).StartsWith(TEXT("WayfinderTest-Material-")))||
       Root.IsEmpty()||FPaths::IsRelative(Root)||FPaths::IsRelative(UserDir)||!FPaths::IsSamePath(FPaths::GetPath(UserDir),Root/TEXT("Tests"))||
       !FPaths::IsUnderDirectory(Folder,FPaths::ConvertRelativePathToFull(UserDir))||!Signal.EndsWith(TEXT(".yield"))||!FPaths::IsSamePath(FPaths::GetPath(Signal),Root/TEXT("Evidence")))
    {UE_LOG(LogTemp,Error,TEXT("MATERIAL_NATIVE_PROBE refused unsafe profile"));return false;}
    IFileManager::Get().FindFiles(Leases,*(Root/TEXT("lease-*")),true,false);
    if(!Leases.IsEmpty()||IFileManager::Get().FileExists(*Signal)){UE_LOG(LogTemp,Display,TEXT("GENESIS_SMOKE YIELD player launch"));FPlatformMisc::RequestExitWithStatus(false,75);return true;}
    auto Practice=std::make_unique<FMaterialPracticeState>();bool Pass=false;
    if(Mode==TEXT("Write")){
        auto Browse=std::make_unique<FMaterialPracticeState>();using O=FMaterialPracticeState::BrowseOrder;
        const auto IDs=Browse->Browse(O::Longest,true);Browse->Selected=100;Browse->StepOrdered(1,O::Longest,true);
        const auto Stock=Browse->BrowsePage(O::Longest,true,0);
        if(IDs.size()!=98||Browse->Selected!=199||Stock.Items.size()!=8||Stock.Items.front()!=199||
           !Browse->ChooseMember(Stock.Items[1],true)||Browse->Selected!=198||!Browse->Craft(false)||Browse->Latest.Parents[0].Item!=198||
           Browse->ChooseMember(198,false)){
            UE_LOG(LogTemp,Error,TEXT("MATERIAL_NATIVE_PROBE individual measured selection failed"));
            if (FoundrySession::Running(TEXT("Material"))) FoundrySession::Finish(TEXT("Material"),false,TEXT("measured selection failed"));
            else FPlatformMisc::RequestExitWithStatus(false,1);
            return true;
        }
        Practice->Selected=142;
        const int64 SameTick=FDateTime::UtcNow().GetTicks();
        Pass=JournalFiles(Folder).IsEmpty()&&Practice->Craft(false)&&SaveJournalTo(Folder,*Practice,SameTick)&&Practice->Craft(true)&&SaveJournalTo(Folder,*Practice,SameTick)&&JournalFiles(Folder).Num()==2;
        if(Pass){const auto Ordered=JournalFiles(Folder);Pass=FCString::Atoi64(*Ordered[0].Left(19))==SameTick+1&&FCString::Atoi64(*Ordered[1].Left(19))==SameTick;}
    }else if(Mode==TEXT("Read")){
        const auto Files=JournalFiles(Folder);
        Pass=Files.Num()==2&&LoadJournal(*Practice)==EJournalLoad::Loaded&&Practice->Twigs.Count==98&&Practice->Fiber.Count==6;
        if(Pass){Practice->StepBasket(-1);const auto* B=Practice->InspectBasket();Pass=B&&B->Parents[0].Item==142;
            if(Pass){const auto Trace=Quartermaster::TraceOrigins(*B,{Practice->Archive.data(),Practice->Count},true);Pass=Trace.Status==Quartermaster::HistoryStatus::Complete&&std::any_of(Trace.Origins.begin(),Trace.Origins.end(),[](const auto& H){return H.Item==142&&H.NaturalSource==4042;});}
            if(Pass)Pass=LoadNamedJournal(Folder,Files[1],*Practice)==EJournalLoad::Loaded&&Practice->Twigs.Count==99&&JournalFiles(Folder).Num()==2;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("MATERIAL_NATIVE_PROBE %s %s folder=%s"),*Mode,Pass?TEXT("PASS"):TEXT("FAIL"),*Folder);
    if (FoundrySession::Running(TEXT("Material"))) FoundrySession::Finish(TEXT("Material"),Pass,Pass ? TEXT("measured stock and immutable journal order") : TEXT("journal validation failed"));
    else FPlatformMisc::RequestExitWithStatus(false,Pass?0:1);
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMaterialPracticeNativeJournal,"Unwritten.Artisan.PracticeJournal",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMaterialPracticeNativeJournal::RunTest(const FString&)
{
    FString UserDir;
    const FString Folder=FPaths::ConvertRelativePathToFull(JournalFolder());
    if(!FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest"))||!FParse::Param(FCommandLine::Get(),TEXT("unattended"))||
       !FParse::Value(FCommandLine::Get(),TEXT("UserDir="),UserDir)||!FPaths::GetCleanFilename(UserDir).StartsWith(TEXT("WayfinderTest-"))||
       !FPaths::IsUnderDirectory(Folder,FPaths::ConvertRelativePathToFull(UserDir))||!JournalFiles(Folder).IsEmpty()){
        AddError(TEXT("Private fresh Wayfinder test-user-dir required; refused to write any journal."));return false;
    }
    auto Trial=std::make_unique<FMaterialPracticeState>();Trial->Selected=142;
    if(!TestTrue(TEXT("Craft selected twig and save actual native journal"),Trial->Craft(false)&&SaveJournalTo(Folder,*Trial)))return false;
    const auto First=JournalFiles(Folder);if(!TestEqual(TEXT("One immutable journal"),First.Num(),1))return false;
    if(!TestTrue(TEXT("Craft random twig and save a new receipt"),Trial->Craft(true)&&SaveJournalTo(Folder,*Trial)))return false;
    const auto Both=JournalFiles(Folder);if(!TestEqual(TEXT("Two preserved journals"),Both.Num(),2))return false;
    auto Restored=std::make_unique<FMaterialPracticeState>();
    if(!TestTrue(TEXT("Restore most recent native receipt"),LoadNamedJournal(Folder,Both[0],*Restored)==EJournalLoad::Loaded))return false;
    Restored->StepBasket(-1);const auto* Basket=Restored->InspectBasket();
    if(!TestTrue(TEXT("Exact older basket and remaining stock"),Basket&&Basket->Parents[0].Item==142&&Restored->Twigs.Count==98&&Restored->Fiber.Count==6))return false;
    const auto Trace=Quartermaster::TraceOrigins(*Basket,{Restored->Archive.data(),Restored->Count},true);
    TestTrue(TEXT("Original tree #4042"),Trace.Status==Quartermaster::HistoryStatus::Complete&&std::any_of(Trace.Origins.begin(),Trace.Origins.end(),[](const auto& H){return H.Item==142&&H.NaturalSource==4042;}));
    TestTrue(TEXT("Restore earlier receipt without overwriting history"),LoadNamedJournal(Folder,First[0],*Restored)==EJournalLoad::Loaded&&Restored->Twigs.Count==99&&JournalFiles(Folder).Num()==2);
    return true;
}
#endif
