// Specialist owner overlay, compiled by Check.py. No access to real slots.
#include "Fixture.h"
#include "Headway/JournalRecord.h"
#include "Works.h"
#include "Echoes/PinnedSite.h"
#include "Echoes/Observer.h"
#include "Echoes/RestoredBay.h"
#include "Artisan/BeamReceipt.h"
#include <limits>
#include "Headway/VisitingMill.h"
#include "Engineering/WaterDrive.h"

namespace C=Continuum;
namespace E=Echoes;
namespace H=Headway;
namespace Q=Quartermaster;
namespace fs=std::filesystem;
using C::Result;

static void Write(const char* File,C::Bytes B)
{
    REQUIRE(!fs::exists(File));
    std::ofstream Out(File,std::ios::binary);
    Out.write(reinterpret_cast<const char*>(B.data()),B.size());
    Out.close();
    REQUIRE(Out);
}

// Closed, dry scene analogue for the native query. Trace against the real
// kit envelopes, including the lintel, shaft and machinery. The target itself
// must be the first hit. The view cone here is a fixture, not a UE camera.
static bool Exposed(const E::Room& Kit,E::Point Eye,E::Trace Part,E::Point Q)
{
    const double Ahead=Q.X-Eye.X;
    if (Ahead<=0. || std::abs(Q.Y-Eye.Y)>Ahead || std::abs(Q.Z-Eye.Z)>.70*Ahead) return false;
    double First=2.;
    bool Found=false;
    const auto Hit=[&](E::Trace Id,E::Point Centre,E::Point Size)
    {
        double Enter=0.,Leave=1.;
        const auto Axis=[&](double A,double B,double C,double Width)
        {
            const double Lo=C-.5*Width,Hi=C+.5*Width;
            if (A==B) return A>=Lo && A<=Hi;
            const double L=(Lo-A)/(B-A),H=(Hi-A)/(B-A);
            Enter=std::max(Enter,std::min(L,H));
            Leave=std::min(Leave,std::max(L,H));
            return Enter<=Leave;
        };
        if (Axis(Eye.X,Q.X,Centre.X,Size.X) && Axis(Eye.Y,Q.Y,Centre.Y,Size.Y) &&
            Axis(Eye.Z,Q.Z,Centre.Z,Size.Z) && Enter<First)
        {
            First=Enter;
            Found=Id==Part && Leave>=1.;
        }
    };
    for (const auto& M : Kit.Pieces)
        if (M.Solid) Hit(M.Part,M.Centre,M.Size);
    Hit(E::Trace::Wheel,Kit.Axle,{.76,2.45,2.45});
    Hit(E::Trace::Gate,{Kit.Gate.X,Kit.Gate.Y,Kit.Gate.Z+.28},{1.2,.22,1.69});
    return Found;
}

