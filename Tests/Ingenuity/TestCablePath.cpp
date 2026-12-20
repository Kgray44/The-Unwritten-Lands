#include "CablePath.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <type_traits>

using namespace Ingenuity::Forge::Cable;
using Point=Ingenuity::Flex::Point;
using Grade=Ingenuity::Forge::Copper::Grade;
#define PATH_OK(X) do {if (!(X)) {std::fprintf(stderr,"Cable path %d: %s\n",__LINE__,#X);std::exit(1);}}while(false)

struct Site
{
    std::array<Surface,5> Hits{{
        {{1,5,{0.,0.,0.}},{0.,0.,1.}},
        {{1,5,{80.,0.,0.}},{0.,0.,1.}},
        {{2,5,{160.,0.,20.}},{0.,0.,1.},true},
        {{3,5,{240.,0.,20.}},{0.,-1.,0.}},
        {{4,5,{320.,0.,40.}},{0.,0.,-1.}}
    }};
    Point Obstacle{};
    bool Block=false,Permit=true;
    double Radius=0.;
    Path Installed{};
    bool Current(const Surface& S) const
    {
        return std::find(Hits.begin(),Hits.end(),S)!=Hits.end();
    }
    bool Clear(Point A,Point B,double R) const
    {
        if (R!=Radius || std::min(A.Z,B.Z)<R-1.e-7) return false;
        if (!Block) return true;
        const auto Edge=B-A;
        const double T=std::clamp((Obstacle-A).Dot(Edge)/Edge.Dot(Edge),0.,1.);
        return (Obstacle-A-Edge*T).Size()>R+1.;
    }
    bool Install(std::uint64_t Ticket,const Path& P)
    {
        if (!Permit || Installed.Ticket || Ticket!=P.Ticket) return false;
        Installed=P;
        return true;
    }
};

int main()
{
    static_assert(!std::is_copy_constructible_v<Draft> && Path::Max==16);
    Site Yard;
    const auto& S=Yard.Hits;
    Recipe Stock;
    PATH_OK(Stock.Add({Colour::Green,Grade::Heavy}));
    const double R=Yard.Radius=Stock.RadiusCm();
    Draft Cable(Stock,400.);
    Pivot Pin;
    auto Slope=S[0];
    Slope.Normal={0.,.8,.6};
    PATH_OK(Seat(Slope,R,Pin) && Pin.Clip && Pin.At.Y>0. && Pin.At.Z>0.);
    Slope.Normal={0.,.6,.8};
    PATH_OK(Seat(Slope,R,Pin) && !Pin.Clip && !Cable.Begin(1,Slope,Yard));
    Slope.Normal.Z=1.;
    PATH_OK(!Seat(Slope,R,Pin));
    PATH_OK(Cable.Begin(1,S[0],Yard));
    Path Preview;
    PATH_OK(!Cable.Preview(1,S[1],-1.,Yard,Preview) && !Cable.Preview(1,S[1],321.,Yard,Preview));
    PATH_OK(!Cable.Preview(1,S[1],std::numeric_limits<double>::infinity(),Yard,Preview));
    PATH_OK(Cable.Preview(1,S[1],10.,Yard,Preview) && Preview.TotalCm()==90. && Cable.RemainingCm()==400.);
    PATH_OK(Cable.Place(1,S[1],10.,Yard) && Cable.Laid()==Preview && Cable.RemainingCm()==310.);
    Ingenuity::Flex::Span<Path::Links> Body;
    PATH_OK(Preview.Seed(0,Body) && std::abs(Body.ArcCm()-90.)<1.e-5);
    Yard.Obstacle=Body.Nodes[Path::Links/2];
    PATH_OK(std::abs(Yard.Obstacle.Y)>R+1. && std::abs(Yard.Obstacle.Z-R)<1.e-7);
    PATH_OK(Cable.Place(1,S[2],0.,Yard) && Cable.Place(1,S[3],2.,Yard));
    const auto Before=Cable.Read();
    Yard.Block=true; // blocks the old slack bow while its straight chord is clear
    PATH_OK(!Cable.Finish(1,S[4],4.,Yard) && !Yard.Installed.Ticket);
    Yard.Block=false;
    ++Yard.Hits[2].Mount.Revision;
    PATH_OK(!Cable.Finish(1,S[4],4.,Yard) && Cable.Read()==Before && !Yard.Installed.Ticket);
    --Yard.Hits[2].Mount.Revision;
    Yard.Permit=false;
    PATH_OK(!Cable.Finish(1,S[4],4.,Yard) && Cable.Read()==Before && !Yard.Installed.Ticket);
    Yard.Permit=true;
    PATH_OK(Cable.Finish(1,S[4],4.,Yard) && !Cable.Cancel(1) && !Cable.Begin(1,S[0],Yard));
    const auto& Cut=Yard.Installed;
    PATH_OK(Cut.Valid() && Cut.Count==4 && std::get<Recipe>(Cut.Stock)==Stock);
    PATH_OK(!Cut.Pins[0].Clip && !Cut.Pins[1].Clip && Cut.Pins[2].Clip && Cut.Pins[3].Clip && Cut.Pins[4].Clip);
    PATH_OK(Cut.Pins[3].At.Y< -R && Cut.Pins[4].At.Z<40.-R && Cable.RemainingCm()==400.-Cut.TotalCm());

    Site Bench;
    Bench.Radius=Ingenuity::Forge::Copper::StockFor(Grade::Fine).RadiusCm();
    Draft Wire(Grade::Fine,90.);
    PATH_OK(Wire.Begin(2,S[0],Bench) && Wire.Place(2,S[1],4.,Bench));
    const auto Old=Wire.Read();
    auto Next=Old;
    ++Next.Revision;
    ++Next.Ticket;
    PATH_OK(!Wire.Replace(Old,Next,Bench));
    Next.Ticket=Old.Ticket;
    Next.LengthCm[0]=91.;
    PATH_OK(!Wire.Replace(Old,Next,Bench) && Wire.RemainingCm()==6.);
    Next.LengthCm[0]=80.;
    PATH_OK(Wire.Replace(Old,Next,Bench) && !Wire.Replace(Old,Next,Bench) && Wire.RemainingCm()==10.);
    PATH_OK(Wire.Cancel(2) && Wire.RemainingCm()==90. && !Bench.Installed.Ticket);
    PATH_OK(Wire.Begin(3,S[0],Bench) && Wire.Place(3,S[1],10.,Bench) && Wire.Finish(3,Bench));
    PATH_OK(!Wire.RemainingCm() && Bench.Installed.TotalCm()==90.);
    auto Broken=Bench.Installed;
    Broken.Count=Path::Max+1;
    PATH_OK(!Broken.Valid() && !Broken.Seed(0,Body));
    std::printf("Jacket %d spans, %.4f cm paid, fine insulated wire %.4f cm paid\n",
        Cut.Count,Cut.TotalCm(),Bench.Installed.TotalCm());
}
