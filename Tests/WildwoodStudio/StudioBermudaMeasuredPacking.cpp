#include "WildwoodStudio/BermudaTerrainSeat.h"
#include <cassert>
#include <iostream>
using namespace WildwoodStudio;
using namespace WildwoodStudio::Ecology::BermudaSeat;
// Numeric fixtures taken from native measured scan dimensions, not new assets.
// No private root data, geometry generation or native rendering claim.
int main()
{
    ForestArt::CrownMetrics Metrics;
    const double Actual[17][3]={
        {.31701,.32656,.14669},{.28410,.27574,.16926},{.27879,.25507,.14235},
        {.21562,.22138,.21774},{.18779,.20103,.17772},{.19233,.20286,.14464},
        {.18484,.16231,.14043},{.16596,.18989,.09990},{.16096,.15853,.32255},
        {.14995,.13479,.28566},{.15303,.12816,.23626},{.06735,.07377,.11245},
        {.02357,.03440,.06021},{.01603,.02900,.08239},{.04304,.08858,.04783},
        {.08527,.07415,.04945},{.05520,.06889,.04707}};
    for(unsigned V=0;V<17;++V)Metrics.Scans[unsigned(ForestArt::Role::Grass)][V]={Actual[V][0],Actual[V][1],Actual[V][2]};
    ForestArt::Placement P;P.Kind=ForestArt::Role::Grass;P.Interaction=ForestArt::Contact::Rooted;P.HeelRadiusM=.09;
    unsigned Legacy=0,Measured=0;
    for(unsigned V=0;V<17;++V){P.Variant=V;P.Scale=1.65;Legacy+=InterleaveGrass(P,Metrics);Measured+=InterleaveGrass(P,Metrics,true);}
    assert(Legacy==3&&Measured==15);
    P.Variant=3;P.Scale=1.65;assert(!InterleaveGrass(P,Metrics));assert(InterleaveGrass(P,Metrics,true));
    assert(!ClearsGrassHeel(.118,0.,.004,P));assert(ClearsGrassHeel(.120,0.,.004,P));
    P.Variant=8;P.Scale=1.65;assert(!InterleaveGrass(P,Metrics,true));
    P.Scale=1.;assert(InterleaveGrass(P,Metrics,true));
    P.Variant=17;assert(!InterleaveGrass(P,Metrics,true));
    P.Variant=3;P.Kind=ForestArt::Role::Fern;assert(!InterleaveGrass(P,Metrics,true));
    P.Kind=ForestArt::Role::Grass;P.Interaction=ForestArt::Contact::Obstacle;assert(!InterleaveGrass(P,Metrics,true));
    P.Interaction=ForestArt::Contact::Rooted;P.HalfWidthM=.1;assert(!InterleaveGrass(P,Metrics,true));
    P.HalfWidthM=0.;P.Scale=10.;assert(!InterleaveGrass(P,Metrics,true));
    std::cout<<"Measured native variant fixture: legacy "<<Legacy<<" of 17, opt-in "<<Measured<<" of 17, heel boundary unchanged\n";
}