static void Look(bool Returning,const E::Site& Pin,const E::Visit& State,const C::Identity& Land,C::Key Number)
{
    namespace F=Fellowship;
    const auto Kit=E::Interior(Pin,State);
    F::Descriptor Live{{Land.World,Land.Authored,Land.Terrain},Pin.Past.Bay.World,1,1,Fixture::Site.Rules,Number};
    REQUIRE(E::Digits(Land.World)=="0000002a0000002a0000002a0000002a" && Land.Terrain==300 && Land.Version==7);
    for (unsigned I : {1u,2u})
    {
        const char* File=I==1 ? "a.private" : "b.private";
        const std::string Profile(64,char('1'+I));
        // Local standalone scope uses a profile prefix. The visitor
        // experiment uses Headway's public actor binding and never sends
        // a local profile to the host. Core must admit a stable mapping.
        const bool Guest=I==2;
        const auto Address=H::AddressOf(Live.Land,100+I);
        const E::Audience Player{100+I,Guest ? Address.Observer : Profile.substr(0,32),
                                 Land.World,unsigned(Land.Authored),Land.Terrain};
        const H::Reader Who{{Profile,E::Digits(Land.World),Player.Observer,Land.Terrain,Player.Authored},true};
        REQUIRE(Address.Matches(Who.Owner)==Guest);
        const auto Data=Returning ? Fixture::ReadFile(File) : C::Buffer{};
        auto Book=H::Book::Open(Who,std::string(Data.begin(),Data.end()));
        REQUIRE(Book);
        const F::Link Link{Returning ? 2u : 1u,1,Player.Actor};
        F::Visit Session(Link.Incarnation,Link.Actor);
        F::Grant Policy{Live.World,Link.Actor,Live.Rules,Pin.Past.Bay.Site,true,true};
        E::Observer Check{Session,Link,Live,Policy,Player};
        const double Y=Returning ? -1.18 : 0.;
        E::Perspective P{{I==1 ? -3.4 : -4.8,Y,I==1 ? 1.55 : 1.74},{1.,0.,0.},{-3.4,Y,1.}};
        const auto Read=[&](const E::Site& S)
        {
            REQUIRE(S==Pin);
            return E::Recognize(Kit.Axle,P,[&](E::Trace T,E::Point Q){return Exposed(Kit,P.Eye,T,Q);});
        };
        const auto Forbidden=[](const E::Site&)->std::optional<E::Trace>{REQUIRE(false);return {};};
        REQUIRE(!Check.Inspect(Pin,Forbidden));
        REQUIRE(Session.Begin(Link,Live,Policy,1,10)==F::Admission::Waiting);
        REQUIRE(Session.Finish(Link,Live,Live,Policy,2,true)==F::Admission::Ready);
        auto Stale=Check; ++Stale.From.Serial;
        REQUIRE(!Stale.Inspect(Pin,Forbidden));
        ++Live.Land.Terrain; REQUIRE(!Check.Inspect(Pin,Forbidden)); --Live.Land.Terrain;
        auto Foreign=Pin; ++Foreign.Terrain;
        REQUIRE(!Check.Inspect(Foreign,Forbidden));
        REQUIRE(!Check.Inspect(Pin,[&](const auto& S){Policy.Observe=false;return Read(S);}));
        REQUIRE(!Check.Inspect(Pin,Forbidden)); Policy.Observe=true;
        const auto Normal=P;
        P.Forward.X=-1.; REQUIRE(!Check.Inspect(Pin,Read)); P=Normal;
        P.Body.X=-17.; REQUIRE(!Check.Inspect(Pin,Read)); P=Normal;
        P.Eye.Z=std::numeric_limits<double>::quiet_NaN(); REQUIRE(!Check.Inspect(Pin,Read)); P=Normal;
        REQUIRE(!E::Recognize(Kit.Axle,P,[](auto,auto){return false;}));
        unsigned Samples=0;
        REQUIRE(!E::Recognize(Kit.Axle,P,[&](auto,auto){return ++Samples==1;}));
        REQUIRE(!E::Witness(Pin,Player,E::Trace::Paving));
        const auto DraftSight=Check.Inspect(Pin,Read);
        REQUIRE(DraftSight && DraftSight->Seen==(Returning ? E::Trace::Wall : E::Trace::Wheel));
        if (Returning)
            REQUIRE(!Exposed(Kit,P.Eye,E::Trace::Wheel,E::Faces(Kit.Axle)[0].A));
        const auto Target=Link;
        auto S=*DraftSight;
        const auto Dispatch=[&](const E::Observer& Current,F::Link Captured)
        {
            return Current.MayDeliver(Pin,S) && (!Guest ||
                H::MayDeliverMill(Pin.Past,S,Captured,Session,Current.From,Live,Policy));
        };
        auto See=[&]{
            return Book->Commit(Who,Book->Revision(),[&](H::Book& Draft){
                return Draft.Observe(S.EventId,H::ObservedMill{Pin.Past,S});
            },[&](H::Word Before,const std::string& Bytes){
                REQUIRE(!Returning && !Before);
                Write(File,{reinterpret_cast<const C::Byte*>(Bytes.data()),Bytes.size()});
                return true;
            });
        };
        REQUIRE(!S.Sequence && S.EventId.empty() && !S.Committed && !Check.MayDeliver(Pin,S) && !See());
        // The fixture stands in only for Core's durable event admission.
        S.EventId=E::JournalKey((Returning ? 920 : 900)+I);
        S.Sequence=(Returning ? 20 : 0)+I;
        REQUIRE(!Check.MayDeliver(Pin,S) && !See());
        S.Committed=true;
        Policy.Observe=false; REQUIRE(!Dispatch(Check,Target)); Policy.Observe=true;
        S.Visible=false; REQUIRE(!Check.MayDeliver(Pin,S) && !See()); S.Visible=true;
        S.Generation=unsigned(Land.Version); REQUIRE(!Check.MayDeliver(Pin,S) && !See()); S.Generation=Land.Terrain;
        S.Observer=std::string(32,char('1'+3-I)); REQUIRE(!Check.MayDeliver(Pin,S) && !See()); S.Observer=Player.Observer;
        REQUIRE(Dispatch(Check,Target) && See()!=Returning);
        if (Guest)
        {
            REQUIRE(!Dispatch(Check,Stale.From));
            REQUIRE(Session.End(Link,[](auto){}));
            REQUIRE(!Dispatch(Check,Target));
            const auto Next=Stale.From;
            REQUIRE(Session.Begin(Next,Live,Policy,3,15)==F::Admission::Waiting);
            REQUIRE(!Dispatch(Stale,Next));
            REQUIRE(Session.Finish(Next,Live,Live,Policy,4,true)==F::Admission::Ready);
            E::Observer Rejoined{Session,Next,Live,Policy,Player};
            REQUIRE(!Dispatch(Check,Target) && !Dispatch(Rejoined,Target));
            // A fresh sighting on the replacement visit has a new address
            // and event. It cannot create a second entry for the same site.
            const auto Again=Rejoined.Inspect(Pin,Read);
            REQUIRE(Again);
            S=*Again; S.Sequence=(Returning ? 30 : 10)+I;
            S.EventId=E::JournalKey((Returning ? 930 : 910)+I);
            S.Committed=true;
            REQUIRE(Dispatch(Rejoined,Next) && !See());
            REQUIRE(Session.End(Next,[](auto){}));
            REQUIRE(!Dispatch(Rejoined,Next));
        }
        else
        {
            S.EventId=E::JournalKey((Returning ? 930 : 910)+I); S.Sequence+=10;
            REQUIRE(Dispatch(Check,Target) && !See());
            REQUIRE(Session.End(Link,[](auto){}));
        }
        REQUIRE(Book->Observations().size()==1 && Book->Pages().empty());
        REQUIRE(Book->Revision()==1);
        if (Returning) REQUIRE(Book->Pack()==std::string(Data.begin(),Data.end()));
        REQUIRE(!Check.MayDeliver(Pin,S) && !Check.Inspect(Pin,Forbidden));
    }
    std::printf("PASS %s, two views, stale visitor delivery refused on reconnect, digest %u, one observation each\n",
        Returning ? "jamb occludes rim" : "rim through both openings",Land.Terrain);
}

