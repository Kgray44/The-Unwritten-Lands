// Specialist only. Compile with the six pinned owner returns.
#include "Architect/Willowbend.h"
#include "Architect/MillSeats.h"
#include "Fellowship/Willowbend.h"
#include "Architect/Formwork.h"
#include "Keystone/Stock.h"
#include "Artisan/BeamReceipt.h"
#include "Quartermaster/BeamDelivery.h"
#include "Fixture.h"
#include "Echoes/Willowbend.h"
#include "Approach.h"
#include "Echoes/PinnedSite.h"
#include "Echoes/RestoredBay.h"
#include "Fellowship/Visit.h"
#include <io.h>

namespace A=Architect;
namespace C=Continuum;
namespace K=Keystone;
namespace Q=Quartermaster;
namespace fs=std::filesystem;
using C::Buffer;
using C::Key;
using C::Result;

// Disposable Core fixture. No native slot enumeration. Only a complete,
// verified generation becomes visible, by create-if-absent on one volume.
struct Store
{
    fs::path Temp;
    std::string Fault;
    bool StageAndFlush(C::Bytes Data) const
    {
        FILE* F=nullptr;
        if (_wfopen_s(&F,Temp.c_str(),L"wbx") || !F) return false;
        const bool Ok=std::fwrite(Data.data(),1,Data.size(),F)==Data.size() &&
            !std::fflush(F) && !_commit(_fileno(F));
        return !std::fclose(F) && Ok;
    }
    bool ReadStaged(Buffer& B) const
    {
        B=Fixture::ReadFile(Temp);
        if (Fault=="damage") B.back()^=1;
        return true;
    }
    Result Promote(Key Previous,Key Number) const
    {
        REQUIRE(Previous+1==Number && Number<=3);
        if (Previous && !fs::exists(std::to_string(Previous)+".visible")) return Result::Stale;
        if (Fault=="before") std::_Exit(71);
        std::error_code Error;
        fs::create_hard_link(Temp,std::to_string(Number)+".visible",Error);
        if (Error) return Error==std::errc::file_exists ? Result::Stale : Result::Full;
        if (Fault=="after") std::_Exit(72);
        return Result::Ready;
    }
};

// Continuum's shaped-chain v1 excludes the offcut from its staging stack.
// Retain the actual Quartermaster rack and consumed claims in the optional
// fixture payload under the same publication barrier, never a second save.
constexpr auto CargoBytes=Q::PackGraphRecordSize+Q::MemberStackBytes+Q::ClaimRecordSize;
Buffer Payload(const Q::MemberStack& Rack,const Q::MaterialClaims& Claims,const Q::PackGraph& Pack,
               const Echoes::Site& Pin,int AcrossMm)
{
    C::Writer W;
    W.Add(Q::EncodePackGraph(Pack)); W.Add(Q::EncodeMemberStack(Rack)); W.Add(Q::EncodeClaims(Claims));
    W.Put(std::bit_cast<C::Word>(AcrossMm),4);
    Echoes::WriteSite(W,Pin);
    return W.Data;
}

static std::optional<Echoes::Site> ReadPin(C::Bytes B,Key Terrain,int& AcrossMm)
{
    if (B.size()<=CargoBytes+4) return {};
    C::Reader Input{B.subspan(CargoBytes)};
    const int Offset=std::bit_cast<int>(Input.U32());
    auto Pin=Echoes::ReadSite(Input,Echoes::Mill,Terrain);
    if (!Pin || !Input.End() || Pin->Recipe!=3 || Pin->Approach.empty()) return {};
    AcrossMm=Offset;
    return Pin;
}
struct Host
{
    A::Survey Survey;
    Key Terrain;
    Result ReadMark(C::Bytes B,C::Mark& M) const {return Fixture::ReadMark(B,M);}
    Result ValidateCamp(C::Bytes B,const C::Repair& R,std::span<const C::Piece> Homes) const
    {
        Q::MemberStack Rack;
        Q::MaterialClaims Claims;
        Q::PackGraph Pack;
        int AcrossMm=0;
        const auto Pin=ReadPin(B,Terrain,AcrossMm);
        if (!Pin || (!R.Accepted.Operation && AcrossMm) ||
            !A::Same(Survey.Datum.Base,{100.*Pin->Floor.X,100.*Pin->Floor.Y,100.*Pin->Floor.Z}) ||
            !Echoes::RestoredBay(*Pin,R,{},Homes,Survey,AcrossMm) ||
            !Q::DecodePackGraph(B.first(Q::PackGraphRecordSize),R.Site.World,Pack)) return Result::Damaged;
        B=B.subspan(Q::PackGraphRecordSize);
        const auto At=Q::FindPack(Pack,R.Delivered.Item);
        const auto Spare=Q::FindPack(Pack,R.Offcut.Item);
        if (Spare==Q::MaxPackNodes || Pack.Nodes[Spare].Parent!=R.Site.StockTile ||
            (R.Accepted.Operation ? At!=Q::MaxPackNodes : At==Q::MaxPackNodes || Pack.Nodes[At].Parent!=R.Site.SiteTile) ||
            !Q::DecodeMemberStack(B.first(Q::MemberStackBytes),R.Site.World,Rack) ||
            !Q::DecodeClaims(B.subspan(Q::MemberStackBytes,Q::ClaimRecordSize),R.Site.World,Claims) ||
            Rack.Count!=1 || Rack.Members[0].Ref!=Q::ItemRef{R.Offcut.Item,R.Offcut.History})
            return Result::Damaged;
        if (R.Accepted.Operation && (Claims.Last.Step!=Q::ClaimStep::Consume ||
            Claims.Last.Id!=R.Accepted.Operation)) return Result::Damaged;
        return Result::Ready;
    }
};

