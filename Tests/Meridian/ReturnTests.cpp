// run.py stages the exact private owner sources into a temporary directory.
#include "ColdArchive.h"
#include "../../Source/UnwrittenLands/Meridian/FirstInk.h"
#include "../../Source/UnwrittenLands/Meridian/Overlook.h"
#include "Replay.inc"
#include "CompassNative/Measurements.h"
#include "../../Source/UnwrittenLands/UI/WayfinderII/SurveyPage.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstdlib>

using namespace Journey;
static int Checks=0;
#define CHECK(x) do {++Checks; if (!(x)) {std::cerr<<"Failed line "<<__LINE__<<" "<<#x<<'\n'; std::exit(1);}} while(false)
static FGuid Id(char C){return {std::string(32,C)};}

static FFieldPrint Picture(const Local& Reader,bool Reeds)
{
    FFieldPrint Print{};
    Print.PhotoId=Id(Reeds ? 'b':'a');
    Print.World=Id('3');
    Print.Utc={Reeds ? 106 : 105};
    Print.Filename=Reeds ? "ScreenShot00002.png":"ScreenShot00001.png";
    Print.ImageHash={std::string(64,Reeds ? 'd':'c')};
    Print.Position=Reader.Island.GetActorLocation()+FVector{6600,200,0};
    Print.Wind=FVector2D{};
    Print.Rain=0.f;
    return Print;
}

static void Shutter(Local& Reader,bool Reeds)
{
    const auto Print=Picture(Reader,Reeds);
    const auto Before=Reader.Book.Entries.Num();
    CHECK(!Print.JournalCaption(Print.Filename,Print.ImageHash).IsEmpty());
    if (!Reeds)
    {
        for (int Case=0;Case<12;++Case)
        {
            Local Test=Reader;
            auto Bad=Print;
            if (Case==0) Bad.Position.X+=2501; // just outside the owner's 25 m radius
            if (Case==1) Bad.World=Id('8');
            if (Case==2) Bad.Utc.Ticks=102; // before selection
            if (Case==3) Bad.HorizontalFov+=1;
            if (Case==4) Bad.Filename="ScreenShotO0001.png";
            if (Case==5) Bad.ImageHash={};
            if (Case==6) Test.Selected=Id('7');
            if (Case==7) Test.Trip={};
            if (Case==8) Test.Island.WorldId=Id('8');
            if (Case==9) Test.Admitted=false;
            if (Case==10) Test.Started=106;
            if (Case==11) Bad.Lens.Mm=-10;
            Test.OnPrint(Bad);
            CHECK(Test.Book.Entries.Num()==Before && Test.Book.Prints.IsEmpty());
        }
    }
    Reader.OnPrint(Print);
    CHECK(Reader.Book.Entries.Num()==Before+1 && Reader.Book.Prints.Contains(Print.PhotoId));
    Reader.OnPrint(Print);
    CHECK(Reader.Book.Entries.Num()==Before+1);
}

