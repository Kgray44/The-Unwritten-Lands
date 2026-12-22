#include "WayfinderMenu.h"
#include "../Horizon.h"
#include "../Integration/MaterialPractice.h"

void SWayfinderMenu::MaterialPractice()
{
    Kicker=TEXT("FIELD WORKSHOP     /     PRACTICE");
    Title=TEXT("Threads of origin");
    if(!Session->Solo()||!Session->PC.IsValid()){Detail=TEXT("Return to a solo session to use this practice workshop.");Add(TEXT("Back"),[this]{Back();});return;}
    if(!Session->MaterialPracticeState)Session->MaterialPracticeState=MakeShared<FMaterialPracticeState>();
    auto& Trial=*Session->MaterialPracticeState;
    Detail=FString::Printf(TEXT("Each twig is an individual object. %d twigs and %d fibers remain. This temporary workshop does not modify your world inventory or saves."),int32(Trial.Twigs.Count),int32(Trial.Fiber.Count));
    if(!Feedback.IsEmpty())Detail+=TEXT("\n")+Feedback;
    Choice(TEXT("Inspect twig"),[this](int32 D){Session->MaterialPracticeState->Step(D);Show(Page,Focus);},FString::Printf(TEXT("#%llu"),Trial.Selected));
    if(const auto* H=Trial.Inspect())
    {
        Add(TEXT("Natural source"),nullptr,FString::Printf(TEXT("Tree #%llu · place #%llu"),H->NaturalSource,H->Place));
        Add(TEXT("Measured mass and length"),nullptr,FString::Printf(TEXT("%llu g · %llu mm"),H->Facts.MassGrams,H->Facts.LengthMm));
        Add(TEXT("Moisture and condition"),nullptr,FString::Printf(TEXT("%.2f%% · %.1f%%"),H->Facts.MoisturePpm/10000.,H->Facts.ConditionPpm/10000.));
    }
    const auto Craft=[this](bool Random)
    {
        const bool Made=Session->MaterialPracticeState->Craft(Random);
        Feedback=Made?TEXT("Basket woven. Exact member identities preserved."):TEXT("Selected twig protected, reserved, unavailable, or insufficient fibers.");
        Show(Page,Focus);
    };
    Add(TEXT("Weave a basket from selected twig"),[Craft]{Craft(false);},TEXT("1 twig + 2 fibers"));
    Add(TEXT("Weave a basket from random twig"),[Craft]{Craft(true);},TEXT("Recorded seed"));
    if(Trial.Latest.Item)
    {
        const auto Trace=Quartermaster::TraceHistory(Trial.Latest,{Trial.Archive.data(),Trial.Count},true);
        Add(TEXT("Latest basket"),nullptr,FString::Printf(TEXT("Item #%llu"),Trial.Latest.Item));
        if(Trace.Status==Quartermaster::HistoryStatus::Complete)
            for(const auto& H:Trace.Events)
                Add(H.Kind==Quartermaster::HistoryKind::Gathered?TEXT("Gathered material"):TEXT("Woven basket"),nullptr,
                    H.Kind==Quartermaster::HistoryKind::Gathered?FString::Printf(TEXT("#%llu · source #%llu"),H.Item,H.NaturalSource):
                        FString::Printf(TEXT("#%llu · %d exact inputs"),H.Item,int32(H.Count)));
    }
    Add(TEXT("Reset practice stock"),[this]{Session->MaterialPracticeState->Reset();Feedback.Reset();Show(Page,Focus);});
    Add(TEXT("Back"),[this]{Back();});
}
