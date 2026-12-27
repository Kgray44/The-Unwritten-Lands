#include "CampFixture.h"
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

using namespace Fixture;
namespace fs=std::filesystem;

struct Host
{
    Result ReadMark(Bytes Data,Mark& Out) const { return Fixture::ReadMark(Data,Out); }
    Result ValidateCamp(Bytes Data,const Repair& R,std::span<const Piece> Homes) const
    {
        Camp C;
        return Data.empty() ? Result::Ready : OpenCamp(Data,R,Homes,Inspect,C);
    }
};

static fs::path Slot(Key Number) { return std::to_string(Number)+".published"; }

// Private, single-Core fixture. Only immutable, numbered publications count.
// No-overwrite hard link gives one visibility point on NTFS and POSIX.
struct PrivateStore
{
    std::string Fault;
    std::string Temp;

    explicit PrivateStore(std::string Failure) : Fault(std::move(Failure))
    {
        // A crashed process may have left the staged name as a second link
        // to the committed image. Never truncate, reuse or promote that file.
        unsigned N=0;
        do { Temp="candidate-"+std::to_string(++N)+".tmp"; } while (fs::exists(Temp));
    }
    bool StageAndFlush(Bytes Image) const
    {
#ifdef _WIN32
        FILE* F=nullptr;
        if (fopen_s(&F,Temp.c_str(),"wbx")) return false;
#else
        FILE* F=std::fopen(Temp.c_str(),"wbx");
        if (!F) return false;
#endif
        const auto Target=Fault=="full" ? Image.size()/2 : Image.size();
        bool Good=std::fwrite(Image.data(),1,Target,F)==Target && !std::fflush(F);
#ifdef _WIN32
        Good=Good && !_commit(_fileno(F));
#else
        Good=Good && !fsync(fileno(F));
#endif
        return !std::fclose(F) && Good && Target==Image.size();
    }
    bool ReadStaged(Buffer& Out) const
    {
        Out=ReadFile(Temp.c_str());
        if (Fault=="bad-readback") Out.back()^=1;
        return true;
    }
    Result Promote(Key Previous,Key Number) const
    {
        if (Fault=="before") std::_Exit(71);
        if ((Previous && !fs::exists(Slot(Previous))) || fs::exists(Slot(Number))) return Result::Stale;
        std::error_code Error;
        fs::create_hard_link(Temp.c_str(),Slot(Number),Error);
        if (Error) return Result::Full;
        if (Fault=="after") std::_Exit(72);
        fs::remove(Temp.c_str());
        return Result::Ready;
    }
};

static Generation Initial(const Buffer& Legacy)
{
    return {1,BuildMark(Legacy,Site,Fit,false),Prepared(),{}};
}

static Generation Install(const Generation& Old,const Buffer& Legacy)
{
    Generation New{Old.Number+1,BuildMark(Legacy,Site,Fit,true),{},{}};
    Mark A,B;
    REQUIRE(ReadMark(Old.Waymark,A)==Result::Ready && ReadMark(New.Waymark,B)==Result::Ready);
    REQUIRE(StageRepair(Old.Mill,Site,Fit,A,B,{true,true,true,true},true,1004,4,New.Mill)==Result::Ready);
    return New;
}

// Match the public shape of the existing First Companion ready handshake.
// This is a host-side fixture. No network transport or native peer is implied.
struct Endpoint
{
    const void* Level;
    bool Authority=true,ClientReady=true;
    bool HasAuthority() const { return Authority; }
    const void* GetWorld() const { return Level; }
};
struct IslandView : Endpoint
{
    bool Ready=true;
    decltype(TaggedMark::WorldId) WorldId;
    std::int32_t AuthoredRevision;
    Word Digest;
    decltype(TaggedMark::Recipe) Recipe;

    explicit IslandView(const Identity& Land)
        : Endpoint{&Land},WorldId{Land.World[0],Land.World[1],Land.World[2],Land.World[3]},
          AuthoredRevision(Land.Authored),Digest(Land.Terrain),
          Recipe{Land.Seed,Land.Version,Land.Forest,Land.Bank,Land.Radius,Land.Relief} {}
};