static void BearHome(Local& Reader,const FEntry& At)
{
    auto& Book=Reader.Book;
    const auto Revision=Book.Entries.Num();
    Reader.Reading=At;
    Reader.Walker.Feet=Reader.Island.GetActorLocation()+At.At*100.;
    AHorizonController PC{&Reader,Book.Region,true,true};
    FMapAccess Access;
    FMapSheet Sheet;
    CHECK(Access.Read(&PC,Sheet) && Sheet.Stops.Num()==1);
    CHECK(!Access.Activate(&PC,Id('7')));
    CHECK(Access.Activate(&PC,Sheet.Stops[0].Place));
    const int Row=Sheet.Stops[0].VisitRow;
    const auto Fix=Access.Sight(&PC,Revision,Row);
    CHECK(Fix && Fix->Bearing==225 && Fix->Turn==-45 && Fix->RiseMetres==0.);
    Meridian::Ruler Draft;
    Draft.Place(Meridian::Metres(At.At));
    CHECK(!Draft.Reading<FSurveyLine>());
    Draft.Place(Meridian::Metres(Sheet.Stops[0].At));
    const auto Line=Draft.Reading<FSurveyLine>();
    CHECK(Line && Line->Degrees()==Fix->Bearing && Line->Horizontal==Fix->HorizontalMetres);
    CHECK(!Access.Sight(&PC,Revision-1,Row));
    CHECK(!Access.Sight(&PC,Revision,Row+1)); // a rename isn't a destination
    for (int Case=0;Case<11;++Case)
    {
        Local Bad=Reader;
        auto Other=PC;
        Other.Reader=&Bad;
        if (Case==0) Bad.Walker.Grounded=false;
        if (Case==1) Bad.Walker.Attached=true;
        if (Case==2) Bad.Walker.CurrentFloor.Walkable=false;
        if (Case==3) Bad.Walker.CurrentFloor.HitResult.Blocking=false;
        if (Case==4) Bad.Walker.Feet.X+=2;
        if (Case==5) Bad.Walker.Feet.Z+=36;
        if (Case==6) Bad.Camera.Phase=1;
        if (Case==7) Bad.Token.Generation=1;
        if (Case==8) Other.PlayerCameraManager.Present=false;
        if (Case==9) Bad.Reading.Utc=0;
        if (Case==10) Bad.Reading.At={90,90,0};
        CHECK(!Access.Sight(&Other,Revision,Row));
    }
    CHECK(Book.Entries.Num()==Revision && Sheet.Places.Num()==1);
}

static void WriteTrip(Local& Reader)
{
    auto& Book=Reader.Book;
    int Kind,Feature;
    FEntry E;
    Reader.Trip=E.Trip=Id('1');
    while (std::cin>>Kind>>E.At.X>>E.At.Y>>Feature>>E.Utc>>E.Place.Id>>E.Photo.Id>>std::quoted(E.Text))
    {
        E.Kind=EEvent(Kind);
        E.Feature=EFeature(Feature);
        if (E.Kind==EEvent::Photo) { Shutter(Reader,E.Photo==Id('b'));continue; }
        CHECK(Book.Append(E));
        if (E.Kind==EEvent::Place) Reader.Selected=E.Place;
        if (E.At.X==70 && E.At.Y==6) BearHome(Reader,E);
        if (E.Kind==EEvent::Finish) Reader.Trip={};
    }
    CHECK(std::cin.eof() && Book.Drain(true) && !Book.ReadOnly);
}

static void Corruption(FRegion Region)
{
    FTrail Other;
    Other.Open("B",Region);
    CHECK(Other.ReplayComplete && Other.Order.IsEmpty() && Other.Prints.IsEmpty());
    for (const auto* Profile:{"truncated","damaged"})
    {
        Other.Open(Profile,Region);
        CHECK(!Other.ReplayComplete && Other.ReadOnly && Other.Entries.Num()==14);
        CHECK(!Other.Append(Other.Entries.Last()));
    }
    Region.World=Id('8');
    Other.Open("A",Region);
    CHECK(Other.ReplayComplete && Other.Entries.IsEmpty());
    Other.Open("copied",Region);
    CHECK(!Other.ReplayComplete && Other.ReadOnly && Other.Entries.IsEmpty());
}

