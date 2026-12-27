// Optional combined test. The four specialist inputs are pinned in Run.ps1.
// The opaque Camp field is framed by this TEST adapter only. Stock Continuum
// does not yet dispatch Keepsake in production.
#include "Outing.h"
#include "Keepsake/JournalLink.h"
#include "CampFixture.h"
#include "Echoes/Willowbend.h"
#include "Touchstone/SharedPage.h"
#include "Headway/JournalRecord.h"

namespace CT = Continuum;
namespace TS = Touchstone;
namespace KP = Keepsake;
using CT::Buffer;
using CT::Bytes;
using CT::Result;

static void Write(const char* File, Bytes Data)
{
    EXPECT(Data.size() < CT::MaxBytes && !std::filesystem::exists(File));
    std::ofstream Out(File,std::ios::binary);
    Out.write(reinterpret_cast<const char*>(Data.data()),Data.size());
    Out.close();
    EXPECT(Out);
}

static CT::Generation Mill(Bytes Legacy)
{
    CT::Generation Next{2,Fixture::BuildMark(Legacy,Fixture::Site,Fixture::Fit,true),{},{}};
    CT::Mark Before,After;
    EXPECT(Fixture::ReadMark(Fixture::BuildMark(Legacy,Fixture::Site,Fixture::Fit,false),Before) == Result::Ready);
    EXPECT(Fixture::ReadMark(Next.Waymark,After) == Result::Ready);
    EXPECT(CT::StageRepair(Fixture::Prepared(),Fixture::Site,Fixture::Fit,Before,After,
                          {true,true,true,true},true,1004,4,Next.Mill) == Result::Ready);
    return Next;
}

static Buffer Frame(Bytes Camp, const Outing::Host& H)
{
    CT::Writer W;
    W.Put(Camp.size(),4);
    W.Add(Camp);
    W.Add(H.Image());
    return W.Data;
}

struct Adapter
{
    KP::Flower Admission;
    Result ReadMark(Bytes Data, CT::Mark& M) const { return Fixture::ReadMark(Data,M); }
    Result Split(Bytes Data, Outing::Host& H, Bytes& Body) const
    {
        CT::Reader R{Data};
        Body = R.Take(R.U32());
        H.Receipt = Admission;
        return R.Good && H.Load(R.Left) ? Result::Ready : Result::Damaged;
    }
    Result ValidateCamp(Bytes Data,const CT::Repair& Repair,std::span<const CT::Piece> Homes) const
    {
        CT::Camp C;
        Outing::Host H;
        Bytes Body;
        if (Split(Data,H,Body) != Result::Ready || !Echoes::Willowbend.Matches(Repair.Site) ||
            H.Receipt.Book.World != Repair.Site.World || H.Receipt.First.Place != Repair.Site.Site ||
            H.Receipt.Root.Item == Repair.Event.Item) return Result::Conflict;
        const auto Code = CT::OpenCamp(Body,Repair,Homes,Fixture::Inspect,C);
        if (Code != Result::Ready) return Code;
        for (const auto& N : C.Inventory.Nodes)
            if (N.Id && (N.Id == H.Receipt.Root.Item || N.Id == H.Album.Assembly || N.Id == H.Stock.Id))
                return Result::Conflict;
        return Result::Ready;
    }
};

static const Headway::Reader Local{{std::string(64,'1'),std::string(32,'2'),std::string(32,'3'),7,1},true};
static const Headway::VerifiedPrint Bank{Local.Owner,{std::string(32,'a'),std::string(64,'b'),"ScreenShot00001.png"}};

static void KeepPrint()
{
    auto Journal = Headway::Book::Open(Local,{});
    EXPECT(Journal && Journal->Commit(Local,Journal->Revision(),[](auto& Draft)
    {
        return Draft.Ask(Bank,"The first afternoon by the stream");
    },[](auto,const std::string& Text)
    {
        Write("private.note",{reinterpret_cast<const CT::Byte*>(Text.data()),Text.size()});
        return true;
    }));
    const auto Photo = KP::MatchJournal(*Journal,Local,Bank);
    EXPECT(Photo);
    const KP::Ribbon P{{Outing::Book,630},{Outing::Book,630,1,{2301,3301},Photo}};
    Write("private.ribbon",KP::PackRibbon(P));
}

