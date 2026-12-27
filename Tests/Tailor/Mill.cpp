#include "Tailor/Return.h"
#include "Tailor/FittingInput.h"
#include <fstream>
#include <string>
#ifdef TAILOR_NEIGHBORS
#include "Keystone/Definitions.h"
#include "Hearth/Curtain.h"
#include "Hearth/ArrangementRecord.h"
#endif
#include <cassert>
#include <cstdio>

namespace MillTrial
{
using namespace Tailor;
namespace QM=Quartermaster;

void Geometry()
{
    Pattern P;
    P.Lined=P.Pockets=true;
    Pattern Invalid;
    Invalid.Product=Use::Curtain;
    Invalid.Armhole=-1;
    assert(Cut(Invalid,1500,1800).Error==Problem::Seam);
    const auto Full=Cut(P,1500,4600);
    assert(Full.Error==Problem::None && Full.Count==12 && Full.At==Part::Back);
    assert(Full.Sewn+Full.Usable+Full.Waste==6900000);
    assert(Cut(P,1500,4000).Error==Problem::Yardage);
    assert(Cut(P,880,10000).Error==Problem::Width);
    P.Down=Grain::WeftDown;
    assert(Cut(P,1500,4600).Error==Problem::GrainDirection);
    P.Down=Grain::WarpDown;
    ++P.Width;
    assert(Cut(P,1500,4600).Error==Problem::Seam);
}
// The mill, bench permission, canonical map, material estimates, body
// dimensions and neighboring player sessions are explicit test fixtures.
constexpr Fabric Canvas{80,1,300,20,45,600,1100};
constexpr Bath Indigo{81,802,12000000,3000000,0x31587a,750};
constexpr Bath Madder{81,803,8000000,3000000,0x953c24,800};
constexpr Mount Mill{{2},{5},{9},true};
constexpr Rod Rail{{9},1100,1500,12,0,211};
constexpr Key World=71;
Quote Order(bool Curtain)
{
    Pattern P;
    P.Pockets=!Curtain;
    if (Curtain)
    {
        P.Product=Use::Curtain;
        P.Down=Grain::WeftDown;
        P.Width=1300; P.Length=1350;
    }
    const Key N=Curtain ? 1 : 0;
    return {{P,Curtain ? Madder : Indigo},{{11+N,111+N},Canvas,1500,Curtain ? 1600 : 2400},
        {21+N,121+N},World,51,1+N,52,1+N,600+N,90+N,Curtain ? Mill : Mount{},Curtain ? Rail : Rod{},N};
}
struct MillBench
{
    QM::MemberStack Stock{World,51,1,80,2}, Dyes{World,52,1,81,2};
    std::vector<QM::ItemHistory> Archive;
    int Writes=0;
    Tag Jacket{},Curtain{};
    MillBench()
    {
        for (auto* Stack:{&Stock,&Dyes})
            for (int I=0; I<2; ++I)
            {
                const Key Item=(Stack==&Stock ? 11 : 21)+I;
                Stack->Members[I].Ref={Item,Item+100};
                Archive.push_back({World,Item+100,Item,Stack->Material,1,7,Item+300,99});
            }
    }

