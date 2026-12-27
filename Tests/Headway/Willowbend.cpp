// Paired only. Needs the Echoes owner's MillHistory.h and Willowbend.h.
// Uses their real visible-sighting validator. The sightline inputs are fixtures.
#include "../../Source/UnwrittenLands/Headway/ObservedMill.h"
#include "../../Source/UnwrittenLands/Headway/JournalRecord.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace E=Echoes;
namespace H=Headway;
#define REQUIRE(Expr) do { if (!(Expr)) { std::fprintf(stderr,"Failure on line %d\n",__LINE__); std::exit(1); } } while (false)

int main(int Argc,char** Argv)
{
    REQUIRE(Argc==3);
    const std::string Phase=Argv[1];
    const auto& History=E::Mill;
    const auto& Bay=History.Bay;
    const std::string World="0000002a0000002a0000002a0000002a";
    const H::Reader Author{{std::string(64,'2'),World,E::JournalKey(1),7,1},true};
    const H::Reader Friend{{std::string(64,'3'),World,E::JournalKey(2),7,1},true};
    const H::VerifiedPrint First{Author.Owner,{E::JournalKey(100),std::string(64,'a'),"ScreenShot00009.png"}};
    const std::string Question="Where does the water go?";
    const auto Id=First.Original.PhotoId;
    std::ifstream Input(Argv[2],std::ios::binary);
    REQUIRE(Input.good()==(Phase!="ford"));
    std::string Data{std::istreambuf_iterator<char>(Input),{}};
    Input.close();
    auto Book=H::Book::Open(Author,Data);
    REQUIRE(Book);
    E::Sighting Host{Bay.World,Bay.Site,Bay.SiteVersion,1,E::JournalKey(901),World,
        Author.Owner.Observer,7,1,E::Trace::Wheel,true,true};
    auto See=[&](const E::Sighting& Witness){
        return Book->Commit(Author,Book->Revision(),[&](H::Book& Draft){
            return Draft.Observe(Witness.EventId,H::ObservedMill{History,Witness});
        },[&](H::Word,const std::string& Bytes){Data=Bytes;return true;});
    };
    auto Edit=[&](auto Change){
        REQUIRE(Book->Commit(Author,Book->Revision(),Change,
            [&](H::Word,const std::string& Bytes){Data=Bytes;return true;}));
    };
    if (Phase=="ford")
    {
        Edit([&](H::Book& Draft){return Draft.Ask(First,Question);});
        REQUIRE(Book->Observations().empty());
    }
    else
    {
        REQUIRE(!H::Book::Open(Friend,Data));
        REQUIRE(Book->Matches(Author,Id,First) && Book->Find(Id)->Lines.front()==Question);
        auto Paving=Host; Paving.Seen=E::Trace::Paving;
        auto Hidden=Host; Hidden.Visible=false;
        auto Uncommitted=Host; Uncommitted.Committed=false;
        auto Other=Host; Other.Observer=Friend.Owner.Observer; Other.EventId=E::JournalKey(902);
        auto Wrong=Host; ++Wrong.Version;
        REQUIRE(!See(Paving) && !See(Hidden) && !See(Other) && !See(Wrong) && !See(Uncommitted));
        if (Phase=="mill")
        {
            REQUIRE(See(Host) && !See(Host));
            REQUIRE(Book->Find(Id)->Site.empty());
            Edit([&](H::Book& Draft){return Draft.Relate(Id,E::JournalKey(Bay.Site));});
            Edit([&](H::Book& Draft){return Draft.Add(Id,"The wheel is still.");});
            auto Second=H::Book::Open(Friend,{});
            REQUIRE(Second && Second->Observe(Other.EventId,H::ObservedMill{History,Other}));
            REQUIRE(!Second->Observe(Other.EventId,H::ObservedMill{History,Other}));
            REQUIRE(Second->Pages().empty() && Second->Observations().size()==1);
        }
        else if (Phase=="return")
        {
            REQUIRE(!See(Host));
            Host.EventId=E::JournalKey(911); ++Host.Sequence; Host.Seen=E::Trace::Wall;
            REQUIRE(!See(Host) && Book->Observations().size()==1);
            REQUIRE(Book->Find(Id)->Site==E::JournalKey(Bay.Site));
            Edit([&](H::Book& Draft){return Draft.Add(Id,"I followed the wall back.");});
        }
        else
        {
            REQUIRE(Phase=="verify" && Book->Find(Id)->Lines.size()==3);
            REQUIRE(Book->Pages().size()==1 && Book->Observations().size()==1);
            REQUIRE(Book->Find(Id)->Site==E::JournalKey(Bay.Site) && Book->Pack()==Data);
        }
    }
    std::ofstream Output(Argv[2],std::ios::binary|std::ios::trunc);
    Output<<Data;
    Output.close();
    REQUIRE(Output.good());
    std::printf("Echoes + Headway %s PASS pages=%zu observations=%zu revision=%u\n",
        Phase.c_str(),Book->Pages().size(),Book->Observations().size(),Book->Revision());
}