static void ReadTogether(const Outing::Host& H)
{
    KP::Ribbon P;
    const auto Ribbon = Fixture::ReadFile("private.ribbon");
    EXPECT(!KP::ReadRibbon(Ribbon,{91,8,2601,600},Outing::Leaves,P));
    EXPECT(KP::ReadRibbon(Ribbon,Outing::Book,Outing::Leaves,P));
    EXPECT(P.Last.Page == H.Find().Slot && P.Last.Page == P.Link.Page);
    const auto Data = Fixture::ReadFile("private.note");
    const std::string Notes(Data.begin(),Data.end());
    const auto Journal = Headway::Book::Open(Local,Notes);
    auto Other = Local;
    Other.Owner.Profile[0] = '4';
    EXPECT(Journal && !Headway::Book::Open(Other,Notes));
    auto Replaced = Bank;
    Replaced.Original.Hash[0] = 'c';
    EXPECT(!KP::MatchJournal(*Journal,Local,Replaced));
    const auto Photo = KP::MatchJournal(*Journal,Local,Bank);
    EXPECT(Photo && Photo == P.Link.Picture);

    const TS::Peer Reader{7,101},Guest{8,102};
    const TS::Neighbours Seats{{15,Reader,301,6,81},{15,Guest,302,7,82}};
    TS::PageAccess Live{{Seats,60.,6.,2.,.98,true,true,true,true},
                        {P.Link.Book.Album,P.Link.Page,P.Link.Revision,400},40,true,false,true,true};
    TS::SharedPage Share;
    const KP::Edition E{P.Link,{P.Link.Book,8,101,630,1,H.Saved.Revision,40,H.Receipt.Root}};
    const KP::Reading Visit{8,101,40,true};
    const auto Render = [&](KP::Id Now)
    {
        const bool Can = KP::SeatedView(Share,Guest,Live,E,400,Now);
        const KP::Permission A{E.For,Can,Live.Place.Fits(),Can,500,7,Photo};
        const auto Ticket = KP::RequestFrame(E,Visit,A,H.Saved,H.Receipt,H.View());
        return KP::Project(E,Visit,A,H.Saved,H.Receipt,H.View(),500,Ticket);
    };
    EXPECT(Share.Show(Reader,Live,101,100));
    EXPECT(!Render(101).Open);
    EXPECT(Share.Answer({TS::Activity::Page,101,Guest,Reader},true,Live,102));
    const auto Shared = Render(103);
    EXPECT(Shared.Open && Shared.Specimen == KP::Mount::Original && Shared.Print == KP::Picture::Photograph);
    EXPECT(Shared.When == KP::Season::Spring && Shared.KnownMill && Shared.Day == 1 && Shared.Year == 1);
    // Rights change invalidates the snapshot even if a stale caller later
    // passes back the former rights epoch.
    ++Live.Rights;
    EXPECT(!Render(104).Open);
    --Live.Rights;
    EXPECT(!Render(105).Open);
    EXPECT(!Share.Show(Reader,Live,102,106));
    EXPECT(Share.Show(Reader,Live,102,1100));
    EXPECT(Share.Answer({TS::Activity::Page,102,Guest,Reader},true,Live,1101));
    EXPECT(Share.View(Guest,102,Live,1102) == 400);
    Share.Leave(Guest,102);
    EXPECT(!Share.View(Guest,102,Live,1103));
    EXPECT(!Render(1104).Open && KP::Reopen(P.Last,Outing::Book,Outing::Leaves) == 630);
    std::puts("winter fixture | spring 1 year 1 Willowbend | Headway link matched | Touchstone closed -> accepted -> left | owner 630");
}

int main(int argc, char** argv)
{
    EXPECT(argc == 2);
    const std::string Mode(argv[1]);
    const auto Legacy = Fixture::ReadFile("synthetic.sav");
    CT::Mark Original;
    EXPECT(Fixture::ReadMark(Legacy,Original) == Result::Ready);
    Outing::Host H;
    // Resolve a pinned source receipt independently. Never gather on return.
    H.Receipt = {Outing::Book,{2301,3301},6301,85,Outing::Yarrow(),Outing::DayOne};
    const Adapter Host{H.Receipt};
    CT::Generation G;
    Buffer Camp;
    if (Mode == "press")
    {
        G = Mill(Legacy);
        CT::Mark Mark;
        std::vector<CT::Piece> Homes;
        EXPECT(Fixture::ReadMark(G.Waymark,Mark) == Result::Ready && CT::ReadHomes(Mark,Homes) == Result::Ready);
        EXPECT(CT::PackCamp(Fixture::Outing(),G.Mill,Homes,Camp) == Result::Ready);
        H.Gather();
        H.Step(1,KP::Action::Start,600);
        H.Step(2,KP::Action::Interrupt,610);
    }
    else
    {
        const bool Winter = Mode == "winter";
        EXPECT(Winter || Mode == "resume");
        auto Image = Fixture::ReadFile(Winter ? "winter.bin" : "paused.bin");
        const auto Load = [&]{return CT::Open(Image,Winter ? 4 : 3,Original.Land,Fixture::Site,Host,G);};
        EXPECT(Load() == Result::Ready);
        const auto Prior = G;
        Image[Image.size()-5] ^= 1;
        EXPECT(Load() == Result::Damaged && G == Prior);
        Bytes Part;
        EXPECT(Host.Split(G.Camp,H,Part) == Result::Ready && G.Mill.Event.Item == 100);
        Camp.assign(Part.begin(),Part.end());
        if (Winter)
        {
            EXPECT(H.Find().Slot == 630 && H.Album.Count == 1 && H.Stock.Count == 1);
            const auto Retry = H.Saved.Last;
            EXPECT(H.Apply(Retry,H.Admit(Retry,730)) == KP::Result::Replay);
            ReadTogether(H);
            return 0;
        }
        EXPECT(H.Saved.State == KP::Stage::Paused && H.Find().Slot == 600);
        H.Step(3,KP::Action::Resume,700);
        H.Step(4,KP::Action::Mount,720,620);
        H.Step(5,KP::Action::Move,730,630);
        KeepPrint();
    }
    G.Camp = Frame(Camp,H);
    ++G.Number;
    Buffer Image;
    EXPECT(CT::Seal(G,Original.Land,Fixture::Site,Host,Image) == Result::Ready);
    Write(Mode == "press" ? "paused.bin" : "winter.bin",Image);
    std::printf("generation %llu bytes %zu | repaired beam 100 | flower 2301 slot %llu\n",
        static_cast<unsigned long long>(G.Number),Image.size(),static_cast<unsigned long long>(H.Find().Slot));
}
