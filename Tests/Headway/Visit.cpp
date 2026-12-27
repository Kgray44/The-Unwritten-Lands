// Synthetic sightlines and seats with the actual owner admission and page gates.
// Seven fresh processes share only the two disposable private records in visit.py.
#include "../../Source/UnwrittenLands/Headway/JournalRecord.h"
#include "../../Source/UnwrittenLands/Headway/SharedLine.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace E=Echoes;
namespace H=Headway;
namespace F=Fellowship;
namespace T=Touchstone;
static unsigned Checks;
#define REQUIRE(Expr) do { ++Checks; if (!(Expr)) { std::fprintf(stderr,"Failure on line %d\n",__LINE__); std::exit(1); } } while (false)

static std::string Read(const char* Path)
{
    std::ifstream File(Path,std::ios::binary);
    return {std::istreambuf_iterator<char>(File),{}};
}

int main(int Argc,char** Argv)
{
    REQUIRE(Argc==2);
    const std::string Phase=Argv[1];
    const bool Rejoin=Phase=="rejoin";
    const std::string World="0000002a0000002a0000002a0000002a";
    const H::Reader A{{std::string(64,'2'),World,E::JournalKey(1),7,1},true};
    const H::Reader B{{std::string(64,'3'),World,E::JournalKey(2),7,1},true};
    const auto Saved=Read("author.book"), Prior=Read("guest.book");
    REQUIRE(!Saved.empty() && !H::Book::Open(B,Saved) && Prior.empty()!=Rejoin);
    auto Author=H::Book::Open(A,Saved), Guest=H::Book::Open(B,Prior);
    const auto Photo=E::JournalKey(100);
    REQUIRE(Author && Guest && Author->Find(Photo) && Author->Find(Photo)->Lines.size()==3);
    REQUIRE(Guest->Pages().empty() && Guest->Observations().size()==size_t(Rejoin));
    auto Island=F::Descriptor{{{42,42,42,42},1,7},E::Mill.Bay.World,1,1,2,3};
    const F::Key Epoch=Rejoin ? 77 : 15;
    const F::Link Host{Epoch,6,1};
    F::Link Friend{Epoch,9,2};
    F::Visit Left(Epoch,1), Right(Epoch,2);
    F::Grant Owner{Island.World,1,2,E::Mill.Bay.Site,true,true};
    F::Grant Visitor{Island.World,2,2,E::Mill.Bay.Site,true,false};
    E::Sighting Wheel{Island.World,E::Mill.Bay.Site,E::Mill.Bay.SiteVersion,2,E::JournalKey(902),
        World,B.Owner.Observer,7,1,E::Trace::Wheel,true,true};
    auto Allowed=[&](F::Link Target){
        return H::MayDeliverMill(E::Mill,Wheel,Target,Right,Friend,Island,Visitor);
    };
    auto Receive=[&](bool Writable){
        return Allowed(Friend) && Guest->Commit(B,Guest->Revision(),[&](H::Book& Next){
            return Next.Observe(Wheel.EventId,H::ObservedMill{E::Mill,Wheel});
        },[&](H::Word Before,const std::string& Data){
            REQUIRE(!Before && Prior.empty() && !Rejoin);
            if (!Writable) return false;
            std::ofstream File("guest.book",std::ios::binary);
            File<<Data;
            File.close();
            return File.good();
        });
    };
    REQUIRE(Left.Begin(Host,Island,Owner,1,100)==F::Admission::Waiting);
    REQUIRE(Left.Finish(Host,Island,Island,Owner,2,true)==F::Admission::Ready);
    REQUIRE(Right.Begin(Friend,Island,Visitor,1,100)==F::Admission::Waiting);
    Visitor.Observe=true;
    REQUIRE(!Allowed(Friend));
    REQUIRE(Right.Finish(Friend,Island,Island,Visitor,2,true)==F::Admission::Ready);
    REQUIRE(Allowed(Friend) && !Allowed(Host) && !Allowed({15,8,2}));
    ++Visitor.Site; REQUIRE(!Allowed(Friend)); --Visitor.Site;
    ++Island.Land.Id[2]; REQUIRE(!Allowed(Friend)); --Island.Land.Id[2];
    ++Island.Rules; REQUIRE(!Allowed(Friend)); --Island.Rules;
    Wheel.Observer=A.Owner.Observer; REQUIRE(!Allowed(Friend)); Wheel.Observer=B.Owner.Observer;
    Wheel.Seen=E::Trace::Paving; REQUIRE(!Allowed(Friend)); Wheel.Seen=E::Trace::Wheel;
    Wheel.Committed=false; REQUIRE(!Allowed(Friend)); Wheel.Committed=true;
    Wheel.Visible=false; REQUIRE(!Allowed(Friend)); Wheel.Visible=true;
    ++Wheel.Generation; REQUIRE(!Allowed(Friend)); --Wheel.Generation;
    Visitor.Observe=false;
    REQUIRE(!Allowed(Friend) && !Receive(true));
    const T::Peer Reader{1,6}, FriendSeat{2,9}, Third{3,11};
    T::Neighbours Seats{{Epoch,Reader,7,4,3},{Epoch,FriendSeat,8,4,4}};
    T::PageAccess Live{{Seats,60.,0.,0.,1.,true,true,true,true},
        {70,71,Author->Revision(),72,Island.World},81,true,false,false,false};
    T::SharedPage Share;
    H::SharedLine Text(Share);
    auto Access=[&](){return H::ReadingAccess(Live,Island,{Left,Host,Owner},{Right,Friend,Visitor});};
    auto Preview=[&](size_t Line){return Text.Preview(A,*Author,Photo,Line,Access());};
    auto ReadLine=[&](T::Peer Who,T::Id Ticket,T::Id Now){
        return Text.View(A,*Author,Who,Ticket,Access(),Now);
    };
    auto Accept=[&](T::Id Ticket,T::Id Now){
        REQUIRE(Text.Answer({T::Activity::Page,Ticket,FriendSeat,Reader},true,Access(),Now));
    };
    REQUIRE(Preview(1).empty() && ReadLine(FriendSeat,31,5).empty());
    Live.MayShow=Live.MayView=true;
    REQUIRE(!Share.View(FriendSeat,31,Access().Live(),6));
    if (Phase=="invite")
    {
        const std::string Chosen="The wheel is still.";
        REQUIRE(Text.Preview(B,*Author,Photo,1,Access()).empty());
        REQUIRE(Preview(1)==Chosen && Preview(3).empty() && !Text.Offer(A,*Author,Access(),30,8));
        ++Live.Selected.Snapshot;
        ++Live.Selected.Item; REQUIRE(Preview(1).empty()); --Live.Selected.Item;
        ++Live.Selected.SavedWorld; REQUIRE(Preview(1).empty()); --Live.Selected.SavedWorld;
        REQUIRE(Preview(1)==Chosen && Text.Offer(A,*Author,Access(),31,20));
        REQUIRE(ReadLine(FriendSeat,31,21).empty());
        REQUIRE(!Text.Answer({T::Activity::Page,31,Third,Reader},true,Access(),22));
        Accept(31,23);
        REQUIRE(ReadLine(Third,31,24).empty() && ReadLine(FriendSeat,32,24).empty());
        REQUIRE(ReadLine(FriendSeat,31,25)==Chosen && !Allowed(Friend));
        REQUIRE(Guest->Pages().empty() && Guest->Observations().empty());
        ++Live.Rights; REQUIRE(ReadLine(FriendSeat,31,26).empty()); --Live.Rights;
        REQUIRE(ReadLine(FriendSeat,31,27).empty() && !Share.View(FriendSeat,31,Live,28));
        ++Live.Selected.Snapshot;
        REQUIRE(Preview(0)=="Where does the water go?" && Text.Offer(A,*Author,Access(),32,1050));
        Accept(32,1051);
        REQUIRE(ReadLine(FriendSeat,32,1052)=="Where does the water go?");
        const auto BeforeWithdrawal=Access();
        Visitor.Enter=false;
        REQUIRE(Text.View(A,*Author,FriendSeat,32,BeforeWithdrawal,1053).empty());
        Visitor.Enter=true;
        REQUIRE(ReadLine(FriendSeat,32,1054).empty() && !Share.View(FriendSeat,32,Live,1054));
        ++Live.Selected.Snapshot;
        REQUIRE(Preview(1)==Chosen && Text.Offer(A,*Author,Access(),33,2100));
        Accept(33,2101);
        REQUIRE(ReadLine(FriendSeat,33,32100).empty());
        REQUIRE(Preview(0).empty()); // Same snapshot cannot authorize a different line.
        ++Live.Selected.Snapshot;
        REQUIRE(Preview(1)==Chosen && Text.Offer(A,*Author,Access(),34,33000));
        REQUIRE(!Text.Answer({T::Activity::Page,34,FriendSeat,Reader},false,Access(),33001));
        REQUIRE(ReadLine(FriendSeat,34,33002).empty() && !Share.View(FriendSeat,34,Live,33002));
        REQUIRE(Preview(1).empty());
        ++Live.Selected.Snapshot;
        REQUIRE(Preview(1)==Chosen && Text.Offer(A,*Author,Access(),35,34100));
        REQUIRE(ReadLine(FriendSeat,35,42100).empty()); // Invitation expired before any answer.
        ++Live.Selected.Snapshot;
        REQUIRE(Preview(1)==Chosen && Text.Offer(A,*Author,Access(),36,43000));
        Accept(36,43001);
        REQUIRE(ReadLine(FriendSeat,36,43001)==Chosen);
        REQUIRE(Right.End(Friend,[&](F::Link){ Text.Withdraw(); }));
        REQUIRE(ReadLine(FriendSeat,36,43002).empty());
        const auto Old=Friend;
        ++Friend.Serial;
        Visitor.Observe=true;
        REQUIRE(Right.Begin(Friend,Island,Visitor,43003,43100)==F::Admission::Waiting);
        REQUIRE(Right.Finish(Friend,Island,Island,Visitor,43004,true)==F::Admission::Ready);
        REQUIRE(!Allowed(Old) && Allowed(Friend) && !Access().Live().Allowed());
        REQUIRE(!Share.View({2,Friend.Serial},36,Live,43005) && Read("guest.book").empty());
    }
    else
    {
        REQUIRE(Phase=="visit" || Rejoin);
        Visitor.Observe=true;
        if (!Rejoin)
        {
            REQUIRE(!Receive(false) && Guest->Revision()==0 && Read("guest.book").empty());
            REQUIRE(Receive(true));
        }
        else REQUIRE(!Allowed({15,9,2}));
        REQUIRE(!Receive(true));
        Wheel.EventId=E::JournalKey(903); ++Wheel.Sequence; Wheel.Seen=E::Trace::Wall;
        REQUIRE(Allowed(Friend) && !Receive(true));
        REQUIRE(Guest->Revision()==1 && Guest->Pages().empty() && Guest->Observations().size()==1);
        REQUIRE(Guest->Pack()==Read("guest.book") && !H::Book::Open(A,Guest->Pack()));
        REQUIRE(Preview(2)=="I followed the wall back." && Text.Offer(A,*Author,Access(),35,20));
        Accept(35,21);
        if (!Rejoin) Live.Turning=true;
        else REQUIRE(Author->Commit(A,Author->Revision(),[&](H::Book& Draft){
            return Draft.Add(Photo,"Another line, still private.");
        },[](H::Word,const std::string&){return true;})); // Disposable in-memory author edit.
        REQUIRE(ReadLine(FriendSeat,35,22).empty() && !Share.View(FriendSeat,35,Live,23));
    }
    std::printf("PASS %s checks=%u guest pages=%zu sites=%zu\n",Phase.c_str(),Checks,
                Guest->Pages().size(),Guest->Observations().size());
}
