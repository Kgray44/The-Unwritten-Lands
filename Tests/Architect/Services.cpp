#include "Architect/Profiles.h"
#include "Architect/Services.h"
#include <cassert>
#include <cstdio>
#include <memory>

int main()
{
    using namespace Architect::Services;
    const auto Dock=Architect::Profiles::Span(28000,4000,2000,120,200,3000);
    assert(Dock);
    Geometry Deck;
    for (auto Slab : Dock->Deck)
        Deck.push_back({{Deck.size()+1,10,12,100},Slab});
    const Layer Bed=Deck.at(1).From;
    auto Rig=std::make_unique<Field::Rig>();
    Rig->Open(103);
    const auto Seen=Rig->Bench.View.Seen;
    constexpr auto Crank=Forge::Kind::Crank,Generator=Forge::Kind::Generator;
    auto Space=StandOn(Deck,Bed,{3000,1000,0},800,*Rig,Seen,Crank);
    assert(Space && Space->Body.Volume()==940ull*500*1350 && Rig->Count==0);
    assert(!StandOn(Deck,Bed,{2000,1000,0},800,*Rig,Seen,Crank)); // two permits
    auto Old=Bed; --Old.Revision;
    assert(!StandOn(Deck,Old,{3000,1000,0},800,*Rig,Seen,Crank));
    auto Hole=Cut(Deck,{{3469,750,-120},{3470,751,0}},{&Bed,1});
    assert(Hole && !StandOn(Hole->Result,Bed,{3000,1000,0},800,*Rig,Seen,Crank));
    auto Crate=Add(Deck,{{80,1,64,100},{{2200,900,0},{2350,1050,600}}});
    assert(Crate && !StandOn(Crate->Result,Bed,{3000,1000,0},800,*Rig,Seen,Crank));
    assert(StandOn(Crate->Result,Bed,{3000,1000,0},180,*Rig,Seen,Crank));
    // The engineering fixture owns the shaft, belt, stale stamp and pulley datum.
    assert(Rig->Mount(Seen,Crank,{300.,100.,5.}).Status==Field::Result::Committed);
    assert(!StandOn(Deck,Bed,{3000,1800,0},800,*Rig,Seen,Generator));
    const auto Fresh=Rig->Bench.View.Seen;
    assert(!StandOn(Deck,Bed,{3010,1800,0},800,*Rig,Fresh,Generator));
    assert(StandOn(Deck,Bed,{3000,1800,0},800,*Rig,Fresh,Generator) && Rig->Count==1);
    // Earthworks fixture spans two regions, with two exits and no terrain writer.
    const std::array<Layer,4> Walls{{{1,2,64,8},{2,2,64,8},{3,2,64,9},{4,2,64,9}}};
    const auto RoomBelow=Room({{0,-2000,-3000},{6000,2000,-300}},200,Walls);
    const Solid Void{{0,-3200,-3000},{6000,3200,0}},Exit{{2500,-3100,-3000},{3500,3100,-900}};
    const Solid Water{{1000,-1000,-3500},{1700,1000,-3000}},Pier{{0,1900,-3100},{300,2400,0}};
    assert(RoomBelow && !Clear(*RoomBelow,Exit));
    const auto Pass=ThroughCellar(*RoomBelow,Walls[0],Walls[2],Void,Exit,{&Water,1});
    assert(Pass && Pass->Changed.size()==2 && Pass->Volume()==840000000 && Clear(Pass->Result,Exit));
    assert(!ThroughCellar(*RoomBelow,Walls[0],Walls[2],Void,Exit,{&Pier,1}));
    auto Flood=Water; ++Flood.Hi[2];
    assert(!ThroughCellar(*RoomBelow,Walls[0],Walls[2],Void,Exit,{&Flood,1}));
    auto Short=Exit; Short.Hi[1]=1999;
    assert(!ThroughCellar(*RoomBelow,Walls[0],Walls[2],Void,Short,{}));
    std::puts("PASS one bed, 1 mm2 hole rejected, withdrawal blocked, Ingenuity pulley alignment, two cellar exits, water and pier veto");
}
