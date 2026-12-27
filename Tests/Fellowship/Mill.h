#pragma once
// Disposable Core publication and clearance fixture for the pinned owner
// returns. Nothing here discovers a user slot or opens a network endpoint.
#include "Fellowship/Willowbend.h"
#include "Architect/Willowbend.h"
#include "Architect/MillSeats.h"
#include "Artisan/BeamReceipt.h"
#include "Echoes/PinnedSite.h"
#include "Echoes/RestoredBay.h"
#include "Keystone/Stock.h"
#include "Fixture.h"
#include <io.h>

namespace Trial
{
namespace F=Fellowship;
namespace A=Architect;
namespace C=Continuum;
namespace Q=Quartermaster;
namespace K=Keystone;
namespace fs=std::filesystem;
using C::Key;
using C::Result;

// Continuum's optional camp field carries the rest of this fixture's
// transaction. No sibling stock file or recoverable client-side copy.
struct Cargo
{
    Q::MemberStack Rack;
    Q::PackGraph Load;
    Q::MaterialClaims Claims;
    Q::BeamOffer Transfer;
    Key ClaimRevision=0;
    Echoes::Site Bank{};

    C::Buffer Encode() const
    {
        C::Writer W;
        W.Add(Q::EncodeMemberStack(Rack));
        W.Add(Q::EncodePackGraph(Load));
        W.Add(Q::EncodeClaims(Claims));
        W.Put(Transfer.Operation); W.Put(Transfer.Rack); W.Put(Transfer.RackRevision);
        W.Put(Transfer.StockRevision); W.Put(Transfer.Prepared.Item); W.Put(Transfer.Prepared.History);
        W.Put(ClaimRevision);
        Echoes::WriteSite(W,Bank);
        return W.Data;
    }

    bool Decode(C::Bytes Bytes,const C::Bay& Site,unsigned Terrain)
    {
        C::Reader R{Bytes};
        if (!Q::DecodeMemberStack(R.Take(Q::MemberStackBytes),Site.World,Rack) ||
            !Q::DecodePackGraph(R.Take(Q::PackGraphRecordSize),Site.World,Load) ||
            !Q::DecodeClaims(R.Take(Q::ClaimRecordSize),Site.World,Claims)) return false;
        Transfer={F::Address(Site),R.Get(),R.Get(),R.Get(),R.Get(),{R.Get(),R.Get()}};
        ClaimRevision=R.Get();
        const auto Pin=Echoes::ReadSite(R,Echoes::Mill,Terrain);
        if (!Pin || !R.End() || !Pin->Past.Bay.Matches(Site)) return false;
        Bank=*Pin;
        return true;
    }
};

struct Store
{
    fs::path Temp;
    bool Damage=false;
    bool StageAndFlush(C::Bytes B) const
    {
        FILE* File=nullptr;
        if (_wfopen_s(&File,Temp.c_str(),L"wbx") || !File) return false;
        const bool Ok=std::fwrite(B.data(),1,B.size(),File)==B.size() &&
            !std::fflush(File) && !_commit(_fileno(File));
        return !std::fclose(File) && Ok;
    }
    bool ReadStaged(C::Buffer& B) const
    {
        B=Fixture::ReadFile(Temp);
        if (Damage) B.back()^=1;
        return true;
    }
    Result Promote(Key Previous,Key Number) const
    {
        REQUIRE(Previous+1==Number && Number<=3);
        if (Previous==2 && !fs::exists("2.visible")) return Result::Stale;
        std::error_code Error;
        fs::create_hard_link(Temp,std::to_string(Number)+".visible",Error);
        return Error ? Result::Stale : Result::Ready;
    }
};

struct Mill
{
    C::Bay Site=Fixture::Site;
    C::Intent Fit=Fixture::Fit;
    C::Buffer Legacy=Fixture::ReadFile("legacy.sav");
    Artisan::BeamReceipt Cut;
    C::Mark Mark;
    A::Survey Survey;
    K::Specimen Beam;
    Echoes::Room Room;
    int AcrossMm=0;
    C::Generation Published;
    Cargo Goods;
    Q::StockPiece Piece;
    Q::BeamOffer Offer;
    F::Descriptor Live;
    unsigned Publications=0;

