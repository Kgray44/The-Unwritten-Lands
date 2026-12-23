#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "DeliveryRecord.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FQuartermasterFirstDelivery,"Unwritten.Quartermaster.FirstDelivery",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FQuartermasterFirstDelivery::RunTest(const FString&)
{
    using namespace Quartermaster;
    State Live=MakeFirstDelivery();
    constexpr std::array Steps{Operation::PickUp,Operation::Deliver,Operation::BuildRail,
        Operation::HangLine,Operation::PutAway};
    for (std::size_t I=0; I<Steps.size(); ++I)
        if (!TestTrue(TEXT("One authoritative fixture change"),Apply(Live,{I+1,I,Steps[I]},{true,true,true})==Result::Applied))
            return false;
    State Restored;
    const auto Record=Encode(Live);
    TestTrue(TEXT("Round trip the same fixture record"),Decode(Record,Restored)==Result::Applied && Restored==Live);
    TestTrue(TEXT("A replay cannot grant another fitting"),Apply(Restored,{5,4,Operation::PutAway},{true,true,true})==Result::Replay &&
        Restored.Spare==Support::Drawer && Restored.Line==Support::Rail && Restored.Revision==5);
    return true;
}
#endif
