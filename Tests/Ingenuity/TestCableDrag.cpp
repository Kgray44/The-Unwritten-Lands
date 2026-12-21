#include "CableDrag.h"
#include <cstdio>
#include <cstdlib>

using namespace Ingenuity::Forge::Cable;
using Ingenuity::Flex::Point;
using Ingenuity::Forge::Copper::Grade;
#define DRAG_CHECK(X) do { if (!(X)) {std::fprintf(stderr,"CableDrag %d: %s\n",__LINE__,#X);std::exit(1);} } while(false)
static bool Near(double A,double B) {return std::abs(A-B)<1.e-7;}
static Surface Wall(std::uint64_t Id,double Y,double Z=120.,double X=0.)
{
    return {{Id,1,{X,Y,Z}},{1.,0.,0.},false};
}
struct Workshop
{
    std::uint64_t Missing=0;
    bool Obstruction=false;
    Path Installed{};
    bool Current(const Surface& S) const {return S.Mount.Id!=Missing && S.Mount.Revision==1;}
    bool Clear(Point A,Point B,double Radius) const {return !Obstruction && std::min(A.Z,B.Z)>Radius;}
    bool Install(std::uint64_t Id,const Path& Cut)
    {
        if (Installed.Ticket || Id!=Cut.Ticket || !Cut.Check(*this)) return false;
        Installed=Cut;
        return true;
    }
};
using Simulation=std::array<Ingenuity::Flex::Span<Path::Links>,4>;
static void Seed(const Path& P,Simulation& Sim)
{
    DRAG_CHECK(P.Count<=int(Sim.size()));
    for (int I=0;I<P.Count;++I) DRAG_CHECK(P.Seed(I,Sim[I]));
}
static Projected Camera(Point P) {return {2.*P.Y,2.*(120.-P.Z),100.+P.X,1.,.5};}

static void Edit(Path::Material Material)
{
    Workshop H;
    Draft D(Material,200.);
    const auto A=Wall(1,-40.),B=Wall(2,40.),Far=Wall(3,90.);
    DRAG_CHECK(D.Begin(5,A,H) && D.Place(5,B,0.,H));
    const auto& Live=D.Laid();
    const Path Start=Live;
    Simulation S;
    Seed(Live,S);
    const auto P=S[0].Nodes[6];
    const Point Lower=P+Point{0.,0.,-10.};
    Drag Tool;
    DRAG_CHECK(!Tool.PressWorld(Live,S,Lower,1.));
    DRAG_CHECK(Tool.PressWorld(Live,S,P,1.));
    DRAG_CHECK(!Tool.Release(D,.1,Lower,&Far,H) && Live==Start); // quick swipe
    DRAG_CHECK(Tool.PressWorld(Live,S,P,1.));
    DRAG_CHECK(!Tool.Release(D,Drag::HoldSeconds,P,&Far,H) && Live==Start); // held still
    DRAG_CHECK(Tool.PressWorld(Live,S,P,1.));
    DRAG_CHECK(Tool.Update(D,.3,Lower,nullptr,H) && Tool.Holding());
    DRAG_CHECK(Near(Tool.Preview()->LengthCm[0],90.) && Live==Start && Near(D.RemainingCm(),120.));
    Tool.Cancel();
    DRAG_CHECK(!Tool.Selection() && !Tool.Preview() && !Tool.Release(D,.4,Lower,nullptr,H));
    DRAG_CHECK(Tool.PressWorld(Live,S,P,1.) && Tool.Update(D,.3,Lower,nullptr,H));
    H.Obstruction=true;
    DRAG_CHECK(!Tool.Release(D,.4,Lower,nullptr,H) && Live==Start);
    H.Obstruction=false;
    DRAG_CHECK(Tool.PressWorld(Live,S,P,1.) && Tool.Update(D,.3,Lower,nullptr,H));
    DRAG_CHECK(!Tool.Release(D,.45,P+Point{0.,0.,-125.},nullptr,H) && Live==Start);
    DRAG_CHECK(Tool.PressWorld(Live,S,P,1.) && Tool.Release(D,.3,Lower,nullptr,H));
    DRAG_CHECK(Near(Live.TotalCm(),90.) && Near(D.RemainingCm(),110.));
    Seed(Live,S);

    // Pick between live particles, away from the straight chord. Moving
    // up twelve pixels returns six cm even after intermediate previews.
    S[0].Kick({0.,0.,-12.});
    S[0].Advance(1./60.,Live.Pins[0].At,Live.Pins[1].At,Live.LengthCm[0]);
    const auto& N=S[0].Nodes;
    const auto Between=N[4]+(N[5]-N[4])*.375;
    const auto Screen=Camera(Between);
    int Measurements=0;
    auto Deferred=[&](Point V,bool Measure)
    {
        auto Image=Camera(V);
        if (Measure) ++Measurements;
        else Image.CmPerPixel=1.;
        return Image;
    };
    DRAG_CHECK(!Tool.PressScreen(Live,S,{Screen.X,Screen.Y+500.},2.,Deferred) && !Measurements);
    DRAG_CHECK(!Tool.PressScreen(Live,S,{Screen.X,Screen.Y},2.,[](Point V,bool Measure){
        auto Image=Camera(V);
        if (Measure) Image.CmPerPixel=0.;
        return Image;
    }) && !Tool.Selection());
    DRAG_CHECK(Screen.Y>5. && Tool.PressScreen(Live,S,{Screen.X,Screen.Y},2.,Deferred));
    DRAG_CHECK(Measurements==1);
    DRAG_CHECK(Tool.Selection()->Link==4 && Near(Tool.Selection()->Fraction,.375));
    DRAG_CHECK((Tool.Selection()->At-Between).Size()<1.e-7);
    DRAG_CHECK(Tool.Update(D,.25,Pixel{Screen.X,Screen.Y+8.},nullptr,H));
    DRAG_CHECK(Near(Tool.Preview()->TotalCm(),94.));
    DRAG_CHECK(Tool.Release(D,.4,Pixel{Screen.X,Screen.Y-12.},nullptr,H));
    DRAG_CHECK(Near(Live.TotalCm(),84.) && Near(D.RemainingCm(),116.));

    Seed(Live,S);
    const auto Mid=S[0].Nodes[6];
    const auto Clip=Wall(4,Mid.Y,Mid.Z);
    DRAG_CHECK(Tool.PressWorld(Live,S,Mid,1.) && Tool.Update(D,.08,Mid,&Clip,H));
    DRAG_CHECK(Tool.Preview()->Count==2 && Live.Count==1);
    H.Missing=4;
    DRAG_CHECK(!Tool.Release(D,.1,Mid,&Clip,H) && Live.Count==1);
    H.Missing=0;
    DRAG_CHECK(Tool.PressWorld(Live,S,Mid,1.) && Tool.Update(D,.06,Mid,&Clip,H));
    DRAG_CHECK(D.Place(5,Far,0.,H)); // another accepted edit makes the capture stale
    const auto Extended=Live;
    DRAG_CHECK(!Tool.Release(D,.1,Mid,&Clip,H) && Live==Extended);
    Seed(Live,S);
    DRAG_CHECK(Tool.PressWorld(Live,S,Mid,1.) && Tool.Release(D,.1,Mid,&Clip,H));
    DRAG_CHECK(Live.Count==3 && Live.Pins[1].Hit==Clip && Live.Pins[1].Clip);
    Path More=Live;
    ++More.Revision;
    More.LengthCm[0]+=2.;
    DRAG_CHECK(!Live.SameSpan(More,0) && Live.SameSpan(More,1) && Live.SameSpan(More,2));
    DRAG_CHECK(!Live.SameSpan(More,-1) && !Live.SameSpan(More,3));
    More.Pins[2]=Live.Pins[0];
    DRAG_CHECK(!Live.SameSpan(More,1) && !Live.SameSpan(More,2));
    More=Live; ++More.Ticket;
    DRAG_CHECK(!Live.SameSpan(More,1));
    DRAG_CHECK(Live.Pins[2].Hit==B && Live.Pins[3].Hit==Far && Near(Live.LengthCm[2],50.));
    DRAG_CHECK(Near(Live.TotalCm(),Extended.TotalCm()) && Live.Stock==Material);
    const auto Accepted=Live;
    DRAG_CHECK(D.Finish(5,H) && H.Installed==Accepted && Near(D.RemainingCm(),200.-Accepted.TotalCm()));
}