    explicit Mill(bool Reverse)
    {
        if (Reverse) {std::swap(Site.StockOwner,Site.Owner); Fit.Actor=Site.Owner; Fit.Builder={73};}
        REQUIRE(Fixture::ReadMark(Legacy,Mark)==Result::Ready);
        const auto& L=Mark.Land;
        Live={{L.World,L.Authored,L.Terrain},Site.World,1,700,Site.Rules,1};
        const auto Input=Fixture::ReadFile("cut.bin");
        C::Reader R{Input};
        REQUIRE(Artisan::DecodeBeam(R.Take(Artisan::BeamBytes),Site.World,Cut));
        REQUIRE(Q::DecodePackGraph(R.Take(Q::PackGraphRecordSize),Site.World,Goods.Load));
        const auto& I=Cut.Intent;
        const auto& W=Cut.Survey.Wood;
        const auto& Mass=Cut.Yield.Product;
        Beam={I.World,0,Cut.Survey.Origin.NaturalSource,Cut.Product.Item,1,K::MillStock,K::Oak,
            K::Grade::MillSurveyed,{I.Mark.Length*1000,W.WidthMm*1000,W.DepthMm*1000,0,0},
            {Key(Mass.Dry*1000),Key(Mass.Water*1000),Cut.Product.Facts.MoisturePpm}};
        REQUIRE(K::CheckInventory(Beam,Cut.Product)==K::Check::Ready && K::CheckFit(Beam,1,K::MillJoint)==K::Fit::Within);
        Survey={I.World,I.Rules,I.Site,I.SiteRevision,I.Assembly,I.Bay,I.Neighbor,14,15,90,
            Site.StockOwner,Site.Owner,Cut.Product.Material,Cut.Pattern.DefinitionRevision,
            Fit.StockRevision,Fit.SiteRevision,1,Beam.Revision,{Fit.Item,Fit.History},
            {I.Mark.Length,W.WidthMm,W.DepthMm},{{},{},80,60,100,100},
            {{0,0,500},0},Site.Socket,Site.OpenSocket,Site.Masonry,Site.Left,Site.Right};
        REQUIRE(Echoes::Willowbend.Matches(Survey) && A::SameBay(Survey,Site));
        AcrossMm=Reverse ? 10 : 0;
        Piece={Cut.Product.Item,I.Mark.Length,{},false,true};
        Offer={F::Address(Site),779,89,1,7,{Cut.Product.Item,Cut.Product.History}};
        Key N=fs::exists("3.visible") ? 3 : (fs::exists("2.visible") ? 2 : 0);
        if (N)
        {
            Load(N);
            return;
        }
        // Only new profiles survey the reference bank. A restart must restore
        // the admitted pin with the stock and Waymark, even after a lost reply.
        const auto Ground=[](double X,double)
        {
            const bool Wet=X>=3.;
            return Echoes::Ground{Wet ? 4.2 : 4.96+std::max(0.,-X-4.)*.06,4.55,.06,true,Wet,false};
        };
        auto Bank=Echoes::Survey(Echoes::Mill,3,L.Terrain,{17,0.,0.,60,61,true},Ground);
        REQUIRE(Bank && Echoes::FromBend(*Bank,{-4.,17.,0.},Ground));
        Goods.Bank=*Bank;
        Mount();
        // Pre-transfer custody is the single post-cut input. There is no
        // Continuum repair generation until an actual delivery is accepted.
        Published.Number=1; // Artisan input generation
        Goods.Claims=Cut.Cut.Claims;
        Goods.Rack={91,89,1,70,2};
        Goods.Rack.Members[0]={Offer.Prepared};
        Goods.Rack.Members[1]={{Cut.Spare.Item,Cut.Spare.History}};
        auto& M=Published.Mill;
        M.Site=Site; M.Source=Cut.Survey.Origin; M.Shaped=Cut.Product; M.Offcut=Cut.Spare;
        M.LossGrams=Cut.Yield.Waste.Total();
        M.Stock={91,90,7,70,2}; M.Installed={91,501,4};
        M.Stock.Members[0]={{101,1010}}; M.Stock.Members[1]={{102,1020}};
        REQUIRE(Q::LocateBeam(Offer,Goods.Rack,M.Stock,M.Installed,true)==Q::BeamHome::GiverRack);
    }

    void Mount()
    {
        REQUIRE(Goods.Bank.Floor.Z*100.==Survey.Datum.Base.Z && Goods.Bank.Path.size()==37 &&
                !Goods.Bank.Approach.empty() && Goods.Bank.Terrain==Mark.Land.Terrain);
        Room=Echoes::Interior(Goods.Bank,{});
        REQUIRE(A::ReadSeats(Goods.Bank,Room,Survey) && Survey.Seats.Left.Top==2560 &&
                Survey.Seats.Left.Width==160 && Survey.Seats.Right==Survey.Seats.Left);
    }

