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
    const auto Restore=Make({{"Forward","A"},{"Left","W"},{"Right","D"}},{{"Forward","W"},{"Left","A"}});
    assert(Restore.Valid&&Restore.Write&&Restore.Write->Physical=="W");
}
