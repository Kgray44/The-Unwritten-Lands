#include "Hearth/ArrangementRecord.h"
#include "Hearth/Curtain.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#ifdef HEARTH_ECHOES
#include <Echoes/Interior.h>
#endif
#ifdef HEARTH_CONTINUUM
#include <Continuum/WaymarkView.h>
#include "Fixture.h"
#ifdef HEARTH_FELLOWSHIP
#include "Hearth/Visitors.h"
#include <iomanip>
#include <iostream>
#endif
#endif
#ifdef HEARTH_TAILOR
#include <Tailor/Return.h>
#endif

namespace
{
using namespace Hearth;
struct Id
{
    unsigned A{},B{},C{},D{};
    bool operator==(const Id&) const = default;
    bool IsValid() const { return *this!=Id{}; }
};
constexpr Links<Id> Mill{{71,0,0,91},{2},{3},{4},{5,0,0,81},{6},{Id{7},Id{8}}};
const auto L=RecordLinks(Mill);
constexpr Guid Shelf{9};
struct Vec { double X,Y,Z; };
struct Rotation { Vec Vector() const { return {-1.,0.,0.}; } };
struct WindowPiece
{
    int Kind=9;
    ::Id Id=Mill.Window,Builder{21};
    Vec At{-171,0,0};
    unsigned Turn=12;
    Rotation Facing() const { return {}; }
    Vec Point(double X,double Y,double Z) const { return {At.X-X,At.Y-Y,At.Z+Z}; }
    Vec Local(Vec P) const { return {At.X-P.X,At.Y-P.Y,P.Z-At.Z}; }
};
struct Home
{
    Id World=Mill.World;
    int Serial=18;
    WindowPiece Window;
    const WindowPiece* Find(Id G) const { return G==Window.Id ? &Window : nullptr; }
};

// The fitted sill, measurements, custody, rod clearance and edit rights
// are host fixtures. Neither mill stock nor a support is spawned on load.
struct View
{
    Home H;
    Surface Table{{26,0,62,40,1,0},72,90};
    static Box Chair(double X,double Y,unsigned Turn)
    {
        const double Angle=Turn*std::numbers::pi/12.;
        return {X,Y,27,27,std::cos(Angle),std::sin(Angle)};
    }
    std::array<Box,2> Chairs{Chair(-87,-76,23),Chair(-84,75,1)};
    Box Door{511,360,9,161,1,0}, Fire{255,0,58,58,1,0};
    Box Bookcase{-110,340,22,60,1,0};
    bool DoorOpen=true;
    std::array<Point,4> Floors{{{-20,0},{-20,360},{340,360},{700,360}}};
    bool Walk(Point A,Point B) const
    {
        if (Crosses(Bookcase,A,B,42.) || !(Distance(A,B)<=800.)) return false;
        const int N=1+int(Distance(A,B)/10.);
        for (int I=0;I<=N;++I)
        {
            const auto F=double(I)/N;
            const Point P{std::lerp(A.X,B.X,F),std::lerp(A.Y,B.Y,F)};
            if (std::none_of(Floors.begin(),Floors.end(),[&](Point Tile)
                { return std::abs(P.X-Tile.X)<=180. && std::abs(P.Y-Tile.Y)<=180.; })) return false;
        }
        return true;
    }
    Access Paths(const Links<Guid>& Binding) const
    {
        if (!Matches(Binding)) return {};
        const Corner Room{Door,Table.Frame,Fire,Chairs,{},42.,85.,DoorOpen};
        return Inspect(Room,[&](Point A,Point B){return Walk(A,B);},[](int,Point){return true;});
    }
    bool EditAllowed=true,Visible=true,Sweep=true;
    Shape Curtain{6,55,110,10,false,true};
    bool Matches(const Links<Guid>& Links) const { return Links==L && ToGuid(H.World)==Links.World; }
    bool Resolve(Guid Base,Byte Socket,Surface& S) const
    {
        if (Base==L.Table && Socket==0) S=Table;
        else if (Base==Shelf && Socket==1) S={Bookcase,60.5,41.};
        else if (Base==L.Window && Socket==1)
            S={{H.Window.At.X+36,0,16,101,-1,0},97.5,100};
        else if (Base==L.Window && Socket==2)
            S={{H.Window.At.X+16,0,9,98,-1,0},222.,122.,Mount::Rod};
        else return false;
        return true;
    }
    bool Measure(ItemId Item,Shape& D) const
    {
        switch (Item)
        {
        case 11: D={12,9,3,0,true}; break;  // book on the table
        case 12: D={5,8,38}; break;         // tall album
        case 13: if (!Visible) return false; D=Curtain; break;
        case 14: D={9,9,22}; break;         // pot
        case 15: D={13,11,3,0,true}; break;
        case 16: D={12,10,4,0,true}; break;
        case 17: D={11,9,2,0,true}; break;
        case 18: D={5,13,33}; break;        // frame
        case 19: D={4,4,15}; break;         // candle
        default: return false;
        }
        return true;
    }
    bool MayEdit(const Arrangement&,const Setting&) const { return EditAllowed; }
    bool Clear(const Setting&,const Placed&) const { return Sweep; }
};

#ifdef HEARTH_ECHOES
#include "WorkingMill.inl"
#endif

Arrangement Furnish(View& V)
{
    Arrangement A{L};
    auto Place=[&](Setting P){ assert(Edit(A,P,V,A).Ready()); };
    Place({11,0,L.Table,0,Mount::Top,{-39,-18},3.25});
    Place({12,0,L.Table,0,Mount::Top,{31,15},-4.});
    Place({13,0,L.Window,2,Mount::Rod,{0,3.25},-1.5,16});
    Place({14,0,L.Window,1,Mount::Top,{0,-66}});
    Place({15,0,L.Window,1,Mount::Top,{0,-20},1.});
    Place({16,15,L.Window,1,Mount::Top,{0,-20},-1.});
    Place({17,16,L.Window,1,Mount::Top,{0,-20},1.});
    Place({18,0,L.Window,1,Mount::Top,{0,18},2.});
    Place({19,0,L.Window,1,Mount::Top,{0,60},21.});
    return A;
}

void Move(View& V,Arrangement& A)
{
    const auto Original=A;
    Display Initial{};
    assert(Arrange(A,V,Initial).Ready());
    assert(Initial[6].Top==106.5 && Initial[2].Top==222.);
    V.EditAllowed=false;
    auto Draw=A.Items[2];
    Draw.Draw=100;
    assert(Edit(A,Draw,V,A).Why==Fit::Protected && A==Original);
    V.EditAllowed=true;
    assert(Edit(A,Draw,V,A).Ready());
    Display Preview{};
    assert(Arrange(A,V,Preview).Ready() && Preview[2].Foot.HalfY==10.);
    assert(Edit(A,Original.Items[2],V,A).Ready() && A==Original);
    auto Over=A.Items[1];
    Over.At=A.Items[0].At;
    assert(Edit(A,Over,V,A).Why==Fit::Overlap && A==Original);
    Over.At={61,0};
    assert(Edit(A,Over,V,A).Why==Fit::Edge && A==Original);
    V.Sweep=false;
    assert(Arrange(A,V,Preview).Why==Fit::Sweep);
    V.Sweep=true;
    // A quarter turn leaves only 22 cm at the second chair. Reject it
    // before changing even a single attachment. A half turn keeps access.
    V.Table={{27,11,62,40,0,1},72,90};
    assert(V.Paths(L).Why==Obstacle::Seat && Arrange(A,V,Initial).Why==Fit::Passage);
    V.Table={{27,11,62,40,-1,0},72,29};
    assert(V.Paths(L).Ready());
    const auto Failed=Arrange(A,V,Initial);
    assert(Failed.Why==Fit::Tall && Failed.Item==12 && A==Original);
    assert(Initial[0].Foot.X==-13 && Initial[0].Foot.Y==-18);
    Setting Alternate{12,0,Shelf,1,Mount::Top,{},-4.};
    assert(Edit(A,Alternate,V,A).Ready());
    assert(Arrange(A,V,Preview).Ready());
    assert(Preview[0].Foot.X==66 && Preview[0].Foot.Y==29 && Preview[0].Bottom==72.);
    assert(Preview[1].Bottom==60.5 && A.Items[1].Item==12 && A.Count==9);
    V.H.Window.At.X-=20.;
    assert(Arrange(A,V,Preview).Ready());
    assert(Preview[2].Foot.X==Initial[2].Foot.X-20. && Preview[8].Foot.X==Initial[8].Foot.X-20.);
}

void Negative(View V,const Arrangement& A,const Record& Bytes)
{
    Arrangement Held=A;
    auto Bad=A;
    Bad.Items[6].Under=Bad.Items[6].Item;
    Record Copy{};
    assert(!Encode(Bad,Copy));
    Bad=A;
    Bad.Items[8].Item=Bad.Items[0].Item;
    assert(!Encode(Bad,Copy));
    Copy=Bytes;
    Copy[0]=0;
    assert(!Restore(Copy,L,V,Held).Ready());
    Copy=Bytes;
    Copy.back()=1;
    assert(!Restore(Copy,L,V,Held).Ready());
    assert(!Restore(std::span(Bytes).first(RecordSize-1),L,V,Held).Ready());
    auto Other=L;
    Other.World[3]++;
    assert(!Restore(Bytes,Other,V,Held).Ready());
    // A closed door defers the return. Opening it retries the same
    // bytes without taking ownership of the door or erasing the setting.
    V.DoorOpen=false;
    Arrangement Pending{};
    assert(Restore(Bytes,L,V,Pending).Why==Fit::Passage && Pending==Arrangement{});
    V.DoorOpen=true;
    assert(Restore(Bytes,L,V,Pending).Ready() && Pending==A);
    const auto Safe=V.Table;
    V.Table.Frame={27,11,62,40,0,1};
    assert(Restore(Bytes,L,V,Held).Why==Fit::Passage && Held==A);
    V.Table=Safe;
    V.Visible=false;
    assert(Restore(Bytes,L,V,Held).Why==Fit::Missing && Held==A);
}

#ifdef HEARTH_CONTINUUM
// Encode synthetic HomeSave v1 bytes in the fixture only. Use Continuum's
// real reader to recover the chair transforms in another process.
namespace C=Continuum;
C::Buffer HomeSample()
{
    C::Writer W;
    W.Put(0x01014d48,4);
    W.Id(L.World);
    W.Put(11,1);
    auto Put=[&](Guid Id,Byte Kind,double X,double Y,Byte Turn,Byte Active,
                 Guid Base={},Byte Socket=0,double Z=0.)
    {
        W.Id(Id); W.Id({21}); W.Id(Base);
        for (double D:{X,Y,Z}) W.Put(std::bit_cast<ItemId>(D));
        for (Byte B:{Kind,Turn,Socket,Active,Byte{}}) W.Put(B,1);
    };
    Put(L.Chairs[0],20,-87.,-76.,23,0,{31});
    Put(L.Chairs[1],20,-84.,75.,1,0,{31});
    Put(L.Table,4,27.,11.,12,0,{31});
    Put(L.Window,9,-191.,0.,12,0,{31},2);
    Put(L.Fire,1,255.,0.,0,1,{},0,-18.);
    Put(L.Door,7,511.,360.,0,1,{33});
    Put({31},6,-20.,0.,0,0);
    Put({32},6,-20.,360.,0,0);
    Put({33},6,340.,360.,0,0);
    Put(Shelf,22,-110.,340.,0,0,{32});
    Put({34},6,700.,360.,0,0);
    W.Put(C::Checksum(W.Data),4);
    return W.Data;
}

void ReadHome(std::ifstream& Input,View& V,Trial::House& H)
{
    C::Mark Mark;
    Mark.Land.World=L.World;
    Mark.Homes.resize(HomePhysics::HeaderBytes+11*HomePhysics::PieceBytes);
    assert(Input.read(reinterpret_cast<char*>(Mark.Homes.data()),Mark.Homes.size()));
    std::vector<C::Piece> Pieces;
    assert(C::ReadHomes(Mark,Pieces)==C::Result::Ready && Pieces.size()==11);
    assert(Pieces[0].Id==L.Chairs[0] && Pieces[0].At[0]==-87. && Pieces[0].Turn==23);
    assert(Pieces[1].Id==L.Chairs[1] && Pieces[1].At[1]==75. && Pieces[1].Turn==1);
    assert(Pieces[2].Id==L.Table && Pieces[2].Turn==12 && Pieces[3].Id==L.Window);
    for (int I=0;I<2;++I)
        V.Chairs[I]=View::Chair(Pieces[I].At[0],Pieces[I].At[1],Pieces[I].Turn);
    assert(Pieces[4].Id==L.Fire && Pieces[5].Id==L.Door && Pieces[5].Active);
    V.Fire={Pieces[4].At[0],Pieces[4].At[1],58,58,1,0};
    V.Door={Pieces[5].At[0],Pieces[5].At[1],9,161,1,0};
    V.DoorOpen=Pieces[5].Active!=0;
    V.Table.Frame={Pieces[2].At[0],Pieces[2].At[1],62,40,-1,0};
    assert(Pieces[4].Kind==1 && Pieces[5].Kind==7 && Pieces[9].Id==Shelf && Pieces[9].Base==Guid{32});
    V.Bookcase.X=Pieces[9].At[0];
    V.Bookcase.Y=Pieces[9].At[1];
    for (int I=0;I<4;++I)
    {
        const auto& P=Pieces[I==3 ? 10 : 6+I];
        assert(P.Kind==6 && P.At[2]==0.);
        V.Floors[I]={P.At[0],P.At[1]};
    }
    auto Key=[](Guid G){ return Trial::Key{G[0],G[1],G[2],G[3]}; };
    H.Saved.World=Key(Mark.Land.World);
    const int Index[]={5,2,3,4,0,1};
    for (int I=0;I<6;++I)
    {
        const auto& P=Pieces[Index[I]];
        auto& Value=H.Saved.Pieces[I];
        Value={Key(P.Id),Value.Kind,{P.At[0],P.At[1],P.At[2]},P.Turn,bool(P.Active),Key(P.Builder)};
    }
    assert(V.Paths(L).Ready());
    V.H.Window.At.X=Pieces[3].At[0];
    Mark.Homes.back()^=1;
    assert(C::ReadHomes(Mark,Pieces)==C::Result::Damaged);
}

struct Passage
{
    Trial::House& H;
    View& V;
    double RadiusCm() const { return 42.; }
    double ReachCm() const { return 85.; }
    bool Walk(Point P,Point Q,Trial::Key) const { return V.Walk(P,Q); }
    bool Hand(int,Box,Point) const { return true; }
    Access CheckSeat(const Links<Trial::Key>& Room,const Trial::Target& T)
    { return Approach<Trial::Kind>(H,Room,T,Trial::Vec{},Trial::Bounds,*this); }
};

#ifdef HEARTH_FELLOWSHIP
#include "Visitors.inl"
#endif

// The host and guest reopen the same copy in separate portable processes.
// Recheck the two orders of arrival and departure against those exact pieces.
void ComeBack(Trial::House& H,View& V,const Arrangement& A,bool GuestFirst)
{
    Passage Live{H,V};
    auto Room=Trial::Mill;
    Room.World=H.Saved.World;
    Room.Window=H.Saved.Pieces[2].Id;
    assert(RecordLinks(Room)==A.Room && H.Uses.empty());
    Trial::Builder First{H,GuestFirst ? 12 : 11,Room.Chairs[GuestFirst ? 1 : 0]};
    Trial::Builder Second{H,GuestFirst ? 11 : 12,Room.Chairs[GuestFirst ? 0 : 1]};
    Seats One{First,Room,Live},Two{Second,Room,Live};
    auto Use=[](auto& Actor)
    { return Actor.Interact(Actor.Inspect()).Outcome==EHomeOutcome::Accepted; };
    assert(One.Inspect().Verb==EHomeVerb::Sit && Two.Inspect().Verb==EHomeVerb::Sit);
    const auto Porch=V.Floors[3];
    V.Floors[3]=V.Floors[2];
    assert(!Use(One) && !Use(Two) && H.Uses.empty());
    V.Floors[3]=Porch;
    assert(Use(One) && Use(Two) && H.Uses.size()==2);
    H.Saved.Pieces[0].Active=V.DoorOpen=false;
    ++H.Saved.Serial;
    assert(Use(One) && H.Uses.size()==1 && H.Uses[0].Player==Second.Player);
    assert(!Use(One) && H.Uses.size()==1);
    H.Saved.Pieces[0].Active=V.DoorOpen=true;
    ++H.Saved.Serial;
    assert(Use(Two) && H.Uses.empty() && V.Paths(A.Room).Ready());
    std::puts("Revisit PASS | restored chairs, missing porch denied, fresh claims, stand through door closure");
}
#endif

#ifdef HEARTH_TAILOR
void Hang(View& V,const Arrangement& A)
{
    // Identity and material provenance are fixture inputs. Exercise the
    // real measurement, mount, fold, motion and disclosure boundaries.
    Tailor::Tag Label;
    Label.Shape.Product=Tailor::Use::Curtain;
    Label.Shape.Width=1300;
    Label.Shape.Length=1100;
    Label.Made={13,113};
    Label.Hung={Tailor::Words(Mill.Site),Tailor::Words(Mill.Window),{10},true};
    Tailor::Rod Rail{{10},1100,1220,-16,0,222};
    auto Result=Tailor::Hang(Label,Mill,V.H,9,Rail,true,2.,false);
    assert(Result && !Tailor::Hang(Label,Mill,V.H,9,Rail,false,2.,false));
    V.Curtain=CurtainSize(*Result,6.,20.);
    Display D;
    Panel Moving,Still;
    assert(Arrange(A,V,D).Ready() && Weave(*Result,Label,Mill,V.H,A.Items[2],D[2],Moving));
    auto Reduced=Tailor::Hang(Label,Mill,V.H,9,Rail,true,2.,true);
    assert(Reduced && Weave(*Reduced,Label,Mill,V.H,A.Items[2],D[2],Still));
    assert(Moving.Samples.front().X==Still.Samples.front().X && Moving.Samples.front().U==1. &&
        Still.Samples.back().Z==112.);
    assert(std::abs(Moving.Samples.back().X-Still.Samples.back().X)>2.7);
    assert(Still.Current(Mill,V.H,A.Items[2]));
    auto Moved=V.H;
    Moved.Window.At.Y+=10.;
    ++Moved.Serial;
    assert(!Still.Current(Mill,Moved,A.Items[2]));
    assert(!Weave(*Reduced,Label,Mill,Moved,A.Items[2],D[2],Still));
    auto Shifted=A.Items[2];
    ++Shifted.Draw;
    assert(!Still.Current(Mill,V.H,Shifted));
    assert(Still.Current(Mill,V.H,A.Items[2]));
    Rail.Anchor.A++;
    assert(!Tailor::Hang(Label,Mill,V.H,9,Rail,true,0.,false));
}
#endif
}

