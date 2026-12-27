#if __has_include("../../Source/UnwrittenLands/Headway/JournalRecord.h")
#include "../../Source/UnwrittenLands/Headway/JournalRecord.h"
#else
#include "UnwrittenLands/Headway/JournalRecord.h"
#endif
#include "../../Source/UnwrittenLands/Meridian/MillView.h"
#include "UnwrittenLands/Headway/VisitingMill.h"
#include <cstdlib>
#include <iostream>

// Real Kestrel deployment, site admission, Headway observations and installation
// readback. Fixture camera pose, visibility, beam stock and shared world binding.
namespace K=Kestrel;
namespace E=Echoes;
namespace H=Headway;
namespace F=Fellowship;
namespace Q=Quartermaster;
using namespace Meridian;
static int SightChecks=0;
#define CHECK(x) do {++SightChecks;if (!(x)) {std::cerr<<"Failed "<<__LINE__<<" "<<#x<<'\n';std::exit(1);}} while(false)

static E::Receipt RepairedBay()
{
    const auto& B=E::Mill.Bay;
    Q::MemberStack Stock{B.World,92,1,71,2};
    Stock.Members[0]={{200,2000}};
    Stock.Members[1]={{201,2001}};
    Q::InstalledSet Set{B.World,B.Assembly,1};
    const Q::ItemHistory Mark{B.World,2000,200,71,1,B.SiteTile,2010,8,Q::HistoryKind::Gathered};
    const auto Pick=Q::PickMembers(Stock,{&Mark.Item,1},true);
    const Q::InstallationOrder Order{B.World,B.Assembly,1,1,B.Slot,2002,5,B.SiteTile,8};
    const auto Plan=Q::InstallMember(Stock,Set,Pick,Mark,Order,{true,true,true,true});
    const auto Beam=Q::MakeInstallationReceipt(Plan,Order,781,true);
    CHECK(Q::ValidInstallationReceipt(Beam));
    return Beam;
}

