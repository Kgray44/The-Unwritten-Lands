// Compile only with cl /Zs /W4 /WX /std:c++20 /EHsc Tools/Homestead/CheckActions.cpp.
// The types stand in for UE handles. All predicates are the production ones.
#include "../../Source/UnwrittenLands/Homestead/HomeIntent.h"
#include "../../Source/UnwrittenLands/Homestead/HomePhysics.h"

namespace
{
using B=EHomeBlock;
using V=EHomeVerb;
enum class K { Door,Lantern,Chair,Fire,Chest };
struct GroundOnly { float SeatedAmount() const; };
struct Partial : GroundOnly { float SeatedWeight() const; };
struct Chair : Partial { bool OccupiedChair(int&) const; };
static_assert(!HomeIntent::ChairProvider<GroundOnly> && !HomeIntent::ChairProvider<Partial>);
static_assert(HomeIntent::ChairProvider<Chair>);
static_assert(HomeIntent::Verb(K::Door,false,false,false)==V::Open);
static_assert(HomeIntent::Verb(K::Door,true,false,false)==V::Close);
static_assert(HomeIntent::Verb(K::Lantern,true,false,false)==V::TurnOff);
static_assert(HomeIntent::Verb(K::Lantern,false,false,false)==V::TurnOn);
static_assert(HomeIntent::Verb(K::Chair,false,true,false)==V::Sit);
static_assert(HomeIntent::Verb(K::Chair,false,true,true)==V::Stand);
static_assert(HomeIntent::Verb(K::Chair,false,false,true)==V::None);
static_assert(HomeIntent::Verb(K::Chest,true,true,false)==V::None);
static_assert(HomeIntent::Verb(K::Fire,true,true,false)==V::None);
static_assert(HomeIntent::Reach(220.,true,false)==B::None);
static_assert(HomeIntent::Reach(220.01,true,false)==B::TooFar);
static_assert(HomeIntent::Reach(520.,true,true)==B::None);
static_assert(HomeIntent::Reach(520.01,true,true)==B::TooFar);
static_assert(HomeIntent::Reach(-1.,true,false)==B::TooFar);
static_assert(HomeIntent::Reach(1.,false,false)==B::Obstructed);
static_assert(HomeIntent::Reach(1.,false,true)==B::Obstructed);
static_assert(HomeIntent::Permission(true,true,false)==B::None);
static_assert(HomeIntent::Permission(true,false,false)==B::Protected);
static_assert(HomeIntent::Permission(false,false,true)==B::Remote);
static_assert(HomeIntent::Permission(false,true,true)==B::Remote);

struct Key
{
    int Value;
    constexpr bool IsValid() const { return Value!=0; }
    constexpr bool operator==(const Key&) const = default;
};
struct Target
{
    Key World,Id,Builder;
    int Serial,Session,Walker;
    K Kind;
    V Verb;
    double SeatStart;
    bool Active,Shared;
    B EditBlock=B::Unavailable;
};
constexpr Target Seen{{12},{34},{56},78,2,10,K::Chair,V::Stand,100.,false,false};
template<class T,class M> constexpr bool RejectChange(T Original,M T::*Field,M Value)
{
    auto Current=Original;
    Current.*Field=Value;
    return !HomeIntent::SameTarget(Original,Current);
}
static_assert(HomeIntent::SameTarget(Seen,Seen));
static_assert(RejectChange(Seen,&Target::World,Key{13}));
static_assert(RejectChange(Seen,&Target::Id,Key{35}));
static_assert(RejectChange(Seen,&Target::Builder,Key{57}));
static_assert(RejectChange(Seen,&Target::Serial,79));
static_assert(RejectChange(Seen,&Target::Session,3));
static_assert(RejectChange(Seen,&Target::Walker,11));
static_assert(RejectChange(Seen,&Target::Kind,K::Door));
static_assert(RejectChange(Seen,&Target::Verb,V::Sit));
static_assert(RejectChange(Seen,&Target::SeatStart,101.));
static_assert(RejectChange(Seen,&Target::Active,true));
static_assert(RejectChange(Seen,&Target::Shared,true));
static_assert(!HomeIntent::SameTarget(Target{},Target{}));
struct Use { int Action,Player,Id; double Start; };
constexpr Use Sit{1,4,7,55.};
static_assert(HomeIntent::OwnSeat(Sit,4,7,55.));
static_assert(!HomeIntent::OwnSeat(Sit,5,7,55.));
static_assert(!HomeIntent::OwnSeat(Sit,4,8,55.));
static_assert(!HomeIntent::OwnSeat(Sit,4,7,54.));
static_assert(!HomeIntent::OwnSeat(Use{2,4,7,55.},4,7,55.));

using Mode=EHomeAlignment;
static_assert(HomeIntent::Allows(false,false,Mode::Auto));
static_assert(HomeIntent::Allows(false,false,Mode::Free));
static_assert(!HomeIntent::Allows(false,false,Mode::Socket));
static_assert(HomeIntent::Allows(true,false,Mode::Socket));
static_assert(!HomeIntent::Allows(true,false,Mode::Free));
static_assert(HomeIntent::Allows(true,true,Mode::Socket));
static_assert(HomeIntent::Allows(true,true,Mode::Free));
static_assert(!HomeIntent::Allows(true,true,Mode(255)));

constexpr bool Removal()
{
    Target A=Seen;
    A.EditBlock=B::None;
    Target Other=A;
    ++Other.Session;
    if (HomeIntent::Armed(A,Other,1.,2.5)) return false;
    Other=A;
    ++Other.Serial;
    if (HomeIntent::Armed(A,Other,1.,2.5)) return false;
    Other=A;
    ++Other.Id.Value;
    if (HomeIntent::Armed(A,Other,1.,2.5)) return false;
    Other=A;
    Other.EditBlock=B::Protected;
    return !HomeIntent::Armed(A,Other,1.,2.5) && !HomeIntent::Armed(A,A,2.5,2.5) &&
        HomeIntent::Armed(A,A,2.49,2.5);
}
static_assert(Removal());
struct Axis
{
    double Value;
    constexpr bool Equals(Axis Other,double Tolerance) const
    {
        return Value-Other.Value<=Tolerance && Other.Value-Value<=Tolerance;
    }
};
struct Pose
{
    Axis At,Yaw;
    constexpr Axis GetLocation() const {return At;}
    constexpr Axis GetRotation() const {return Yaw;}
};
struct Preview
{
    Key World{1},Moving{2},Support{3};
    int Walker=4,Serial=30,Session=5,Turn=3,Socket=3;
    Mode Alignment=Mode::Socket;
    K Kind=K::Door;
    bool Snapped=true,HasGhost=true;
    B Block=B::None;
    Pose Transform{{10.},{0.}};
};
constexpr bool SupportGates()
{
    Preview P;
    if (!HomeIntent::CanMarkSupport(P)) return false;
    P.Block=B::InvalidPlacement;
    if (HomeIntent::CanMarkSupport(P)) return false;
    P.Block=B::Stale;
    if (HomeIntent::CanMarkSupport(P)) return false;
    P={};
    P.Snapped=false;
    if (HomeIntent::CanMarkSupport(P)) return false;
    P={};
    P.HasGhost=false;
    if (HomeIntent::CanMarkSupport(P)) return false;
    P={};
    P.Support={};
    if (HomeIntent::CanMarkSupport(P)) return false;
    P.Support=P.Moving;
    if (HomeIntent::CanMarkSupport(P)) return false;
    P={};
    P.Socket=4;
    return !HomeIntent::CanMarkSupport(P);
}
static_assert(SupportGates());

constexpr bool Bearings(unsigned Side,int X,int Y)
{
    const auto Edge=HomeIntent::BayEdge(Side,180.,180.);
    if (Edge.X!=X || Edge.Y!=Y) return false;
    // Compare every combination against the same load rule used by Fit.
    const int Elements[8]{0,1,2,3,4,5,6,7};
    for (unsigned W=0;W<16;++W) for (unsigned C=0;C<16;++C)
    {
        const int* Walls[4]{};
        const int* Posts[4]{};
        for (unsigned I=0;I<4;++I)
        {
            if (W&(1u<<I)) Walls[I]=&Elements[I];
            if (C&(1u<<I)) Posts[I]=&Elements[I+4];
        }
        const auto* Hit=HomeIntent::RoofSupport(Side,Walls,Posts);
        if ((Hit!=nullptr)!=HomePhysics::RoofBearing(W,C)) return false;
        if (!Hit) continue;
        if (*Hit<4)
        {
            if (!Walls[(*Hit+2)%4]) return false;
        }
        else if (C!=15 || Hit!=Posts[Side] || HomePhysics::RoofBearing(W,0)) return false;
    }
    return true;
}
static_assert(Bearings(0,180,0));
static_assert(Bearings(1,0,180));
static_assert(Bearings(2,-180,0));
static_assert(Bearings(3,0,-180));

template<class M> constexpr bool RejectPreview(M Preview::*Field,M Value)
{
    Preview New;
    New.*Field=Value;
    return !HomeIntent::SamePreview(Preview{},New) && !HomeIntent::SamePreview(New,Preview{});
}
static_assert(HomeIntent::SamePreview(Preview{},Preview{}));
static_assert(RejectPreview(&Preview::World,Key{20}));
static_assert(RejectPreview(&Preview::Moving,Key{0}));
static_assert(RejectPreview(&Preview::Support,Key{4}));
static_assert(RejectPreview(&Preview::Walker,6));
static_assert(RejectPreview(&Preview::Serial,31));
static_assert(RejectPreview(&Preview::Session,6));
static_assert(RejectPreview(&Preview::Turn,4));
static_assert(RejectPreview(&Preview::Socket,0));
static_assert(RejectPreview(&Preview::Alignment,Mode::Auto));
static_assert(RejectPreview(&Preview::Kind,K::Lantern));
static_assert(RejectPreview(&Preview::Snapped,false));
static_assert(RejectPreview(&Preview::HasGhost,false));
static_assert(RejectPreview(&Preview::Block,B::InvalidPlacement));
static_assert(RejectPreview(&Preview::Transform,Pose{{11.01},{0.}}));
static_assert(RejectPreview(&Preview::Transform,Pose{{10.},{.1}}));
}