int main(int Count,char** Args)
{
    View V;
    Record Bytes{};
    if (Count==1)
    {
        auto A=Furnish(V);
        Move(V,A);
        assert(Encode(A,Bytes));
        Negative(V,A,Bytes);
        std::ofstream Copy("private.bin",std::ios::binary);
        assert(Copy.write(reinterpret_cast<const char*>(Bytes.data()),Bytes.size()));
#ifdef HEARTH_CONTINUUM
        const auto Homes=HomeSample();
        assert(Copy.write(reinterpret_cast<const char*>(Homes.data()),Homes.size()));
#endif
        std::printf("Move PASS | book (-13,-18) -> (66,29) cm, 38 cm album refused under 29 cm, 9 items, %zu bytes\n",Bytes.size());
        return 0;
    }
    assert(Count==2);
#ifdef HEARTH_FELLOWSHIP
    if (std::string_view(Args[1])=="observe") { Observe(); return 0; }
#endif
    std::ifstream Copy("private.bin",std::ios::binary);
    assert(Copy.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size()));
#ifdef HEARTH_CONTINUUM
    Trial::House H;
    ReadHome(Copy,V,H);
#else
    V.Table.Frame={27,11,62,40,-1,0};
    V.H.Window.At.X=-191.;
    std::puts("Continuum NOT RUN | fixture supplies support poses");