// Core fixture extends only the test payload, retaining Architect's rack and
// claims intact. Never store personal observations in the world generation.
struct Host
{
    C::Buffer Original;
    Artisan::BeamReceipt Cut{};
    // The forward owner fixture uses the confirmed centred placement.
    // Reuse the original cut dimensions and the admitted Homestead datum.
    Architect::Survey Survey(const C::Repair& R) const
    {
        const auto& B=R.Site;
        const auto& W=Cut.Survey.Wood;
        return {B.World,B.Rules,B.Site,B.SiteVersion,B.Assembly,B.Slot,B.Neighbor,
            B.StockTile,B.SiteTile,B.Stack,B.StockOwner,B.Owner,B.Material,B.DefinitionVersion,
            Fixture::Fit.StockRevision,Fixture::Fit.SiteRevision,1,1,{R.Delivered.Item,R.Delivered.History},
            {int(Cut.Intent.Mark.Length),int(W.WidthMm),int(W.DepthMm)},
            {{},{},80,60,100,100},{{0,0,500},0},B.Socket,B.OpenSocket,B.Masonry,B.Left,B.Right};
    }
    E::Site Pin{};
    E::Receipt Coupling;
    Works::Batch Stock;
    Works::Outlet Water;
    bool Repaired=false;
    // Decode into a disposable staging target. A failed C::Open discards it.
    Host* Restored=nullptr;