static void Controls(const Buffer& Legacy,const Identity& Land)
{
    const auto First=Initial(Legacy),Next=Install(First,Legacy);
    Mark A,B;
    REQUIRE(ReadMark(First.Waymark,A)==Result::Ready && ReadMark(Next.Waymark,B)==Result::Ready);
    Endpoint Peer{&Land};
    IslandView Live(Land);
    const auto Lookup=[&](bool Allowed=true)
    {
        return CompanionReceipt(Peer,Live,Next,Site,Fit,Allowed,Host{});
    };
    REQUIRE(Lookup().Status==Result::Replay && Lookup(false).Status==Result::Denied && !Lookup(false).Item);
    Peer.ClientReady=false;
    REQUIRE(Lookup().Status==Result::Denied);
    Peer.ClientReady=true; Peer.Authority=false;
    REQUIRE(Lookup().Status==Result::Denied);
    Peer.Authority=true; Live.Level=&Legacy;
    REQUIRE(Lookup().Status==Result::Denied);
    Live.Level=&Land; ++Live.Digest;
    REQUIRE(Lookup().Status==Result::DifferentWorld);
    Live=IslandView(Land); ++Live.WorldId.D;
    REQUIRE(Lookup().Status==Result::DifferentWorld);
    Live=IslandView(Land); ++Live.Recipe.BankEdition;
    REQUIRE(Lookup().Status==Result::DifferentWorld);
    auto Changed=Fit; Changed.StockRevision--;
    Repair Unchanged=First.Mill;
    constexpr QM::InstallationAccess Valid{true,true,true,true};
    auto Try=[&](const Intent& I,QM::InstallationAccess Access,bool Admitted)
    {
        return StageRepair(First.Mill,Site,I,A,B,Access,Admitted,1004,4,Unchanged);
    };
    REQUIRE(Try(Changed,Valid,true)==Result::Stale);
    REQUIRE(Try(Fit,{},true)==Result::Denied && Try(Fit,Valid,false)==Result::Denied);
    REQUIRE(Unchanged==First.Mill);
    REQUIRE(Rejoin(Next.Mill,Site,Fit,false).Status==Result::Denied);
    REQUIRE(Rejoin(Next.Mill,Site,Changed,true).Status==Result::Conflict);
    Changed=Fit; ++Changed.Operation;
    REQUIRE(StageRepair(Next.Mill,Site,Changed,B,B,Valid,true,1005,5,Unchanged)==Result::Stale);
    REQUIRE(StageRepair(Next.Mill,Site,Fit,B,B,Valid,true,1005,5,Unchanged)==Result::Replay);
    REQUIRE(Unchanged==First.Mill);
    Buffer Blob;
    REQUIRE(Seal(Next,Land,Site,Host{},Blob)==Result::Ready);
    Generation Candidate=First;
    auto TryOpen=[&](const Identity& Expected,const Bay& Target=Site)
    {
        return Open(Blob,2,Expected,Target,Host{},Candidate);
    };
    auto Other=Land; ++Other.World[3];
    REQUIRE(TryOpen(Other)==Result::DifferentWorld);
    Other=Land; ++Other.Terrain;
    REQUIRE(TryOpen(Other)==Result::DifferentWorld);
    Other=Land; ++Other.Authored;
    REQUIRE(TryOpen(Other)==Result::DifferentWorld);
    Other=Land; Other.Region+="X";
    REQUIRE(TryOpen(Other)==Result::DifferentWorld);
    Other=Land; ++Other.Bank;
    REQUIRE(TryOpen(Other)==Result::DifferentWorld);
    auto Foreign=Site; ++Foreign.World;
    REQUIRE(TryOpen(Land,Foreign)==Result::DifferentWorld);
    Foreign=Site; ++Foreign.Slot;
    REQUIRE(TryOpen(Land,Foreign)==Result::DifferentWorld);
    for (std::size_t Length=0; Length<Blob.size(); Length+=137)
        REQUIRE(Open(Bytes(Blob).first(Length),2,Land,Site,Host{},Candidate)==Result::Damaged);
    Blob[4]=99;
    REQUIRE(TryOpen(Land)==Result::Future);
    REQUIRE(Candidate==First);
    auto Mixed=Next;
    Mixed.Waymark=First.Waymark;
    REQUIRE(Seal(Mixed,Land,Site,Host{},Blob)==Result::Damaged);
    Mixed=First; Mixed.Waymark=Next.Waymark;
    REQUIRE(Seal(Mixed,Land,Site,Host{},Blob)==Result::Damaged);
    Mixed=Next; ++Mixed.Mill.LossGrams;
    REQUIRE(Seal(Mixed,Land,Site,Host{},Blob)==Result::Damaged);
    Mixed=Next; Mixed.Mill.Stock.Members[0].Ref=Mixed.Mill.Event.Parents[0];
    REQUIRE(Seal(Mixed,Land,Site,Host{},Blob)==Result::Damaged);
    Mixed=Next; Mixed.Waymark.resize(MaxBytes+1);
    REQUIRE(Seal(Mixed,Land,Site,Host{},Blob)==Result::Full);
    std::vector<Piece> Pieces;
    REQUIRE(ReadHomes(B,Pieces)==Result::Ready);
    Pieces.back().Socket=Site.OpenSocket;
    REQUIRE(!MatchesBay(Next.Mill,Pieces));
    Pieces.pop_back(); Pieces.erase(Pieces.begin()+1);
    REQUIRE(!MatchesBay(First.Mill,Pieces));
    B.Homes.back()^=1;
    REQUIRE(ReadHomes(B,Pieces)==Result::Damaged);
    B.Homes.resize(8193);
    REQUIRE(ReadHomes(B,Pieces)==Result::Damaged);
    // Existing practice receipts still resume independently. Never import a rail as stock.
    auto Bank=QM::MakeFirstDelivery();
    REQUIRE(QM::Apply(Bank,{1,0,QM::Operation::PickUp},{true,true,true})==QM::Result::Applied);
    QM::State Resumed;
    const auto BankBytes=QM::Encode(Bank);
    REQUIRE(QM::RecoverPractice(BankBytes,Resumed).Accepted && Resumed==Bank);
    REQUIRE(Open(BankBytes,2,Land,Site,Host{},Candidate)==Result::Damaged && Candidate==First);
    std::puts("PASS stale, denied, replay, collision, identity, truncation, mixed generations, provenance, homes, practice isolation");
}