static void Projection()
{
    Workshop H;
    Draft D(Grade::Fine,240.);
    DRAG_CHECK(D.Begin(1,Wall(1,-40.,120.,20.),H) && D.Place(1,Wall(2,40.,120.,20.),0.,H));
    DRAG_CHECK(D.Place(1,Wall(3,40.),0.,H) && D.Place(1,Wall(4,-40.),0.,H));
    Drag Tool;
    Simulation S;
    Seed(D.Laid(),S);
    DRAG_CHECK(Tool.PressScreen(D.Laid(),S,{0.,0.},1.,Camera));
    DRAG_CHECK(Tool.Selection()->Span==2); // frontmost overlapping run
    DRAG_CHECK(Tool.Release(D,.4,Pixel{0.,12.},nullptr,H));
    DRAG_CHECK(Near(D.Laid().LengthCm[0],80.) && Near(D.Laid().LengthCm[2],86.));
    DRAG_CHECK(D.Cancel(1) && D.Begin(2,Wall(5,-40.),H) && D.Place(2,Wall(6,40.,120.,60.),0.,H));
    Seed(D.Laid(),S);
    auto Perspective=[](Point P)
    {
        const double Z=100.+P.X;
        return Projected{200.*P.Y/Z,200.*(120.-P.Z)/Z,Z,Z,Z/200.};
    };
    const auto& N=S[0].Nodes;
    const auto At=Perspective(N[2]+(N[3]-N[2])*.35);
    DRAG_CHECK(Tool.PressScreen(D.Laid(),S,{At.X,At.Y},.5,Perspective));
    DRAG_CHECK(Tool.Selection()->Link==2 && Near(Tool.Selection()->Fraction,.35));
    Tool.Cancel();
    DRAG_CHECK(!Tool.PressScreen(D.Laid(),S,{0.,0.},1.,[](Point){return Projected{};}));

    // A vertical taut wire uses +Y in the fixture frame. Pulling back
    // through the chord cannot shorten the cut below its pin separation.
    DRAG_CHECK(D.Cancel(2) && D.Begin(3,Wall(7,0.,80.),H) && D.Place(3,Wall(8,0.,160.),0.,H));
    Seed(D.Laid(),S);
    const Point Centre=N[6];
    DRAG_CHECK(Tool.PressWorld(D.Laid(),S,Centre,1.));
    DRAG_CHECK(Tool.Release(D,.4,Centre+Point{0.,5.,0.},nullptr,H) && Near(D.Laid().TotalCm(),85.));
    Seed(D.Laid(),S);
    DRAG_CHECK(Tool.PressWorld(D.Laid(),S,N[6],1.));
    DRAG_CHECK(Tool.Release(D,.4,Centre,nullptr,H) && Near(D.Laid().TotalCm(),80.));
}
int main()
{
    Edit(Grade::Standard);
    Edit(Recipe{});
    Projection();
    std::puts("Cable drag: wire, jacket, perspective, cancellation and staged edits passed");
}
