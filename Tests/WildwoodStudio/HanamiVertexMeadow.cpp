#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiArtOpenSubstrate.h"
#include <cassert>
#include <cstdio>
namespace H=WildwoodStudio::HanamiArtOpenSubstrate;
int main(){
    using WildwoodStudio::HanamiTerrainSubstrate::Site;
    Site v{true,true,.4,.2,.94,.36,2.,.25,.45,0.};
    const double prior=.18;
    assert(H::VertexMeadow(prior,true,v)>.6);
    assert(H::VertexMeadow(prior,false,v)==prior);
    auto test=v;test.Dry=false;assert(H::VertexMeadow(prior,true,test)==prior);
    test=v;test.Mapped=false;assert(H::VertexMeadow(prior,true,test)==prior);
    test=v;test.Rock=.72;assert(H::VertexMeadow(prior,true,test)==prior);
    test=v;test.NormalZ=.73;assert(H::VertexMeadow(prior,true,test)==prior);
    test=v;test.Slope=.85;assert(H::VertexMeadow(prior,true,test)==prior);
    test=v;test.Canopy=.57;assert(H::VertexMeadow(prior,true,test)==prior);
    test=v;test.Grass=.06;assert(H::VertexMeadow(prior,true,test)==prior);
    test=v;test.DrainageM=.2;assert(H::VertexMeadow(prior,true,test)==prior);
    test=v;test.Moisture=.09;assert(H::VertexMeadow(prior,true,test)==prior);
    assert(H::VertexMeadow(1.,true,v)==1.);
    std::puts("VERTEX_LIVING_MEADOW_PURE_CONTRACT no_native=1 no_optical=1");
}
