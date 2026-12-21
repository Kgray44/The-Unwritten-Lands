#include "FieldRig.h"
#include "JumperCut.h"
#include "CableCircuit.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <limits>

using namespace Ingenuity::Forge;
namespace S=Ingenuity::Forge::Spatial;
namespace C=Ingenuity::Forge::Cable;
namespace Cut=C::Cutter;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"Jumper %d: %s\n",__LINE__,#x); std::exit(1); } } while(false)

struct SurfaceOwner
{
    C::Pivot Live;
    bool CurrentStud(const C::Pivot& P) const {return Live==P;}
    bool Current(const C::Support&) const {return false;}
    bool Current(const C::Surface&) const {return false;}
    bool FreeTip(const C::Pivot& P) const {return P.Hanging && !P.Clip;}
    bool Clear(Cut::Point,Cut::Point,double) const {return true;}
    double MeasureCm(const C::Support&,int,const Part&,int) const {return -1.;}
};

int main()
{
    auto R=std::make_unique<Field::Rig>();
    R->Open(101);
    const auto& B=R->Bench;
    const auto& Seen=B.View.Seen;
    const auto& L=B.C.Built;
    auto Mount=[&](Kind K,Vec P)
    {
        CHECK(R->Mount(Seen,K,P).Status==S::Result::Committed);
        return R->Installed[R->Count-1].Item;
    };
    const auto Crank=Mount(Kind::Crank,{0.,-90.,0.});
    const auto Gen=Mount(Kind::Generator,{0.,-10.,0.});
    const auto Switch=Mount(Kind::Switch,{15.,58.,0.});
    const auto Lamp=Mount(Kind::Lamp,{-20.,128.,0.});
    CHECK(R->Link(Seen,{0,Gen,Switch,0,0}).Status==S::Result::Committed);
    const auto Original=L.Cables[0];
    const std::array<Wire,2> Neighbours{{{Train::CoreBase+1,Switch,Lamp,1,0,182.,Copper::Grade::Fine},
        {Train::CoreBase+6,Lamp,Gen,1,1,215.,Copper::Grade::Heavy}}};
    CHECK(R->PatchCores(Seen,Neighbours).Status==S::Result::Committed);
    auto Step=[&](int Times){for (int I=0;I<Times;++I) R->Bench.Advance(R->Access,1./120.);};
    auto Use=[&](S::Id Item){CHECK(R->Use(Seen,Item).Status==S::Result::Committed);};
    Use(Switch);Step(120);Use(Crank);Step(360);
    const double Lit=B.View.Inspect(Lamp).Measures.LampW.value_or(0.);
    CHECK(Lit>0.);
    const auto Loaded=S::MeasureLead(R->Access,B.C,B.Blade,Seen,Original.Id);
    CHECK(Loaded.Item==Original.Id && Loaded.Connection==Original && Loaded.Amps && Loaded.DropV && Loaded.LossW);
    const auto Current=*Loaded.Amps;
    CHECK(std::abs(Current)>1.e-8 && Loaded.Ohms==Original.Resistance());
    CHECK(std::abs(Current-B.C.Network.LeadAmps[1]*std::abs(B.C.Power.Omega))<1.e-8);
    CHECK(std::abs(*Loaded.DropV-Current*Loaded.Ohms)<1.e-12);
    CHECK(std::abs(*Loaded.LossW-Current*Current*Loaded.Ohms)<1.e-12);
    CHECK(R->Editing(Seen).Status!=S::Result::Available);
    const auto Old=Seen;
    CHECK(R->Cut(Seen,Original.Id).Status!=S::Result::Committed && L.Cables[0]==Original);
    Use(Crank);Step(240);
    const auto Meter=S::MeasureLead(R->Access,B.C,B.Blade,Seen,Original.Id);
    CHECK(Meter.Item==Original.Id && Meter.AreaMM2==.86 && Meter.DiameterMM==7.8);
    CHECK(Meter.Amps && *Meter.Amps==0. && Meter.DropV && *Meter.DropV==0. && Meter.LossW && *Meter.LossW==0.);
    CHECK(R->Editing(Seen).Status==S::Result::Available);
    Cut::Interval D;
    using Lead=WireDetail::Lead;
    constexpr int Mid=Lead::First-1+Lead::Links/2;
    double Previous=-1.;
    for (int I=0;I<Lead::Tip-1;++I)
    {
        CHECK(Cut::OnJumper(Original,Meter.PointsCm,I,.5,D));
        CHECK(D.PaidCm>Previous && std::abs(D.PaidCm+D.RestCm-Original.CutCm)<1.e-8);
        Previous=D.PaidCm;
    }
    CHECK(!Cut::OnJumper(Original,Meter.PointsCm,Mid,std::numeric_limits<double>::quiet_NaN(),D));
    CHECK(!Cut::OnJumper(Original,Meter.PointsCm,Lead::Tip-1,.5,D));
    CHECK(Cut::OnJumper(Original,Meter.PointsCm,0,0.,D) && !Cut::Interior(Original,D));
    CHECK(Cut::OnJumper(Original,Meter.PointsCm,Mid,0.,D) && Cut::Interior(Original,D));
    CHECK(D.PaidCm>D.RestCm+1.);
    auto Moved=Meter.PointsCm;
    Moved[Mid].Z-=10.;
    Cut::Interval Still;
    CHECK(Cut::OnJumper(Original,Moved,Mid,0.,Still) && D.PaidCm==Still.PaidCm);
    Cut::Quote Quote;
    const C::Stamp Address{(std::uint64_t(1)<<61)|Original.Id,Seen.Revision};
    Quote.Arm(111,20,Address,Original.CutCm,0);
    CHECK(Quote.Current(111,21,Address,Original.CutCm,0));
    CHECK(!Quote.Current(112,21,Address,Original.CutCm,0));
    CHECK(!Quote.Current(111,21,{Address.Id,Address.Revision+1},Original.CutCm,0));
    CHECK(!Quote.Current(111,21,Address,Original.CutCm+1.,0));
    CHECK(!Quote.Current(111,622,Address,Original.CutCm,0));

    C::Ends Ends[2];
    for (int Side:{0,1})
    {
        const auto PartId=Side ? Original.B : Original.A;
        const auto Tip=L.Parts[L.Index(PartId)].Post(0);
        C::Path Path;
        CHECK(Cut::Remainder(Original,D,Side,true,Side+51,R->Access.Binding,
            {Tip.X,Tip.Y,Tip.Z},{-1.,0.,0.},Path));
        const auto& Stud=Path.Pins[Side];
        const auto Free=Stud.At-Cut::Point{0.,0.,Path.LengthCm[0]};
        Path.Pins[1-Side]={{{std::uint64_t(65+Side),0,Free},{0.,0.,1.},false},Free,false,true};
        SurfaceOwner Host{Stud};
        CHECK(Stud.Stud==PartId && Path.Valid() && Cut::Clips(Path)==0 && Path.Check(Host));
        CHECK(Stud.SleeveCm>0. && Stud.Hit.Mount.At!=Stud.At);
        CHECK(std::abs(Path.TotalCm()-(Side ? D.RestCm : D.PaidCm))<1.e-7);
        auto& End=Ends[Side];
        CHECK(End.Lay(Path.Ticket,Path,Host));
        CHECK(End.Read(Side,1)->PartId==PartId && End.Read(Side,1)->LengthCm==0.);
        CHECK(!End.Read(1-Side,1)->PartId && End.Gauge(1)==Original.Stock);
        CHECK(!End.Set(End.Seen(),L,Side,1,0,0,Host));
        std::array<Wire,6> Wires{};
        int Count=99;
        CHECK(C::Collect(End,L,Host,Wires,Count) && Count==0);
        // Terminal trial callers only expose Current(Support), never terrain samples.
        struct Probe
        {
            const C::Pivot& Expected;
            bool CurrentStud(const C::Pivot& P) const {return Expected==P;}
            bool Current(const C::Support&) const {return false;}
            bool FreeTip(const C::Pivot& P) const {return P.Hanging && !P.Clip;}
            double MeasureCm(const C::Support&,int,const Part&,int) const {return -1.;}
        } Trial{Stud};
        CHECK(End.Check(End.Seen(),L,Trial));
        ++Host.Live.Hit.Mount.Revision;
        CHECK(!End.Check(End.Seen(),L,Host));
        auto Forged=Path;
        Forged.Pins[Side].Clip=true;
        CHECK(!Forged.Valid());
    }
    CHECK(std::abs(Ends[0].CutCm(1)+Ends[1].CutCm(1)-Original.CutCm)<1.e-7);
    CHECK(R->Cut(Old,Original.Id).Status!=S::Result::Committed);
    const auto Confirmed=Seen;
    CHECK(R->Cut(Confirmed,Original.Id).Status==S::Result::Committed);
    CHECK(R->Cut(Confirmed,Original.Id).Status!=S::Result::Committed);
    CHECK(!L.Wires && B.C.Cores().size()==2 && B.C.Cores()[0]==Neighbours[0] && B.C.Cores()[1]==Neighbours[1]);
    Use(Crank);Step(360);
    CHECK(B.C.Power.Turning && B.C.Power.Omega>0. && !B.C.Power.Trip);
    CHECK(B.View.Inspect(Lamp).Measures.LampW.value_or(-1.)==0.);
    std::printf("post wire %.9f cm -> %.9f + %.9f cm, %.6f W -> open, two routed neighbours intact\n",
        Original.CutCm,D.PaidCm,D.RestCm,Lit);
}