    Problem Make(Quote Q,bool Interrupt=false,bool Allowed=true,bool Collision=false,Problem Fit=Problem::None,bool ClothAccess=true,bool DyeAccess=true,const Quote* SeenQuote=nullptr)
    {
        const bool IsDrop=Q.Style.Shape.Product==Use::Curtain;
        const Key Base=IsDrop ? 60 : 30;
        const auto L=Cut(Q.Style.Shape,Q.Source.Width,Q.Source.Length);
        std::array<Ref,12> Ids{};
        for (int I=0;I<L.Returned;++I) Ids[I]={Base+2+I,Base+102+I};
        if (Collision) Ids[0]=Q.Source.Id;
        const Bench B{Stock,Dyes,Archive,{Allowed,true,true,true,true},
            {World,Base+100,Base,Key(Writes+2),7,99},{Ids.data(),std::size_t(L.Returned)},ClothAccess,DyeAccess};
        const auto Mounting=IsDrop ? Mill : Mount{};
        if (IsDrop) Fit=Measure(Q.Style.Shape,Mounting,Rail);
        return Confirm(SeenQuote ? *SeenQuote : Q,Q,B,Fit,[&](const Quote& Seen,const Result& R)
        {
            if (Interrupt) return false;
            const auto& H=R.Craft.History;
            const auto T=Label(Seen,{H.Item,H.History});
            assert(Matches(T,Seen,H));
            auto Trace=QM::TraceOrigins(H,Archive,true);
            assert(Trace.Status==QM::HistoryStatus::Complete && Trace.Count==2);
            assert(R.BoundUg+R.SpentBathUg==Seen.Style.Color.SolidsUg);
            assert(R.DryUg+R.OffcutUg+R.WasteUg==Key(1500)*Seen.Source.Length*300);
            auto Remaining=R.Craft.Remaining[0];
            for (int I=0; I<L.Returned; ++I)
            {
                const auto Piece=R.Remnant(I);
                assert(Piece.Cloth==Canvas && Piece.Width>=100 && Piece.Length>=100);
                assert(R.Scraps[I].Parents[0]==Seen.Source.Id && R.Scraps[I].Count==1);
                assert(QM::PickMembers(Remaining,{&Piece.Id.Item,1},true).Items[0]==Piece.Id);
            }
            assert(QM::ValidMemberStack(Remaining));
            // Atomic owner stand-in. Nothing above this point mutates custody.
            Stock=Remaining; Dyes=R.Craft.Remaining[1];
            Archive.push_back(H);
            Archive.insert(Archive.end(),R.Scraps.begin(),R.Scraps.begin()+L.Returned);
            (IsDrop ? Curtain : Jacket)=T;
            ++Writes;
            std::printf("%s panels=%d sewn=%llu offcuts=%d usable=%llu waste=%llu mm2 dye=%llu+%llu ug\n",
                IsDrop ? "curtain" : "jacket",L.Count,L.Sewn,L.Returned,L.Usable,L.Waste,R.BoundUg,R.SpentBathUg);
            return true;
        });
    }
};

void Interactions()
{
    struct Pad
    {
        int Current;
        int BoundKey(int Logical) const { return Logical==10 ? Current : Logical; }
    } Player{20};
    assert(ComparePressed(Player,10,20,true,false));
    Player.Current=24;
    assert(!ComparePressed(Player,10,20,true,false) && ComparePressed(Player,10,24,true,false));
    assert(!ComparePressed(Player,10,24,false,false) && !ComparePressed(Player,10,24,true,true));
    SwatchKeys Keys;
    const auto First=Keys.Resolve(Action::Dye,Indigo.Lot);
    const auto Other=Keys.Resolve(Action::Dye,Indigo.Lot+(1ull<<32));
    assert(First && Other && First!=Other && Keys.Resolve(Action::Dye,Indigo.Lot)==First);
    WayfinderII::FitFocus Focus{*First};
    Focus.Offer(0,*Other,true,true);
    Focus.Offer(1,*First,false,true);
    assert(Focus.Best==1);

    MillBench M;
    const auto Q=Order(false);
    TryOn D{Q.Style};
    const auto Stock=M.Stock, Dyes=M.Dyes;
    bool Visible=true, Interrupt=true, OnScreen=false;
    int Calls=0;
    auto Press=[&](Action A,Key Painted=2,bool Repeat=false)
    {
        return Activate(D,A,Madder,Q,Advice::Ready,2,Painted,Repeat,[&](const TryOn& Next)
        {
            OnScreen=Visible && Next.Open && !Next.Original;
            return Visible;
        },[&](const Quote& Request){ ++Calls; return M.Make(Request,Interrupt); });
    };
    assert(Press(Action::Dye)==Problem::None && OnScreen);
    assert(Press(Action::Confirm)==Problem::Fit); // quote predates dye change
    assert(Press(Action::DepthNext)==Problem::None && D.Choice.Color==Madder);
    assert(Press(Action::Compare)==Problem::None && !OnScreen);
    assert(Press(Action::Confirm)==Problem::Fit);
    assert(Press(Action::Cancel)==Problem::None && !OnScreen && !D.Open);
    assert(Press(Action::Confirm)==Problem::Changed);
    D=TryOn{Q.Style};
    Visible=false;
    assert(!CanCut(D,Q.Source,Advice::Ready,false) && Press(Action::Confirm)==Problem::Fit);
    Visible=true;
    assert(Press(Action::Confirm,1)==Problem::Changed && Press(Action::Confirm,2,true)==Problem::Changed);
    assert(!Calls && Press(Action::Confirm)==Problem::Changed);
    assert(D.Open && M.Stock==Stock && M.Dyes==Dyes && !M.Writes);
    Interrupt=false;
    assert(Press(Action::Confirm)==Problem::None && !D.Open && !OnScreen);
    assert(Press(Action::Confirm)==Problem::Changed && M.Writes==1 && Calls==2);
    puts("mapped input, focus, preview loss, cancel, stale layout, interrupted confirm and one debit passed");
}

void Fitting()
{
    TryOn D{Order(false).Style};
    assert(D.Change(Action::Dye,Madder) && D.Change(Action::Lining));
    const auto Edited=D.Choice;
    assert(D.Change(Action::Compare) && D.Original && D.Change(Action::Compare));
    for (int N=0; N<3; ++N) assert(D.Change(Action::DepthNext));
    assert(D.Page==Depth::Simple && D.Choice==Edited);
    assert(D.Change(Action::Shorter) && D.Change(Action::Undo) && D.Choice==Edited);
    assert(D.Change(Action::Cancel) && D.Original && !D.Open && !D.Change(Action::Confirm));

    Identity::V1::FIds Look{};
    Look[Identity::TrailPack]=1;
    GearContact Gear;
    ExplorerDrape::Tunic Shirt;
    Gear.Shirt=&Shirt;
    for (int Size:{-1,0,1})
    {
        Pattern P=Edited.Shape;
        P.Width+=Size*50; P.Length+=Size*40; P.Sleeve+=Size*40;
        P.Armhole+=Size*15;
        Body B{980+Size*100,620+Size*40,P.Sleeve,320+Size*30,0,800+Size*40};
        Look[Identity::Coat]=1;
        assert(CheckFit(P,Canvas,B,Look,Gear)==Advice::TryRidge);
        Look[Identity::Coat]=0;
        for (int Frame=0;Frame<24;++Frame)
        {
            const float Yaw=Frame*.2617994f;
            const float Back=-14.f-Size-2.f*std::sin(Yaw);
            Shirt.Clear();
            Shirt.Include(Back,0,-18,true); Shirt.Finish();
            const float Swing=5.f*std::sin(Yaw);
            const ExplorerDrape::Frame::Arms Points{{{-1,-18,-6},{Swing,-21,-32},{Swing,-25,-50},
                {-1,18,-6},{-Swing,21,-32},{-Swing,25,-50}}};
            ExplorerDrape::Frame Sample;
            Sample.FitSleeves(Points,Points,1.f);
            Gear.Arms=Sample.Sleeves;
            Gear.Strap={Back+1,0,-18}; Gear.Outer={Back-3,0,-18};
            Gear.OuterApproved=true; Gear.UsingOuter=false; Gear.CapeRolled=false;
            Gear.Glider=Frame>=18;
            Gear.OuterWingClear=Gear.Glider;
            B.ChestExpansionMm=Frame>=6 && Frame<12 ? 36 : 12;
            B.FreeDropMm=P.Length+(Frame>=12 && Frame<18 ? 8 : 80);
            assert(CheckFit(P,Canvas,B,Look,Gear)==Advice::RollCape);
            Gear.CapeRolled=true;
            assert(CheckFit(P,Canvas,B,Look,Gear)==Advice::OuterStrap);
            Gear.UsingOuter=true;
            assert(CheckFit(P,Canvas,B,Look,Gear)==Advice::Ready);
            if (Gear.Glider)
            {
                Gear.OuterWingClear=false;
                Look[Identity::TrailPack]=0;
                assert(CheckFit(P,Canvas,B,Look,Gear)==Advice::FoldWing);
                Look[Identity::TrailPack]=1;
            }
            Gear.OuterApproved=false;
            assert(CheckFit(P,Canvas,B,Look,Gear)==Advice::StowPack);
        }
        B.FreeDropMm=P.Length-1;
        assert(CheckFit(P,Canvas,B,Look,Gear)==Advice::ShorterHem);
        B.ChestMm+=230;
        assert(CheckFit(P,Canvas,B,Look,Gear)==Advice::MoreEase);
    }
    puts("3 body grades x 24 posed samples, pack/wing routes, undo, compare and cancel passed");
}

struct Guid
{
    unsigned A{},B{},C{},D{};
    bool IsValid() const { return A!=0; }
    bool operator==(const Guid&) const = default;
};
struct Location { double X,Y,Z; };
struct Window
{
    Guid Id{5}, Builder{99};
    struct Rotation
    {
        bool Turned;
        Location Vector() const { return Turned ? Location{0,1,0} : Location{1,0,0}; }
    };
    Rotation Facing() const { return {Turn!=0}; }
    Location Local(Location P) const
    {
        return !Turn ? Location{P.X-At.X,P.Y-At.Y,P.Z-At.Z} : Location{P.Y-At.Y,At.X-P.X,P.Z-At.Z};
    }
    Location At{10,20,0};
    int Kind=4, Turn=0;
    Location Point(double X,double Y,double Z) const
    {
        return !Turn ? Location{At.X+X,At.Y+Y,At.Z+Z} : Location{At.X-Y,At.Y+X,At.Z+Z};
    }
};
struct Ledger
{
    Guid World{71};
    int Serial=1;
    Window Frame;
    const Window* Find(Guid G) const { return G==Guid{5} ? &Frame : nullptr; }
};

#ifdef TAILOR_NEIGHBORS
// Real Hearth edit, record, placement and curtain surface. The room owner
// supplies a fixture rod in the live window frame. Sewn identity is required.
struct RoomRead
{
    Hearth::Links<Hearth::Guid> Links;
    Key Item;
    const Drape& Cloth;
    const Window& Frame;
    bool Matches(const Hearth::Links<Hearth::Guid>& R) const { return R==Links; }
    bool Resolve(Hearth::Guid G,Hearth::Byte Socket,Hearth::Surface& S) const
    {
        if (G!=Links.Window || Socket!=9) return false;
        const auto Axis=Frame.Facing().Vector();
        const auto Here=Frame.Point(Rail.OutCm,Rail.CenterCm,Rail.HeightCm);
        S={{Here.X,Here.Y,14.,56.,Axis.X,Axis.Y},Here.Z,Rail.FreeDropMm/10.,Hearth::Mount::Rod};
        return true;
    }
    bool Measure(Key K,Hearth::Shape& D) const
    {
        D=Hearth::CurtainSize(Cloth,13.,18.);
        return K==Item;
    }
    bool Clear(const Hearth::Setting&,const Hearth::Placed&) const { return true; }
    bool MayEdit(const Hearth::Arrangement&,const Hearth::Setting&) const { return true; }
};
#endif

void WindowReturn(const Tag& T)
{
#ifdef TAILOR_NEIGHBORS
    Hearth::Links<Guid> Room{{71},{2},{3},{4},{5},{6},{{{7},{8}}}};
#else
    struct FixtureLinks
    {
        Guid World{71}, Site{2}, Window{5};
        bool Valid() const { return true; }
    } Room;
#endif
    Ledger House;
    const auto A=Hang(T,Room,House,4,Rail,true,0.,false);
    assert(A && A->ReverseFace && A->Shape.Down==Grain::WeftDown);
    const auto First=A->Point(House.Frame,.5,1.);
    assert(std::abs(First.X-22)<1e-6 && First.Z==76);
#ifdef TAILOR_NEIGHBORS
    const auto Links=Hearth::RecordLinks(Room);
    Hearth::Arrangement Before{Links}, Fitted;
    RoomRead Owner{Links,T.Made.Item,*A,House.Frame};
    const Hearth::Setting Drawn{T.Made.Item,0,Links.Window,9,Hearth::Mount::Rod,{},0.,50};
    assert(Hearth::Edit(Before,Drawn,Owner,Fitted).Ready());
    Hearth::Record Saved;
    assert(Hearth::Encode(Fitted,Saved));
#endif
    House.Frame.At={200,300,100};
    House.Frame.Turn=6;
    ++House.Serial;
    const auto Guest=Hang(T,Room,House,4,Rail,true,5.,false);
    assert(Guest);
    const auto Hem=Guest->Point(House.Frame,.5,1.);
    const auto Top=Guest->Point(House.Frame,.5,0.);
    assert(std::abs(Hem.Y-319)<1e-6 && Hem.Z==176 && std::abs(Top.Y-312)<1e-6);
#ifdef TAILOR_NEIGHBORS
    RoomRead Visitor{Links,T.Made.Item,*Guest,House.Frame};
    Hearth::Arrangement Rejoined;
    assert(Hearth::Restore(Saved,Links,Visitor,Rejoined).Ready() && Rejoined==Fitted);
    Hearth::Display Display;
    assert(Hearth::Arrange(Rejoined,Visitor,Display).Ready());
    Hearth::Panel Surface;
    assert(Hearth::Weave(*Guest,T,House.Frame,Rejoined.Items[0],Display[0],Surface));
    assert(Surface.front().U==1. && Surface.back().U==0.);
    assert(std::abs(Surface.back().X-19.)<.001 && std::abs(Surface.back().Z-76.)<.001);
    assert(std::abs(Surface.back().Y-Surface.front().Y-64.)<.001);
    auto Wrong=Drawn; Wrong.Item=T.Cloth.Item;
    assert(!Hearth::Weave(*Guest,T,House.Frame,Wrong,Display[0],Surface));
    puts("neighbor readback: Hearth edit, restore, 50% draw to 64 cm and reversed UV passed");
#endif
    const auto Still=Hang(T,Room,House,4,Rail,true,5.,true);
    assert(Still && Still->DeflectionCm==0);
    assert(!Hang(T,Room,House,4,Rail,false,5.,false));
    auto Small=Rail;
    Small.FreeDropMm=1200;
    assert(!Hang(T,Room,House,4,Small,true,5.,false));
    House.Frame.Kind=1;
    assert(!Hang(T,Room,House,4,Rail,true,5.,false));
    puts("guest projection, moved + turned window, 7 cm breeze, motion reduction and access checks passed");
}
void Outbound(const char* Path)
{
    Geometry();
    Interactions();
#ifdef TAILOR_NEIGHBORS
    using Pin=Keystone::Pin;
#else
    struct Pin { std::string_view Id; Key Revision; bool operator==(const Pin&) const = default; };
#endif
    const Pin Approved{"fixture.canvas",1};
    assert(ResolveFabric(Approved,Approved,Canvas)==Canvas);
    assert(!ResolveFabric(Pin{"fixture.canvas",2},Approved,Canvas));
    auto Loft=Describe(Canvas,Grain::WarpDown,6000000,500);
    assert(Loft && Loft->DryUg==1800000000 && Loft->WetUg==2700000000);
    assert(Describe(Canvas,Grain::WeftDown,4800000,0)->DryUg==1440000000);
    assert(Describe(Canvas,Grain::WeftDown,4800000,0)->DownStretchPermille==Loft->AcrossStretchPermille);
    assert(!Describe(Canvas,Grain::WarpDown,1,601));

    MillBench M;
    const auto Stock=M.Stock, Dyes=M.Dyes;
    const auto J=Order(false), C=Order(true);
    Fitting();
    assert(M.Make(J,true)==Problem::Changed);
    auto Bad=J;
    Bad.Source.Length=2200;
    assert(M.Make(Bad)==Problem::Yardage);
    Bad=J; Bad.Style.Color.CapacityMm2=100;
    assert(M.Make(Bad)==Problem::Dye);
    assert(M.Make(J,false,false)==Problem::Access);
    assert(M.Make(J,false,true,true)==Problem::Stock);
    assert(M.Make(J,false,true,false,Problem::Fit)==Problem::Fit);
    assert(M.Make(J,false,true,false,Problem::None,true,false)==Problem::Access);
    assert(M.Make(J,false,true,false,Problem::None,false,true)==Problem::Access);
    M.Stock.Members[0].Reserved=true;
    assert(M.Make(J)==Problem::Access);
    M.Stock.Members[0].Reserved=false;
    assert(M.Stock==Stock && M.Dyes==Dyes && !M.Writes);
    assert(M.Make(J)==Problem::None && M.Writes==1);
    assert(M.Make(J)==Problem::Changed);
    Bad=C; Bad.Source=J.Source;
    assert(M.Make(Bad)==Problem::Access);
    Bad=C; Bad.Target.ReverseFace=false;
    assert(M.Make(C,false,true,false,Problem::None,true,true,&Bad)==Problem::Changed);
    Bad=C; ++Bad.SupportRevision;
    assert(M.Make(C,false,true,false,Problem::None,true,true,&Bad)==Problem::Changed);
    assert(M.Make(C)==Problem::None && M.Writes==2);
    assert(M.Jacket.Cloth!=M.Curtain.Cloth && M.Stock.Count==5 && M.Dyes.Count==0);
    std::ofstream Out(Path,std::ios::binary);
    auto Put=[&](const auto& Bytes){ Out.write(reinterpret_cast<const char*>(Bytes.data()),Bytes.size()); };
    Put(Encode(M.Jacket)); Put(Encode(M.Curtain));
    Put(QM::EncodeMemberStack(M.Stock)); Put(QM::EncodeMemberStack(M.Dyes));
    for (const auto& H:M.Archive) Put(QM::EncodeItemHistory(H));
    Out.close();
    assert(Out.good());
    puts("interruption, reserved, replay, insufficient, reuse and two independent cuts passed");
}

void Inbound(const char* Path)
{
    std::ifstream In(Path,std::ios::binary);
    auto Get=[&](auto& Bytes)
    {
        In.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size());
        assert(In.good());
    };
    TagBytes A,B; Get(A); Get(B);
    QM::MemberStackRecord Members;
    QM::MemberStack Stock,Dyes;
    Get(Members); assert(QM::DecodeMemberStack(Members,World,Stock) && Stock.Count==5);
    Get(Members); assert(QM::DecodeMemberStack(Members,World,Dyes) && !Dyes.Count);
    std::array<QM::ItemHistory,11> Archive{};
    for (auto& H:Archive)
    {
        QM::ItemHistoryRecord Bytes; Get(Bytes);
        assert(QM::DecodeItemHistory(Bytes,World,H));
    }
    assert(In.peek()==std::char_traits<char>::eof());
    const auto& J=Archive[4];
    const auto& C=Archive[9];
    const auto Jacket=Restore(A,World,Order(false),J,{});
    const auto Curtain=Restore(B,World,Order(true),C,Mill);
    assert(Jacket && Curtain && Jacket->Rgb==Indigo.Rgb && Curtain->Rgb==Madder.Rgb);
    assert(QM::TraceOrigins(J,Archive,true).Count==2 && QM::TraceOrigins(C,Archive,true).Count==2);
    assert(!Restore(B,World+1,Order(true),C,Mill));
    assert(!Restore(B,World,Order(true),J,Mill));
    assert(!Restore(B,World,Order(true),C,{}));
    for (std::size_t I=0;I<B.size();++I)
    {
        auto Corrupt=B; Corrupt[I]^=1;
        assert(!Restore(Corrupt,World,Order(true),C,Mill));
    }
    auto Shuffled=Archive;
    std::reverse(Shuffled.begin(),Shuffled.end());
    Key Usable=0;
    for (std::size_t I=0;I<Stock.Count;++I)
    {
        const auto Id=Stock.Members[I].Ref;
        const auto A1=Offcut(*Jacket,Order(false),J,Shuffled,Id);
        const auto B1=Offcut(*Curtain,Order(true),C,Shuffled,Id);
        assert(bool(A1)!=bool(B1));
        const auto& Piece=A1 ? *A1 : *B1;
        Usable+=Key(Piece.Width)*Piece.Length;
    }
    assert(Usable==2364528);
    auto Scraps=Offcut(*Jacket,Order(false),J,Archive,Stock.Members[0].Ref);
    Pattern Small; Small.Product=Use::Curtain; Small.Width=480; Small.Length=550;
    assert(Scraps && Cut(Small,Scraps->Width,Scraps->Length).Error==Problem::None);
    assert(!Offcut(*Jacket,Order(false),J,std::span(Archive).first(8),Stock.Members[0].Ref));
    assert(!Offcut(*Jacket,Order(false),J,Archive,Jacket->Cloth));
    WindowReturn(*Curtain);
    puts("cold fixture return: 2 tags, 11 histories, 5 remnants, 176 corruptions rejected");
}

}

int main(int Argc,char** Argv)
{
    using namespace MillTrial;
    if (Argc!=3) return 2;
    if (std::string(Argv[1])=="make") Outbound(Argv[2]);
    else if (std::string(Argv[1])=="return") Inbound(Argv[2]);
    else return 2;
}