static std::vector<Piece> HomesOf(const Generation& G)
{
    Mark M;
    std::vector<Piece> Pieces;
    REQUIRE(ReadMark(G.Waymark,M)==Result::Ready && ReadHomes(M,Pieces)==Result::Ready);
    return Pieces;
}

static Generation AddCamp(const Generation& G,bool Travel)
{
    auto New=G;
    const auto Homes=HomesOf(G);
    Camp C;
    if (Travel)
    {
        REQUIRE(G.Number==3 && OpenCamp(G.Camp,G.Mill,Homes,Inspect,C)==Result::Ready);
        REQUIRE(Settle(C.Mill,Trip(C.Mill,900,7200),C.Rules,true,C.Mill)==Result::Ready);
    }
    else
    {
        REQUIRE(G.Number==2 && G.Camp.empty());
        C=Outing();
    }
    ++New.Number;
    REQUIRE(PackCamp(C,G.Mill,Homes,New.Camp)==Result::Ready);
    return New;
}

static void CampControls(const Generation& G)
{
    const auto Before=AddCamp(G,false);
    const auto Homes=HomesOf(G);
    Camp C;
    REQUIRE(OpenCamp(Before.Camp,G.Mill,Homes,Inspect,C)==Result::Ready);
    CheckTime(C);
    auto Load=C.Delivery.Last;
    --Load.GraphRevision;
    REQUIRE(QM::AdvanceCargo(C.Delivery,C.Inventory,Load,{true,true,true}).Status==QM::CargoResult::Conflict);
    ++Load.Sequence;
    REQUIRE(QM::AdvanceCargo(C.Delivery,C.Inventory,Load,{true,true,true}).Status==QM::CargoResult::Stale);
    auto Broken=C;
    Broken.Inventory.Nodes[3].Parent=301;
    Buffer Scratch;
    REQUIRE(PackCamp(Broken,G.Mill,Homes,Scratch)==Result::Conflict);
    Broken=C; Broken.Craft={62};
    REQUIRE(PackCamp(Broken,G.Mill,Homes,Scratch)==Result::Ready);
    Camp Out;
    REQUIRE(OpenCamp(Scratch,G.Mill,Homes,Inspect,Out)==Result::MissingContent && Out==Camp{});
    Scratch=Before.Camp;
    Scratch.back()^=1;
    REQUIRE(OpenCamp(Scratch,G.Mill,Homes,Inspect,Out)==Result::Damaged && Out==Camp{});
    Scratch[0]=2;
    REQUIRE(OpenCamp(Scratch,G.Mill,Homes,Inspect,Out)==Result::Future && Out==Camp{});
    REQUIRE(SharedHistory(G.Mill,C.Mill,false)==Milestones{});
    std::puts("PASS missing craft, stale cargo, machine damage, elapsed limits, history denial");
}