    Result ReadMark(C::Bytes B,C::Mark& M) const {return Fixture::ReadMark(B,M);}
    Result ValidateCamp(C::Bytes Payload,const C::Repair& R,std::span<const C::Piece> Homes) const
    {
        if (!E::Willowbend.Matches(R.Site)) return Result::DifferentWorld;
        if (Cut.Survey.Origin!=R.Source || Cut.Product!=R.Shaped || Cut.Spare!=R.Offcut) return Result::Damaged;
        if (Original.empty())
        {
            Q::PackGraph Pack;
            if (Payload.size()<Q::PackGraphRecordSize ||
                !Q::DecodePackGraph(Payload.first(Q::PackGraphRecordSize),R.Site.World,Pack)) return Result::Damaged;
            const auto Beam=Q::FindPack(Pack,R.Delivered.Item);
            const auto Spare=Q::FindPack(Pack,R.Offcut.Item);
            if (Spare>=Pack.Count || Pack.Nodes[Spare].Parent!=R.Site.StockTile ||
                (R.Accepted.Operation ? Beam!=Q::MaxPackNodes :
                    Beam>=Pack.Count || Pack.Nodes[Beam].Parent!=R.Site.SiteTile)) return Result::Damaged;
            Payload=Payload.subspan(Q::PackGraphRecordSize);
            Q::MemberStack Rack;
            Q::MaterialClaims Claims;
            return Payload.size()>Q::MemberStackBytes &&
                Q::DecodeMemberStack(Payload.first(Q::MemberStackBytes),91,Rack) &&
                Q::DecodeClaims(Payload.subspan(Q::MemberStackBytes),91,Claims) &&
                Rack.Count==1 && Rack.Members[0].Ref.Item==R.Offcut.Item &&
                (!R.Accepted.Operation || (Claims.Last.Step==Q::ClaimStep::Consume &&
                    Claims.Last.Id==R.Accepted.Operation)) ? Result::Ready : Result::Damaged;
        }
        C::Reader In{Payload};
        const auto Prefix=In.Take(Original.size());
        if (!std::equal(Prefix.begin(),Prefix.end(),Original.begin(),Original.end()) ||
            In.Get()!=E::Mill.Cottage || In.Get()!=E::Mill.Machinery || In.Get()!=E::Mill.CouplingSlot ||
            In.Get()!=2 || In.Get()!=unsigned(Repaired)) return Result::Damaged;
        const auto Site=E::ReadSite(In,E::Mill,300);
        if (!Site || !Site->Past.Bay.Matches(R.Site)) return Result::Damaged;
        E::Receipt Link;
        if (Repaired && !Q::DecodeInstallationReceipt(In.Take(Q::InstallationReceiptBytes),91,Link)) return Result::Damaged;
        Q::PackGraph Graph;
        Q::MaterialClaims Claims;
        if (!Q::DecodePackGraph(In.Take(Q::PackGraphRecordSize),91,Graph) ||
            !Q::DecodeClaims(In.Take(Q::ClaimRecordSize),91,Claims)) return Result::Damaged;
        const auto A=In.Get(),B=In.Get(),Tick=In.Get(),Revision=In.Get();
        const auto View=E::RestoredBay(*Site,R,Link,Homes,Survey(R),0);
        if (!In.End() || !View || View->Beam.Operation!=(Repaired ? 780u : 0u) ||
            View->Coupling.Operation!=(Repaired ? 781u : 0u) || A>1000000000 || B!=1000000000-A ||
            Revision>Tick || Graph.World!=R.Site.World) return Result::Damaged;
        if (Restored)
        {
            Restored->Pin=*Site;
            Restored->Coupling=Link;
            Restored->Stock.Graph=Graph; Restored->Stock.Claims=Claims;
            Restored->Water.Feed.VolumeUL=static_cast<int64>(A);
            Restored->Water.Tail.VolumeUL=static_cast<int64>(B);
            Restored->Water.Tick=Tick;
            Restored->Water.Feed.Revision=Restored->Water.Tail.Revision=Revision;
        }
        else if (*Site!=Pin || Link!=Coupling || Graph!=Stock.Graph || Claims!=Stock.Claims ||
            A!=C::Key(Water.Feed.VolumeUL) || B!=C::Key(Water.Tail.VolumeUL) ||
            Tick!=Water.Tick || Revision!=Water.Feed.Revision ||
            Water.Feed.Revision!=Water.Tail.Revision) return Result::Damaged;
        return Result::Ready;
    }
    C::Buffer Season() const
    {
        C::Writer W;
        W.Add(Original);
        for (C::Key V : std::array<C::Key,5>{E::Mill.Cottage,E::Mill.Machinery,E::Mill.CouplingSlot,2,Repaired}) W.Put(V);
        E::WriteSite(W,Pin);
        if (Repaired) W.Add(Q::EncodeInstallationReceipt(Coupling));
        W.Add(Q::EncodePackGraph(Stock.Graph)); W.Add(Q::EncodeClaims(Stock.Claims));
        W.Put(Water.Feed.VolumeUL); W.Put(Water.Tail.VolumeUL); W.Put(Water.Tick); W.Put(Water.Feed.Revision);
        return W.Data;
    }
};