    Result ReadMark(C::Bytes Bytes,C::Mark& Out) const {return Fixture::ReadMark(Bytes,Out);}
    Result ValidateCamp(C::Bytes Bytes,const C::Repair& R,std::span<const C::Piece> Homes) const
    {
        Cargo Loaded;
        if (!Loaded.Decode(Bytes,R.Site,Mark.Land.Terrain) ||
            (Goods.Bank.ReachId && Loaded.Bank!=Goods.Bank) ||
            Loaded.Bank.Floor.Z*100.!=Survey.Datum.Base.Z ||
            Loaded.Transfer!=Offer || R.Source!=Cut.Survey.Origin ||
            R.Shaped!=Cut.Product || R.Offcut!=Cut.Spare || Loaded.Rack.Count!=1 ||
            Loaded.Rack.Members[0].Ref!=Q::ItemRef{R.Offcut.Item,R.Offcut.History} ||
            Q::FindPack(Loaded.Load,Cut.Spare.Item)==Q::MaxPackNodes) return Result::Damaged;
        const auto History=Echoes::RestoredBay(Loaded.Bank,R,{},Homes,Survey,AcrossMm);
        if (!History || History->Coupling.State!=Echoes::Origin::Original) return Result::Damaged;
        const auto Index=Q::FindPack(Loaded.Load,R.Delivered.Item);
        if (!R.Accepted.Operation)
            return Index!=Q::MaxPackNodes && Loaded.Load.Nodes[Index].Parent==Site.SiteTile &&
                !Loaded.ClaimRevision && Loaded.Claims==Cut.Cut.Claims &&
                Q::LocateBeam(Offer,Loaded.Rack,R.Stock,R.Installed,true,&R.Delivered)==Q::BeamHome::StagingStack ?
                Result::Ready : Result::Damaged;
        if (History->Beam.State!=Echoes::Origin::Installed ||
            History->Beam.Operation!=Fit.Operation || History->Beam.Item!=Fit.Item ||
            History->Beam.HistoryId!=R.Event.History)
            return Result::Damaged;
        const auto Binding=Order(Loaded.ClaimRevision);
        const auto Receipt=R.Receipt();
        return R.Accepted==Fit && Index==Q::MaxPackNodes && Loaded.Claims.Last.Id==Fit.Operation &&
            Loaded.Claims.Last.Step==Q::ClaimStep::Consume && Loaded.Claims.Revision>=3 &&
            Loaded.Claims.Revision-3==Loaded.ClaimRevision &&
            Q::LocateBeam(Offer,Loaded.Rack,R.Stock,R.Installed,true,&R.Delivered,&Binding,&Receipt)==Q::BeamHome::Installed ?
            Result::Ready : Result::Damaged;
    }

    Q::BeamFit Order(Key Revision) const
    {
        return {F::Address(Site),Fit.Operation,Fit.Actor,Fit.StockRevision,Fit.SiteRevision,
                Revision,{Fit.Item,Fit.History}};
    }

    void Load(Key N)
    {
        REQUIRE(C::Open(Fixture::ReadFile(std::to_string(N)+".visible"),N,Mark.Land,Site,*this,Published)==Result::Ready);
        REQUIRE(Goods.Decode(Published.Camp,Site,Mark.Land.Terrain));
        Mount();
        auto Bad=Goods;
        ++Bad.Bank.Terrain;
        auto Altered=Published;
        Altered.Camp=Bad.Encode();
        REQUIRE(C::Validate(Altered,Mark.Land,Site,*this)==Result::Damaged);
        Altered.Camp=Published.Camp;
        Altered.Camp.pop_back();
        REQUIRE(C::Validate(Altered,Mark.Land,Site,*this)==Result::Damaged);
        Live.Generation=N;
        if (Published.Mill.Accepted.Operation)
        {
            auto Floating=Published;
            Floating.Waymark=Fixture::BuildMark(Legacy,Site,Fit,true);
            REQUIRE(C::Validate(Floating,Mark.Land,Site,*this)==Result::Damaged);
        }
    }

    Result Commit(C::Generation& Candidate,const Cargo& Next,bool Damage=false)
    {
        Candidate.Number=Published.Number+1;
        Candidate.Camp=Next.Encode();
        Store Disk{std::to_string(Candidate.Number)+"-"+std::to_string(++Publications)+".stage",Damage};
        auto Code=C::Publish(Candidate,Published.Number,Mark.Land,Site,*this,Disk);
        if (Code==Result::Ready) Load(Candidate.Number);
        return Code;
    }

    void Deliver(Q::BeamConsent Consent)
    {
        auto G=Published;
        auto& R=G.Mill;
        Q::BeamDelivery D;
        REQUIRE(Q::StageBeamDelivery(F::Address(Site),Goods.Rack,R.Stock,R.Installed,R.Shaped,
            Offer,Consent,1003,3,D)==Q::Result::Applied);
        const auto Moved=Q::StageBeamLoad(Goods.Load,D,R.Shaped,Goods.Load.Revision,14,15,Consent);
        REQUIRE(Moved.Status==Q::PackResult::Ready);
        R.Delivered=D.Delivered; R.Stock=D.Stock;
        G.Waymark=Fixture::BuildMark(Legacy,Site,Fit,false);
        REQUIRE(Commit(G,{D.Rack,Moved.Graph,Goods.Claims,D.Delivered.Accepted,0,Goods.Bank})==Result::Ready);
    }

