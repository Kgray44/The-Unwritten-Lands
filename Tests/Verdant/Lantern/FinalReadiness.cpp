#include "../../../Source/UnwrittenLands/Verdant/LanternReady.h"
using namespace Verdant::Lantern;
static_assert(FinalReadiness::Continue(false,0,0.)==false);
static_assert(FinalReadiness::Continue(true,301,6.)==true);
static_assert(FinalReadiness::Continue(true,1500,25.)==true);
static_assert(FinalReadiness::Continue(true,3600,20.)==false);
static_assert(FinalReadiness::Continue(true,300,35.)==false);
int main(){}
