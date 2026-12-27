// Optional combined test. The specialist inputs are pinned in Run.ps1.
// The opaque Camp field is framed by this TEST adapter only. Stock Continuum
// does not yet dispatch Keepsake in production.
#include "Outing.h"
#include "Keepsake/JournalLink.h"
#include "CampFixture.h"
#include "Echoes/Willowbend.h"
#include "Touchstone/SharedPage.h"
#include "Headway/JournalRecord.h"
#include "Headway/ObservedMill.h"
#include "Fellowship/Visit.h"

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

static const Headway::Reader Local{{std::string(64,'1'),"0000002a0000002a0000002a0000002a",Echoes::JournalKey(7),7,1},true};
static const Headway::VerifiedPrint Bank{Local.Owner,{std::string(32,'a'),std::string(64,'b'),"ScreenShot00001.png"}};

static Echoes::Sighting Wheel()
{
    const auto& B = Echoes::Mill.Bay;
    return {B.World,B.Site,B.SiteVersion,1,Echoes::JournalKey(Outing::DayOne.Visit),Local.Owner.World,
            Local.Owner.Observer,7,1,Echoes::Trace::Wheel,true,true};
}

static void KeepPrint()
{
    auto Journal = Headway::Book::Open(Local,{});
    EXPECT(Journal && Journal->Commit(Local,Journal->Revision(),[](auto& Draft)
    {
        const auto Seen = Wheel();
        return Draft.Observe(Seen.EventId,Headway::ObservedMill{Echoes::Mill,Seen}) &&
               Draft.Ask(Bank,"The first afternoon by the stream") &&
               Draft.Relate(Bank.Original.PhotoId,Echoes::JournalKey(Seen.Site));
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
    EXPECT(Photo && Photo == P.Link.Picture && Journal->Observations().size() == 1);
    EXPECT(Journal->Observations()[0].Event == Echoes::JournalKey(H.Receipt.First.Visit));
    EXPECT(Journal->Find(Bank.Original.PhotoId)->Site == Echoes::JournalKey(H.Receipt.First.Place));

    namespace FS = Fellowship;
    const FS::Descriptor World{{{42,42,42,42},1,300},91,1,1,4,4};
    const FS::Link Peer{15,102,8};
    FS::Visit Session{15,8};
    FS::Grant Rights{91,8,4,500,true,false};
    EXPECT(Session.Begin(Peer,World,Rights,1,3000) == FS::Admission::Waiting);
    EXPECT(Session.Finish(Peer,World,World,Rights,2,true) == FS::Admission::Ready);
    EXPECT(Session.Allows(Peer,World,Rights,FS::Right::Visit));

    const TS::Peer Reader{7,101},Guest{8,102};
    const TS::Neighbours Seats{{15,Reader,301,6,81},{15,Guest,302,7,82}};
    TS::PageAccess Live{{Seats,60.,6.,2.,.98,true,true,true,true},
                        {P.Link.Book.Album,P.Link.Page,P.Link.Revision,400},40,true,false,true,true};
    TS::SharedPage Share;
    const KP::Edition E{P.Link,{P.Link.Book,8,101,630,1,H.Saved.Revision,40,H.Receipt.Root}};
    const KP::Reading Visit{8,101,40,true};
    const auto Render = [&](KP::Id Now)
    {
        const bool Can = Session.Allows(Peer,World,Rights,FS::Right::Visit) &&
                         KP::SeatedView(Share,Guest,Live,E,400,Now);
        const auto Place = Session.Allows(Peer,World,Rights,FS::Right::Observe,500) ? KP::Id(500) : 0;
        const KP::Permission A{E.For,Can,Live.Place.Fits(),Can,Place,7,Photo};
        const auto Ticket = KP::RequestFrame(E,Visit,A,H.Saved,H.Receipt,H.View());
        return KP::Project(E,Visit,A,H.Saved,H.Receipt,H.View(),500,Ticket);
    };
    EXPECT(Share.Show(Reader,Live,101,100));
    EXPECT(!Render(101).Open);
    EXPECT(Share.Answer({TS::Activity::Page,101,Guest,Reader},true,Live,102));
    const auto WithoutLandmark = Render(103);
    EXPECT(WithoutLandmark.Open && !WithoutLandmark.KnownMill && WithoutLandmark.Day == 1);
    Rights.Observe = true;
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
    EXPECT(Session.End(Peer,[&](const auto&){Share.Leave(Guest,102);}));
    EXPECT(!Session.Allows(Peer,World,Rights,FS::Right::Visit));
    std::puts("Echoes wheel witnessed once | Fellowship entry alone hides place and page");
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
        const auto Sighting = Wheel();
        auto Unknown = Sighting;
        Unknown.Visible = false;
        EXPECT(!(Headway::ObservedMill{Echoes::Mill,Unknown})(Unknown.EventId,Local.Owner));
        const auto Seen = Headway::ObservedMill{Echoes::Mill,Sighting}(Sighting.EventId,Local.Owner);
        EXPECT(Seen && Seen->Committed && Seen->Site == Echoes::JournalKey(H.Receipt.First.Place) &&
               Seen->Event == Echoes::JournalKey(H.Receipt.First.Visit));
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
        CT::Mark Returned;
        std::vector<CT::Piece> Homes;
        EXPECT(Fixture::ReadMark(G.Waymark,Returned) == Result::Ready);
        EXPECT(CT::ReadHomes(Returned,Homes) == Result::Ready);
        CT::Camp C;
        EXPECT(CT::OpenCamp(Camp,G.Mill,Homes,Fixture::Inspect,C) == Result::Ready);
        if (Winter)
        {
            // The fixture calendar maps this later settled interval to winter.
            // Production season length remains the world's decision.
            EXPECT(C.Mill.Through == 7800 && C.Mill.Rack == 7);
            EXPECT(H.Saved.Origin.First.Tick == 600 && H.Saved.Origin.First.When == KP::Season::Spring);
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
        EXPECT(CT::Settle(C.Mill,Fixture::Trip(C.Mill,900,7200),C.Rules,true,C.Mill) == Result::Ready);
        EXPECT(CT::PackCamp(C,G.Mill,Homes,Camp) == Result::Ready);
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
