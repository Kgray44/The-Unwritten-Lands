#include "../../Source/UnwrittenLands/Quartermaster/DeliveryRecord.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool Value, const char* What)
{
    if (!Value) { std::fprintf(stderr,"%s\n", What); std::exit(1); }
}
int main()
{
    const Access allowed{true,true,true};
    auto s=MakeFirstDelivery();
    auto run=[&](Operation op, std::uint64_t id, Access a=Access{true,true,true})
    { return Apply(s, {id,s.Revision,op},a); };
    Check(run(Operation::PickUp,1,{false,true,true})==Result::Denied,"remote pickup denied");
    Check(run(Operation::PickUp,1)==Result::Applied,"pick up intact crate");
    Check(s.Crate==Support::Hands && s.Inputs && s.Spare==Support::Crate && s.Line==Support::Belt,"intact custody");
    Check(Apply(s,{1,0,Operation::PickUp},allowed)==Result::Replay,"lost reply replay");
    Check(Apply(s,{1,0,Operation::Deliver},allowed)==Result::Conflict,"command id binds operation");
    Check(run(Operation::Deliver,2,{true,true,false})==Result::Blocked,"obstructed cradle preserves hands");
    Check(s.Crate==Support::Hands && s.Revision==1,"denial is atomic");
    Check(run(Operation::Deliver,2)==Result::Applied && s.Sealed,"sealed delivery");
    Check(run(Operation::BuildRail,3,{true,false,true})==Result::Denied && s.Inputs && !s.Rail,"consent checked");
    Check(run(Operation::BuildRail,3)==Result::Applied && s.Rail && !s.Inputs && !s.Sealed,"one board and two pegs become one installed rail");
    Check(run(Operation::HangLine,4)==Result::Applied && s.Line==Support::Rail && s.LineMillimeters==12000,"coil preserved on rail");
    Check(run(Operation::PutAway,5,{true,true,false})==Result::Blocked && s.Spare==Support::Crate,"full drawer leaves fitting");
    Check(run(Operation::PutAway,5)==Result::Applied && s.Spare==Support::Drawer,"fitting stored");
    State restored{};
    Check(Restore(s,restored)==Result::Applied && restored==s,"restore exact manifest and replay history");
    auto bad=s; bad.LineMillimeters=24000;
    Check(Restore(bad,restored)==Result::Invalid && restored==s,"bad save does not overwrite");
    const auto malformed=bad;
    Check(Apply(bad,{6,5,Operation::TakeLine},allowed)==Result::Invalid && bad==malformed,"malformed live state cannot mutate");
    Check(Apply(restored,{5,4,Operation::PutAway},allowed)==Result::Replay,"post-restore retry");
    Check(Apply(restored,{6,4,Operation::TakeLine},allowed)==Result::Stale,"stale command denied");
    Check(Apply(restored,{6,5,Operation::TakeLine},allowed)==Result::Applied && restored.Line==Support::Belt,"retrieve same line");
    Check(Apply(restored,{7,6,Operation::HangLine},allowed)==Result::Applied && restored.Line==Support::Rail,"rehang same line");
    const auto record=Encode(restored);
    State decoded{};
    Check(Decode(record,decoded)==Result::Applied && decoded==restored,"wire record round trip");
    auto broken=record; broken[0]=0;
    Check(Decode(broken,decoded)==Result::Invalid && decoded==restored,"bad magic and existing state preserved");
    Check(Decode(std::span{record}.first(record.size()-1),decoded)==Result::Invalid,"truncated record rejected");
    auto invalidBoolean=record; invalidBoolean[23]=2;
    Check(Decode(invalidBoolean,decoded)==Result::Invalid,"noncanonical boolean rejected");
    auto unknown=restored; ++unknown.Format;
    Check(Restore(unknown,restored)==Result::Invalid,"future format rejected");
    for (std::uint64_t id=8;id<80;++id)
        Check(Apply(restored,{id,restored.Revision,id%2==0?Operation::TakeLine:Operation::HangLine},allowed)==Result::Applied,"bounded receipt ring rolls");
    Check(Apply(restored,{1,0,Operation::PickUp},allowed)==Result::Stale,"evicted replay cannot mutate");
    Check(Apply(restored,{1,restored.Revision,Operation::TakeLine},allowed)==Result::Stale,"evicted command id cannot be reused with a fresh revision");
    std::puts("PASS Quartermaster First Delivery: custody, conservation, denials, replay and validated restore");
}
