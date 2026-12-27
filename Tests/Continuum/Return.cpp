#include "Fixture.h"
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
    Result ValidateCamp(Bytes Data,const Repair&,std::span<const Piece>) const
    {
        return Data.empty() ? Result::Ready : Result::Future;
    }
};

static fs::path Slot(Key Number) { return std::to_string(Number)+".published"; }

// Private, single-Core fixture. Only immutable, numbered publications count.
// No-overwrite hard link gives one visibility point on NTFS and POSIX.
struct PrivateStore
{
    std::string Fault;
    bool StageAndFlush(Bytes Image) const
    {
#ifdef _WIN32
        FILE* F=nullptr;
        if (fopen_s(&F,"candidate.tmp","wbx")) return false;
#else
        FILE* F=std::fopen("candidate.tmp","wbx");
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
        Out=ReadFile("candidate.tmp");
        if (Fault=="bad-readback") Out.back()^=1;
        return true;
    }
    Result Promote(Key Previous,Key Number) const
    {
        if (Fault=="before") std::_Exit(71);
        if ((Previous && !fs::exists(Slot(Previous))) || fs::exists(Slot(Number))) return Result::Stale;
        std::error_code Error;
        fs::create_hard_link("candidate.tmp",Slot(Number),Error);
        if (Error) return Result::Full;
        if (Fault=="after") std::_Exit(72);
        fs::remove("candidate.tmp");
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

static void Controls(const Buffer& Legacy,const Identity& Land)
{
    const auto First=Initial(Legacy),Next=Install(First,Legacy);
    Mark A,B;
    REQUIRE(ReadMark(First.Waymark,A)==Result::Ready && ReadMark(Next.Waymark,B)==Result::Ready);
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
    Blob[4]++;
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

static void Compare(const Generation& G,const Buffer& Legacy)
{
    const auto Expected=Initial(Legacy);
    REQUIRE(G==(G.Number==1 ? Expected : Install(Expected,Legacy)));
    const auto& R=G.Mill;
    std::printf("generation=%llu masonry=40 bearings=41,42 bay=11 neighbor=12:open item=100 stock=",
                static_cast<unsigned long long>(G.Number));
    for (std::size_t I=0; I<R.Stock.Count; ++I)
        std::printf("%s%llu",I?",":"",static_cast<unsigned long long>(R.Stock.Members[I].Ref.Item));
    std::printf(" installed=%zu stack_rev=%llu assembly_rev=%llu op=%llu\n",R.Installed.Count,
                static_cast<unsigned long long>(R.Stock.Revision),static_cast<unsigned long long>(R.Installed.Revision),
                static_cast<unsigned long long>(R.Accepted.Operation));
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
    if (Mode=="prepare")
    {
        REQUIRE(Publish(Initial(Legacy),0,Land,Site,Host{},Store)==Result::Ready);
        return 0;
    }
    const Key Current=fs::exists(Slot(2)) ? 2 : 1;
    const auto Image=ReadFile(Slot(Current));
    const auto Previous=Current>1 ? ReadFile(Slot(Current-1)) : Buffer{};
    Generation G;
    auto Code=Recover({Current,Image},{Current-1,Previous},false,Land,Site,Host{},G);
    if (Mode=="future" || Mode=="damaged" || Mode=="recover")
    {
        REQUIRE(Code==(Mode=="future" ? Result::Future : Result::Damaged) && G.Number==0);
        std::puts(Explain(Code));
        auto Fallback=Recover({Current,Image},{Current-1,Previous},true,Land,Site,Host{},G);
        if (Mode!="recover") { REQUIRE(Fallback==Code && !G.Number); return 0; }
        REQUIRE(Fallback==Result::Ready && G.Number==Current-1);
        Compare(G,Legacy);
        return 0;
    }
    REQUIRE(Code==Result::Ready);
    if (Mode=="install")
    {
        const auto Proposed=Install(G,Legacy);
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
        auto Answer=Rejoin(G.Mill,Site,Fit,true);
        REQUIRE(Answer.Status==Result::Replay && Answer.Operation==780 && Answer.Event==1004 &&
                Answer.Item==100 && Answer.PieceId==Fit.PieceId && Answer.Remaining==2 && Answer.Revision==5);
        std::puts("authorized receipt replay op=780 event=1004 item=100 piece=43 remaining=2");
    }
    else REQUIRE(Mode=="read");
    Compare(G,Legacy);
}
