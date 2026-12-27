#if __has_include("../../Source/UnwrittenLands/Headway/JournalRecord.h")
#include "../../Source/UnwrittenLands/Headway/JournalRecord.h"
#else
#include "UnwrittenLands/Headway/JournalRecord.h"
#endif
#include "../../Source/UnwrittenLands/Meridian/MillView.h"
#include "UnwrittenLands/Headway/VisitingMill.h"
#include "UnwrittenLands/Echoes/Observer.h"
#include "UnwrittenLands/Echoes/ProtectedWalk.h"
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
#include "MillRays.inc"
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

    // Continuum's synthetic legacy world has recipe version 7 and digest 300.
    constexpr unsigned Terrain=300,RecipeVersion=7;
    const H::Reader Author{{std::string(64,'2'),"0000002a0000002a0000002a0000002a",Observer,Terrain,1},true};
    auto Journal=H::Book::Open(Author,{});
    CHECK(Journal);
    // Echoes' surveyed kit above a synthetic channel. The kit's +X points
    // north in this fixture. Homestead's member is a test collision box at
    // the first span, never a replacement installation or a new site.
    const auto Ground=[](double X,double){
        const bool Wet=X>=3.;
        return E::Ground{Wet ? 4.2 : 4.96+std::max(0.,-X-4.)*.06,4.55,.06,true,Wet,false};
    };
    auto Pin=E::Survey(E::Mill,3,Terrain,{17,0.,0.,60,61,true},Ground);
    CHECK(Pin && Pin->Floor.Z==5. && E::FromBend(*Pin,{-4.,17.,0.},Ground));
    auto Room=E::Interior(*Pin,{});
    const E::Point Span=E::Targets(Room)[0].At;
    Room.Pieces.push_back({E::Trace::FirstSpan,E::Finish::Oak,Span,{.16,3.42,.16},true});
    const E::Strip OldLane[]{{{-20,-15,0},{-20,20,0},1.5}};
    const E::Strip NewLane[]{{{18,-15,0},{18,20,0},1.5}};
    const E::Strip Crossed[]{{Pin->Floor,Pin->Wheel,1.5}};
    CHECK(E::PreservesWalks(*Pin,Room,OldLane,NewLane));
    CHECK(!E::PreservesWalks(*Pin,Room,Crossed,NewLane));
    CHECK(!E::PreservesWalks(*Pin,Room,OldLane,Crossed));
    const E::Audience Who{101,Observer,{42,42,42,42},1,Terrain};
    auto InKit=[&]{
        const auto D=K::Basis(View.Camera).Chord;
        const E::Point Eye{View.Eye.North,View.Eye.East,View.Eye.Up-Pin->Floor.Z};
        return E::Perspective{Eye,{D.x,D.y,D.z},{Eye.X+1,Eye.Y,Eye.Z-.5}};
    };
    int Projections=0;
    auto Project=[&](E::Trace Part,E::Point Q){
        ++Projections;
        return Hit{B.World,Observer,View.Frame,{Q.X,Q.Y,Q.Z+Pin->Floor.Z},
                   true,Exposed(Room,InKit().Eye,Part,Q),true};
    };
    auto Face=[&]{return SightMill(Wing,Flight,View,House,*Pin,InKit(),Project);};
    CHECK(!Face() && Projections==0); // old long-range view exceeds owner distance
    View.Eye={-9,0,10};
    View.Camera={0,-.38,0};
    House=Project(E::Trace::Wheel,E::Faces(Room.Axle)[0].A);
    CHECK(House.FirstVisible);
    const auto ClearFace=Face();
    CHECK(ClearFace && ClearFace->Part==E::Trace::Wheel);
    auto OtherCamera=InKit();
    OtherCamera.Body.X-=12.;
    CHECK(!SightMill(Wing,Flight,View,House,*Pin,OtherCamera,Project));
    OtherCamera=InKit(); OtherCamera.Eye.X-=1.;
    CHECK(!SightMill(Wing,Flight,View,House,*Pin,OtherCamera,Project));
    OtherCamera=InKit(); OtherCamera.Forward={1.,0.,0.};
    CHECK(!SightMill(Wing,Flight,View,House,*Pin,OtherCamera,Project));
    int Samples=0;
    CHECK(!SightMill(Wing,Flight,View,House,*Pin,InKit(),[&](auto Part,auto Q){
        auto PointHit=Project(Part,Q);
        if (++Samples!=1) PointHit.FirstVisible=false;
        return PointHit;
    }));
    Room.Pieces.push_back({E::Trace::Parapet,E::Finish::Fieldstone,{-5,0,4},{.25,20,10},true});
    CHECK(!Face() && !Project(E::Trace::FirstSpan,Span).FirstVisible);
    Room.Pieces.pop_back();
    const auto Draft=E::Witness(*Pin,Who,ClearFace->Part);
    CHECK(Draft && !Draft->Committed && !Draft->Sequence);
    // Synthetic Core transaction completion for the owner witness.
    auto First=*Draft;
    First.EventId=E::JournalKey(901); First.Sequence=1; First.Committed=true;
    auto Again=First; ++Again.Sequence; Again.EventId=E::JournalKey(902);
    auto Beam=RepairedBay();
    BeamHit Oak{Project(E::Trace::FirstSpan,Span),781,B.Assembly,B.Slot};
    CHECK(Oak.Surface.FirstVisible);
    auto Read=[&](std::uint64_t Visible){
        const auto Seen=Face();
        if (!Seen) return Match::None;
        auto Member=Oak;
        Member.Operation=Visible;
        return MillView(Wing,Flight,View,*Seen,Author,*Journal,{E::Mill,Again},Beam,Member);
    };
    CHECK(Read(781)==Match::None); // no earlier local recognition
    CHECK(Journal->Observe(First.EventId,H::ObservedMill{E::Mill,First}));
    const auto Original=Journal->Pack();
    CHECK(Read(781)==Match::VisibleRepair);
    CHECK(Read(0)==Match::FamiliarMill && Read(782)==Match::FamiliarMill);
    const auto AllowedOak=Oak;
    // A narrow foreground obstruction interrupts the beam ray while both
    // rim rays remain clear in Echoes' first-blocker test.
    Room.Pieces.push_back({E::Trace::Timber,E::Finish::Split,{-4,0,3.88},{.16,.32,.18},true});
    Oak.Surface=Project(E::Trace::FirstSpan,Span);
    CHECK(!Oak.Surface.FirstVisible && Read(781)==Match::FamiliarMill);
    Room.Pieces.pop_back();
    Oak.Surface=Project(E::Trace::FirstSpan,Span);
    CHECK(Oak.Surface.FirstVisible && Read(781)==Match::VisibleRepair);
    for (int Case=0;Case<8;++Case)
    {
        if (Case==0) Oak.Surface.FirstVisible=false;
        if (Case==1) Oak.Surface.Observer="other";
        if (Case==2) ++Oak.Surface.Frame;
        if (Case==3) ++Oak.Surface.World;
        if (Case==4) Oak.Surface.Resident=false;
        if (Case==5) Oak.Surface.Readable=false;
        if (Case==6) ++Oak.Assembly;
        if (Case==7) ++Oak.Slot;
        CHECK(Read(781)==Match::FamiliarMill);
        Oak=AllowedOak;
    }
    ++View.Frame; ++House.Frame;
    CHECK(MillView(Wing,Flight,View,*ClearFace,Author,*Journal,{E::Mill,Again},Beam,Oak)==Match::None);
    --View.Frame; --House.Frame;
    Again.Seen=E::Trace::Wall;
    CHECK(Read(781)==Match::None);
    Again.Seen=First.Seen;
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
    F::Descriptor Live{{{42,42,42,42},1,Terrain},B.World,1,1,4,3};
    F::Visit Guest(15,101);
    F::Link Peer{15,9,101};
    F::Grant Grant{B.World,101,4,B.Site,true,true};
    int Callbacks=0;
    auto Received=[&](F::Link Address){
        E::Observer Visit{Guest,Address,Live,Grant,Who};
        auto Witness=Visit.Inspect(*Pin,[&](const E::Site&)->std::optional<E::Trace>{
            if (const auto Current=Face()) return Current->Part;
            return {};
        });
        if (!Witness || Witness->Seen!=Again.Seen || !Visit.MayDeliver(*Pin,Again) ||
            !H::MayDeliverMill(E::Mill,Again,Address,Guest,Peer,Live,Grant)) return Match::None;
        ++Callbacks;
        return Read(781);
    };
    CHECK(H::AddressOf(Live.Land,Peer.Actor).Matches(Author.Owner));
    CHECK(Guest.Begin(Peer,Live,Grant,1,100)==F::Admission::Waiting);
    CHECK(Received(Peer)==Match::None);
    CHECK(Guest.Finish(Peer,Live,Live,Grant,2,true)==F::Admission::Ready);
    CHECK(Received(Peer)==Match::VisibleRepair);
    const E::Observer Active{Guest,Peer,Live,Grant,Who};
    Again.Generation=RecipeVersion;
    CHECK(!Active.MayDeliver(*Pin,Again) && Read(781)==Match::None);
    Again.Generation=Terrain;
    CHECK(!Active.Inspect(*Pin,[&](const E::Site&)->std::optional<E::Trace>{
        auto Current=Face();
        CHECK(Current);
        Grant.Observe=false;
        return Current->Part;
    }));
    const auto BeforeRevocation=Projections;
    CHECK(Received(Peer)==Match::None && Projections==BeforeRevocation);
    Grant.Observe=true;
    ++Live.Land.Terrain;
    CHECK(Received(Peer)==Match::None && Projections==BeforeRevocation);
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
        "Echoes two-point close view, separate beam, occlusion, visitor and reconnect checked. No discovery writes.\n";
}
