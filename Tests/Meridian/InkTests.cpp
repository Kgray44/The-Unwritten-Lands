#include "../../Source/UnwrittenLands/Meridian/FirstInk.h"
#include "../../Source/UnwrittenLands/UI/WayfinderII/SurveyPage.h"
#include <cstdlib>
#include <iostream>
#include <limits>

static int Checks=0;
#define CHECK(x) do {++Checks; if (!(x)) {std::cerr<<"Failed line "<<__LINE__<<" "<<#x<<'\n'; std::exit(1);}} while(false)
using namespace Meridian;

static void PaperTest()
{
    int Segments=0;
    for (int Hole=-1;Hole<4;++Hole)
    {
        Segments=0;
        auto Sample=[&](int N,int E)->std::optional<Point>{
            if (N+2*E==Hole) return {};
            return Point{N*4.+1.,E*4.+1.,N*2.+1.};
        };
        SurveySquare(0,0,Sample,[&](Point A,Point B){
            CHECK(A.North==3. && B.North==3. && A.Up==2. && B.Up==2.);
            CHECK(A.East>=1. && B.East<=5.);
            ++Segments;
        });
        CHECK(Segments==(Hole<0 ? 2 : 0));
    }
    for (double Peak:{9.,std::numeric_limits<double>::quiet_NaN()})
        Contours({Point{},Point{5,1,Peak},Point{5,5,1},Point{1,5,1}},[](Point,Point){ CHECK(false); });
    Ruler Sketch;
    Sketch.Place({0,0,0}); Sketch.Place({12,16,0});
    CHECK(Sketch.Start && Sketch.End);
    Sketch.Place({}); CHECK(!Sketch.Start && !Sketch.End);
    CHECK(SameStop({0,0,1},{.03,.04,1}));
    CHECK(!SameStop({0,0,1},{0,0,3}));
    CHECK(!SameStop({0,0,0},{0,.051,0}));
    CHECK(!SameStop({4097,0,0},{4097,0,0}));
    for (double Zoom:{.5,1.,2.5,4.,5.,10.,20.,32.})
    {
        const auto Bar=Scale(Zoom);
        CHECK(Bar.Pixels>=40 && Bar.Pixels<=100);
        CHECK(Bar.Pixels==Project({0,Bar.Metres,0},{},Zoom).Right);
    }
    const auto Plot=Project({34,16,0},{6,-14},4.);
    CHECK(Plot.Right==40. && Plot.Down==-80.);
}

static void Readers()
{
    enum class Guide { Immersive, Explorer, Expedition };
    struct Profile { struct { Guide Mode; } Options; };
    CHECK(!ReadNavigation(Profile{{Guide::Immersive}}).TurnHelp);
    CHECK(ReadNavigation(Profile{{Guide::Explorer}}).TurnHelp);
    CHECK(ReadNavigation(Profile{{Guide::Expedition}}).Method==Depth::Navigator);
    struct Override:Profile { Navigation MeridianNavigation() const { return {Depth::Navigator,false,false}; } };
    Override Other{{{Guide::Expedition}}};
    CHECK(!ReadNavigation(Other).ShowPosition && !ReadNavigation(Other).TurnHelp);
    WayfinderII::SurveyPage Page;
    CHECK(!FirstPrint(Page,0,0) && Page.Index==-1);
    CHECK(FirstPrint(Page,2,2) && Page.Photo(2,2)==0);
    const int Ticket=Page.Index;
    CHECK(Page.Matches(Ticket,5,5,'p','p','a','a',true,false));
    CHECK(!Page.Matches(Ticket,5,5,'p','p','a','b',true,false));
    CHECK(!Page.Matches(Ticket,5,6,'p','p','a','a',true,false));
    CHECK(!Page.Matches(Ticket,5,5,'p','p','a','a',true,true));
    Page.Turn(1,2,2);
    CHECK(!Page.Matches(Ticket,5,5,'p','p','a','a',true,false));
    CHECK(!Preview({-2.,91.,3.},false));
    const auto Share=Preview({-2.,91.,3.},true);
    CHECK(Share && Share->BandNorth==-1 && Share->BandEast==1);
    CHECK(!Report(*Share,true,false,true) && !Report(*Share,true,true,false) && !Report(*Share,false,true,true));
    const auto Area=Report(*Share,true,true,true);
    CHECK(Area && Area->North==-32 && Area->East==96 && Area->Up==0.);
    CHECK(!Report({999,2},true,true,true));
    const auto Last=Preview({4096.,-4096.,0},true);
    CHECK(Last && Last->BandNorth==63 && Last->BandEast==-64);
    CHECK(!Preview({4096.01,-4096.,0},true));
}

int main()
{
    PaperTest();
    Readers();
    std::cout<<"Sheet, controller settings, reader and excerpt: "<<Checks<<" checks\n";
}