    // Append one proposal to the fixture's already-validated HomeSave v1.
    // Native play uses Homestead's single EncodeHome path.
    C::Buffer WithMember(const C::Mark& Before,const C::Piece& P,std::size_t Count) const
    {
        C::Writer Data;
        Data.Put(0x01014d48,4); Data.Id(Before.Land.World); Data.Put(Count+1,1);
        Data.Add(C::Bytes(Before.Homes).subspan(21,Before.Homes.size()-25));
        Data.Id(P.Id); Data.Id(P.Builder); Data.Id(P.Base);
        for (double V : P.At) Data.Put(std::bit_cast<Key>(V));
        for (auto V : {P.Kind,P.Turn,P.Socket,P.Active,P.Finish}) Data.Put(V,1);
        Data.Put(C::Checksum(Data.Data),4);
        C::Writer W;
        W.Add(C::Bytes(Legacy).first(Legacy.size()-13));
        Fixture::Name(W,"HomeData"); Fixture::Name(W,"ArrayProperty"); W.Put(1,4);
        Fixture::Name(W,"ByteProperty"); W.Put(0,4);
        W.Put(Data.Data.size()+4,4); W.Put(0,1);
        W.Put(Data.Data.size(),4); W.Add(Data.Data);
        W.Add(C::Bytes(Legacy).last(13));
        return W.Data;
    }

    Result Install(const F::Participant& Caller,const Q::BeamHold& Hold,const Q::BeamFit& Bound,bool Damage)
    {
        auto G=Published;
        auto& R=G.Mill;
        C::Mark Before,After;
        std::vector<C::Piece> Old,New;
        REQUIRE(Fixture::ReadMark(G.Waymark,Before)==Result::Ready && C::ReadHomes(Before,Old)==Result::Ready);
        A::Fieldbook Book;
        Book.Select(Survey);
        if (AcrossMm)
            REQUIRE(Book.Input(A::Action::ToggleFree) && Book.Drag(AcrossMm,0,Survey.Stock.Length));
        const auto Proposed=A::Inspect(Book.View(),Survey,9,[&](A::Pose P){return A::RoomClearance(Room,Survey,P);});
        const auto At=Proposed.Centre;
        REQUIRE(Proposed.Fit.Ready() && Proposed.Fit.Left.Along==120 && Proposed.Fit.Right.Along==120 &&
                At.Z==756. && At.X==171.+AcrossMm*.1);
        G.Waymark=WithMember(Before,{Fit.PieceId,Fit.Builder,Site.Masonry,{At.X,At.Y,At.Z},16,
                                     C::Byte(Survey.Datum.Turn),Site.Socket},Old.size());
        REQUIRE(Fixture::ReadMark(G.Waymark,After)==Result::Ready && C::ReadHomes(After,New)==Result::Ready);
        Q::BeamArrival Arrival{R.Delivered,Goods.Transfer};
        A::VisitView Access{Caller.Session,Caller.From,Live,Caller.Current,A::Provenance::Delivered};
        const A::MillView Owners{Echoes::Mill,Cut,Beam,Arrival,Goods.Rack,R,Access};
        // Echoes kit clearance is independent of native Homestead collision.
        const auto Review=[&]{return A::ValidateFit(Owners,Book.View(),Survey,Fit,Before,After,Proposed.Fit.Reason);};
        ++Access.Link.Serial;
        REQUIRE(Review()==A::Block::Rights);
        Access.Link=Caller.From;
        REQUIRE(Review()==A::Block::Clear);
        auto PreviousPose=New;
        PreviousPose.back().At[2]=760.;
        REQUIRE(A::Anchors(Survey,PreviousPose,Fit.PieceId,AcrossMm)!=A::Block::Clear);
        Q::BeamInstallation Stage;
        REQUIRE(Q::StageBeamInstall(F::Address(Site),Hold,Bound,Goods.Claims,Piece,Goods.Rack,R.Stock,R.Installed,
            Arrival,{91,501,4,8,11,1004,4,15,Fit.Actor},{true,true,true,true},12,Stage)==Q::Result::Applied);
        auto Removed=Q::StageFittedLoad(Goods.Load,Stage,Goods.Load.Revision,Site.SiteTile,true);
        REQUIRE(Removed.Status==Q::PackResult::Ready);
        R.Stock=Stage.Receipt.Stack; R.Installed=Stage.Receipt.Assembly;
        R.Event=Stage.Receipt.Event; R.Accepted=Fit;
        REQUIRE(R.Receipt()==Stage.Receipt);
        return Commit(G,{Goods.Rack,Removed.Graph,Stage.Claims,Goods.Transfer,Bound.ClaimRevision,Goods.Bank},Damage);
    }
};
}
