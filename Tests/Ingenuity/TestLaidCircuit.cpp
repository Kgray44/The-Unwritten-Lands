#include "CableCircuit.h"
#include "CableDrag.h"
#include "FieldRig.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
namespace C=Ingenuity::Forge::Cable;
namespace F=Ingenuity::Forge;
namespace S=F::Spatial;
using P=Ingenuity::Flex::Point;
#define CHECK_LINE(X) do { if (!(X)) {std::fprintf(stderr,"Laid circuit %d: %s\n",__LINE__,#X);std::exit(1);} } while(false)

// A measured test site, not simulated permissions for a live tree. Closed
// endpoints are connected to actual field stand posts, never ideal buses.
struct RouteOwner
{
    const C::Surface A{{1,6,{-75.,0.,0.}},{0.,0.,1.},false};
    const C::Surface B{{2,6,{-75.,150.,0.}},{0.,0.,1.},false};
    const C::Surface Middle{{3,6,{-75.,75.,0.}},{0.,0.,1.},false};
    C::Ends Installed;
    bool Stale=false;
    bool Current(const C::Support& M) const {return !Stale && (M==A.Mount || M==B.Mount || M==Middle.Mount);}
    bool Current(const C::Surface& H) const {return Current(H.Mount) && (H==A || H==B || H==Middle);}
    bool Clear(P X,P Y,double Radius) const {return std::min(X.Z,Y.Z)>=Radius-1.e-7;}
    double SpliceCm(int Side,int N,P At) const
    {
        if (Stale) return -1.;
        return (Installed.Bank(Side)->At-At).Size()+3.+N;
    }
    double MeasureCm(const C::Support& At,int N,const F::Part& Part,int Pin) const
    {
        const auto V=Part.Post(Pin);
        return (P{V.X,V.Y,V.Z}-At.At).Size()+12.+N;
    }
    bool Install(std::uint64_t Id,const C::Path& Route) {return Installed.Lay(Id,Route,*this);}
};

