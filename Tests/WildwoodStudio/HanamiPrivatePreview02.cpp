#include "../../Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Contract.h"
using namespace WildwoodStudio::HanamiPreview02;
constexpr Request F{Fixture,Composed,true,true,true,true,true,false,true,false};
static_assert(Admit(F)==Composed);
static_assert(Admit({Fixture,Control,true,true,true,true,true,false,true,false})==Control);
static_assert(Admit({})==Off);
static_assert(Admit({Fixture,GreenMap,true,true,true,true,true,false,true,false})==Off);
static_assert(Admit({Fixture,Composed,false,true,true,true,true,false,true,false})==Off);
static_assert(Admit({Fixture,Composed,true,false,true,true,true,false,true,false})==Off);
static_assert(Admit({Fixture,Composed,true,true,false,true,true,false,true,false})==Off);
static_assert(Admit({Fixture,Composed,true,true,true,false,true,false,true,false})==Off);
static_assert(Admit({Fixture,Composed,true,true,true,true,true,true,true,false})==Off);
static_assert(Admit({Fixture,Composed,true,true,true,true,true,false,false,false})==Off);
static_assert(Admit({Fixture,Composed,true,true,true,true,false,false,true,false})==Off);
static_assert(Admit({Owner,Composed,true,true,true,true,false,false,true,false})==Off);
static_assert(Admit({Owner,Control,true,true,true,true,false,false,true,true})==Off);
static_assert(Admit({Owner,Composed,true,true,true,true,true,false,true,true})==Off);
static_assert(Admit({Owner,Composed,true,true,true,true,false,false,true,true})==Composed);
static_assert(!Has(Control,DenseDryLitter)&&!Has(Control,BroadField)&&Has(Control,PhysicalRelief));
int main(){return 0;}
