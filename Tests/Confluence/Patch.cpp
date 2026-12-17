#include "Patch.h"
#include <cstdio>

using namespace Confluence::Lab;

static void Check(bool ok,const char* why)
{
    if (!ok) throw std::runtime_error(why);
}

static void Run(Patch& p,double seconds,const Controls& c={},int slices=1)
{
    const double start=p.Volume(), before=p.Ledger.Net;
    int n=0;
    for (int k=0;k<slices;++k)
    {
        double remaining=seconds/slices;
        while (remaining>0.)
        {
            Check(++n<=10000,"substep budget exhausted");
            remaining-=p.Step(remaining,c);
        }
    }
    const double error=(p.Volume()-start)-(p.Ledger.Net-before);
    std::printf("  t %.3f steps %zu peak CFL %.6f stored %.9f net %+.9f residual %+.3g m3\n",
                p.Ledger.Time,p.Ledger.Steps,p.Ledger.PeakCourant,p.Volume(),p.Ledger.Net,error);
    Check(std::abs(error)<1.e-10*std::max(1.,start),"signed volume residual");
    Check(p.Ledger.PeakCourant<=.2000000001,"CFL bound");
}

static void Lake()
{
    std::puts("lake at rest with exposed high ground");
    Patch p(32,12,.18);
    for (int y=0;y<12;++y)
    for (int x=0;x<32;++x)
    {
        Cell& c=p.At(x,y);
        c.Bed=.03*x+.12*std::sin(.61*y+.19*x);
        c.W.H=std::max(0.,.6-c.Bed);
    }
    Run(p,1.);
    double dh=0.,du=0.;
    for (int y=0;y<12;++y)
    for (int x=0;x<32;++x)
    {
        const Cell& c=p.At(x,y);
        dh=std::max(dh,std::abs(c.W.H-std::max(0.,.6-c.Bed)));
        du=std::max(du,std::hypot(c.W.U(),c.W.V()));
    }
    std::printf("  max depth error %.3g m speed %.3g m/s\n",dh,du);
    Check(dh<1.e-11 && du<1.e-10,"lake generated a current");
}

static void Ritter()
{
    std::puts("dry-bed dam break");
    constexpr double h=.4, time=.8, dx=.05;
    const double wave=std::sqrt(Gravity*h);
    Patch p(200,2,dx);
    for (int x=0;x<100;++x)
    for (int y=0;y<2;++y) p.At(x,y).W.H=h;
    Run(p,time);
    double dh=0.,du=0.;
    int n=0;
    for (int x=0;x<200;++x)
    {
        const double s=(x+.5-100.)*dx/time;
        const double c=std::clamp((2.*wave-s)/3.,0.,wave);
        const Water w=p.At(x,0).W;
        dh+=std::abs(w.H-c*c/Gravity);
        if (s>-.6*wave && s<wave)
        {
            du+=std::abs(w.U()-2.*(wave-c));
            ++n;
        }
    }
    std::printf("  mean absolute depth error %.6f m interior speed error %.6f m/s\n",dh/200.,du/n);
    Check(dh/200.<.015 && du/n<.15 && p.At(125,1).W.H>.02,"Ritter fan");
}

static void Gate()
{
    std::puts("barrier storage, partial release, full release");
    Patch p(40,4,.2);
    for (int x=0;x<40;++x)
    for (int y=0;y<4;++y) p.At(x,y).W.H=.25;
    Controls c;
    c.Gate=20; c.Opening=0.; c.Supply=.1;
    Run(p,2.,c);
    Check(std::abs(p.Ledger.Net-.2)<1.e-12 && p.Ledger.GateTransfer==0.,"closed gate supply");
    Check(p.At(19,1).W.H>.25 && p.At(20,1).W.H==.25,"head buildup");
    c.Opening=.3; c.Supply=.04;
    Run(p,.45,c);
    const double partial=p.Ledger.GateTransfer;
    c.Opening=1.; c.Supply=0.;
    Run(p,.45,c);
    double gain=0.;
    for (int x=20;x<40;++x)
    for (int y=0;y<4;++y) gain+=(p.At(x,y).W.H-.25)*.04;
    std::printf("  partial gate %.6f m3 cumulative %.6f m3\n",partial,gain);
    Check(partial>0. && gain>partial && std::abs(gain-p.Ledger.GateTransfer)<1.e-10,"gate exchange");
}

