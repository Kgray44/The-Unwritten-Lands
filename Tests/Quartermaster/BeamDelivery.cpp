#include "../../Source/UnwrittenLands/Quartermaster/BeamDelivery.h"
#include "../../Source/UnwrittenLands/Quartermaster/FieldStack.h"
#include "../../Source/UnwrittenLands/Quartermaster/TimberPattern.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string_view>
#ifdef QM_CONTINUUM
#include "Fixture.h"
#endif

using namespace Quartermaster;
namespace
{
// Willowbend shared fixture. No stock, saves or permissions imported from play.
constexpr BeamBay Bay{91,4,500,6,501,11,12,14,15,90,7,8,70,3};
constexpr BeamOffer Offer{Bay,779,89,1,7,{100,1001}};
constexpr BeamFit Fit{Bay,780,8,8,4,0,{100,1003}};
constexpr InstallationOrder Order{91,501,4,8,11,1004,4,15,8};
constexpr InstalledSet Frame{91,501,4};
constexpr BeamConsent Yes{7,8,true,true,true,true,true};
constexpr InstallationAccess Allowed{true,true,true,true};
constexpr StockPiece Timber{100,3240,{},false,true};

struct Mill
{
    ItemHistory Source{91,1000,95,69,1,14,1020,7,HistoryKind::Gathered};
    ItemHistory Shaped{91,1001,100,70,2,14,0,7,HistoryKind::Crafted,1};
    ItemHistory Offcut{};
    MemberStack Rack{91,89,1,70,2},Stock{91,90,7,70,2};
    Mill()
    {
        Source.Facts={KnownMass,14000};
        Shaped.Parents[0]={95,1000};
        Shaped.Context=620;
        Shaped.Facts={KnownMass|KnownLength,12000,3240};
        Offcut=Shaped; Offcut.History=1002; Offcut.Item=103;
        Offcut.Facts={KnownMass,1800};
        Rack.Members[0]={{100,1001}}; Rack.Members[1]={{103,1002}};
        Stock.Members[0]={{101,1010}}; Stock.Members[1]={{102,1020}};
    }
};

BeamDelivery Deliver(const Mill& M)
{
    BeamDelivery D;
    const auto Try=[&](BeamConsent A){
        return StageBeamDelivery(Bay,M.Rack,M.Stock,Frame,M.Shaped,Offer,A,1003,3,D);
    };
    auto Missing=Yes; Missing.Accepted=false;
    assert(Try(Missing)==Result::Denied && !D.Delivered.Item);
    assert(LocateBeam(Offer,M.Rack,M.Stock,Frame,true)==BeamHome::GiverRack);
    auto Full=Yes; Full.Capacity=false;
    assert(Try(Full)==Result::Blocked && !D.Delivered.Item);
    auto Other=Yes; Other.Receiver=7;
    assert(Try(Other)==Result::Denied);
    assert(Try(Yes)==Result::Applied);
    assert(M.Rack.Count==2 && M.Stock.Count==2); // process disconnects before commit
    assert(Try(Yes)==Result::Applied && D.Rack.Count==1 && D.Stock.Count==3);
    assert(D.Rack.Members[0]==M.Rack.Members[1] && D.Stock.Members[0].Ref==Fit.Member);
    assert(D.Delivered.Context==779 && D.Delivered.Parents[0]==Offer.Prepared);
    BeamDelivery Again;
    assert(StageBeamDelivery(Bay,D.Rack,D.Stock,Frame,M.Shaped,Offer,Yes,1005,4,Again)==Result::Stale);
    assert(!Again.Delivered.Item);
    auto Changed=Offer; Changed.Prepared={103,1002};
    assert(ReadBeamDelivery(Offer,Changed,D.Delivered,D.Rack,D.Stock,Frame,true,true)==Result::Conflict);
    assert(ReadBeamDelivery(Offer,Offer,D.Delivered,D.Rack,D.Stock,Frame,false,true)==Result::Denied);
    assert(ReadBeamDelivery(Offer,Offer,D.Delivered,D.Rack,D.Stock,Frame,true,true)==Result::Replay);
    return D;
}

void ExerciseFailures(const BeamDelivery& D)
{
    auto C=NewClaims(Bay.World);
    BeamHold H;
    BeamInstallation Unchanged;
    const auto Reserve=[&](BeamFit I,std::uint64_t Actor) {
        return ReserveBeam(C,H,Bay,I,D.Stock,Frame,D.Delivered,Timber,Actor,10,30,true);
    };
    const auto Install=[&](BeamFit I,InstallationAccess Access,std::uint64_t Now) {
        return StageBeamInstall(Bay,H,I,C,Timber,D.Rack,D.Stock,Frame,D.Delivered,Order,Access,Now,Unchanged);
    };
    assert(Install(Fit,Allowed,11)==Result::Stale);
    auto Wrong=Fit; Wrong.Bay.Slot=12;
    assert(Reserve(Wrong,8)==Result::Stale);
    assert(Reserve(Fit,7)==Result::Denied);
    Wrong.Bay.Slot=13;
    assert(ReserveBeam(C,H,Wrong.Bay,Wrong,D.Stock,Frame,D.Delivered,Timber,8,10,30,true)==Result::Conflict);
    assert(!C.Revision && !H.Intent.Operation);
    assert(Reserve(Fit,8)==Result::Applied);
    const auto Original=C;
    assert(Reserve(Fit,8)==Result::Replay && C==Original);
    auto Rival=Fit; Rival.Operation=781; Rival.ClaimRevision=C.Revision;
    assert(Reserve(Rival,8)==Result::Conflict);
    BeamHold Other;
    assert(ReserveBeam(C,Other,Bay,Rival,D.Stock,Frame,D.Delivered,Timber,8,12,31,true)==Result::Blocked);
    assert(C==Original && !Other.Intent.Operation);
    const auto Mask=FieldAvailability(D.Stock,C);
    assert(Mask.Members[0].Reserved && !PickMembers(Mask,{&Timber.Id,1},true).Count);
    assert(!D.Stock.Members[0].Reserved);
    assert(Install(Wrong,Allowed,13)==Result::Stale);
    auto Misdirected=H; Misdirected.Intent=Wrong;
    auto MovedOrder=Order; MovedOrder.Slot=13;
    assert(StageBeamInstall(Wrong.Bay,Misdirected,Wrong,C,Timber,D.Rack,D.Stock,Frame,D.Delivered,
                            MovedOrder,Allowed,13,Unchanged)==Result::Conflict);
    assert(!Unchanged.Receipt.Transaction && C==Original);
    assert(Install(Fit,Allowed,30)==Result::Stale);
    assert(ReleaseBeam(C,H,Rival,true)==Result::Stale);
    assert(ReleaseBeam(C,H,Fit,false)==Result::Denied && C==Original);
    assert(ReleaseBeam(C,H,Fit,true)==Result::Applied && !H.Intent.Operation);
    assert(Reserve(Fit,8)==Result::Stale); // delayed reserve after cancel
    assert(Install(Fit,Allowed,14)==Result::Stale);
    Rival.ClaimRevision=C.Revision;
    assert(Reserve(Rival,8)==Result::Applied);
    const std::array<PatternSection,3> Pattern{{{{0,0,0},50},{{1620,0,0},50},{{3240,0,0},50}}};
    const std::array<TimberSection,3> Survey{{{{0,0,0},70,true},{{1620,0,0},40,true},{{3240,0,0},70,true}}};
    auto Access=Allowed;
    const auto Test=AssessTimberPattern(Pattern,Survey,5,1700,10,true);
    assert(Test.Status==PatternFit::TooThin && Test.Section==1);
    Access.Compatible=Test.Status==PatternFit::FitsSampled;
    assert(Install(Rival,Access,15)==Result::Denied && !Unchanged.Receipt.Transaction);
    assert(ReleaseBeam(C,H,Rival,true)==Result::Applied);
    assert(FieldAvailability(D.Stock,C)==D.Stock);
    assert(LocateBeam(Offer,D.Rack,D.Stock,Frame,true,&D.Delivered)==BeamHome::StagingStack);
    Rival.ClaimRevision=C.Revision; ++Rival.Operation;
    assert(Reserve(Rival,8)==Result::Applied && Install(Rival,Allowed,16)==Result::Applied);
    // Lose the candidate before Core publishes it, then disconnect.
    assert(ReleaseBeam(C,H,Rival,true)==Result::Applied);
    assert(D.Stock.Members[0].Ref==Fit.Member && FieldAvailability(D.Stock,C)==D.Stock);
}

BeamInstallation Install(const BeamDelivery& D)
{
    auto Claims=NewClaims(Bay.World);
    BeamHold H;
    assert(ReserveBeam(Claims,H,Bay,Fit,D.Stock,Frame,D.Delivered,Timber,8,10,30,true)==Result::Applied);
    MaterialClaims Restored;
    assert(DecodeClaims(EncodeClaims(Claims),91,Restored) && Restored==Claims);
    BeamInstallation Pending;
    assert(StageBeamInstall(Bay,H,Fit,Restored,Timber,D.Rack,D.Stock,Frame,D.Delivered,
                            Order,Allowed,11,Pending)==Result::Applied);
    const auto& R=Pending.Receipt;
    assert(R.Transaction==780 && R.Event.History==1004 && R.Event.Item==100 && R.Slot==11);
    assert(R.Stack.Count==2 && R.Assembly.Count==1 && Pending.Claims.Last.Step==ClaimStep::Consume);
    assert(Pending.Claims.Revision==3 && Restored.Revision==1);
    assert(!FieldAvailability(D.Stock,Pending.Claims).Id);
    BeamInstallation None;
    assert(StageBeamInstall(Bay,H,Fit,Pending.Claims,Timber,D.Rack,R.Stack,R.Assembly,D.Delivered,
                            Order,Allowed,12,None)==Result::Stale && !None.Receipt.Transaction);
    return Pending;
}

void PhysicalLoad(const Mill& M,const BeamDelivery& D,const BeamInstallation& Installed)
{
    // Post-cut support projection with stone and offcut still on the bench.
    constexpr PackLimits Limits{50000,100000,{4000,300,300},{4000,300,300}};
    PackGraph G{91,4,5};
    G.Nodes[0]={14,0,{1,1,{1,1,1}},Limits,true};
    G.Nodes[1]={15,0,{1,1,{1,1,1}},Limits,true};
    G.Nodes[2]={96,14,{850,320,{120,70,45}}};
    G.Nodes[3]={100,14,{12000,20736,{3240,80,80}}};
    G.Nodes[4]={103,14,{1800,3111,{486,80,80}}};
    auto Impostor=Yes; Impostor.Receiver=9;
    assert(StageBeamLoad(G,D,M.Shaped,4,14,15,Impostor).Status==PackResult::Denied);
    assert(StageBeamLoad(G,D,M.Shaped,4,14,16,Yes).Status==PackResult::Stale);
    const auto Move=StageBeamLoad(G,D,M.Shaped,4,14,15,Yes);
    assert(Move.Status==PackResult::Ready && LoadOf(Move.Graph,15).Contents.MassGrams==12000);
    assert(LoadOf(Move.Graph,14).Contents.MassGrams==2650);
    G.Nodes[1].Limits.MassGrams=11999;
    const auto TooHeavy=StageBeamLoad(G,D,M.Shaped,4,14,15,Yes);
    assert(TooHeavy.Status==PackResult::Mass && TooHeavy.Graph==G);
    const auto Done=StageFittedLoad(Move.Graph,Installed,5,15,true);
    assert(Done.Status==PackResult::Ready && FindPack(Done.Graph,100)==MaxPackNodes);
    assert(LoadOf(Done.Graph,15).Contents.MassGrams==0 && LoadOf(Done.Graph,14).Contents.MassGrams==2650);
    assert(Done.Graph.Nodes[FindPack(Done.Graph,103)]==G.Nodes[4]);
    assert(StageFittedLoad(Done.Graph,Installed,5,15,true).Status==PackResult::Stale);
}

void Verify(const Mill& M,const MemberStack& Rack,const ItemHistory& Delivered,
            const InstallationReceipt& R,const MaterialClaims& Claims)
{
    assert(Claims.Last.Id==Fit.Operation && Claims.Last.Step==ClaimStep::Consume);
    assert(Claims.Entries[0].Piece==Fit.Member.Item && Claims.Entries[0].Part.End==Timber.LengthMm);
    assert(Rack.Count==1 && Rack.Members[0]==M.Rack.Members[1] && Rack.Members[0].Ref.Item==M.Offcut.Item);
    assert(R.Stack.Members==M.Stock.Members && R.Stack.Count==2 && R.Assembly.Count==1);
    assert(R.Assembly.Members[0].Slot==11 && R.Assembly.Members[0].Ref.Item==100);
    assert(Delivered.Context==Offer.Operation && Delivered.Parents[0]==Offer.Prepared);
    assert(M.Shaped.Facts.MassGrams+M.Offcut.Facts.MassGrams+200==M.Source.Facts.MassGrams);
    const std::array Chain{M.Source,M.Shaped,M.Offcut,Delivered};
    const auto Trace=TraceHistory(R.Event,Chain,true);
    assert(Trace.Status==HistoryStatus::Complete && Trace.Events.size()==4 && Trace.Events.front()==M.Source);
    assert(TraceHistory(M.Offcut,Chain,true).Status==HistoryStatus::Complete);
    const auto Reply=[&](const BeamFit& I,const MemberStack& Source,const MemberStack& Stock,bool CanRead){
        return ReadBeamInstall(Offer,Fit,I,Delivered,R,Source,Stock,R.Assembly,true,CanRead);
    };
    assert(Reply(Fit,Rack,R.Stack,true)==Result::Replay);
    auto OtherRack=Rack; ++OtherRack.Id;
    assert(Reply(Fit,OtherRack,R.Stack,true)==Result::Conflict);
    assert(LocateBeam(Offer,Rack,R.Stack,R.Assembly,true,&Delivered,&Fit,&R)==BeamHome::Installed);
    assert(LocateBeam(Offer,M.Rack,R.Stack,R.Assembly,true,&Delivered,&Fit,&R)==BeamHome::Unknown);
    assert(LocateBeam(Offer,Rack,R.Stack,R.Assembly,false,&Delivered,&Fit,&R)==BeamHome::Unknown);
    assert(Reply(Fit,Rack,R.Stack,false)==Result::Denied);
    assert(Reply(Fit,M.Rack,R.Stack,true)==Result::Conflict); // duplicate item on giver
    assert(Reply(Fit,Rack,M.Stock,true)==Result::Conflict);
    auto Changed=Fit; Changed.Actor=7;
    assert(Reply(Changed,Rack,R.Stack,true)==Result::Conflict);
    Changed=Fit; ++Changed.Operation;
    assert(Reply(Changed,Rack,R.Stack,true)==Result::Stale);
    assert(ReadBeamDelivery(Offer,Offer,Delivered,Rack,R.Stack,R.Assembly,true,true)==Result::Stale);
    std::puts("PASS Willowbend 779 -> 780, 100/1001 -> 1003 -> 1004, bay 501/11, spare 101+102, offcut 103, loss 200 g");
}

#ifdef QM_CONTINUUM
// Feed the actual Continuum candidate a synthetic HomeSave v1 projection.
// No native placement, Waymark file or generated terrain is asserted here.
Continuum::Mark MarkFor(bool Fitted)
{
    using Continuum::Piece;
    const auto& S=Fixture::Site;
    Continuum::Mark Mark;
    Mark.Land.World={91};
    const std::array Pieces{
        Piece{S.Masonry,{73},{},{0,0,500},6},Piece{S.Left,{73},S.Masonry,{171,171,500},15},
        Piece{S.Right,{73},S.Masonry,{171,-171,500},15,18,3},
        Piece{Fixture::Fit.PieceId,Fixture::Fit.Builder,S.Masonry,{171,0,760},16}};
    Continuum::Writer W;
    W.Put(0x01014d48,4); W.Id(Mark.Land.World); W.Put(Fitted ? 4 : 3,1);
    for (const auto& P : Pieces)
    {
        if (!Fitted && P.Kind==16) break;
        W.Id(P.Id); W.Id(P.Builder); W.Id(P.Base);
        for (double X : P.At) W.Put(std::bit_cast<Continuum::Key>(X));
        for (auto V : {P.Kind,P.Turn,P.Socket,P.Active,P.Finish}) W.Put(V,1);
    }
    W.Put(Continuum::Checksum(W.Data),4);
    Mark.Homes=W.Data;
    return Mark;
}
void CheckPeerBoundary(const Mill& M,const BeamDelivery& D,const InstallationReceipt& R)
{
    auto Input=Fixture::Prepared();
    assert(Input.Source==M.Source && Input.Shaped==M.Shaped && Input.Offcut==M.Offcut);
    assert(Input.Stock==D.Stock && Input.Delivered==D.Delivered && Input.Installed==Frame);
    Input.Stock=D.Stock; Input.Delivered=D.Delivered;
    Continuum::Repair Next;
    const auto& S=Fixture::Site;
    assert(Continuum::StageRepair(Input,S,Fixture::Fit,MarkFor(false),MarkFor(true),Allowed,
                                  true,1004,4,Next)==Continuum::Result::Ready);
    assert(Next.Receipt()==R);
    assert(Continuum::Rejoin(Next,S,Fixture::Fit,true).Status==Continuum::Result::Replay);
    std::puts("PASS Continuum StageRepair identical receipt and Rejoin replay, synthetic HomeData");
}
#endif

// Fixture-only round trip in a new directory. Core supplies the durable
// intent binding (Fit) and approved input history (Mill) on both sides.
template<class Record>
void Write(std::ofstream& File,const Record& Bytes)
{
    File.write(reinterpret_cast<const char*>(Bytes.data()),Bytes.size());
    assert(File.good());
}
template<class Record,class T>
void Read(std::ifstream& File,T& Out,bool (*Decode)(std::span<const std::uint8_t>,std::uint64_t,T&))
{
    Record Bytes{};
    File.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size());
    assert(File.good() && Decode(Bytes,91,Out));
}
}

