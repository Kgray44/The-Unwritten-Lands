// run.py stages the exact private owner sources into a temporary directory.
#include "OwnerTypes.h"
#include "../../Source/UnwrittenLands/Meridian/FirstInk.h"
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

static void Replay(Local& Reader)
{
    auto& Book=Reader.Book;
    std::ifstream Input("events.txt");
    int Kind,Feature;
    FEntry E;
    E.Trip=Id('1');
    while (Input>>Kind>>E.At.X>>E.At.Y>>Feature>>E.Utc>>E.Place.Id>>E.Photo.Id>>std::quoted(E.Text))
    {
        E.Kind=EEvent(Kind);
        E.Feature=EFeature(Feature);
        CHECK(Book.CanApply(E));
        Book.Apply(E);
        if (E.Kind==EEvent::Photo) CHECK(!Book.CanApply(E));
    }
    CHECK(Input.eof() && Book.Entries.Num()==15);
    Reader.Selected=Book.Order.Last();
    CHECK(Book.Order.Num()==1 && Book.Trips[E.Trip].Visits==2);
    CHECK(Book.Trips[E.Trip].Walked==28.);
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
    CHECK(Link.PhotoId==Id('a') && Link.Leaf=="ScreenShot00001.png");
    const auto Key=Record->Place.Id;
    const FBlake3Hash Hash{std::string(64,'c')},Later{std::string(64,'d')};
    FFieldPrint Lens{Id('a'),Id('3'),{66,2,0},{105}};
    auto Open=[&](const FBlake3Hash* Bytes,const FFieldPrint* Receipt){
        return Access.Photo(&PC,Key,Link.PhotoId,Link.Leaf,Bytes,Receipt);
    };
    const auto View=Open(&Hash,&Lens);
    CHECK(View.State==EMapPhoto::Located && View.Vista && View.Vista->VisitRow==3);
    CHECK(Open(nullptr,nullptr).State==EMapPhoto::Missing);
    CHECK(Open(&Later,&Lens).State==EMapPhoto::Unverified);
    CHECK(Open(&Hash,nullptr).State==EMapPhoto::Unverified);
    for (int Change=0;Change<4;++Change)
    {
        auto Other=Lens;
        if (Change==0) Other.PhotoId=Id('b');
        if (Change==1) Other.World=Id('8');
        if (Change==2) Other.Utc.Ticks++;
        if (Change==3) Other.Position.X+=.1;
        CHECK(Open(&Hash,&Other).State==EMapPhoto::Unverified);
    }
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
    Reader.Book.Region={Id('3'),9,1,173,20,21,22};
    AHorizonController PC{&Reader,Reader.Book.Region,true,true};
    FMapAccess Access;
    FMapSheet Sheet;
    CHECK(Access.Read(&PC,Sheet) && !Sheet.Cells.Num() && !Sheet.Places.Num());
    Replay(Reader);
    CHECK(Access.Read(&PC,Sheet));
    if (std::string(argv[1])=="walk") Walk(Sheet);
    else { Original(Access,PC); Boundaries(Access,PC); }
    std::cout<<argv[1]<<": "<<Checks<<" checks\n";
}