static double Play(bool Loosen)
{
    auto Field=std::make_unique<F::Field::Rig>();
    auto& R=*Field;
    R.Open(26);
    const auto& Seen=R.Bench.View.Seen;
    const auto& L=R.Bench.C.Built;
    const auto& Graph=R.Bench.C.Network;
    const auto& Power=R.Bench.C.Power;
    auto Stand=[&](F::Kind Kind,F::Vec At)
    {
        CHECK_LINE(R.Mount(Seen,Kind,At).Status==S::Result::Committed);
        return R.Installed[R.Count-1].Item;
    };
    const auto Crank=Stand(F::Kind::Crank,{0.,-90.,0.});
    const auto Gen=Stand(F::Kind::Generator,{0.,-10.,0.});
    const auto Switch=Stand(F::Kind::Switch,{15.,58.,0.});
    const auto Lamp=Stand(F::Kind::Lamp,{-20.,128.,0.});
    CHECK_LINE(R.Link(Seen,{0,Gen,Switch,0,0}).Status==S::Result::Committed);
    C::Recipe Stock;
    CHECK_LINE(Stock.Set(0,{C::Colour::Orange,F::Copper::Grade::Fine}));
    CHECK_LINE(Stock.Set(1,{C::Colour::Blue,F::Copper::Grade::Heavy}));
    RouteOwner Site;
    C::Draft Draft(Stock,2400.);
    CHECK_LINE(Draft.Begin(101,Site.A,Site) && Draft.Place(101,Site.B,0.,Site));
    std::array<Ingenuity::Flex::Span<12>,2> Shapes{};
    const auto& Route=Draft.Laid();
    CHECK_LINE(Route.Seed(0,Shapes[0]));
    C::Drag Grip;
    const P Split=Shapes[0].Nodes[6];
    CHECK_LINE(Grip.PressWorld(Route,Shapes,Split,1.) && Grip.Release(Draft,.06,Split,&Site.Middle,Site));
    CHECK_LINE(Route.Count==2 && Route.LengthCm[1]==75. && !Route.Pins[1].Clip);
    if (Loosen)
    {
        for (int I=0;I<2;++I) CHECK_LINE(Route.Seed(I,Shapes[I]));
        const P Start=Shapes[0].Nodes[6],Down=Start-P{0.,0.,12.};
        CHECK_LINE(Grip.PressWorld(Route,Shapes,Start,1.) && Grip.Update(Draft,.3,Down,nullptr,Site));
        CHECK_LINE(Route.TotalCm()==150. && Grip.Preview() && Grip.Preview()->LengthCm[0]==87.);
        CHECK_LINE(Grip.Release(Draft,.4,Down,nullptr,Site));
        CHECK_LINE(Route.LengthCm[1]==75. && Route.TotalCm()==162.);
    }
    CHECK_LINE(Draft.Finish(101,Site) && !Draft.Finish(101,Site));
    auto& E=Site.Installed;
    auto Plug=[&](int Side,int N,S::Id Id,int Pin)
    {
        const auto Old=E.Seen();
        CHECK_LINE(E.Set(Old,L,Side,N,Id,Pin,Site));
        CHECK_LINE(!E.Set(Old,L,Side,N,0,0,Site));
    };
    std::array<F::Wire,6> Leads{};
    int Used=0;
    auto Collect=[&]()
    {
        CHECK_LINE(C::Collect(E,L,Site,Leads,Used));
        for (int I=0;I<Used;++I) Leads[I].Id=F::Train::CoreBase+I+1;
        return std::span<const F::Wire>(Leads.data(),std::size_t(Used));
    };
    Plug(0,1,Switch,1);
    Plug(0,2,Gen,1);
    CHECK_LINE(Collect().empty());
    Plug(1,1,Lamp,0);
    CHECK_LINE(R.PatchCores(Seen,Collect()).Status==S::Result::Committed && Used==1);
    auto Use=[&](S::Id Id)
    {
        CHECK_LINE(R.Use(Seen,Id).Status==S::Result::Committed);
        for (int I=0;I<240;++I) R.Bench.Advance(R.Access,1./120.);
    };
    Use(Switch);
    CHECK_LINE(!Graph.Generator && !Graph.Tripped);
    Plug(1,2,Lamp,1);
    CHECK_LINE(R.PatchCores(Seen,Collect()).Status==S::Result::Committed && Used==2);
    const double Series=L.Cables[0].Resistance()+Leads[0].Resistance()+Leads[1].Resistance()+
        F::Copper::ArmatureOhm+F::Copper::LampOhm+F::Copper::SwitchOhm;
    const double A=F::Copper::EmfPerRadS*std::abs(Graph.Ratios[L.Index(Gen)])/Series;
    CHECK_LINE(std::abs(Graph.LeadAmps[1]-A)<1.e-8 && std::abs(Graph.LeadAmps[2]+A)<1.e-8);
    Use(Crank);
    const double Watts=Power.LightWatts(Graph,L.Index(Lamp));
    CHECK_LINE(Watts>0. && !Power.Trip && std::abs(Power.Balance(Graph))<1.e-6);
    Use(Crank);
    CHECK_LINE(!Power.Turning);
    const auto Frozen=E.Seen();
    Site.Stale=true;
    CHECK_LINE(!E.Set(Frozen,L,1,2,0,0,Site) && E.Seen()==Frozen);
    Site.Stale=false;
    Plug(1,2,0,0);
    CHECK_LINE(R.PatchCores(Seen,Collect()).Status==S::Result::Committed && Used==1 && !Graph.Generator);
    std::printf("Paid %.5f cm series %.9f ohm running %.6f W\n",E.LengthCm(),Series,Watts);
    // Extend both cores at the far end with a new length of wire.
    Plug(1,1,0,0);
    RouteOwner More;
    C::Draft Second(Stock,2400.);
    CHECK_LINE(Second.Begin(222,More.B,More) && Second.Place(222,More.A,0.,More) && Second.Finish(222,More));
    auto& X=More.Installed;
    for (int N=1;N<=2;++N)
    {
        const P Hub{-75.+N*4.,150.,8.};
        const auto Key=F::JointBase+N;
        const auto Old=E.Seen();
        CHECK_LINE(!E.Set(Old,L,1,N,Key,0,Site));
        CHECK_LINE(E.Join(Old,1,N,Key,Hub,Site));
        CHECK_LINE(!E.Join(Old,1,N,Key,Hub,Site));
        CHECK_LINE(X.Join(X.Seen(),0,N,Key,Hub,More));
        CHECK_LINE(!X.Join(X.Seen(),1,N,Key,Hub,More));
        CHECK_LINE(X.Set(X.Seen(),L,1,N,Lamp,N-1,More));
    }
    std::array<F::Wire,6> Extension{};
    int Extra=0;
    CHECK_LINE(Collect().size()==2 && C::Collect(X,L,More,Extension,Extra) && Extra==2);
    for (int I=0;I<2;++I)
    {
        Leads[I+2]=Extension[I];
        Leads[I+2].Id=F::Train::CoreBase+I+3;
        CHECK_LINE(Leads[I].B==Leads[I+2].A && Leads[I].B==F::JointBase+I+1);
        CHECK_LINE(Leads[I].CutCm==E.CutCm(I+1) && Leads[I+2].CutCm==X.CutCm(I+1));
    }
    CHECK_LINE(R.PatchCores(Seen,{Leads.data(),4}).Status==S::Result::Committed);
    double Sum=L.Cables[0].Resistance()+F::Copper::ArmatureOhm+F::Copper::LampOhm+F::Copper::SwitchOhm;
    for (int I=0;I<4;++I) Sum+=Leads[I].Resistance();
    CHECK_LINE(std::abs(Graph.LeadAmps[1]-F::Copper::EmfPerRadS*std::abs(Graph.Ratios[L.Index(Gen)])/Sum)<1.e-8);
    CHECK_LINE(Graph.LeadAmps[1]>0. && Graph.LeadAmps[2]<0.);
    More.Stale=true;
    CHECK_LINE(!C::Collect(X,L,More,Extension,Extra));
    More.Stale=false;
    CHECK_LINE(X.Set(X.Seen(),L,0,1,0,0,More));
    CHECK_LINE(C::Collect(X,L,More,Extension,Extra) && Extra==1);
    CHECK_LINE(Extension[0].A==F::JointBase+2 && !X.Read(0,1)->PartId);
    return Series;
}
int main()
{
    const double Short=Play(false);
    const double Long=Play(true);
    const double Extra=.12*(F::Copper::OhmsPerM(F::Copper::Grade::Fine)+
        F::Copper::OhmsPerM(F::Copper::Grade::Heavy));
    CHECK_LINE(std::abs(Long-Short-Extra)<1.e-9);
}