static void Compare(const Generation& G,const Buffer& Legacy)
{
    auto Expected=Initial(Legacy);
    if (G.Number>=2) Expected=Install(Expected,Legacy);
    if (G.Number>=3) Expected=AddCamp(Expected,false);
    if (G.Number>=4) Expected=AddCamp(Expected,true);
    REQUIRE(G==Expected);
    if (G.Number>=3)
    {
        Camp C;
        REQUIRE(OpenCamp(G.Camp,G.Mill,HomesOf(G),Inspect,C)==Result::Ready);
        const auto Replay=QM::AdvanceCargo(C.Delivery,C.Inventory,C.Delivery.Last,{true,true,true});
        REQUIRE(Replay.Status==QM::CargoResult::Replay && Replay.Graph==C.Inventory &&
                C.Inventory.Nodes[3].Parent==303 && C.Inventory.Nodes[4].Parent==304);
        const auto Events=SharedHistory(G.Mill,C.Mill,true);
        REQUIRE(Events.RepairOperation==780 && Events.FirstUsefulLoad==(G.Number==4 ? 900 : 0));
        if (G.Number==4)
        {
            auto W=C.Mill;
            REQUIRE(Settle(W,W.Last,C.Rules,true,W)==Result::Replay && W==C.Mill);
            REQUIRE(W.Logs==3 && W.Rack==7 && W.WorkingSeconds==5400 && W.Through==7800);
        }
        double Stored=0;
        REQUIRE(InspectMachine(C,&Stored)==Result::Ready);
        std::printf("tent=44 fire=45 canoe=60 mooring=61 hold=303 crate=304 cargo=305 wires=6 cell_J=%.6f "
                    "logs=%llu rack=%llu worked_s=%llu first_load=%llu\n",Stored,
                    static_cast<unsigned long long>(C.Mill.Logs),static_cast<unsigned long long>(C.Mill.Rack),
                    static_cast<unsigned long long>(C.Mill.WorkingSeconds),static_cast<unsigned long long>(C.Mill.FirstLoad));
    }
    const auto& R=G.Mill;
    std::printf("generation=%llu masonry=40 bearings=41,42 bay=11 neighbor=12:open item=100 stock=",
                static_cast<unsigned long long>(G.Number));
    for (std::size_t I=0; I<R.Stock.Count; ++I)
        std::printf("%s%llu",I?",":"",static_cast<unsigned long long>(R.Stock.Members[I].Ref.Item));
    std::printf(" installed=%zu stack_rev=%llu assembly_rev=%llu op=%llu\n",R.Installed.Count,
                static_cast<unsigned long long>(R.Stock.Revision),static_cast<unsigned long long>(R.Installed.Revision),
                static_cast<unsigned long long>(R.Accepted.Operation));
}

