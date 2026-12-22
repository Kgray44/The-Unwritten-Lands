#include "WayfinderMenu.h"
#include "../Horizon.h"
#include "../Integration/MaterialPractice.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
    FString JournalFolder(){return FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("MaterialPractice"));}
    enum class EJournalLoad { Missing, Loaded, Invalid };
    EJournalLoad LoadJournal(FMaterialPracticeState& Trial)
    {
        TArray<FString> Files;
        const FString Folder=JournalFolder();
        IFileManager::Get().FindFiles(Files,*FPaths::Combine(Folder,TEXT("*.practice")),true,false);
        if(Files.IsEmpty())return EJournalLoad::Missing;
        Files.Sort();
        const FString Path=FPaths::Combine(Folder,Files.Last());
        const int64 Size=IFileManager::Get().FileSize(*Path);
        constexpr int64 MaxBytes=13+5*(1+Quartermaster::ItemHistoryBytes);
        TArray<uint8> Bytes;
        if(Size<13||Size>MaxBytes||!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.Num()!=Size||
           !FMaterialPracticeState::Decode({Bytes.GetData(),std::size_t(Bytes.Num())},Trial))return EJournalLoad::Invalid;
        return EJournalLoad::Loaded;
    }
    bool SaveJournal(const FMaterialPracticeState& Trial)
    {
        const auto Data=Trial.Encode();if(Data.empty())return false;
        const FString Folder=JournalFolder();
        auto& Platform=FPlatformFileManager::Get().GetPlatformFile();
        if(!Platform.CreateDirectoryTree(*Folder))return false;
        const FString Name=FString::Printf(TEXT("%019lld-%s"),FDateTime::UtcNow().GetTicks(),*FGuid::NewGuid().ToString(EGuidFormats::Digits));
        const FString Partial=FPaths::Combine(Folder,Name+TEXT(".partial"));
        const FString Final=FPaths::Combine(Folder,Name+TEXT(".practice"));
        TArray<uint8> Bytes;Bytes.Append(Data.data(),int32(Data.size()));
        // New immutable receipt, same-directory rename. Never replace an existing receipt.
        return !Platform.FileExists(*Final)&&FFileHelper::SaveArrayToFile(Bytes,*Partial)&&Platform.MoveFile(*Final,*Partial);
    }
}

void SWayfinderMenu::MaterialPractice()
{
    Kicker=TEXT("FIELD WORKSHOP     /     PRACTICE");
    Title=TEXT("Threads of origin");
    if(!Session->Solo()||!Session->PC.IsValid()){Detail=TEXT("Return to a solo session to use this practice workshop.");Add(TEXT("Back"),[this]{Back();});return;}
    if(!Session->MaterialPracticeState)
    {
        Session->MaterialPracticeState=MakeShared<FMaterialPracticeState>();
        const auto Restored=LoadJournal(*Session->MaterialPracticeState);
        if(Restored==EJournalLoad::Loaded)Feedback=TEXT("Practice journal restored with its exact material history.");
        else if(Restored==EJournalLoad::Invalid)Feedback=TEXT("Practice journal could not be validated. Its files were not changed.");
    }
    auto& Trial=*Session->MaterialPracticeState;
    Detail=FString::Printf(TEXT("Each twig is an individual object. %d twigs and %d fibers remain. This separate workshop does not modify your world inventory or saves. Save a practice journal to inspect exact provenance after restart."),int32(Trial.Twigs.Count),int32(Trial.Fiber.Count));
    if(!Feedback.IsEmpty())Detail+=TEXT("\n")+Feedback;
    Choice(TEXT("Inspect twig"),[this](int32 D){Session->MaterialPracticeState->Step(D);Show(Page,Focus);},FString::Printf(TEXT("#%llu"),Trial.Selected));
    if(const auto* H=Trial.Inspect())
    {
        Add(TEXT("Natural source"),nullptr,FString::Printf(TEXT("Tree #%llu Â· place #%llu"),H->NaturalSource,H->Place));
        Add(TEXT("Measured mass and length"),nullptr,FString::Printf(TEXT("%llu g Â· %llu mm"),H->Facts.MassGrams,H->Facts.LengthMm));
        Add(TEXT("Moisture and condition"),nullptr,FString::Printf(TEXT("%.2f%% Â· %.1f%%"),H->Facts.MoisturePpm/10000.,H->Facts.ConditionPpm/10000.));
    }
    const auto Craft=[this](bool Random)
    {
        const bool Made=Session->MaterialPracticeState->Craft(Random);
        Feedback=Made?TEXT("Basket woven. Exact member identities preserved."):TEXT("Selected twig protected, reserved, unavailable, or insufficient fibers.");
        Show(Page,Focus);
    };
    Add(TEXT("Weave a basket from selected twig"),[Craft]{Craft(false);},TEXT("1 twig + 2 fibers"));
    Add(TEXT("Weave a basket from random twig"),[Craft]{Craft(true);},TEXT("Recorded seed"));
    if(const auto* Basket=Trial.InspectBasket())
    {
        Choice(TEXT("Inspect woven basket"),[this](int32 D){Session->MaterialPracticeState->StepBasket(D);Show(Page,Focus);},
            FString::Printf(TEXT("%d of %d | #%llu"),int32(Trial.BasketFocus+1),int32(Trial.Next),Basket->Item));
        const auto Trace=Quartermaster::TraceHistory(*Basket,{Trial.Archive.data(),Trial.Count},true);
        if(Trace.Status==Quartermaster::HistoryStatus::Complete)
            for(const auto& H:Trace.Events)
                Add(H.Kind==Quartermaster::HistoryKind::Gathered?TEXT("Gathered material"):TEXT("Woven basket"),nullptr,
                    H.Kind==Quartermaster::HistoryKind::Gathered?FString::Printf(TEXT("#%llu Â· source #%llu"),H.Item,H.NaturalSource):
                        FString::Printf(TEXT("#%llu Â· %d exact inputs"),H.Item,int32(H.Count)));
    }
    Add(TEXT("Save practice journal"),[this]{Feedback=SaveJournal(*Session->MaterialPracticeState)?TEXT("Practice journal saved. Reopen this workshop after restarting to restore it."):TEXT("Could not save a valid journal; previous receipts are intact.");Show(Page,Focus);});
    Add(TEXT("Restore latest practice journal"),[this]{const auto Loaded=LoadJournal(*Session->MaterialPracticeState);Feedback=Loaded==EJournalLoad::Loaded?TEXT("Restored exact stock and basket history."):TEXT("No valid current journal; your practice stock is unchanged.");Show(Page,Focus);});
    Add(TEXT("Reset practice stock"),[this]{Session->MaterialPracticeState->Reset();Feedback.Reset();Show(Page,Focus);});
    Add(TEXT("Back"),[this]{Back();});
}
