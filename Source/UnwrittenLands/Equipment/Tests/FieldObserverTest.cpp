#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "../FieldObserver.h"
#include "../FieldSubject.h"
#include "../../Wildlife/WildEcology.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFieldMemberTest,"Unwritten.Equipment.FieldMember",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFieldMemberTest::RunTest(const FString&)
{
    const FGuid World(1,2,3,4),Other(1,2,3,5);
    for (int32 I=0; I<Wilds::Count; ++I)
    {
        const FName Name(UTF8_TO_TCHAR(Wilds::Catalogue[I].Name));
        const FName Next(UTF8_TO_TCHAR(Wilds::Catalogue[(I+1)%Wilds::Count].Name));
        for (uint32 Member : {0u,Wilds::Member(17u,0)})
        {
            const FWildSubject Target{World,Member,Name,FVector(500.,0.,0.),12.f};
            TArray<FWildSubject> List{Target};
            bool Missing=false;
            auto Find=[&](){return FieldKit::UniqueSubject(List,World,Member,Name,&Missing);};
            TestTrue(TEXT("Initial presentation"),Find()==List.GetData());
            List[0].Species=Next;
            TestTrue(TEXT("Reused slot and ID"),!Find());
            List.Add(Target);
            List.Last().World=Other;
            TestTrue(TEXT("Other island"),!Find());
            List.Add(Target);
            List.Last().Center.Y=36.;
            TestTrue(TEXT("Reordered LOD uses latest pose"),Find()==&List.Last());
            List.Add(Target);
            TestTrue(TEXT("Ambiguous presentation"),!Find() && !Missing);
            List.Reset();
            TestTrue(TEXT("Culled"),!Find() && Missing);
            FieldKit::SubjectWindow Window;
            TestFalse(TEXT("Unavailable before acquisition"),Window.SamePresentation(0));
            Window.Seen(1.,12);
            TestTrue(TEXT("Same island during a missing LOD"),Window.SamePresentation(12));
            TestFalse(TEXT("Unready during travel"),Window.SamePresentation(0));
            TestFalse(TEXT("Replaced presenter with same island ID"),Window.SamePresentation(13));
            TestTrue(TEXT("Hold for missing LOD"),Missing && Window.Obscured(1.06));
            TestTrue(TEXT("Branch replaces missing LOD"),Window.Obscured(1.15));
            TestTrue(TEXT("Still recoverable"),Window.CanResume(1.239));
            TestFalse(TEXT("No deadline extension"),Window.CanResume(1.241));
            List.Add(Target);
            List[0].World=Other;
            TestTrue(TEXT("Travel cancels hold"),!Find() && !Missing);
            List[0]=Target;
            TestTrue(TEXT("Reappeared"),Find()==List.GetData() && !Missing);
            List.Add(Target);
            List.Last().Species=Next;
            List.Add(Target);
            List.Last().Id^=1u;
            List.Last().Center.X=350.;
            FieldKit::SubjectChoice Choice;
            TestTrue(TEXT("First eligible body"),Choice.Consider(List[0],500.));
            TestFalse(TEXT("No tie breaker by display order"),Choice.Consider(List[1],500.));
            TestTrue(TEXT("No arbitrary track"),Choice.Resolve(List)==nullptr);
            FieldKit::SubjectChoice Reverse;
            Reverse.Consider(List[1],500.);
            Reverse.Consider(List[0],500.);
            TestTrue(TEXT("Reversing a tie cannot choose a winner"),Reverse.Resolve(List)==nullptr);
            TestTrue(TEXT("Closer subject breaks tie"),Choice.Consider(List[2],350.));
            TestFalse(TEXT("Further subject cannot restore tie"),Choice.Consider(List[1],500.));
            TestTrue(TEXT("Resolve nearer track"),Choice.Resolve(List)==&List[2]);
        }
    }
    return true;
}
#endif
