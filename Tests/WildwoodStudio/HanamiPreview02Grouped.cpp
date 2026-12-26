#include "../../Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Contract.h"
using namespace WildwoodStudio::HanamiPreview02;
static_assert(NextGroupPhase(Control,GroupPhase::Long)==GroupPhase::Forest);
static_assert(NextGroupPhase(Composed,GroupPhase::Long)==GroupPhase::Geography);
static_assert(NextGroupPhase(Control,GroupPhase::Geography)==GroupPhase::None);
static_assert(NextGroupPhase(Composed,GroupPhase::Geography)==GroupPhase::Forest);
static_assert(NextGroupPhase(Control,GroupPhase::Forest)==GroupPhase::Field);
static_assert(NextGroupPhase(Composed,GroupPhase::Forest)==GroupPhase::Field);
static_assert(NextGroupPhase(Control,GroupPhase::Field)==GroupPhase::Done);
static_assert(NextGroupPhase(Composed,GroupPhase::Field)==GroupPhase::Done);
static_assert(NextGroupPhase(Off,GroupPhase::Long)==GroupPhase::None);
static_assert(NextGroupPhase(Composed,GroupPhase::Done)==GroupPhase::None);
int main(){return 0;}