// The native path uses EncodeHome. This dry tagged Waymark fixture carries
// the actual edited pieces through Continuum's independent v1 reader.
static Buffer Project(const Buffer& Empty,const C::Guid& World,const std::vector<C::Piece>& Parts)
{
    C::Writer Data;
    Data.Put(0x01014d48,4); Data.Id(World); Data.Put(Parts.size(),1);
    for (const auto& P : Parts)
    {
        Data.Id(P.Id); Data.Id(P.Builder); Data.Id(P.Base);
        for (double V : P.At) Data.Put(std::bit_cast<Key>(V));
        for (auto V : {P.Kind,P.Turn,P.Socket,P.Active,P.Finish}) Data.Put(V,1);
    }
    Data.Put(C::Checksum(Data.Data),4);
    C::Writer W;
    W.Add(C::Bytes(Empty).first(Empty.size()-13));
    Fixture::Name(W,"HomeData"); Fixture::Name(W,"ArrayProperty"); W.Put(1,4);
    Fixture::Name(W,"ByteProperty"); W.Put(0,4);
    W.Put(Data.Data.size()+4,4); W.Put(0,1);
    W.Put(Data.Data.size(),4); W.Add(Data.Data);
    W.Add(C::Bytes(Empty).last(13));
    return W.Data;
}

