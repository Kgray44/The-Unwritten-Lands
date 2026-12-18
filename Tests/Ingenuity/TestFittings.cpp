// Portable C++20. The fixture traces sealed geometry only. Hydraulic flow
// and volume debits are tested in the separate penstock integration.
#include "Fittings.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace
{
using namespace Ingenuity::Fittings;

void Need(bool OK,const char* Label)
{
    if (!OK)
    {
        std::fprintf(stderr,"FAIL %s\n",Label);
        std::exit(1);
    }
}

Piece At(Kind Type,double Y,double Z,int Turn=0)
{
    return {0,Type,{Y,Z},Turn};
}

std::uint32_t Add(Bed& B,Piece P)
{
    const char* Why=nullptr;
    const auto Id=B.Next;
    Need(B.Put(P,Why) && B.Index(Id)==B.Count-1 && B.Next==Id+1,"fit independent part");
    return Id;
}

void Deny(Bed& B,Piece P,const char* Label)
{
    const auto Prior=B;
    const char* Why=nullptr;
    Need(!B.Put(P,Why) && Why && *Why,Label);
    Need(B.Count==Prior.Count && B.Next==Prior.Next && B.Parts==Prior.Parts,"denial is atomic");
}

void Contacts()
{
    const auto A=At(Kind::Pipe,-20.,100.);
    const auto B=At(Kind::Pipe,20.,100.);
    const auto R=Compare(A,B);
    Need(R.Status==Match::Seal && R.A==1 && R.B==0,"opposing horizontal ports");
    Need(Compare(B,A).A==0 && Compare(B,A).B==1,"candidate order");
    for (double X : {-.05,.05}) for (double Y : {-.05,.05})
        Need(Compare(A,At(Kind::Pipe,20.+X,100.+Y)).Status==Match::Seal,"independent seal tolerances");
    Need(Compare(A,At(Kind::Pipe,20.051,100.)).Status==Match::Near,"axial gap");
    Need(Compare(A,At(Kind::Pipe,20.,100.051)).Status==Match::Near,"lateral mismatch");
    Need(Compare(A,At(Kind::Pipe,19.949,100.)).Status==Match::Block,"collar penetration");
    Need(Compare(A,At(Kind::Pipe,90.,100.)).Status==Match::None,"distant");
    Need(Compare(A,At(Kind::Pipe,-20.,100.,1)).Status==Match::Block,"no crossing");
    Need(Compare(A,At(Kind::Pipe,-20.,111.9)).Status==Match::Block,"collar wider than barrel");
    const auto Vertical=Compare(At(Kind::Pipe,0.,80.,1),At(Kind::Pipe,0.,120.,3));
    Need(Vertical.Status==Match::Seal && Vertical.A==1 && Vertical.B==1,"turned pipe indexing");
    const auto Bend=At(Kind::Elbow,0.,100.,1);
    Need(Bend.Port(0)==Point{0.,80.} && Bend.Port(1)==Point{20.,100.} &&
         Bend.Normal(0)==Point{0.,-1.} && Bend.Normal(1)==Point{1.,0.},"quarter-turn elbow");
    const auto Tank=At(Kind::TankB,40.,100.,2);
    Need(Tank.Exits()==1 && Tank.Port(0)==Point{0.,100.} && Tank.Normal(0)==Point{-1.,0.},
         "upright reversed tank");
    Need(Compare(Tank,At(Kind::Pipe,40.,168.)).Status==Match::Block,"tank body remains above port");
}

void Dogleg()
{
    const std::array<Piece,8> Parts={{
        At(Kind::TankA,-130.,160.), At(Kind::Pipe,-70.,160.),
        {0,Kind::Valve,{-30.,160.},0,4}, At(Kind::Elbow,10.,160.),
        {0,Kind::Pipe,{10.,100.},3,0,80.}, At(Kind::Elbow,10.,40.,2),
        At(Kind::Pipe,50.,40.), At(Kind::TankB,110.,40.,2)
    }};
    Bed B;
    Need(!Trace(B).Valid,"empty plate");
    std::array<std::uint32_t,8> Id{};
    for (int I : {5,2,0,7,1,6,3,4})
    {
        Need(!Trace(B).Valid,"unsealed during construction");
        Id[I]=Add(B,Parts[I]);
    }
    const auto Path=Trace(B);
    Need(Path.Valid && Path.Count==8 && Path.Forward && Path.Reverse,"complete tank to tank path");
    for (int I=0;I<Path.Count;++I)
    {
        Need(Path.Order[I]==B.Index(Id[I]) && Path.Snapshot[I]==B.Parts[Path.Order[I]],
             "trace follows contacts rather than insertion order");
        Need(Path.Entry[I]==(I==5 ? 1 : 0),"entry follows the elbow turn");
    }
    const auto Spare=Add(B,At(Kind::Check,180.,180.));
    Need(Trace(B).Valid && Trace(B).Snapshot==Path.Snapshot,"disconnected hardware stays outside path");
    Deny(B,At(Kind::Pipe,10.,100.),"collateral collision with existing vertical pipe");
    Deny(B,At(Kind::TankA,185.,24.),"second source");
    Deny(B,At(Kind::Pipe,-70.,160.,2),"already occupied outlet");
    auto Valve=B.Parts[B.Index(Id[2])];
    const char* Why=nullptr;
    Valve.Opening=0;
    Need(B.Put(Valve,Why) && Trace(B).Valid && Trace(B).Snapshot!=Path.Snapshot,
         "closed valve is still sealed but invalidates the cached setting");
    Valve.Opening=4;
    Valve.Pos.Z+=.2;
    Need(B.Put(Valve,Why) && !Trace(B).Valid,"offset opens a quick joint");
    Valve.Pos.Z=160.;
    Need(B.Put(Valve,Why) && Trace(B).Snapshot==Path.Snapshot,"realign without changing identity");
    auto Bad=B;
    Bad.Parts[Bad.Index(Spare)].Id=Id[4];
    Need(!Trace(Bad).Valid,"duplicate id outside connected path");
    Bad=B;
    Bad.Parts[Bad.Index(Spare)].Pos={10.,100.};
    Need(!Trace(Bad).Valid,"extraneous overlapping part invalidates trace");
    Need(B.Remove(Spare) && B.Remove(Id[4]) && !Trace(B).Valid,"remove a sealed span");
    Need(!B.Remove(Id[4]),"retired id");
    Deny(B,Path.Snapshot[4],"stale edit on retired id");
    const auto Fresh=Add(B,Parts[4]);
    const auto Rebuilt=Trace(B);
    Need(Fresh>Spare && Rebuilt.Valid && Rebuilt.Order==Path.Order && Rebuilt.Snapshot!=Path.Snapshot,
         "same position and slot, different component identity");
}

void Checks()
{
    for (int Left : {0,2}) for (int Right : {0,2})
    {
        Bed B;
        Add(B,At(Kind::TankA,-80.,120.));
        Add(B,At(Kind::Check,-20.,120.,Left));
        Add(B,At(Kind::Check,20.,120.,Right));
        Add(B,At(Kind::TankB,80.,120.,2));
        const auto Path=Trace(B);
        Need(Path.Valid && Path.Count==4 && Path.Forward==(Left==0 && Right==0) &&
             Path.Reverse==(Left==2 && Right==2),"check-valve direction and opposed checks");
    }
    Bed B;
    Add(B,At(Kind::TankB,-80.,120.));
    Add(B,At(Kind::Check,-20.,120.));
    Add(B,At(Kind::Pipe,20.,120.));
    Add(B,At(Kind::TankA,80.,120.,2));
    const auto Reverse=Trace(B);
    Need(Reverse.Valid && !Reverse.Forward && Reverse.Reverse &&
         Reverse.Order[0]==3 && Reverse.Entry[2]==1,"trace starts at A on either side");
}

void Limits()
{
    Bed B;
    Deny(B,At(Kind::TankB,-200.01,196.,2),"reversed outlet outside edge");
    Deny(B,At(Kind::TankA,200.,196.01),"high tank rim");
    Deny(B,At(Kind::TankA,0.,9.99),"tank collar below bed");
    Deny(B,At(Kind::TankA,0.,100.,1),"sideways tank");
    Deny(B,At(Kind::Pipe,0.,270.01),"collar above plate");
    Deny(B,At(Kind::Pipe,234.01,100.,1),"collar beyond side");
    Deny(B,At(Kind::Pipe,0.,100.,4),"invalid turn");
    Deny(B,At(static_cast<Kind>(77),0.,100.),"invalid part type");
    Deny(B,At(Kind::Elbow,std::numeric_limits<double>::infinity(),100.),"nonfinite position");
    for (double L : {10.,35.,140.01,150.,std::numeric_limits<double>::quiet_NaN()})
        Deny(B,{0,Kind::Pipe,{0.,100.},0,0,L},"invalid length");
    Deny(B,{0,Kind::Check,{0.,100.},0,2},"opening on check");
    Deny(B,{0,Kind::Valve,{0.,100.},0,5},"oversize opening");
    Add(B,At(Kind::TankB,-200.,196.,2));
    Add(B,At(Kind::TankA,200.,10.));
    Add(B,{0,Kind::Pipe,{0.,270.},0,0,140.});
    Add(B,{0,Kind::Pipe,{234.,150.},1,0,20.});
    Bed Full;
    for (int I=0;I<24;++I) Add(Full,At(Kind::Pipe,-180.+88.*(I%4),25.+40.*(I/4)));
    Deny(Full,At(Kind::Pipe,200.,200.),"part capacity");
    Full.Count=25;
    Need(!Trace(Full).Valid && Full.Index(1)<0,"corrupt count");
    B.Next=0xffffffffu;
    Deny(B,At(Kind::Pipe,0.,140.),"no id wrap");
}
}

int main()
{
    Contacts();
    Dogleg();
    Checks();
    Limits();
    std::puts("PASS fitting geometry, seals, plate limits, stable ids, directional tracing and stale-route detection");
}
