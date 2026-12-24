#include "../../Source/UnwrittenLands/CompassNative/BindingPlan.h"
#include <cassert>
using namespace CompassNative::PrimaryBinding;
int main()
{
    const std::vector<Mapping> Keymap={{"Forward","W"},{"Left","A"},{"Right","D"}};
    const auto Noop=Make(Keymap,{{"Forward","W"}});assert(Noop.Valid&&!Noop.Write);
    const auto Free=Make(Keymap,{{"Forward","Q"}});assert(Free.Valid&&Free.Write&&Free.Write->Action=="Forward"&&Free.Write->Physical=="Q");
    assert(!Make(Keymap,{{"Forward","A"}}).Valid); // no hidden swap
    const auto Swap=Make(Keymap,{{"Forward","A"},{"Left","W"}});assert(Swap.Valid&&Swap.Write&&Swap.Write->Action=="Forward");
    assert(!Make(Keymap,{{"Forward","A"},{"Left","A"}}).Valid);
    assert(!Make(Keymap,{{"Forward","Q"},{"Left","E"}}).Valid);
    assert(!Make(Keymap,{{"Forward","A"},{"Right","W"}}).Valid);
    assert(!Make(Keymap,{{"Missing","Q"}}).Valid);
    assert(!Make(Keymap,{{"Forward",""}}).Valid);
    assert(!Make(Keymap,{{"Forward","Q"},{"Forward","R"}}).Valid);
    assert(!Make({{"Forward","W"},{"Left","W"}},{{"Forward","Q"}}).Valid);
    assert(!Make(Keymap,{{"Forward","A"},{"Left","D"},{"Right","W"}}).Valid);
    const auto captured=Review(Keymap,"Forward","A");assert(captured.Valid&&captured.Before.size()==2&&captured.After.size()==2);
    assert(captured.Before[0]==(Mapping{"Forward","W"})&&captured.Before[1]==(Mapping{"Left","A"}));
    assert(captured.After[0]==(Mapping{"Forward","A"})&&captured.After[1]==(Mapping{"Left","W"}));
    assert(SameReview(captured,Review(Keymap,"Forward","A")));
    assert(!SameReview(captured,Review({{"Forward","W"},{"Left","Z"},{"Right","A"}},"Forward","A")));
    assert(!SameReview(captured,Review({{"Forward","Q"},{"Left","A"},{"Right","D"}},"Forward","A")));
    const auto newFree=Review(Keymap,"Forward","Q");assert(newFree.Valid&&newFree.After.size()==1&&newFree.After[0].Physical=="Q");
    assert(Review(Keymap,"Forward","W").Valid&&Review(Keymap,"Forward","W").After.empty());
    assert(!Review(Keymap,"Missing","A").Valid&&!Review(Keymap,"Forward","").Valid);
    assert(!Review({{"Forward","A"},{"Left","A"}},"Forward","Q").Valid);
    const auto Restore=Make({{"Forward","A"},{"Left","W"},{"Right","D"}},{{"Forward","W"},{"Left","A"}});
    assert(Restore.Valid&&Restore.Write&&Restore.Write->Physical=="W");
}