int main(int argc,char** argv)
{
    REQUIRE(argc==5);
    const std::string Mode=argv[1];
    const bool Reverse=std::string_view(argv[2])=="reverse";
    const auto Legacy=Fixture::ReadFile("legacy.sav");
    C::Mark Land;
    REQUIRE(Fixture::ReadMark(Legacy,Land)==Result::Ready);
    Artisan::BeamReceipt Cut;
    const auto Product=Fixture::ReadFile("cut.bin");
    REQUIRE(Product.size()>=Artisan::BeamBytes &&
        Artisan::DecodeBeam(C::Bytes(Product).first(Artisan::BeamBytes),91,Cut));
    const auto& W=Cut.Survey.Wood;
    const auto& Weight=Cut.Yield.Product;
    const auto& I=Cut.Intent;
    K::Specimen Spec{I.World,0,Cut.Survey.Origin.NaturalSource,Cut.Product.Item,1,K::MillStock,
        K::Oak,K::Grade::MillSurveyed,{I.Mark.Length*1000,W.WidthMm*1000,W.DepthMm*1000,0,0},
        {Key(Weight.Dry*1000),Key(Weight.Water*1000),Cut.Product.Facts.MoisturePpm}};
    REQUIRE(K::CheckInventory(Spec,Cut.Product)==K::Check::Ready);
    REQUIRE(K::CheckFit(Spec,1,K::MillJoint)==K::Fit::Within);
    const auto& D=Spec.Dimensions;
    for (auto U : {K::Unit::Inches,K::Unit::Metres}) REQUIRE(K::Display(D.Length,U)->Original==3240000);
    auto B=Fixture::Site;
    auto Fit=Fixture::Fit;
    if (Reverse) {std::swap(B.StockOwner,B.Owner); Fit.Actor=B.Owner; Fit.Builder={73};}
    const Q::BeamBay Bay{I.World,I.Rules,I.Site,I.SiteRevision,I.Assembly,I.Bay,I.Neighbor,
        B.StockTile,B.SiteTile,B.Stack,B.StockOwner,B.Owner,Cut.Product.Material,Cut.Pattern.DefinitionRevision};
    A::Survey S{Bay.World,Bay.Rules,Bay.Site,Bay.SiteVersion,Bay.Assembly,Bay.Slot,Bay.Neighbor,
        Bay.StockTile,Bay.SiteTile,Bay.Stack,Bay.StockOwner,Bay.Owner,Bay.Material,Bay.DefinitionVersion,
        Fit.StockRevision,Fit.SiteRevision,1,Spec.Revision,{Fit.Item,Fit.History},
        {int(D.Length/1000),int(D.Width/1000),int(D.Depth/1000)},
        {{},{},80,60,100,100},
        {{0,0,500},0},B.Socket,B.OpenSocket,B.Masonry,B.Left,B.Right};
    REQUIRE(A::SameBay(S,B) && Echoes::Willowbend.Matches(B) && Echoes::Willowbend.Matches(S));
    const bool Read=Mode=="rejoin" || Mode=="retry";
    const Key Number=Mode=="cover" ? 3 : Read || Mode=="roof" ? 2 : 1;
    Host Authority{S,Land.Land.Terrain};
    C::Generation G;
    std::optional<Echoes::Site> Site;
    int Recorded=0;
    if (Mode=="prepare")
    {
        // The same level, synthetic 5 m floor used by the Fellowship fixture.
        // Only first admission can survey it. Never pick a new site on reload.
        const auto Sample=[](double X,double)
        {
            const bool Wet=X>=3.;
            return Echoes::Ground{Wet ? 4.2 : 4.96+std::max(0.,-X-4.)*.06,4.55,.06,true,Wet,false};
        };
        Site=Echoes::Survey(Echoes::Mill,3,Land.Land.Terrain,{17,0.,0.,60,61,true},Sample);
        REQUIRE(Site && Echoes::FromBend(*Site,{-4.,17.,0.},Sample));
    }
    else
    {
        const auto Data=Fixture::ReadFile(std::to_string(Number)+".visible");
        REQUIRE(C::Open(Data,Number,Land.Land,B,Authority,G)==Result::Ready);
        Site=ReadPin(G.Camp,Land.Land.Terrain,Recorded);
        int Ignored=0;
        REQUIRE(!ReadPin(G.Camp,Land.Land.Terrain+1,Ignored));
        REQUIRE(!ReadPin(C::Bytes(G.Camp).first(G.Camp.size()-1),Land.Land.Terrain,Ignored));
        REQUIRE(Recorded==(G.Mill.Accepted.Operation && Reverse ? 10 : 0));
    }
    REQUIRE(Site && Site->Path.size()==37 && !Site->Approach.empty() && Site->Floor.Z*100.==S.Datum.Base.Z);
    const auto Room=Echoes::Interior(*Site,{});
    REQUIRE(A::ReadSeats(*Site,Room,S));
    REQUIRE(S.Seats.Left.Top==2560 && S.Seats.Left.Width==160 && S.Seats.Right==S.Seats.Left);
    const int Curb=S.Stock.Depth+S.Seats.Left.Top-A::BearingHeight;
    REQUIRE(Curb==40 && A::RoomClearance(Room,S,{S.Stock})==A::Block::Clear);
    auto Bad=Room;
    auto Pad=std::find_if(Bad.Pieces.begin(),Bad.Pieces.end(),[](const auto& M)
        {return M.Part==Echoes::Trace::Bearing && M.Skin==Echoes::Finish::Oak;});
    REQUIRE(Pad!=Bad.Pieces.end());
    auto Unchanged=S;
    Pad->Centre.Z+=.001;
    REQUIRE(!A::ReadSeats(*Site,Bad,Unchanged) && Unchanged==S);
    REQUIRE(A::RoomClearance(Bad,S,{S.Stock})==A::Block::Collision);
    Pad->Solid=false;
    REQUIRE(!A::ReadSeats(*Site,Bad,Unchanged));
    // A loose obstruction at the outer lip forces a shift inwards.
    // Both seats still carry the full width. A second obstruction vetoes it.
    auto BlockedRoom=Room;
    BlockedRoom.Pieces.push_back({Echoes::Trace::Timber,Echoes::Finish::Split,
                                  {1.74,0.,2.60},{.02,.04,.04},true});
    A::Fieldbook Try;
    Try.Select(S);
    const auto Options=[&]{
        return A::Inspect(Try.View(),S,9,[&](auto P){return A::RoomClearance(BlockedRoom,S,P);},true);
    };
    const auto Choice=Options();
    REQUIRE(Choice.Fit.Reason==A::Block::Collision && Choice.CanAlign && Choice.Alternative.X==-40);
    REQUIRE(Try.AlignChecked(Choice) && Options().Fit.Ready() && Options().Fit.Left.Across==80.);
    REQUIRE(Try.Input(A::Action::Undo) && Try.View().Draft.X==0);
    BlockedRoom.Pieces.push_back({Echoes::Trace::Timber,Echoes::Finish::Split,
                                  {1.68,0.,2.60},{.02,.04,.04},true});
    REQUIRE(!Options().CanAlign && !Try.AlignChecked(Options()));
    namespace F=Fellowship;
    const F::Descriptor Live{{Land.Land.World,Land.Land.Authored,Land.Land.Terrain},S.World,1,1,S.Rules,Number};
    F::Grant Grant{S.World,Fit.Actor,S.Rules,S.Site,true,true,false,true,true};
    F::Visit Peer(10,Fit.Actor);
    const F::Link Link{10,1,Fit.Actor};
    REQUIRE(Peer.Begin(Link,Live,Grant,1,10)==F::Admission::Waiting);
    REQUIRE(Peer.Finish(Link,Live,Live,Grant,2,true)==F::Admission::Ready);
    const Q::BeamOffer Offer{Bay,779,89,1,7,{100,1001}}; // pinned accepted delivery in this fixture
    Q::PackGraph Original;
    REQUIRE(Product.size()>=Artisan::BeamBytes+Q::PackGraphRecordSize &&
        Q::DecodePackGraph(C::Bytes(Product).subspan(Artisan::BeamBytes,Q::PackGraphRecordSize),91,Original));
    const int Offset=Mode=="fit" && Reverse ? 10 : Recorded;
    Store Disk{argv[3],argv[4]};
    if (Mode=="prepare")
    {
        G.Number=1;
        G.Waymark=Fixture::BuildMark(Legacy,B,Fit,false);
        auto& R=G.Mill;
        R.Site=B; R.Source=Cut.Survey.Origin; R.Shaped=Cut.Product; R.Offcut=Cut.Spare;
        R.LossGrams=Cut.Yield.Waste.Total(); R.Installed={91,501,4};
        Q::MemberStack Rack{91,89,1,70,2},Stock{91,90,7,70,2};
        Rack.Members[0]={{100,1001}}; Rack.Members[1]={{103,1002}};
        Stock.Members[0]={{101,1010}}; Stock.Members[1]={{102,1020}};
        Q::BeamDelivery Transfer;
        REQUIRE(Rack.Members[0].Ref==Offer.Prepared);
        REQUIRE(Q::StageBeamDelivery(Bay,Rack,Stock,R.Installed,R.Shaped,Offer,
            {B.StockOwner,B.Owner,true,true,true,true,true},1003,3,Transfer)==Q::Result::Applied);
        R.Delivered=Transfer.Delivered; R.Stock=Transfer.Stock;
        const auto Move=Q::StageBeamLoad(Original,Transfer,R.Shaped,Original.Revision,B.StockTile,B.SiteTile,
            {B.StockOwner,B.Owner,true,true,true,true,true});
        REQUIRE(Move.Status==Q::PackResult::Ready);
        G.Camp=Payload(Transfer.Rack,Cut.Cut.Claims,Move.Graph,*Site,0);
        REQUIRE(C::Publish(G,0,Land.Land,B,Authority,Disk)==Result::Ready);
        return 0;
    }
    auto& R=G.Mill;
    C::Mark Before;
    std::vector<C::Piece> Homes;
    REQUIRE(Fixture::ReadMark(G.Waymark,Before)==Result::Ready && C::ReadHomes(Before,Homes)==Result::Ready);
    REQUIRE(Approach::CheckRoute(Room,S,Homes));
    if (R.Accepted.Operation)
    {
        // Rehydrate only from the saved site, offset and admitted timber.
        std::vector<A::MeasuredPiece> Parts;
        for (const auto& P : Homes)
        {
            Parts.push_back({P.Id,P.Base,P.At,P.Kind,P.Turn,P.Socket,P.Active!=0});
            auto& Part=Parts.back();
            if (P.Id==Fit.PieceId)
            {
                Part.Member=S.Stock;
                Part.AcrossMm=Recorded;
                Part.SeatDropMm=A::BearingHeight-S.Seats.Left.Top;
            }
            if (P.Kind==10 && P.Base==S.Masonry) Part.CurbMm=Curb;
        }
        const auto Matches=[&]{return A::MatchesInstalled(S,Parts,Fit.PieceId,Recorded);};
        REQUIRE(Matches());
        for (auto& Part : Parts)
        {
            if (Part.Id==Fit.PieceId)
            {
                --Part.Member.Depth;
                REQUIRE(!Matches());
                ++Part.Member.Depth;
            }
            if (Part.Kind==10 && Part.Base==S.Masonry)
            {
                ++Part.CurbMm;
                REQUIRE(!Matches());
                --Part.CurbMm;
            }
            if (Part.Kind==15 && Part.Base==S.Masonry)
            {
                Part.At[2]+=.1;
                REQUIRE(!Matches());
                Part.At[2]-=.1;
            }
        }
        REQUIRE(Matches());
        if (Mode=="cover") std::puts("PASS cold beam, curb and all four post positions, 1 mm drift refused");
    }
    auto WrongPin=G.Camp;
    WrongPin[CargoBytes]^=1;
    REQUIRE(Authority.ValidateCamp(WrongPin,R,Homes)==Result::Damaged);
    if (Mode=="cover") std::printf("PASS restored Echoes site %llu, approach %zu, offset %d mm\n",
        Site->ReachId,Site->Approach.size(),Recorded);
    if (Mode=="cover") std::puts("PASS level 320 cm west lane, both lip views clear, lintel and blocked lane refused");
    if (Read || Mode=="cover")
    {
        // Same-generation recovery through the actual owner channel. The
        // offered member, claim revision and site come from this fixture's
        // immutable inputs. The recovering client supplies no inventory.
        Q::MemberStack SavedRack;
        Q::PackGraph SavedGraph;
        Q::MaterialClaims SavedClaims;
        auto Contents=C::Bytes(G.Camp);
        REQUIRE(Q::DecodePackGraph(Contents.first(Q::PackGraphRecordSize),91,SavedGraph));
        Contents=Contents.subspan(Q::PackGraphRecordSize);
        REQUIRE(Q::DecodeMemberStack(Contents.first(Q::MemberStackBytes),91,SavedRack));
        REQUIRE(Q::DecodeClaims(Contents.subspan(Q::MemberStackBytes,Q::ClaimRecordSize),91,SavedClaims));
        const Q::StockPiece Spare{103,486,{},false,true};
        const auto CheckSpare=[&](std::int64_t Length){
            return Artisan::FindRackOffcut(Cut,SavedRack,SavedGraph,Spare,SavedClaims,SavedClaims.Revision,Length);
        };
        const auto Run=CheckSpare(486);
        REQUIRE(Run.Choice.Status==Q::Selection::Found && Run.Choice.Piece==103 && Run.LongestMm==486 &&
                Run.FreeMm==486 && CheckSpare(487).Choice.Status==Q::Selection::Unavailable);
        const Q::BeamFit Bound{Bay,Fit.Operation,Fit.Actor,Fit.StockRevision,Fit.SiteRevision,
                               Cut.Cut.Claims.Revision,S.Delivered};
        const F::Participant Receiver{Peer,Link,Grant,Fit.Builder,true};
        F::Inbox Inbox;
        F::Outbox Outbox;
        const auto Recover=[&](const F::Request& Query){
            return F::ReadMessage(Receiver,Live,Land.Land,G,B,Authority,SavedRack,Offer,Bound,Query);
        };
        F::Request Query{F::Action::Recover,0,1,B.Site,B.Slot,Fit.Item,Fit.History,Fit.Operation};
        const auto Route=[&]{return Inbox.Route(Peer,Link,F::AddressOf(Link),Live,Grant,Query);};
        REQUIRE(Outbox.Prepare(Query) && Route()==F::Path::Recover);
        const auto Ack=Recover(Query);
        REQUIRE(Ack.Status==F::Outcome::Committed && Ack.View.Generation==G.Number && Ack.View.Piece==Fit.PieceId &&
                Ack.View.Installed==R.Event.History && Ack.View.Operation==780 && Ack.View.Neighbor==12);
        // Drop the reply, resend unchanged, then try to reuse the same
        // sequence with a different history. Neither can stage a debit.
        REQUIRE(Outbox.Prepare(Query) && Route()==F::Path::Recover);
        const auto Retried=Recover(Query);
        REQUIRE(Retried.Status==F::Outcome::Committed && Retried.View==Ack.View &&
                Outbox.Receive(Query.Sequence,Retried) && Outbox.Latest().View==Ack.View);
        ++Query.History;
        REQUIRE(Route()==F::Path::Conflict && Recover(Query).Status==F::Outcome::Conflict);
        --Query.History;
        Grant.Observe=false;
        REQUIRE(Route()==F::Path::Refuse && Recover(Query).Status==F::Outcome::Denied);
        Grant.Observe=true;
        SavedRack.Members[0].Protected=true;
        REQUIRE(!CheckSpare(1).FreeMm);
        if (Mode=="cover") std::puts("PASS recovered channel reply, changed history refused, 486 mm rack run");
    }
    if (Mode=="roof" || Mode=="cover")
    {
        REQUIRE(R.Receipt().Transaction==780 && A::Anchors(S,Homes,Fit.PieceId,Offset)==A::Block::Clear);
        const auto Mask=[&]()
        {
            unsigned Posts=0;
            for (const auto& P : Homes) if (P.Base==B.Masonry && P.Kind==15) Posts|=1u<<P.Socket;
            return Posts;
        };
        if (Mode=="roof")
        {
            // Check the actual room against the conservative Homestead roof
            // clearance box (cm, inset 0.2 cm). Do not silently remove history.
            int Intrusions=0;
            for (const auto& M : Room.Pieces)
            {
                if (!M.Solid || std::abs(M.Centre.X)*100.>=186.8+50.*M.Size.X ||
                    std::abs(M.Centre.Y)*100.>=186.8+50.*M.Size.Y ||
                    M.Centre.Z*100.+M.Size.Z*50.<=260.2 ||
                    M.Centre.Z*100.-M.Size.Z*50.>=341.8+Curb*.1) continue;
                REQUIRE(M.Part==Echoes::Trace::Timber && M.Skin==Echoes::Finish::Oak);
                ++Intrusions;
            }
            REQUIRE(Intrusions==2);
            std::puts("BLOCKED full roof on intact Echoes kit: 2 existing lean-to timbers in clearance box");
            // The replacement sheet overlaps the old boards in plan. Neither
            // the sheet nor its supports may remove or penetrate the old kit.
            REQUIRE(A::PatchClearance(Room,Curb)==A::Block::Clear);
            REQUIRE(A::PatchClearance(Room,Curb+20)==A::Block::Collision);
            const auto Patch=A::Patch(Curb);
            const auto& Sheet=Patch.back();
            REQUIRE(Sheet.Slope>0. && Sheet.Y-Sheet.HalfY()<-120. && Sheet.Y+Sheet.HalfY()>186.);
            int Corners=0;
            for (const auto& Post : Patch) if (Post.Rake)
                for (double Side : {-.5,.5})
                {
                    const double Y=Side*Post.Length;
                    REQUIRE(std::abs(Post.Top(Y)-Sheet.Underside(Post.Y+Y))<1.e-9);
                    ++Corners;
                }
            REQUIRE(Corners==8);
            auto Tall=Room;
            Tall.Pieces.push_back({Echoes::Trace::Timber,Echoes::Finish::Oak,{0.,1.20,3.00},{.12,.12,.12},true});
            REQUIRE(A::PatchClearance(Tall,Curb)==A::Block::Clear);
            Tall.Pieces.back().Centre.Z=3.25;
            REQUIRE(A::PatchClearance(Tall,Curb)==A::Block::Collision);
            const auto& Tie=Patch[7];
            REQUIRE(Tie.X==171 && Tie.Z-Tie.HalfZ()==Curb*.1);
            REQUIRE(std::abs(Offset)+S.Stock.Width/2<=Tie.Width*5);
            int Laps=0;
            for (const auto& M : Room.Pieces)
                if (M.Part==Echoes::Trace::Roof && M.Centre.Y*100.>A::Apron &&
                    M.Centre.Y*100.<0. && M.Centre.Z*100.+M.Size.Z*50.<260.+Sheet.Z-Sheet.HalfZ()) ++Laps;
            REQUIRE(Laps>0);
            std::printf("PASS patch clears %zu modules, overlaps %d board centrelines, no removals\n",Room.Pieces.size(),Laps);
            // Four posts and patch are fixture pieces, with no roof debit.
            REQUIRE(!A::RoofHolds(0,Mask(),Curb));
            for (C::Byte Side : std::array<C::Byte,2>{1,2})
            {
                auto Frame=S.Datum;
                Frame.Turn=6*Side;
                const auto At=Frame.Local(A::Edge,A::Edge,0);
                Homes.push_back({{C::Word(45+Side)},Fit.Builder,B.Masonry,{At.X,At.Y,At.Z},15,C::Byte(Frame.Turn),Side});
            }
            REQUIRE(A::RoofHolds(0,Mask(),Curb));
            const auto Top=S.Datum.Local(0,0,A::BearingHeight);
            Homes.push_back({{48},Fit.Builder,B.Masonry,{Top.X,Top.Y,Top.Z},10});
            G.Waymark=Project(Legacy,Land.Land.World,Homes);
            G.Number=3;
            REQUIRE(C::Publish(G,2,Land.Land,B,Authority,Disk)==Result::Ready);
        }
        else
        {
            REQUIRE(A::RoofHolds(0,Mask(),Curb) && Homes.size()==9 && Homes.back().Kind==10);
            const auto& Roof=Homes.back().At;
            const auto Covered=[&](double X,double Y){return A::UnderRoof(X-Roof[0],Y-Roof[1],600-Roof[2],true);};
            REQUIRE(Covered(0,120) && !Covered(0,210) && !Covered(0,-145) && Covered(0,-100));
            REQUIRE(A::PatchClearance(Room,Curb)==A::Block::Clear);
            REQUIRE(R.Stock.Count==2 && R.Installed.Count==1 && R.Offcut.Item==103);
            std::puts("PASS 2560 mm Echoes seats, 40 mm curb, cold roof footprint at 120 cm, exposed at 210 cm");
        }
        return 0;
    }
    if (Read)
    {
        const auto Visit=Echoes::Revisit(Echoes::Mill,R,{});
        REQUIRE(Visit && Visit->Beam.State==Echoes::Origin::Installed && Visit->Beam.Operation==780 &&
            Visit->Beam.Item==100 && Visit->Beam.HistoryId==1004 && Visit->Coupling.State==Echoes::Origin::Original);
        const auto Reply=C::Rejoin(R,B,Fit,Peer.Allows(Link,Live,Grant,F::Right::Observe,B.Site));
        REQUIRE(Peer.End(Link,[](F::Link){}));
        REQUIRE(!Peer.Allows(Link,Live,Grant,F::Right::Fit,B.Site));
        REQUIRE(Reply.Status==Result::Replay && Reply.Item==100 && Reply.Event==1004 &&
            Reply.Operation==780 && Reply.PieceId==Fit.PieceId && Reply.Remaining==2);
        REQUIRE(C::Rejoin(R,B,Fit,false).Status==Result::Denied);
        auto Other=Fit; ++Other.Item;
        REQUIRE(C::Rejoin(R,B,Other,true).Status==Result::Conflict);
        REQUIRE(A::Same(A::Position(Homes.back()),{171.+Offset*.1,0,756}));
        REQUIRE(Homes.size()==6 && R.Stock.Count==2 && R.Installed.Count==1 && R.Offcut.Item==103 &&
            R.Offcut.Facts.MassGrams==1800 && R.LossGrams==200 && R.Event.Actor==B.Owner &&
            R.Stock.Members[0].Ref.Item==101 && R.Stock.Members[1].Ref.Item==102);
        std::printf("PASS op 780, actor %llu, item 100, piece 43, bay 11, adjacent 12 empty, 2 loose, offcut 103, 200 g loss\n",B.Owner);
        return 0;
    }
    REQUIRE(Homes.size()==5 && R.Stock.Count==3 && !R.Installed.Count);
    if (Mode=="old") return 0;
    A::Fieldbook Book;
    Book.Select(S);
    const auto Check=[&](const auto& Pieces,bool Allow=true,A::Block State=A::Block::Clear)
    {
        return A::Review(Book.View(),S,R,Fit,Pieces,Allow,[&](A::Pose){return State;});
    };
    Grant.Fit=false;
    REQUIRE(Check(Homes,Peer.Allows(Link,Live,Grant,F::Right::Fit,B.Site))==A::Block::Rights);
    Grant.Fit=true;
    REQUIRE(Check(Homes,true,A::Block::Passage)==A::Block::Passage);
    auto Changed=Homes;
    Changed[1].At[0]+=.5;
    REQUIRE(Check(Changed)==A::Block::Stale);
    Changed=Homes; Changed[2].Id={99};
    REQUIRE(Check(Changed)==A::Block::Post);
    Book.Input(A::Action::Length,-200);
    REQUIRE(Check(Homes)==A::Block::Left);
    Book.Input(A::Action::Cancel);
    REQUIRE(Check(Homes)==A::Block::Stale && R.Stock.Count==3);
    Book.Select(S);
    if (Reverse)
    {
        REQUIRE(Book.Input(A::Action::ToggleFree) && Book.Drag(Offset,0,S.Stock.Length));
        REQUIRE(Book.View().Draft.X==Offset);
    }
    REQUIRE(Check(Homes,Peer.Allows(Link,Live,Grant,F::Right::Fit,B.Site))==A::Block::Clear);
    C::Mark After;
    const auto Proposed=A::Inspect(Book.View(),S,9,[&](auto P){return A::RoomClearance(Room,S,P);});
    REQUIRE(Proposed.Fit.Left.Along==120 && Proposed.Fit.Right.Along==120 && Proposed.Left.Z==756.);
    REQUIRE(Proposed.Centre.Z==756. && Proposed.Centre.Z+S.Stock.Depth*.1==760.+Curb*.1);
    const auto At=Proposed.Centre;
    REQUIRE(Proposed.Fit.Ready());
    Changed=Homes;
    Changed.push_back({Fit.PieceId,Fit.Builder,S.Masonry,{At.X,At.Y,At.Z},16,C::Byte(S.Datum.Turn),C::Byte(S.Socket)});
    auto Next=Project(Legacy,Land.Land.World,Changed);
    // Use the measured 80 mm stock and the surveyed length to cut a
    // reversible shoulder preview. Never alter the accepted member.
    namespace Shape=A::Formwork;
    const auto Size=S.Stock;
    const Shape::Layer Wood{Fit.Item,Spec.Revision,Cut.Product.Material,B.SiteTile};
    const Shape::Geometry Member{{Wood,{{0,0,0},{Size.Width,Size.Length,Size.Depth}}}};
    const auto Cutout=Shape::Mortise(Member,Wood,{{20,0,20},{60,50,60}},1,16);
    REQUIRE(Cutout && Cutout->Volume()==42*42*50 && Member[0].Shape.Volume()==20736000);
    REQUIRE(Fixture::ReadMark(Next,After)==Result::Ready && C::ReadHomes(After,Changed)==Result::Ready);
    REQUIRE(A::Appended(S,Fit,Homes,Changed,Offset) && Check(Changed)==A::Block::Stale);
    REQUIRE(!A::Appended(S,Fit,Homes,Changed,Offset+1));
    Changed.back().At[2]+=.25;
    REQUIRE(!A::Appended(S,Fit,Homes,Changed,Offset));
    Q::PackGraph Pack;
    REQUIRE(Q::DecodePackGraph(C::Bytes(G.Camp).first(Q::PackGraphRecordSize),91,Pack));
    Q::BeamArrival Arrival{R.Delivered,Offer};
    Q::MaterialClaims Claims;
    REQUIRE(Q::DecodeClaims(C::Bytes(G.Camp).subspan(Q::PackGraphRecordSize+Q::MemberStackBytes,Q::ClaimRecordSize),91,Claims));
    Q::MemberStack Rack;
    REQUIRE(Q::DecodeMemberStack(C::Bytes(G.Camp).subspan(Q::PackGraphRecordSize,Q::MemberStackBytes),91,Rack));
    A::VisitView Rights{Peer,Link,Live,Grant,A::Provenance::Delivered};
    const A::MillView Snapshot{Echoes::Mill,Cut,Spec,Arrival,Rack,R,Rights};
    auto Gate=[&](){return A::ValidateFit(Snapshot,Book.View(),S,Fit,Before,After,A::Block::Clear);};
    REQUIRE(Gate()==A::Block::Clear);
    for (auto Origin : {A::Provenance::Atelier,A::Provenance::Free,A::Provenance::Unknown})
    {
        Rights.Origin=Origin;
        REQUIRE(Gate()==A::Block::Rights);
    }
    Rights.Origin=A::Provenance::Delivered;
    Rights.Grant.Fit=false;
    REQUIRE(Gate()==A::Block::Rights);
    Rights.Grant.Fit=true;
    ++Arrival.Accepted.Bay.Neighbor;
    REQUIRE(Gate()==A::Block::Stock);
    --Arrival.Accepted.Bay.Neighbor;
    REQUIRE(Gate()==A::Block::Clear);
    Q::BeamHold Hold,Second;
    const Q::BeamFit Request{Bay,Fit.Operation,Fit.Actor,Fit.StockRevision,Fit.SiteRevision,Claims.Revision,S.Delivered};
    F::Participant Builder{Peer,Link,Grant,Fit.Builder,true};
    REQUIRE(F::MayFit(Builder,Live,B,Fit,Request));
    Builder.Builder={};
    REQUIRE(!F::MayFit(Builder,Live,B,Fit,Request));
    Q::StockPiece Piece{Fit.Item,S.Stock.Length,{},false,true};
    REQUIRE(Q::ReserveBeam(Claims,Hold,Bay,Request,R.Stock,R.Installed,Arrival,Piece,Fit.Actor,10,30,true)==Q::Result::Applied);
    auto Rival=Request; ++Rival.Operation; Rival.ClaimRevision=Claims.Revision;
    REQUIRE(Q::ReserveBeam(Claims,Second,Bay,Rival,R.Stock,R.Installed,Arrival,Piece,Fit.Actor,11,30,true)==Q::Result::Blocked);
    Q::BeamInstallation Stage;
    REQUIRE(Q::StageBeamInstall(Bay,Hold,Request,Claims,Piece,Rack,R.Stock,R.Installed,Arrival,
        {91,501,4,8,11,1004,4,15,Fit.Actor},{true,true,true,true},12,Stage)==Q::Result::Applied);
    R.Stock=Stage.Receipt.Stack; R.Installed=Stage.Receipt.Assembly;
    R.Event=Stage.Receipt.Event; R.Accepted=Fit;
    REQUIRE(C::Consistent(R) && R.Receipt()==Stage.Receipt);
    const auto Installed=Q::StageFittedLoad(Pack,Stage,Pack.Revision,B.SiteTile,true);
    REQUIRE(Installed.Status==Q::PackResult::Ready);
    REQUIRE(Installed.Graph.Nodes[Q::FindPack(Installed.Graph,103)]==Original.Nodes[Q::FindPack(Original,103)]);
    G.Number=2; G.Waymark=Next; G.Camp=Payload(Rack,Stage.Claims,Installed.Graph,*Site,Offset);
    const auto Code=C::Publish(G,1,Land.Land,B,Authority,Disk);
    if (Disk.Fault=="damage") {REQUIRE(Code==Result::Damaged); return 0;}
    if (Code==Result::Stale) return 42;
    REQUIRE(Code==Result::Ready);
    return 0;
}