static void Tide()
{
    std::puts("dry apron, rising stage backflow, ebb, rewetting");
    Patch p(10,3,.1);
    Controls c;
    c.TailStage=.08;
    Run(p,1.5,c);
    const double high=p.Volume();
    Check(high>.01 && p.At(0,1).W.H>.005,"incoming stage wave");
    c.TailStage=0.;
    Run(p,20.,c);
    Check(p.Volume()<.1*high && p.At(9,1).W.H<.002,"ebb drainage");
    c.TailStage=.04;
    Run(p,1.,c);
    Check(p.At(9,1).W.H>.01,"shore rewetting");
}

static void Obstacle()
{
    std::puts("split flow around emergent block on rough bed");
    Patch p(48,16,.15);
    Controls c;
    c.Supply=.3*2.4*.7; c.TailStage=.3;
    for (int x=0;x<48;++x)
    for (int y=0;y<16;++y)
    {
        Cell& a=p.At(x,y);
        a.Solid=x>=20 && x<24 && y>=5 && y<11;
        a.Manning=.024;
        if (!a.Solid) a.W={.3,.21,0.};
    }
    Run(p,1.,c);
    const auto bow=p.At(19,7).W, lee=p.At(24,7).W;
    const auto right=p.At(19,4).W, left=p.At(19,11).W;
    std::printf("  bow/lee depth %.4f/%.4f m right/left v %.4f/%.4f m/s\n",bow.H,lee.H,right.V(),left.V());
    Check(bow.H>.30 && lee.H<bow.H && p.At(21,6).W.H==0.,"bow and lee");
    Check(right.V()<-.02 && left.V()>.02 && std::abs(right.V()+left.V())<1.e-11,"flow split");
}

static void Bar()
{
    std::puts("pulse over submerged bar, 30 and 120 Hz delivery");
    Patch slow(32,4,.1), fast(32,4,.1);
    for (int x=0;x<32;++x)
    for (int y=0;y<4;++y)
    {
        Cell& a=slow.At(x,y);
        a.Bed=.009*std::max(0,5-std::abs(x-15));
        a.W.H=(x<10 ? .30 : .18)-a.Bed;
        a.Manning=.02;
        fast.At(x,y)=a;
    }
    Run(slow,1.,{},30);
    Run(fast,1.,{},120);
    double dh=0.,du=0.;
    for (int x=0;x<32;++x)
    {
        const Water a=slow.At(x,0).W,b=fast.At(x,0).W;
        dh+=std::abs(a.H-b.H);
        du+=std::abs(a.U()-b.U());
    }
    std::printf("  mean schedule difference %.6f m %.6f m/s\n",dh/32.,du/32.);
    Check(slow.At(20,0).W.H>.19 && fast.At(20,0).W.H>.19,"bar transmission");
    Check(dh/32.<.005 && du/32.<.03,"schedule sensitivity");
}

static void Jump()
{
    std::puts("rectangular conjugate depth jump");
    constexpr double h=.1, fr=2., dx=.1;
    const double q=h*fr*std::sqrt(Gravity*h);
    const double tail=.5*h*(std::sqrt(1.+8.*fr*fr)-1.);
    Patch p(120,3,dx);
    Controls c;
    c.Supply=q*dx*3.; c.FeedDepth=h; c.TailStage=tail;
    for (int x=0;x<120;++x)
    for (int y=0;y<3;++y) p.At(x,y).W={x<60 ? h : tail,q,0.};
    Run(p,1.,c);
    int transition=-1;
    double error=0.;
    for (int x=0;x<120;++x)
    {
        const Water w=p.At(x,1).W;
        if (transition<0 && w.U()<std::sqrt(Gravity*w.H)) transition=x;
        error+=std::abs(w.H-(x<60 ? h : tail));
    }
    std::printf("  conjugate depth %.6f m first subcritical %d mean depth error %.6f m\n",
                tail,transition,error/120.);
    Check(std::abs(transition-60)<=4 && error/120.<.01,"jump drift");
}

int main()
{
    try
    {
        Lake(); Ritter(); Gate(); Tide(); Obstacle(); Jump(); Bar();
        std::printf("C3 PASS cell %zu bytes + scratch %zu bytes per cell\n",sizeof(Cell),sizeof(Water));
    }
    catch (const std::exception& e)
    {
        std::fprintf(stderr,"C3 FAIL %s\n",e.what());
        return 1;
    }
}