// Interoperate with Foundry's separate prepared-stock probe. All stock,
// operation, slot, party and provenance keys below come from its receipt.
// The GVAS mapping and Homestead bearings are private Continuum fixtures.
static void RackReturn(const Buffer& Legacy,const Identity& Land,bool Write,PrivateStore& Store)
{
    constexpr Bay Target{1,4,500,6,900,2,3,3000,5000,30,9,10,70,3,{40},{41},{42},0,1};
    constexpr Intent Order{77,1,2,101,1001,10,{43},{74}};
    QM::MemberStack Rack{1,20,1,70,2},Delivery{1,30,1,70};
    Rack.Members[0]={{100,1000}};
    Rack.Members[1]={{101,1001}};
    const auto Selection=QM::PickMembers(Rack,{&Order.Item,1},true);
    const auto Moved=QM::MoveMembers(Rack,Delivery,Selection,1,true,true,true);
    REQUIRE(Moved.Status==QM::PackResult::Ready);
    REQUIRE(QM::MoveMembers(Moved.Source,Moved.Destination,Selection,1,true,true,true).Status==QM::PackResult::Stale);
    Repair Ready;
    Ready.Site=Target;
    Ready.Rack=Moved.Source;
    Ready.Stock=Moved.Destination;
    Ready.Installed={1,900,1};
    Ready.Delivered={1,1001,101,70,1,3000,4000,9,QM::HistoryKind::Gathered};
    Ready.Delivered.Facts={QM::KnownLength|QM::KnownMass,24000,2400};
    Generation Before{1,BuildMark(Legacy,Target,Order,false),Ready,{}};
    Generation After{2,BuildMark(Legacy,Target,Order,true),{},{}};
    Mark A,B;
    REQUIRE(ReadMark(Before.Waymark,A)==Result::Ready && ReadMark(After.Waymark,B)==Result::Ready);
    REQUIRE(StageRepair(Ready,Target,Order,A,B,{true,true,true,true},true,1100,2,After.Mill)==Result::Ready);
    if (Write)
    {
        REQUIRE(Publish(Before,0,Land,Target,Host{},Store)==Result::Ready);
        REQUIRE(Publish(After,1,Land,Target,Host{},Store)==Result::Ready);
        return;
    }
    Generation Read;
    REQUIRE(Open(ReadFile(Slot(1)),1,Land,Target,Host{},Read)==Result::Ready && Read==Before);
    REQUIRE(Open(ReadFile(Slot(2)),2,Land,Target,Host{},Read)==Result::Ready && Read==After);
    const auto& R=Read.Mill;
    REQUIRE(R.Rack.Count==1 && R.Rack.Members[0]==Rack.Members[0] && R.Stock.Count==0);
    REQUIRE(R.Installed.Count==1 && R.Installed.Members[0].Ref.Item==101);
    REQUIRE(Rejoin(R,Target,Order,true).Remaining==1);
    auto Mixed=Read;
    Mixed.Mill.Rack=Rack;
    REQUIRE(Validate(Mixed,Land,Target,Host{})==Result::Damaged);
    Mixed.Mill.Rack.Revision=2;
    REQUIRE(Validate(Mixed,Land,Target,Host{})==Result::Damaged);
    // Compare every owner record when paired with an independently compiled writer.
    if (fs::exists("receipt.bin"))
    {
        const auto Same=[](const char* File,const auto& Record)
        {
            auto Data=ReadFile(File);
            REQUIRE(std::equal(Data.begin(),Data.end(),Record.begin(),Record.end()));
        };
        Same("prepared.bin",QM::EncodeItemHistory(R.Delivered));
        Same("before.bin",QM::EncodeMemberStack(Rack));
        Same("remaining.bin",QM::EncodeMemberStack(R.Rack));
        Same("delivered.bin",QM::EncodeMemberStack(Before.Mill.Stock));
        Same("site.bin",QM::EncodeMemberStack(R.Stock));
        Same("frame.bin",QM::EncodeInstalledSet(R.Installed));
        Same("receipt.bin",QM::EncodeInstallationReceipt(R.Receipt()));
        std::puts("Foundry seven records byte-identical");
    }
    std::puts("rack=100 site=empty frame=900 slot=2 installed=101 op=77 event=1100");
}