static void CoastDown()
{
    using namespace Ingenuity::Forge;
    Layout L;
    auto Fit=[&](Kind K,double Y,double X,int Teeth=20,double Turn=0.)
    {
        auto P=Make(K,Teeth); P.Pos={X,Y,142.}; P.Spin=Turn;
        const auto Id=L.Next;
        REQUIRE(L.Put(P));
        return Id;
    };
    Fit(Kind::Bearing,-80.,35.);
    Fit(Kind::Shaft,-80.,0.);
    const auto Wheel=Fit(Kind::Flywheel,-80.,-17.);
    Fit(Kind::Gear,-80.,0.,40);
    Fit(Kind::Bearing,-20.,35.);
    Fit(Kind::Shaft,-20.,0.);
    Fit(Kind::Gear,-20.,0.,20,Tau/40.);
    const auto Gen=Fit(Kind::Generator,-20.,-27.);
    const auto Lamp=Fit(Kind::Lamp,125.,33.);
    REQUIRE(L.Connect({0,Gen,Lamp,0,0}) && L.Connect({0,Lamp,Gen,1,1}));
    // Mis-phased mating gears and a removed driving axle must refuse power.
    auto Jammed=L;
    Jammed.Parts[6].Spin=0.;
    WaterDrive Jam;
    REQUIRE(!Jam.Mount(Jammed,Wheel,502));
    auto Broken=L;
    Broken.Parts[1].Pos.Y=-180.;
    WaterDrive Missing;
    REQUIRE(!Missing.Mount(Broken,Wheel,502));
    WaterDrive D;
    REQUIRE(D.Mount(L,Wheel,502));
    Works::Outlet O;
    auto Step=[&](double Opening){return D.Advance(O.Port,++O.Tick,O.Feed,O.Tail,O.Gate(Opening));};
    REQUIRE(Step(0.).Published && !D.State().Omega);
    const auto Drive=Step(1.);
    const double Speed=D.State().Omega;
    REQUIRE(Drive.Published && Drive.LightJ>0. && Speed>0.);
    const auto Shut=Step(0.);
    REQUIRE(Shut.Published && !Shut.TakenJ && D.State().Omega<Speed && Shut.LightJ>0.);
    while (D.State().Turning && O.Tick<100) REQUIRE(Step(0.).Published);
    REQUIRE(!D.State().Omega && !D.State().Trip && std::abs(D.State().Balance(D.Network()))<1.e-7);
    std::printf("separate WaterDrive control: %.5f rad/s, lamp %.5f J, closed coast %.5f J, stopped at tick %llu\n",
                Speed,Drive.LightJ,Shut.LightJ,O.Tick);
}