static void Walk(const FMapSheet& Sheet)
{
    CHECK(Sheet.Cells.Num()==8 && Sheet.Legs.Num()==7);
    CHECK(Sheet.Places.Num()==1 && Sheet.Places[0].Title=="Cherry bend");
    CHECK(Sheet.Stops.Num()==2 && Sheet.Stops[1].PreviousHere==0);
    CHECK(Sheet.Stops[1].WalkedM==16.);
    CHECK(!Sheet.Cells.Contains({22,0})); // midpoint of the gap, beyond the ridge
    bool Seam=false;
    for (const auto& Leg:Sheet.Legs)
    {
        CHECK((Leg.To-Leg.From).Size()==4.);
        if (Leg.From.X==62. && Leg.To.X==66.) Seam=true;
    }
    CHECK(Seam);
    CHECK(PlanObservation(4.,.75,false,false,true,false)==EObservation::Step);
    CHECK(PlanObservation(4.,.75,true,false,true,false)==EObservation::Break);
    CHECK(PlanObservation(4.,5.,false,false,true,false)==EObservation::Break);
    CHECK(!MapRules::Ink(2,2,10,2,0,0,2,0).Whole());
    const auto& Bend=Sheet.Stops[0].At;
    const FMeasure Sight(Bend-FVector{70,6,0});
    CHECK(Sight.Degrees()==225 && Sight.TurnFrom(270)==-45);
    CHECK(!FMeasure(Bend-Bend).HasBearing);
    CHECK(FMeasure({0,1,0}).Degrees()==90 && FMeasure({1,0,0}).Degrees()==0);
    CHECK(FMeasure({-1,0,0}).Degrees()==180 && FMeasure({0,-1,0}).Degrees()==270);
    CHECK(FMeasure({1,-.001,0}).Degrees()==0 && FSurveyLine::Turn(1,359)==2);
    using namespace CompassNative::Measurement;
    Profile Units;
    CHECK(Units.DistanceText(Sight.Horizontal,1)=="5.7 m");
    Units.FieldLength=Length::Imperial;
    CHECK(Units.DistanceText(Sight.Horizontal,1)=="18.6 ft");
    CHECK(Sight.Degrees()==225 && Sight.Horizontal==std::hypot(4.,4.));
    double Worst=0.;
    for (const auto& Row:Sheet.Cells)
        for (double Zoom:{.5,1.,4.,11.37,32.})
        {
            const FNorthUp Map{{63.37,1.21},1280,720,Zoom};
            auto P=Meridian::Project(Meridian::Metres(Row.Value.Sample),{1.21,-63.37},Zoom);
            const auto Hit=Map.Under({float(640+P.Right),float(360+P.Down)});
            if (!Hit) { CHECK(640+P.Right>=1280 || 360+P.Down<0); continue; }
            Worst=std::max(Worst,std::hypot(Row.Value.Sample.X-Hit->North,Row.Value.Sample.Y-Hit->East));
        }
    CHECK(Worst<.001);
    std::cout<<"Max plotted error "<<Worst<<" m. Bearing 225 true, 5.7 m / 18.6 ft. 7 legs, 1 seam, 1 break.\n";
}