int main(int argc,char** argv)
{
    REQUIRE(argc==2 || argc==3);
    const std::string Mode=argv[1];
    const Buffer Legacy=ReadFile("legacy.sav");
    Mark Original;
    REQUIRE(ReadMark(Legacy,Original)==Result::Ready && Original.Homes.empty());
    const Identity Land=Original.Land;
    if (Mode=="legacy")
    {
        std::printf("legacy schema=%d bytes=%zu valid=1\n",Land.Schema,Legacy.size());
        return 0;
    }
    if (Mode=="controls") { Controls(Legacy,Land); return 0; }
    PrivateStore Store{argc==3 ? argv[2] : ""};
    if (Mode=="rack-write" || Mode=="rack-read")
    {
        RackReturn(Legacy,Land,Mode=="rack-write",Store);
        return 0;
    }
    if (Mode=="prepare")
    {
        REQUIRE(Publish(Initial(Legacy),0,Land,Site,Host{},Store)==Result::Ready);
        return 0;
    }
    Key Current=1;
    while (Current<4 && fs::exists(Slot(Current+1))) ++Current;
    const auto Image=ReadFile(Slot(Current));
    const auto Previous=Current>1 ? ReadFile(Slot(Current-1)) : Buffer{};
    Generation G;
    auto Code=Recover({Current,Image},{Current-1,Previous},false,Land,Site,Host{},G);
    if (Mode=="future" || Mode=="damaged" || Mode=="recover" || Mode=="restore")
    {
        REQUIRE(Code==(Mode=="future" ? Result::Future : Result::Damaged) && G.Number==0);
        std::puts(Explain(Code));
        auto Fallback=Recover({Current,Image},{Current-1,Previous},true,Land,Site,Host{},G);
        if (Mode!="recover" && Mode!="restore") { REQUIRE(Fallback==Code && !G.Number); return 0; }
        REQUIRE(Fallback==Result::Ready && G.Number==Current-1);
        Compare(G,Legacy);
        if (Mode=="restore")
        {
            // Private, confirmed restore with no live sessions. Both original
            // publications stay immutable. A new serial supersedes the damaged one.
            REQUIRE(Current==2 && G.Camp.empty());
            G.Number=Current+1;
            REQUIRE(Publish(G,Current,Land,Site,Host{},Store)==Result::Ready);
        }
        return 0;
    }
    REQUIRE(Code==Result::Ready);
    if (Mode=="restored")
    {
        auto Good=Initial(Legacy);
        Good.Number=3;
        REQUIRE(G==Good && Rejoin(G.Mill,Site,Fit,true).Status==Result::Stale);
        std::puts("restored=3 source=1 loose=3 installed=0");
        return 0;
    }
    if (Mode=="camp-controls") { CampControls(G); return 0; }
    if (Mode=="install" || Mode=="camp" || Mode=="away")
    {
        const auto Proposed=Mode=="install" ? Install(G,Legacy) : AddCamp(G,Mode=="away");
        auto Status=Publish(Proposed,G.Number,Land,Site,Host{},Store);
        if (Store.Fault=="full" || Store.Fault=="bad-readback")
        {
            REQUIRE(Status==(Store.Fault=="full" ? Result::Full : Result::Damaged));
            std::puts(Explain(Status));
            return 0;
        }
        REQUIRE(Status==Result::Ready);
        return 0;
    }
    if (Mode=="join")
    {
        auto Answer=CompanionReceipt(Endpoint{&Land},IslandView(Land),G,Site,Fit,true,Host{});
        REQUIRE(Answer.Status==Result::Replay && Answer.Operation==780 && Answer.Event==1004 &&
                Answer.Item==100 && Answer.PieceId==Fit.PieceId && Answer.Remaining==2 && Answer.Revision==5);
        std::printf("receipt %llu %llu %llu %u %llu\n",static_cast<unsigned long long>(Answer.Operation),
                    static_cast<unsigned long long>(Answer.Event),static_cast<unsigned long long>(Answer.Item),
                    Answer.PieceId[0],static_cast<unsigned long long>(Answer.Remaining));
        return 0;
    }
    else REQUIRE(Mode=="read");
    Compare(G,Legacy);
}
