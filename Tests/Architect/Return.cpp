// Specialist only. Compile on the same source tree as the four owner returns.
#include "Architect/Repair.h"
#include "Keystone/Stock.h"
#include "Artisan/BeamReceipt.h"
#include "Quartermaster/BeamDelivery.h"
#include "Fixture.h"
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
        REQUIRE(Previous+1==Number && Number<=2);
        if (Previous && !fs::exists("1.visible")) return Result::Stale;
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
Buffer Payload(const Q::MemberStack& Rack,const Q::MaterialClaims& Claims)
{
    C::Writer W;
    W.Add(Q::EncodeMemberStack(Rack)); W.Add(Q::EncodeClaims(Claims));
    return W.Data;
}
struct Host
{
    A::Survey Survey;
    Result ReadMark(C::Bytes B,C::Mark& M) const {return Fixture::ReadMark(B,M);}
    Result ValidateCamp(C::Bytes B,const C::Repair& R,std::span<const C::Piece> Homes) const
    {
        Q::MemberStack Rack;
        Q::MaterialClaims Claims;
        if (B.size()<Q::MemberStackBytes ||
            !Q::DecodeMemberStack(B.first(Q::MemberStackBytes),R.Site.World,Rack) ||
            !Q::DecodeClaims(B.subspan(Q::MemberStackBytes),R.Site.World,Claims) ||
            Rack.Count!=1 || Rack.Members[0].Ref!=Q::ItemRef{R.Offcut.Item,R.Offcut.History} ||
            A::Anchors(Survey,Homes,R.Accepted.PieceId)!=A::Block::Clear) return Result::Damaged;
        if (R.Accepted.Operation && (Claims.Last.Step!=Q::ClaimStep::Consume ||
            Claims.Last.Id!=R.Accepted.Operation)) return Result::Damaged;
        return Result::Ready;
    }
};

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
    const A::Survey S{Bay.World,Bay.Rules,Bay.Site,Bay.SiteVersion,Bay.Assembly,Bay.Slot,Bay.Neighbor,
        Bay.StockTile,Bay.SiteTile,Bay.Stack,Bay.StockOwner,Bay.Owner,Bay.Material,Bay.DefinitionVersion,
        Fit.StockRevision,Fit.SiteRevision,1,Spec.Revision,{Fit.Item,Fit.History},
        {int(D.Length/1000),int(D.Width/1000),int(D.Depth/1000)},
        {{1500,1620,0,100,2600},{1500,1620,0,100,2600},80,60,100,100},
        {{0,0,500},0},B.Socket,B.OpenSocket,B.Masonry,B.Left,B.Right};
    REQUIRE(A::SameBay(S,B));
    Host Authority{S};
    Store Disk{argv[3],argv[4]};
    C::Generation G;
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
        const Q::BeamOffer Offer{Bay,779,89,1,7,Rack.Members[0].Ref};
        REQUIRE(Q::StageBeamDelivery(Bay,Rack,Stock,R.Installed,R.Shaped,Offer,
            {B.StockOwner,B.Owner,true,true,true,true,true},1003,3,Transfer)==Q::Result::Applied);
        R.Delivered=Transfer.Delivered; R.Stock=Transfer.Stock;
        G.Camp=Payload(Transfer.Rack,Cut.Cut.Claims);
        REQUIRE(C::Publish(G,0,Land.Land,B,Authority,Disk)==Result::Ready);
        return 0;
    }
    const bool Read=Mode=="rejoin" || Mode=="retry";
    REQUIRE(C::Open(Fixture::ReadFile(Read ? "2.visible" : "1.visible"),Read ? 2 : 1,Land.Land,B,Authority,G)==Result::Ready);
    auto& R=G.Mill;
    C::Mark Before;
    std::vector<C::Piece> Homes;
    REQUIRE(Fixture::ReadMark(G.Waymark,Before)==Result::Ready && C::ReadHomes(Before,Homes)==Result::Ready);
    if (Read)
    {
        const auto Reply=C::Rejoin(R,B,Fit,true);
        REQUIRE(Reply.Status==Result::Replay && Reply.Item==100 && Reply.Event==1004 &&
            Reply.Operation==780 && Reply.PieceId==Fit.PieceId && Reply.Remaining==2);
        REQUIRE(C::Rejoin(R,B,Fit,false).Status==Result::Denied);
        auto Other=Fit; ++Other.Item;
        REQUIRE(C::Rejoin(R,B,Other,true).Status==Result::Conflict);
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
    REQUIRE(Check(Homes,false)==A::Block::Rights && Check(Homes,true,A::Block::Passage)==A::Block::Passage);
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
    REQUIRE(Check(Homes)==A::Block::Clear);
    C::Mark After;
    auto Next=Fixture::BuildMark(Legacy,B,Fit,true);
    REQUIRE(Fixture::ReadMark(Next,After)==Result::Ready && C::ReadHomes(After,Changed)==Result::Ready);
    REQUIRE(A::Appended(S,Fit,Homes,Changed) && Check(Changed)==A::Block::Stale);
    Changed.back().At[2]+=.25;
    REQUIRE(!A::Appended(S,Fit,Homes,Changed));
    auto Claims=Cut.Cut.Claims;
    Q::BeamHold Hold,Second;
    const Q::BeamFit Request{Bay,Fit.Operation,Fit.Actor,Fit.StockRevision,Fit.SiteRevision,Claims.Revision,S.Delivered};
    Q::StockPiece Piece{Fit.Item,S.Stock.Length,{},false,true};
    REQUIRE(Q::ReserveBeam(Claims,Hold,Bay,Request,R.Stock,R.Installed,R.Delivered,Piece,Fit.Actor,10,30,true)==Q::Result::Applied);
    auto Rival=Request; ++Rival.Operation; Rival.ClaimRevision=Claims.Revision;
    REQUIRE(Q::ReserveBeam(Claims,Second,Bay,Rival,R.Stock,R.Installed,R.Delivered,Piece,Fit.Actor,11,30,true)==Q::Result::Blocked);
    Q::MemberStack Rack;
    REQUIRE(Q::DecodeMemberStack(C::Bytes(G.Camp).first(Q::MemberStackBytes),91,Rack));
    Q::BeamInstallation Stage;
    REQUIRE(Q::StageBeamInstall(Bay,Hold,Request,Claims,Piece,Rack,R.Stock,R.Installed,R.Delivered,
        {91,501,4,8,11,1004,4,15,Fit.Actor},{true,true,true,true},12,Stage)==Q::Result::Applied);
    R.Stock=Stage.Receipt.Stack; R.Installed=Stage.Receipt.Assembly;
    R.Event=Stage.Receipt.Event; R.Accepted=Fit;
    REQUIRE(C::Consistent(R) && R.Receipt()==Stage.Receipt);
    G.Number=2; G.Waymark=Next; G.Camp=Payload(Rack,Stage.Claims);
    const auto Code=C::Publish(G,1,Land.Land,B,Authority,Disk);
    if (Disk.Fault=="damage") {REQUIRE(Code==Result::Damaged); return 0;}
    if (Code==Result::Stale) return 42;
    REQUIRE(Code==Result::Ready);
    return 0;
}
