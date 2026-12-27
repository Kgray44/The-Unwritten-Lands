#include "../../Source/UnwrittenLands/Headway/JournalRecord.h"
#include <array>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>

using namespace Headway;
static int Checks=0;
#define CHECK(Expr) do { ++Checks; if (!(Expr)) { std::cerr << "Failed at " << __LINE__ << '\n'; std::exit(1); } } while (false)

static std::string Id(char C) { return std::string(32,C); }
static const Reader Me{{Id('1')+Id('2'),Id('3'),Id('4'),173,1},true};
static const VerifiedPrint Bank{Me.Owner,{Id('a'),std::string(64,'c'),"ScreenShot00001.png"}};
static const VerifiedPrint Reeds{Me.Owner,{Id('b'),std::string(64,'d'),"ScreenShot00002.png"}};
static const std::string Question="Where does the water go?";
static const std::string Later="  Dans les roseaux · 雨のあと 🌱  ";
static const std::string Return="I came back by the upper path.";
static const Observation Mill{1,Source::ObservedSite,Me.Owner.World,Me.Owner.Observer,
    Id('e'),Id('f'),173,1,0x100000017ULL,true};

// A fixture for the owner adapters. No photograph, game save or authority emulation.
static std::optional<Observation> Echoes(const std::string& KeyId, const Scope& Owner)
{
    if (KeyId!=Mill.Event || Owner!=Me.Owner) return {};
    return Mill;
}
static std::string Read(const char* Path)
{
    std::ifstream Input(Path,std::ios::binary);
    CHECK(Input.good());
    return {std::istreambuf_iterator<char>(Input),{}};
}

static void Negatives(const Book& Original, const std::string& Bytes)
{
    Reader Other=Me, Guest=Me, Different=Me, Fork=Me, Changed=Me, Second=Me;
    Other.Owner.Profile[0]='9';
    Guest.LocalOwner=false;
    Different.Owner.World[0]='8';
    Fork.Owner.Generation++;
    Changed.Owner.Authored++;
    Second.Owner.Observer=Id('9');
    for (const auto& Access : {Other,Guest,Different,Fork,Changed,Second})
    {
        CHECK(!Book::Open(Access,Bytes));
        CHECK(!Original.Matches(Access,Bank.Original.PhotoId,Bank));
    }
    CHECK(!Book::Open(Guest,{}));
    auto Empty=Book::Open(Other,{});
    CHECK(Empty && Empty->Pages().empty() && !Empty->Ask(Bank,Question));
    CHECK(!Empty->Observe(Mill.Event,Echoes));
    // An independent observer may have their own authoritative sighting.
    auto Peer=Book::Open(Second,{});
    CHECK(Peer && !Peer->Observe(Mill.Event,Echoes));
    auto Personal=[](const auto&, const Scope& Who) {
        auto Fact=Mill;
        Fact.Observer=Who.Observer;
        return Fact;
    };
    CHECK(Peer->Observe(Mill.Event,Personal));
    CHECK(!Peer->Observe(Mill.Event,Personal) && Peer->Pages().empty());

    Book Copy=Original;
    const auto Target=Bank.Original.PhotoId;
    CHECK(!Copy.Ask(Bank,Question));
    const auto Blank=Book::Open(Me,{});
    CHECK(Blank && !Blank->CanResumeDraft(Copy,Bank.Original,false));
    CHECK(Blank->CanResumeDraft(Copy,Reeds.Original,false));
    Book ChangedPlan=Copy;
    CHECK(ChangedPlan.Plan(Target,"Wait for spring."));
    CHECK(!Copy.CanResumeDraft(ChangedPlan,Bank.Original,true));
    CHECK(Copy.CanResumeDraft(ChangedPlan,Bank.Original,false));
    CHECK(ChangedPlan.Set(Target,State::Dismissed));
    CHECK(!Copy.CanResumeDraft(ChangedPlan,Bank.Original,false));
    CHECK(!Copy.Ask({Me.Owner,{Id('7'),Bank.Original.Hash,"../ScreenShot00001.png"}},Question));
    CHECK(!Copy.Add(Target," ") && !Copy.Add(Target,std::string(181,'x')));
    CHECK(!Copy.Add(Target,"one\ntwo") && !Copy.Add(Target,"\xc0\x80"));
    CHECK(!Copy.Add(Target,"\xed\xa0\x80") && !Copy.Add(Target,"\xf4\x90\x80\x80"));
    CHECK(!Copy.Add(Target,std::string("a\0b",3)) && !Copy.Add(Id('8'),"missing"));
    CHECK(!Copy.Relate(Target,Mill.Site));
    auto Change=[&](Book& Next){return Next.Add(Target,Later);};
    auto Fail=[](Word, const std::string&){return false;};
    auto Never=[](Word, const std::string&) -> bool {std::abort();};
    CHECK(!Copy.Commit(Me,Copy.Revision(),Change,Fail));
    CHECK(!Copy.Commit(Me,0,Change,Never));
    CHECK(!Copy.Commit(Guest,Copy.Revision(),Change,Never));
    CHECK(Copy.Pack()==Bytes);

    auto Reject=[&](Observation Fact) {
        CHECK(!Copy.Observe(Mill.Event,[&](const auto&,const auto&){return Fact;}));
    };
    auto Wrong=Mill; Wrong.Committed=false; Reject(Wrong);
    Wrong=Mill; Wrong.Kind=Source::Proximity; Reject(Wrong);
    Wrong=Mill; Wrong.Kind=Source::Report; Reject(Wrong);
    Wrong=Mill; Wrong.Observer=Id('a'); Reject(Wrong);
    Wrong=Mill; Wrong.World=Id('a'); Reject(Wrong);
    Wrong=Mill; Wrong.Event=Id('a'); Reject(Wrong);
    Wrong=Mill; Wrong.Site.clear(); Reject(Wrong);
    Wrong=Mill; ++Wrong.Version; Reject(Wrong);
    Wrong=Mill; ++Wrong.Generation; Reject(Wrong);
    Wrong=Mill; Wrong.Sequence=0; Reject(Wrong);
    CHECK(Copy.Pack()==Bytes);
    for (size_t I=1; I<Bytes.size(); ++I) CHECK(!Book::Open(Me,std::string_view(Bytes).substr(0,I)));
    CHECK(!Book::Open(Me,Bytes+"x"));
    auto Future=Bytes;
    Future[Future.find("Headway/1")+8]='3';
    CHECK(!Book::Open(Me,Future));
    CHECK(!Book::Open(Me,std::string(Book::MaxBytes+1,'a')));
    // Reordering is harmless. Removal, a reused leaf and a replacement sidecar
    // all leave the question available with no matching print.
    std::vector<VerifiedPrint> Album{Reeds,Bank};
    auto Found=[&](){
        return std::find_if(Album.begin(),Album.end(),[&](const auto& Shot){return Copy.Matches(Me,Target,Shot);});
    };
    CHECK(Found()==Album.begin()+1);
    std::reverse(Album.begin(),Album.end());
    CHECK(Found()==Album.begin());
    Album.erase(Album.begin());
    CHECK(Found()==Album.end());
    Album[0]=Bank;
    CHECK(Copy.CanOpen(Me,Bank) && Copy.CanOpen(Me,Reeds));
    CHECK(!Copy.CanOpen(Guest,Bank));
    Album[0].Original.Leaf=Reeds.Original.Leaf;
    CHECK(!Copy.CanOpen(Me,Album[0]));
    Album[0]=Bank;
    Album[0].Original.Hash=Reeds.Original.Hash;
    CHECK(!Copy.CanOpen(Me,Album[0]));
    CHECK(Found()==Album.end());
    Album[0]=Bank;
    Album[0].Original.PhotoId=Reeds.Original.PhotoId;
    CHECK(Found()==Album.end());
    Album[0]=Bank;
    Album[0].Owner=Other.Owner;
    CHECK(Found()==Album.end());
    CHECK(Copy.Find(Target)->Lines.front()==Question);
    Album.push_back(Bank);
    CHECK(Found()==Album.begin()+1);
}