int main()
{
    const auto& B=E::Mill.Bay;
    auto Wing=K::Equipped(B.World,101,1);
    const K::Access Clear{true,true,true,true,true,false};
    CHECK(K::Apply(Wing,{B.World,101,1,1,K::Command::Deploy},Clear)==K::IntentResult::Applied);
    for (int I=0;I<10;++I) CHECK(K::StepDeployment(Wing,K::StockRig(),.125,Clear));
    const auto Flight=K::FlightReadout(true,Wing,Wing.Open,true,14.,-1.,900.);
    CHECK(Flight.Mode==K::ReadoutMode::Flying);
    const std::string Observer=E::JournalKey(101);
    Look View{B.World,Observer,80,{-74,2,50},{0,-.38,0},1.35,16./9.,210,true};
    Hit River{B.World,Observer,80,{66,2,0},true,true,true};
    Hit House{B.World,Observer,80,{0,0,5},true,true,true};
    struct Mark { int Id; struct {double X,Y,Z;} At; };
    struct Known {std::array<Mark,1> Places;};
    const Known Sheet{{Mark{19,{66,2,0}}}};
    int Queries=0;
    auto Return=[&](const Hit& Candidate){
        return Recognize(Wing,Flight,View,Candidate,[&](const Hit& Visible){
            ++Queries;return Bend(Sheet,19,Visible);
        });
    };
    CHECK(Return(River)==Match::FamiliarBend);
    for (int Bad=0;Bad<9;++Bad)
    {
        auto Hidden=River;
        if (Bad==0) Hidden.FirstVisible=false; // far slope
        if (Bad==1) Hidden.Resident=false;
        if (Bad==2) Hidden.Readable=false;
        if (Bad==3) Hidden.At.North=-200;
        if (Bad==4) Hidden.At.East=180;
        if (Bad==5) Hidden.At.Up=150;
        if (Bad==6) ++Hidden.Frame;
        if (Bad==7) ++Hidden.World;
        if (Bad==8) Hidden.Observer="other";
        CHECK(Return(Hidden)==Match::None);
    }
    View.ClearMetres=10; CHECK(Return(River)==Match::None);
    View.ClearMetres=210; View.Surveying=false; CHECK(Return(River)==Match::None);
    View.Surveying=true;
    CHECK(Queries==1);
    CHECK(Return(House)==Match::None);

    const H::Reader Author{{std::string(64,'2'),"0000002a0000002a0000002a0000002a",Observer,7,1},true};
    auto Journal=H::Book::Open(Author,{});
    CHECK(Journal);
    E::Sighting First{B.World,B.Site,B.SiteVersion,1,E::JournalKey(901),Author.Owner.World,
        Author.Owner.Observer,7,1,E::Trace::Wheel,true,true};
    auto Again=First; ++Again.Sequence; Again.EventId=E::JournalKey(902);
    auto Beam=RepairedBay();
    auto Read=[&](std::uint64_t Visible){
        return MillView(Wing,Flight,View,House,Author,*Journal,{E::Mill,Again},Beam,Visible);
    };
    CHECK(Read(781)==Match::None); // no earlier local recognition
    CHECK(Journal->Observe(First.EventId,H::ObservedMill{E::Mill,First}));
    const auto Original=Journal->Pack();
    CHECK(Read(781)==Match::VisibleRepair);
    CHECK(Read(0)==Match::FamiliarMill && Read(782)==Match::FamiliarMill);
    ++Beam.Slot;
    CHECK(Read(781)==Match::FamiliarMill);
    --Beam.Slot;
    House.FirstVisible=false; CHECK(Read(781)==Match::None);
    House.FirstVisible=true; Again.Visible=false; CHECK(Read(781)==Match::None);
    Again.Visible=true; Again.Observer=E::JournalKey(2); CHECK(Read(781)==Match::None);
    Again.Observer=First.Observer; ++Again.Version; CHECK(Read(781)==Match::None);
    --Again.Version;
    // For a visitor, the host's current observation grant is required
    // before dispatch. Only the local side can consult its own journal.
    F::Descriptor Live{{{42,42,42,42},1,7},B.World,1,1,2,3};
    F::Visit Guest(15,101);
    F::Link Peer{15,9,101};
    F::Grant Grant{B.World,101,2,B.Site,true,true};
    int Callbacks=0;
    auto Received=[&](F::Link Address){
        if (!H::MayDeliverMill(E::Mill,Again,Address,Guest,Peer,Live,Grant)) return Match::None;
        ++Callbacks;
        return Read(781);
    };
    CHECK(H::AddressOf(Live.Land,Peer.Actor).Matches(Author.Owner));
    CHECK(Guest.Begin(Peer,Live,Grant,1,100)==F::Admission::Waiting);
    CHECK(Received(Peer)==Match::None);
    CHECK(Guest.Finish(Peer,Live,Live,Grant,2,true)==F::Admission::Ready);
    CHECK(Received(Peer)==Match::VisibleRepair);
    Grant.Observe=false;
    CHECK(Received(Peer)==Match::None);
    Grant.Observe=true;
    ++Live.Land.Terrain;
    CHECK(Received(Peer)==Match::None);
    --Live.Land.Terrain;
    const auto Old=Peer;
    CHECK(Guest.End(Peer,[](F::Link){}));
    CHECK(Received(Old)==Match::None);
    ++Peer.Serial;
    CHECK(Guest.Begin(Peer,Live,Grant,3,100)==F::Admission::Waiting);
    CHECK(Guest.Finish(Peer,Live,Live,Grant,4,true)==F::Admission::Ready);
    CHECK(Received(Old)==Match::None && Callbacks==1);
    CHECK(Received(Peer)==Match::VisibleRepair && Callbacks==2);
    CHECK(K::Apply(Wing,{B.World,101,1,2,K::Command::Fold},Clear)==K::IntentResult::Applied);
    CHECK(Read(781)==Match::None && Return(River)==Match::None);
    CHECK(Journal->Pack()==Original && Journal->Observations().size()==1);
    std::cout<<"Willowbend air sight: "<<SightChecks<<" checks. 11 rejected views before lookup. "
        "Visitor grant and reconnect checked. No discovery writes.\n";
}