static void Original(FMapAccess& Access,AHorizonController& PC)
{
    auto& Book=PC.Reader->Book;
    auto Record=Access.Detail(&PC);
    CHECK(Record && Record->Photos.Num()==2 && Record->Visits.Num()==2);
    WayfinderII::SurveyPage Page;
    CHECK(Meridian::FirstPrint(Page,Record->Notes.Num(),Record->Photos.Num()));
    const auto& Link=Record->Photos[Page.Photo(0,2)];
    CHECK(Link.PhotoId==Id('a') && Link.Leaf=="ScreenShot00001.png" && Link.Utc==105);
    CHECK(Record->Photos[1].PhotoId==Id('b') && Record->Photos[1].Utc==106);
    const auto Key=Record->Place.Id;
    const FBlake3Hash Hash{std::string(64,'c')},Later{std::string(64,'d')};
    const auto Lens=Picture(*PC.Reader,false);
    auto Open=[&](const FBlake3Hash* Bytes,const FFieldPrint* Receipt){
        return Access.Photo(&PC,Key,Link.PhotoId,Link.Leaf,Bytes,Receipt);
    };
    const auto View=Open(&Hash,&Lens);
    CHECK(View.State==EMapPhoto::Located && View.Vista && View.Vista->VisitRow==3);
    CHECK(Open(nullptr,nullptr).State==EMapPhoto::Missing);
    CHECK(Open(&Later,&Lens).State==EMapPhoto::Unverified);
    CHECK(Open(&Hash,nullptr).State==EMapPhoto::Unverified);
    for (int Change=0;Change<8;++Change)
    {
        auto Other=Lens;
        if (Change==0) Other.PhotoId=Id('b');
        if (Change==1) Other.World=Id('8');
        if (Change==2) Other.Utc.Ticks++;
        if (Change==3) Other.Position.X+=.1;
        if (Change==4) Other.Filename="ScreenShot00002.png";
        if (Change==5) Other.ImageHash=Later;
        if (Change==6) Other.HorizontalFov+=1.f;
        if (Change==7) Other.Pixels.X=0;
        CHECK(Open(&Hash,&Other).State==EMapPhoto::Unverified);
    }
    const auto Reeds=Picture(*PC.Reader,true);
    CHECK(Access.Photo(&PC,Key,Id('b'),Reeds.Filename,&Later,&Reeds).State==EMapPhoto::Located);
    CHECK(!Lens.JournalCaption(Link.Leaf,Hash).IsEmpty());
    CHECK(Lens.JournalCaption(Reeds.Filename,Later).IsEmpty());
    CHECK(!FieldAtlas::Pin(Lens,Link.Leaf,Hash,PC.Actual.World,[](const FVector&){return false;}));
    CHECK(Book.Places.Num()==1 && Book.Prints.Num()==2);
    for (int Change=0;Change<6;++Change)
    {
        auto Wrong=PC;
        if (Change==0) Wrong.SamePlayer=false;
        if (Change==1) Wrong.LocalOwner=false;
        if (Change==2) Wrong.Actual.World=Id('8');
        if (Change==3) Wrong.Actual.Terrain++;
        if (Change==4) Wrong.Actual.Ground++;
        if (Change==5) Wrong.Actual.Revision++;
        FMapSheet Out;
        CHECK(Access.Read(&PC,Out));
        CHECK(!Access.Read(&Wrong,Out) && !Out.Cells.Num() && !Out.Places.Num());
        CHECK(!Access.Detail(&Wrong));
        CHECK(Access.Photo(&Wrong,Key,Link.PhotoId,Link.Leaf,&Hash,&Lens).State==EMapPhoto::Unknown);
    }
    CHECK(!MapRules::Current(Book.Region,PC.Actual,1,2,true,true,true,false));
    CHECK(!MapRules::Current(Book.Region,PC.Actual,1,1,true,true,false,false));
    std::cout<<"First print and visit preserved. Missing, changed and foreign receipts refused.\n";
}

// The bank must be known to this reader after reopening the file. A
// second profile at the same camera pose receives no recognition.
static void FlyOver(const FMapAccess& Access,AHorizonController PC)
{
    using namespace Meridian;
    namespace K=Kestrel;
    auto Wing=K::Equipped(3,101,1);
    CHECK(K::Apply(Wing,{3,101,1,1,K::Command::Deploy},{true,true,true,true,true,false})==K::IntentResult::Applied);
    for (int I=0;I<10;++I)
        CHECK(K::StepDeployment(Wing,K::StockRig(),.125,{true,true,true,true,true,false}));
    const auto Flight=K::FlightReadout(true,Wing,Wing.Open,true,14.,-1.,900.);
    Look View{3,"A",80,{-74,2,50},{0,-.38,0},1.35,16./9.,210,true};
    Hit Bank{3,"A",80,{66,2,0},true,true,true};
    int Reads=0;
    auto Observe=[&]{
        return Recognize(Wing,Flight,View,Bank,[&](const Hit& Visible){
            ++Reads;
            FMapSheet Sheet;
            if (!Access.Read(&PC,Sheet)) return Match::None;
            return Bend(Sheet,Id('e'),Visible);
        });
    };
    CHECK(Observe()==Match::FamiliarBend);
    Bank.FirstVisible=false;
    CHECK(Observe()==Match::None && Reads==1);
    Bank.FirstVisible=true;
    PC.SamePlayer=false;
    CHECK(Observe()==Match::None && Reads==2);
    Local Other;
    Other.Book.Open("B",PC.Actual);
    PC.Reader=&Other;
    PC.SamePlayer=true;
    View.Observer=Bank.Observer="B";
    CHECK(Observe()==Match::None && Other.Book.Entries.IsEmpty());
}