int main(int argc,char** argv)
{
    REQUIRE(argc==3 || argc==4);
    const bool Returning=std::string_view(argv[1])=="return";
    const bool Fix=std::string_view(argv[2])=="repair";
    static_assert(E::Willowbend.Matches(Fixture::Site));
    for (const auto& E : E::Record)
        REQUIRE(E::Original(E.Part)==&E && E.Built<=E.Last);
    C::Mark Legacy;
    REQUIRE(Fixture::ReadMark(Fixture::ReadFile("legacy.sav"),Legacy)==Result::Ready);
    Host H;
    H.Repaired=Fix;
    const auto Source=Fixture::ReadFile("cut.bin");
    REQUIRE(Source.size()>=Artisan::BeamBytes &&
            Artisan::DecodeBeam(C::Bytes(Source).first(Artisan::BeamBytes),Fixture::Site.World,H.Cut));
    C::Generation G;
    auto Open=[&](const char* File,C::Key Number)
    {
        REQUIRE(C::Open(Fixture::ReadFile(File),Number,Legacy.Land,Fixture::Site,H,G)==Result::Ready);
    };
    Open("1.visible",1);
    const auto Untouched=E::Revisit(E::Mill,G.Mill,{});
    REQUIRE(Untouched && !Untouched->Beam.Operation && !Untouched->Coupling.Operation &&
            Untouched->Site==500 && Untouched->DriveAssembly==502);
    if (Fix)
    {
        if (!Returning)
        {
            const auto Independent=E::Revisit(E::Mill,G.Mill,Works::FitCoupling(*Untouched));
            REQUIRE(Independent && Independent->Coupling.Item==200 && !Independent->Beam.Operation);
        }
        Open("2.visible",2);
    }
    H.Original=G.Camp;
    if (!Returning)
    {
        // Core dry fixture, the same local datum as Architect's (0,0,500) cm.
        const auto Land=[](double X,double)
        {
            const bool Wet=X>=3.;
            return E::Ground{Wet ? 4.2 : 4.96+std::max(0.,-X-4.)*.06,4.55,.06,true,Wet,false};
        };
        auto Start=E::Survey(E::Mill,3,Legacy.Land.Terrain,{17,0.,0.,60,61,true},Land);
        REQUIRE(Start && E::FromBend(*Start,{-4.,17.,0.},Land));
        H.Pin=*Start;
        Look(false,H.Pin,*Untouched,Legacy.Land,1);
        C::Writer Before;
        E::WriteSite(Before,H.Pin);
        Write("start.pin",Before.Data);
        if (Fix)
        {
            // Same unpowered drive on a disposable fault control. Never run
            // these deliberately opened gates on the walk-away copy.
            Works::Batch Spare;
            Works::Outlet Fault;
            Works::Run(*Untouched,Spare,Fault);
            REQUIRE(Spare.Graph.Revision==1 && Spare.Claims.Revision==2);
            const auto Framed=E::Revisit(E::Mill,G.Mill,{});
            REQUIRE(Framed && Framed->Beam.Operation==780 && !Framed->Coupling.Operation);
            H.Coupling=Works::FitCoupling(*Framed);
            const auto V=E::Revisit(E::Mill,G.Mill,H.Coupling);
            REQUIRE(V && !E::CanPropose(*V,{true,true,true,true}));
            Works::Run(*V,H.Stock,H.Water);
            Works::Remove(H.Coupling);
            auto Wrong=H.Coupling; Wrong.Transaction=780;
            REQUIRE(!E::Revisit(E::Mill,G.Mill,Wrong));
            Works::ReferenceOnly(); CoastDown();
        }
        G.Camp=H.Season();
        ++G.Number;
        C::Buffer Bytes;
        REQUIRE(C::Seal(G,Legacy.Land,Fixture::Site,H,Bytes)==Result::Ready);
        Write("season.visible",Bytes);
        std::printf("PASS %s fixture season 2, %zu bytes\n",argv[2],Bytes.size());
    }
    else
    {
        Host Loaded;
        H.Restored=&Loaded;
        const auto Number=G.Number+1;
        Open("season.visible",Number);
        H.Restored=nullptr;
        C::Writer Back;
        E::WriteSite(Back,Loaded.Pin);
        REQUIRE(Back.Data==Fixture::ReadFile("start.pin"));
        const auto SavedPin=E::Select(E::Region::Pinned,&Loaded.Pin,E::Mill,99,Legacy.Land.Terrain,{},
            [](double,double)->E::Ground {REQUIRE(false);return {};});
        REQUIRE(SavedPin && SavedPin->Recipe==3 && SavedPin->Floor.Z==5.);
        C::Reader Short{C::Bytes(Back.Data).first(Back.Data.size()-1)};
        REQUIRE(!E::ReadSite(Short,E::Mill,300));
        C::Mark World;
        std::vector<C::Piece> Homes;
        REQUIRE(Fixture::ReadMark(G.Waymark,World)==Result::Ready && C::ReadHomes(World,Homes)==Result::Ready);
        const auto Survey=H.Survey(G.Mill);
        const auto V=E::RestoredBay(*SavedPin,G.Mill,Loaded.Coupling,Homes,Survey,0);
        REQUIRE(V);
        REQUIRE(Loaded.Water.Tick==(Fix ? 5u : 0u) && Loaded.Water.Tail.VolumeUL==(Fix ? 13125000 : 0));
        REQUIRE(Loaded.Water.Feed.Revision==(Fix ? 3u : 0u));
        if (Fix) H.Stock.Stage();
        const auto Expected=H.Stock.Plan();
        REQUIRE(Loaded.Stock.Graph==(Fix ? Expected.Graph : H.Stock.Graph));
        REQUIRE(Loaded.Stock.Claims==(Fix ? Expected.Claims : H.Stock.Claims));
        REQUIRE(V && V->Beam.Item==(Fix ? 100u : 0u) && V->Coupling.Item==(Fix ? 200u : 0u));
        Look(true,*SavedPin,*V,Legacy.Land,G.Number);
        const auto Room=E::Interior(*SavedPin,*V);
        REQUIRE(Room.Sleeve==Fix && !Room.Pieces.empty());
        REQUIRE(E::Original(E::Trace::Coupling)->Condition==E::Remains::Missing);
        REQUIRE(E::Original(E::Trace::SecondSpan)->Condition==E::Remains::Fractured);
        REQUIRE(E::Original(E::Trace::Cottage)->Condition==E::Remains::Fractured);
        if (Fix)
        {
            REQUIRE(C::Rejoin(G.Mill,Fixture::Site,Fixture::Fit,true).Status==Result::Replay);
            auto Contact=Survey;
            REQUIRE(Architect::ReadSeats(*SavedPin,Room,Contact));
            const auto Fit=Architect::Bearing(Contact.Seats,{Contact.Stock},15,0);
            REQUIRE(Fit.Ready() && Fit.Left.Along==120. && Fit.Right.Along==120.);
            REQUIRE(Contact.Seats.Left.Top==2560 && Contact.Seats.Right.Top==2560);
            REQUIRE(Homes.back().Id==Fixture::Fit.PieceId && Homes.back().At[2]==756.);
            Host Probe;
            H.Restored=&Probe;
            REQUIRE(H.ValidateCamp(G.Camp,G.Mill,Homes)==Result::Ready);
            auto Floating=Homes;
            Floating.back().At[2]=760.;
            REQUIRE(C::MatchesBay(G.Mill,Floating));
            REQUIRE(H.ValidateCamp(G.Camp,G.Mill,Floating)==Result::Damaged);
            auto Shifted=Homes;
            for (auto& P : Shifted) if (P.Id==Fixture::Site.Left) P.At[0]+=.1;
            REQUIRE(H.ValidateCamp(G.Camp,G.Mill,Shifted)==Result::Damaged);
            REQUIRE(!E::RestoredBay(*SavedPin,G.Mill,Loaded.Coupling,Homes,Survey,1));
            if (argc==4)
            {
                // Optional historical private image, opened read-only. It
                // carries the same IDs but used the earlier post-top datum.
                const auto Prior=G;
                REQUIRE(C::Open(Fixture::ReadFile(argv[3]),Number,Legacy.Land,Fixture::Site,H,G)==Result::Damaged);
                REQUIRE(G==Prior);
                std::puts("PASS previous unseated generation rejected without replacing current image");
            }
            H.Restored=nullptr;
            std::puts("PASS cold member 43, two 120 mm contacts at 2560 mm, 40 mm gap and shifted support refused");
            REQUIRE(Loaded.Stock.Plan().Status!=Q::CutStatus::Ready);
            REQUIRE(Loaded.Coupling.Stack.Count==1 && Loaded.Coupling.Stack.Members[0].Ref.Item==201);
        }
        auto New=E::Mill; ++New.Bay.SiteVersion;
        REQUIRE(!E::Revisit(New,G.Mill,Loaded.Coupling));
        auto Damaged=Fixture::ReadFile("season.visible"); Damaged.back()^=1;
        const auto Saved=G;
        REQUIRE(C::Open(Damaged,Number,Legacy.Land,Fixture::Site,H,G)==Result::Damaged && G==Saved);
        std::printf("PASS cold %s, two private observers, beam %llu, coupling %llu, prior image protected\n",
                    argv[2],V->Beam.Operation,V->Coupling.Operation);
    }
}
