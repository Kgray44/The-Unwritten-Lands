#include "../../Source/UnwrittenLands/WildwoodStudio/PveCompoundTrunk.h"
#include <cassert>
int main(){using namespace WildwoodStudio::PveCompoundTrunk;std::array<Section,15> s{};
for(std::size_t i=0;i<s.size();++i)s[i]={Heights[i],.02,-.05,.16-.02*i/14.,.21,.00001,true};
const auto p=Build(s);assert(p.Plausible&&!p.CollisionQualified&&!p.GroundAndTopCapsProven);assert(p.Rings[0].Radius<s[0].MinRadius&&p.Rings[14].Radius<p.Rings[0].Radius);
s[6].ClosedActual=false;assert(!Build(s).Plausible);s[6].ClosedActual=true;s[6].Z+=.01;assert(!Build(s).Plausible);}
