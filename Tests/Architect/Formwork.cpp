#include "Architect/Profiles.h"
#include <cassert>
#include <cstdio>
using namespace Architect::Profiles;
int main()
{
    // One opening through two seams. Distinct origins and no double credit.
    const std::array<Layer,2> Scope{{{1,1,64,8},{2,1,65,9}}};
    Geometry G{{Scope[0],{{-3000,0,0},{0,300,2700}}},{Scope[1],{{0,0,0},{3000,300,2700}}}};
    const Solid Door{{-500,0,0},{500,300,2000}},Person{{-300,-100,0},{300,500,1900}};
    assert(!Clear(G,Person) && !Cut(G,Door,{Scope.data(),1}) && !Cut(G,Door,Scope,{&Person,1}));
    auto Broken=Scope; ++Broken[1].Revision;
    assert(!Cut(G,Door,Broken));
    const auto First=Cut(G,Door,Scope);
    assert(First && First->Volume()==600000000 && First->Changed.size()==2 && Valid(First->Result));
    for (const auto& Part : First->Changed) assert(Part.Shape.Volume()==300000000);
    assert(Clear(First->Result,Person));
    auto Again=Cut(First->Result,Door,Scope);
    assert(Again && Again->Volume()==0 && Again->Result==First->Result);
    auto Refill=Add(First->Result,{{3,1,70,8},Door});
    assert(Refill && Refill->Volume()==600000000 && !Clear(Refill->Result,Person));
    assert(Add(Refill->Result,{{4,1,70,9},Door})->Volume()==0);
    const std::array<Layer,4> Edges{{{1,2,64,8,true},{2,2,64,8},{3,2,64,8},{4,2,64,8}}};
    auto Home=Room({{0,0,0},{6400,3800,2700}},220,Edges);
    assert(Home && !Room({{0,0,0},{8400,3800,2700}},220,Edges,*Home,*Home));
    auto Wider=Room({{0,0,0},{6400,5800,2700}},220,Edges,*Home,*Home);
    assert(Wider && Wider->front()==Home->front());
    // Fit a recess in a real room edge. Resizing must not erase the handwork.
    Solid Pin{{2100,5580,2100},{2180,5650,2180}};
    auto Joint=Mortise(*Wider,Edges[2],Pin,1,35);
    assert(Joint && Joint->Volume()==82*82*70 && Clear(Joint->Result,Pin));
    assert(!Mortise(*Wider,Edges[2],Pin,1,155));
    assert(!Room({{0,0,0},{6400,7800,2700}},220,Edges,Joint->Result,*Wider));
    auto Ring=Draw({Profile::Tower,2000,2300,3000,32});
    assert(Ring && Ring->front().Vertices[0]==Ring->back().Vertices[3]);
    auto Arch=Draw({Profile::Arch,900,1200,300,15});
    assert(Arch && Arch->back().Vertices[2].Z==0. && Arch->at(7).Vertices[1].Z>1190.);
    const Sweep Stair{Profile::Spiral,350,1450,50,24,3840,16};
    auto Flight=Walk(Stair,900,6100);
    assert(Flight && Flight->Headroom==2260 && Flight->NarrowestRise==160 && Flight->Going>351.);
    assert(Walk(Stair,900,5500)->Headroom==1660 && !Walk(Stair,200,5000));
    const Solid Area{{0,0,0},{4000,2000,5000}};
    const auto Valley=Intersection({.5,0,2000},{0,.5,2000},Area);
    assert(Valley && Valley->High.Z==3000 && Valley->Low.Z==2000);
    assert(!Intersection({1,0,0},{1,0,1},Area));
    auto Bridge=Span(20000,4000,2000,120,200,3000);
    auto Dock=Span(28000,4000,2000,120,200,3000);
    assert(Bridge && Bridge->Deck.size()==10 && Dock && Dock->Supports.size()==30 && Dock->Deck.size()==14);
    assert(Dock->Stations.back()==28000 && !Span(9000,3000,25,120,40,2800));
    // An opening, a machine withdrawal envelope and a pinned post cannot
    // share solid material. No automatic excavation or mount authorization.
    assert(!Add(G,{{7,1,70,9},{{-1000,-500,-1000},{1000,500,900}}},{&Person,1}));
    std::puts("PASS 600000000 mm3 removed, replay 0, pinned resize, mortise, closed ring, arch, spiral, valley, 10/14 bays");
}