int main(int Argc, char** Argv)
{
    CHECK(Argc==3);
    const std::string Phase=Argv[1];
    const auto Bytes=Phase=="ford" ? std::string{} : Read(Argv[2]);
    auto Current=Book::Open(Me,Bytes);
    CHECK(Current);
    auto& Journal=*Current;
    const auto Target=Bank.Original.PhotoId;
    auto Save=[&](auto Mutate) {
        CHECK(Journal.Commit(Me,Journal.Revision(),Mutate,[&](Word Before,const std::string& Data){
            if (Before && Read(Argv[2])!=Journal.Pack()) return false;
            std::ofstream Output(Argv[2],std::ios::binary|std::ios::trunc);
            Output.write(Data.data(),static_cast<std::streamsize>(Data.size()));
            Output.close();
            return Output.good();
        }));
    };
    if (Phase=="ford")
    {
        CHECK(Journal.Pages().empty());
        Save([](Book& Next){return Next.Ask(Bank,Question);});
        CHECK(!Journal.Find(Reeds.Original.PhotoId) && Journal.Observations().empty());
    }
    else
    {
        CHECK(Journal.Find(Target) && Journal.Find(Target)->Lines.front()==Question);
        CHECK(Journal.Matches(Me,Target,Bank) && !Journal.Matches(Me,Target,Reeds));
        if (Phase=="restart")
        {
            Negatives(Journal,Bytes);
            Save([&](Book& Next){return Next.Add(Target,Later);});
            Save([&](Book& Next){return Next.Set(Target,State::Dismissed);});
            Save([](Book& Next){return Next.SetCues(false);});
        }
        else if (Phase=="mill")
        {
            CHECK(!Journal.Cues() && Journal.Find(Target)->Status==State::Dismissed);
            CHECK(!Journal.Add(Target,Return));
            Save([](Book& Next){return Next.Observe(Mill.Event,Echoes);});
            CHECK(!Journal.Observe(Mill.Event,Echoes) && Journal.Find(Target)->Site.empty());
            Save([&](Book& Next){return Next.Set(Target,State::Open);});
            Save([&](Book& Next){return Next.Relate(Target,Mill.Site);});
        }
        else if (Phase=="return")
        {
            CHECK(!Journal.Observe(Mill.Event,Echoes));
            auto Again=Mill; Again.Event=Id('8'); ++Again.Sequence;
            CHECK(!Journal.Observe(Again.Event,[&](auto&,auto&){return Again;}));
            CHECK(Journal.Observations().size()==1 && Journal.Observations()[0].Sequence==Mill.Sequence);
            CHECK(Journal.Find(Target)->Site==Mill.Site && Journal.Find(Target)->Lines.at(1)==Later);
            Book Scratch=Journal;
            Again.Site=Id('2'); Again.Sequence=1;
            CHECK(Scratch.Observe(Again.Event,[&](auto&,auto&){return Again;}));
            CHECK(Scratch.Observations().size()==2 && Scratch.Find(Target)->Site==Mill.Site);
            Save([&](Book& Next){return Next.Add(Target,Return);});
            Save([&](Book& Next){return Next.Set(Target,State::Complete);});
        }
        else if (Phase!="compare")
        {
            CHECK(Phase=="verify");
            const auto& PageA=*Journal.Find(Target);
            CHECK(PageA.Lines.size()==3 && PageA.Lines[1]==Later && PageA.Lines[2]==Return);
            CHECK(PageA.Status==State::Complete && !Journal.Cues());
            CHECK(Journal.Pages().size()==1 && Journal.Observations().size()==1);
            CHECK(Journal.Pack()==Bytes && Journal.Revision()==9);
            Save([&](Book& Next){return Next.Set(Target,State::Open);});
            Save([&](Book& Next){return Next.Plan(Target,"Try the ridge.");});
            Save([&](Book& Next){return Next.Ask(Reeds,Question);});
            CHECK(!Journal.Pair(Target,Id('9')) && !Journal.Pair(Target,Target));
            Save([&](Book& Next){return Next.Pair(Target,Reeds.Original.PhotoId);});
        }
        if (Phase=="compare")
        {
            const auto& First=*Journal.Find(Target);
            CHECK(Journal.Revision()==13 && First.Intention=="Try the ridge.");
            CHECK(First.CompareId==Reeds.Original.PhotoId && Journal.Matches(Me,First.CompareId,Reeds));
            CHECK(!Journal.Matches(Me,Target,Reeds) && !Journal.Matches(Me,First.CompareId,Bank));
            CHECK(Journal.Find(First.CompareId)->Site.empty() && First.Site==Mill.Site);
            CHECK(First.Lines.size()==3 && First.Lines[1]==Later);
            CHECK(!Journal.Add(Target,std::string(181,'x')));
            CHECK(Journal.Pack()==Bytes);
            auto Broken=Bytes;
            const auto Link=Broken.find(First.CompareId);
            CHECK(Link!=Broken.npos);
            Broken.replace(Link,32,Target);
            CHECK(!Book::Open(Me,Broken)); // no self-reference
            Broken.replace(Link,32,Id('7'));
            CHECK(!Book::Open(Me,Broken)); // no unresolved cross-page ID
            // A full book cannot erase earlier words or publish an oversized payload.
            auto Full=Journal;
            const auto Maximum=std::string(180,'X');
            for (unsigned I=1; I<=100; ++I)
            {
                VerifiedPrint More=Bank;
                More.Original.PhotoId=std::string(26,'7')+std::to_string(100000+I);
                More.Original.Leaf="ScreenShot"+std::to_string(10000+I)+".png";
                CHECK(Full.Ask(More,Maximum));
                for (size_t N=1; N<Book::MaxLines; ++N) CHECK(Full.Add(More.Original.PhotoId,Maximum));
                CHECK(!Full.Add(More.Original.PhotoId,"over limit"));
            }
            const auto Order=Full.Index(Target);
            CHECK(Order.size()==101 && Order.back()==1 && Order.front()==101);
            CHECK(Full.Pages()[Order.back()].Original==Reeds.Original);
            CHECK(Full.Pages()[Order.back()].Lines.front()==First.Lines.front());
            const auto Large=Full.Pack();
            CHECK(Large.size()>Book::MaxBytes);
            CHECK(!Full.Commit(Me,Full.Revision(),[](Book& Next){return Next.SetCues(true);},
                [](Word,const std::string&) -> bool {std::abort();}));
            CHECK(Full.Pack()==Large && Read(Argv[2])==Bytes);
            Save([&](Book& Next){return Next.Pair(Target,{});});
            Save([&](Book& Next){return Next.Plan(Target,{});});
            CHECK(Journal.Matches(Me,Target,Bank) && Journal.Pages().size()==2);
            CHECK(Book::Open(Me,Journal.Pack())->Find(Target)->Lines.size()==3);
        }
    }
    std::cout << Phase << " PASS checks=" << Checks << " revision=" << Journal.Revision()
        << " bytes=" << Journal.Pack().size() << '\n';
}