#endif
    assert(Copy.peek()==EOF);
    V.Table.Clearance=29.;
    V.EditAllowed=std::string_view(Args[1])=="host";
    Arrangement A;
    Display D;
    assert(Restore(Bytes,L,V,A).Ready() && Arrange(A,V,D).Ready());
    assert(A.Count==9 && A.Items[2].Draw==16 && A.Items[2].Angle==-1.5);
    assert(D[0].Foot.X==66. && D[0].Foot.Y==29. && D[1].Bottom==60.5 && D[6].Top==106.5);
#ifdef HEARTH_CONTINUUM
#ifdef HEARTH_FELLOWSHIP
    if (std::string_view(Args[1])=="publish") { Publish(H,V,A); return 0; }
#endif
    std::puts("Continuum PASS | synthetic HomeSave projection and damaged copy");
    ComeBack(H,V,A,!V.EditAllowed);
#endif
#ifdef HEARTH_ECHOES
    WorkingMill(V,A);
#endif
    Record RoundTrip{};
    assert(Encode(A,RoundTrip) && RoundTrip==Bytes);
    if (!V.EditAllowed) assert(Edit(A,A.Items[2],V,A).Why==Fit::Protected);
#ifdef HEARTH_TAILOR
    Hang(V,A);
    std::puts("Tailor PASS | rod, folds, full window identity, visibility and reduced motion");
#else
    std::puts("Tailor NOT RUN | fixture supplies drop");
#endif
    std::printf("Fresh %s fixture PASS | exact bytes, cloth %.2f degrees, gather %u%%\n",
        Args[1],A.Items[2].Angle,unsigned(A.Items[2].Draw));
}