static void Boundaries(FMapAccess& Access,AHorizonController PC)
{
    AIsland Island;
    Island.WorldId=PC.Actual.World;
    TerrainStub Ground;
    ChartStub Chart;
    FProvinceSource Source{PC.Actual,&Ground,&Chart,true};
    CHECK(SurveySource::Valid(Island,Source));
    ++Island.Recipe.Seed;
    CHECK(!SurveySource::Valid(Island,Source)); // same GUID, wrong seed
    ++Chart.Seed;
    CHECK(!SurveySource::Valid(Island,Source)); // caller and layout agree but not ground
    --Island.Recipe.Seed; --Chart.Seed;
    Source.Supports=false;
    CHECK(!SurveySource::Valid(Island,Source));

    Local Other;
    Other.Book.Region={Id('3'),8,1,173};
    Other.Book.ReadOnly=false;
    PC.Reader=&Other;
    PC.Actual=Other.Book.Region;
    Other.SharedPin=FVector{-11,66,5};
    Other.ShareExpiry=60.;
    CHECK(!Access.Live(&PC).CreekExcerpt); // ordinary partner beacon
    Other.SharedCreek=Id('e');
    const auto Live=Access.Live(&PC);
    CHECK(Live.CreekExcerpt && Live.CreekExcerpt->X==-1 && Live.CreekExcerpt->Y==1);
    CHECK(!Live.PersonalPin && !Live.Walker && !Live.Selected.IsValid());
    FMapSheet Blank;
    CHECK(Access.Read(&PC,Blank) && !Blank.Cells.Num() && !Blank.Places.Num());
    PC.SamePlayer=false;
    CHECK(!Access.Live(&PC).CreekExcerpt);
    PC.SamePlayer=true;
    Other.Now=60.;
    CHECK(!Access.Live(&PC).CreekExcerpt);
}

int main(int argc,char** argv)
{
    CHECK(argc==2);
    Local Reader;
    const FRegion Region{Id('3'),9,1,173,20,21,22};
    Reader.Island.WorldId=Region.World;
    Reader.Book.Open("A",Region);
    CHECK(Reader.Book.ReplayComplete && !Reader.Book.ReadOnly);
    AHorizonController PC{&Reader,Region,true,true};
    FMapAccess Access;
    FMapSheet Sheet;
    const bool Writing=std::string(argv[1])=="walk";
    if (Writing)
    {
        CHECK(Access.Read(&PC,Sheet) && !Sheet.Cells.Num() && !Sheet.Places.Num());
        WriteTrip(Reader);
    }
    else
    {
        CHECK(std::string(argv[1])=="restart");
        CHECK(!Reader.Selected.IsValid() && Reader.Book.Order.Num()==1);
        CHECK(Access.Activate(&PC,Reader.Book.Order.Last()));
        Corruption(Region);
    }
    CHECK(Reader.Book.Entries.Num()==15 && Reader.Book.Order.Num()==1);
    CHECK(Reader.Book.Trips[Id('1')].Visits==2 && Reader.Book.Trips[Id('1')].Walked==28.);
    CHECK(Access.Read(&PC,Sheet));
    Walk(Sheet);
    if (!Writing) { Original(Access,PC); Boundaries(Access,PC); FlyOver(Access,PC); }
    std::cout<<argv[1]<<": "<<Checks<<" checks\n";
}