int main(int argc,char** argv)
{
    const Mill M;
    if (argc==3 && std::string_view(argv[1])=="read")
    {
        std::ifstream In(argv[2],std::ios::binary);
        MemberStack Rack;
        ItemHistory Delivered;
        InstallationReceipt R;
        MaterialClaims Claims;
        Read<MemberStackRecord>(In,Rack,DecodeMemberStack);
        Read<ItemHistoryRecord>(In,Delivered,DecodeItemHistory);
        Read<InstallationReceiptRecord>(In,R,DecodeInstallationReceipt);
        Read<ClaimRecord>(In,Claims,DecodeClaims);
        assert(In.peek()==std::char_traits<char>::eof());
        Verify(M,Rack,Delivered,R,Claims);
        return 0;
    }
    const auto D=Deliver(M);
    ExerciseFailures(D);
    const auto P=Install(D);
    PhysicalLoad(M,D,P);
    Verify(M,D.Rack,D.Delivered,P.Receipt,P.Claims);
#ifdef QM_CONTINUUM
    CheckPeerBoundary(M,D,P.Receipt);
#endif
    if (argc==1) return 0;
    if (argc!=3 || std::string_view(argv[1])!="write" || std::filesystem::exists(argv[2])) return 2;
    std::ofstream Out(argv[2],std::ios::binary);
    Write(Out,EncodeMemberStack(D.Rack));
    Write(Out,EncodeItemHistory(D.Delivered));
    Write(Out,EncodeInstallationReceipt(P.Receipt));
    Write(Out,EncodeClaims(P.Claims));
    Out.close();
    return Out.good() ? 0 : 1;
}
