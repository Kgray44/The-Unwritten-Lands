#include "Reach.h"
#include "../../Source/UnwrittenLands/CoastDischarge.h"
#include <cstdio>
#include <string_view>

namespace R=Confluence::ReachLab;
static void Check(bool ok,const char* why)
{
    if (!ok) throw std::runtime_error(why);
}
static void Advance(R::Reach& a,double seconds,const R::Forcing& f,int slices=1)
{
    const double volume=a.Storage(), old=a.Net;
    for (int k=0;k<slices;++k)
    {
        double time=seconds/slices;
        while (time>0.)
        {
            Check(a.Steps<40000,"reach substep limit");
            time-=a.Step(time,f);
        }
    }
    const double residual=(a.Storage()-volume)-(a.Net-old);
    std::printf("  t %.2f steps %d net %+.7f m3 residual %+.3g m3 Fr max %.4f limited %d\n",
                a.Time,a.Steps,a.Net,residual,a.PeakFr,a.Limited);
    Check(std::abs(residual)<1.e-10*std::max(1.,volume),"reach budget");
}

static void Uniform()
{
    std::puts("normal depth, rating, gradually varied profile and uniform flow");
    R::Section section{2.4,0.,.035};
    constexpr double slope=.001, supply=.56;
    const double h=section.Normal(supply,slope);
    Check(std::abs(section.Rating(h,slope)-supply)<1.e-12,"rating inverse");
    Check(std::abs(section.Gradient(h,supply,slope))<1.e-12,"normal gradient");
    R::Section rough=section;
    rough.N=.055;
    Check(rough.Normal(supply,slope)>h,"roughness response");
    double upstream=h+.18;
    for (int i=0;i<1000;++i) upstream-=.1*section.Gradient(upstream,supply,slope);
    Check(upstream>h && upstream<h+.18,"GVF backwater profile");
    R::Reach river(32,2.);
    // A face uses mean reconstructed depth over the higher invert. This
    // places the equilibrium cell centre half a bed step above normal.
    const double depth=h+.5*slope*river.Dx;
    for (int i=0;i<river.Count;++i)
    {
        river.Cells[i]=section;
        river.Cells[i].H=depth;
        river.Cells[i].Bed=-i*slope*river.Dx;
    }
    std::fill(river.Q.begin(),river.Q.end(),supply);
    Advance(river,60.,{supply,depth-river.Count*slope*river.Dx,0.});
    double dh=0.,dq=0.;
    for (int i=0;i<river.Count;++i)
    {
        dh=std::max(dh,std::abs(river.Cells[i].H-depth));
        dq=std::max(dq,std::abs(river.Q[i+1]-supply));
    }
    std::printf("  normal %.6f m rough %.6f m GVF upstream %.6f m max dh %.3g m dQ %.3g m3/s\n",
                h,rough.Normal(supply,slope),upstream,dh,dq);
    Check(dh<1.e-10 && dq<1.e-10,"uniform equilibrium");
}

static void Pool()
{
    std::puts("transient inflow into uniform, restricted and broad reaches");
    R::Reach wide(32,2.);
    for (auto& a:wide.Cells) a={2.5,0.,.035,.45};
    R::Reach throat=wide, pool=wide;
    for (int i=16;i<20;++i)
    {
        throat.Cells[i].Width=1.25;
        pool.Cells[i].Width=5.;
    }
    const R::Forcing f{.33,.45,0.};
    Advance(wide,24.,f);
    Advance(throat,24.,f);
    Advance(pool,24.,f);
    const double head=throat.Cells[14].Stage(), base=wide.Cells[14].Stage(), low=pool.Cells[14].Stage();
    std::printf("  upstream stages %.6f m uniform %.6f m restricted %.6f m pool, through throat %.6f m3/s\n",
                base,head,low,throat.Q[18]);
    Check(head>base+.001 && low<base-.001 && throat.Q[0]==f.Supply,"geometry response");
    Check(throat.Q[18]>0. && throat.Q[18]<f.Supply && throat.Net>0.,"storage decouples outflow");
    R::Reach tide(16,2.);
    for (auto& a:tide.Cells) a={2.,0.,.035,.45};
    auto split=tide;
    Advance(tide,10.,{0.,.52,0.});
    Advance(split,10.,{0.,.52,0.},300);
    double dh=0.;
    for (int i=0;i<tide.Count;++i) dh+=std::abs(tide.Cells[i].H-split.Cells[i].H)/tide.Count;
    std::printf("  outlet %+.6f m3/s mean schedule difference %.6f m\n",tide.Q.back(),dh);
    Check(tide.Q.back()<0. && tide.Net>0. && dh<.008,"tailwater reversal");
}

static void Sources()
{
    std::puts("rain, spring, tributary and bounded withdrawal");
    R::Reach p(12,2.);
    for (auto& a:p.Cells) a.H=.25;
    p.Cells[2].Lateral=.01;
    p.Cells[7].Lateral=.06;
    p.Cells[8].Lateral=-.02;
    Advance(p,15.,{0.,{},.00001});
    Check(std::abs(p.Net-15.*(.05+48.*.00001))<1.e-10,"lateral budget");
    R::Reach dry(2,2.);
    for (auto& a:dry.Cells) { a.H=.01; a.Lateral=-1.; }
    Advance(dry,.5,{});
    Check(dry.Limited==2 && dry.Storage()<1.e-10 && dry.Storage()>=0.,"bounded withdrawal");
}

static constexpr int Stations=80;
static constexpr double Ds=.4, Target=.68;
enum class Shape { Straight, Turn, Opposing, Bar, Pool, Exit };

// Matched synthetic cross-sections use the production functions directly.
// This is a comparison against their strip law, not an island replay.
static R::Profile Baseline(int x,Shape shape)
{
    static_assert(R::Lanes==Coast::Discharge::Strips);
    const Coast::Field field{1166,512.,84.};
    R::Profile p;
    p.Width=3.2; p.Ds=Ds;
    if (shape==Shape::Pool) p.Width+=std::clamp((x-20)*.16,0.,2.4);
    if (shape==Shape::Exit) p.Width-=std::clamp((x-20)*.08,0.,1.2);
    if (shape==Shape::Turn || shape==Shape::Opposing || shape==Shape::Bar)
    {
        if (x>=14 && x<32) p.Curvature=.13;
        if (shape!=Shape::Turn && x>=32 && x<56) p.Curvature=-.13;
    }
    const double expansion=(shape==Shape::Pool && x>=20 && x<35) ? .2 :
                           (shape==Shape::Exit && x>=20 && x<35) ? -.1 : 0.;
    Coast::Discharge::Section fit;
    for (int j=0;j<R::Lanes;++j)
    {
        const double y=p.Offset(j), eta=2.*y/p.Width;
        auto& a=p.Line[j];
        a.Depth=.38*(1.-.45*eta*eta);
        if (shape==Shape::Bar)
        {
            const double z=(x-38)/6., d=(eta-.23)/.36;
            const double bar=std::exp(-z*z-d*d);
            a.Depth-=.25*bar;
            a.N+=.02*bar;
        }
        const auto v=Coast::ChannelFlow(field,x*Ds,y,p.Width*.5,a.Depth,.012,p.Curvature,expansion);
        a.Along=v.Forward; a.Left=v.Left; a.Mixing=v.Turbulence;
        fit.Add(a.Depth*p.Width/R::Lanes,a.Along,a.Left);
    }
    const double gain=fit.Fit(Target);
    for (auto& a:p.Line)
    {
        const double scale=std::min(gain,Coast::Discharge::Cap/std::max(1.e-9,std::hypot(a.Along,a.Left)));
        a.Along*=scale; a.Left*=scale;
    }
    Check(std::abs(p.Discharge()-Target)<5.e-5,"production strip fit");
    return p;
}

static void History()
{
    std::puts("same local section, opposed entering momentum");
    auto a=Baseline(8,Shape::Straight), b=a;
    const auto ja=a.Redistribute(Target,{-.50,-.2},true);
    const auto jb=b.Redistribute(Target,{.50,.2},true);
    std::printf("  matched fastest %+.4f and %+.4f m, momentum centres %+.4f and %+.4f m\n",
                a.Fastest(),b.Fastest(),ja.Y,jb.Y);
    Check(a.Fastest()<-.1 && b.Fastest()>.1 && std::abs(ja.Y+jb.Y)<1.e-10,"incoming memory");
}

static void Draw(const R::Profile& p,int i,int row,bool overlay)
{
    const double x=104.+12.*i, top=90.+295.*row;
    for (int j=0;j<R::Lanes;++j)
    {
        const auto& a=p.Line[j];
        const double y=top+4.*(R::Lanes-1-j);
        if (!overlay)
        {
            const int shade=int(170.*std::min(1.,std::abs(a.Along)/1.7));
            std::printf("<path fill='rgb(%d,%d,%d)' d='M%.1f %.1fh12v4h-12z'/>\n",
                        a.Along<0. ? 240 : 13,a.Along<0. ? 88 : 44+shade,a.Along<0. ? 84 : 79+shade,x,y);
        }
        else if (i%3==1 && j%6==3 && std::hypot(a.Along,a.Left)>.025)
            std::printf("<path stroke='white' marker-end='url(#tip)' d='M%.1f %.1fl%.2f %.2f'/>\n",
                        x,y+2.,13.*a.Along,-13.*a.Left);
    }
    if (!overlay) return;
    double mix=0.;
    for (const auto& a:p.Line) mix=std::max(mix,a.Mixing);
    std::printf("<circle cx='%.1f' cy='%.1f' r='2.8' fill='#ffd354'/>"
                "<path stroke='#c892ff' stroke-width='7' d='M%.1f %.1fv%.2f'/>"
                "<path stroke='#80efb3' stroke-width='2' d='M%.1f %.1fh12'/>\n",
                x+6.,top+96.-192.*p.Fastest()/p.Width,x+6.,top+228.,-26.*mix,x,top+260.-24.*p.Discharge());
}

static void Bends(Shape shape,const char* name,bool svg)
{
    R::Jet jet;
    std::vector<std::array<R::Profile,3>> rows;
    if (svg) rows.reserve(Stations);
    double err=0.,peak=0.,maxShift=0.,reverse=0.;
    int changed=0;
    for (int i=0;i<Stations;++i)
    {
        const auto base=Baseline(i,shape);
        auto local=base, carry=base;
        local.Redistribute(Target,{},false);
        jet=carry.Redistribute(Target,jet,true);
        maxShift=std::max(maxShift,std::abs(local.Fastest()-carry.Fastest()));
        if (carry.Fastest()*local.Fastest()<0. && std::abs(carry.Fastest())>.08) ++changed;
        for (const auto& a:carry.Line)
        {
            peak=std::max(peak,std::hypot(a.Along,a.Left));
            reverse+=a.Depth*std::min(0.,a.Along)*carry.Width/(Stations*R::Lanes);
        }
        err=std::max(err,std::abs(carry.Discharge()-Target));
        if (svg) rows.push_back({base,local,carry});
    }
    if (svg)
        for (bool overlay : {false,true})
            for (int i=0;i<Stations;++i)
                for (int row=0;row<3;++row) Draw(rows[i][row],i,row,overlay);
    if (!svg) std::printf("  %-12s max vector %.4f m/s shift %.4f m opposite %d mean reverse %+.6f m3/s dQ %.3g\n",
                          name,peak,maxShift,changed,reverse,err);
    Check(err<1.e-10 && std::isfinite(peak),"profile budget");
    if (shape==Shape::Opposing) Check(reverse<0. && maxShift>.05,"turn memory and return");
}

static void Svg()
{
    std::puts("<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 1120 985' width='1120' height='985'>"
              "<rect width='100%' height='100%' fill='#081726'/><defs><marker id='tip' markerWidth='4' markerHeight='4' "
              "refX='3' refY='2' orient='auto'><path d='M0 0L4 2L0 4Z' fill='white'/></marker></defs>"
              "<g fill='#edf7ff' font-family='Segoe UI,sans-serif' font-size='14'>"
              "<text x='30' y='29' font-size='21'>Confluence C2   /   S-bend with a submerged bar   /   downstream from 0 to 31.6 m</text>"
              "<text x='30' y='53'>Red reverse    Navy 0 to cyan +1.7 m/s    White velocity vectors    Gold fastest strip    Purple peak mixing proxy    Green signed net flow</text>");
    const char* labels[]={"Production strip law","Depth and roughness weighting","Depth, roughness and incoming momentum"};
    for (int i=0;i<3;++i)
    {
        const int y=90+i*295;
        std::printf("<text x='104' y='%d'>%s</text><text x='20' y='%d'>Left</text><text x='20' y='%d'>Right</text>"
                    "<text x='20' y='%d'>Mix 0–1</text><text x='20' y='%d'>0.68 m³/s</text>\n",
                    y-7,labels[i],y+14,y+189,y+223,y+249);
    }
    Bends(Shape::Bar,"bar",true);
    std::puts("<text x='104' y='972'>Left turn 5.6–12.8 m   /   Right turn 12.8–22.4 m   /   Bar centre 15.2 m on the left   /   Straightened coordinates, cross-stream scale exaggerated</text></g></svg>");
}

int main(int argc,char** argv)
{
    try
    {
        if (argc==2 && std::string_view(argv[1])=="--svg") { Svg(); return 0; }
        Uniform(); Pool(); Sources(); History();
        Bends(Shape::Straight,"straight",false);
        Bends(Shape::Turn,"left turn",false);
        Bends(Shape::Opposing,"opposing",false);
        Bends(Shape::Bar,"bar",false);
        Bends(Shape::Exit,"narrow exit",false);
        Bends(Shape::Pool,"broad pool",false);
        std::puts("C2 PASS");
    }
    catch (const std::exception& e)
    {
        std::fprintf(stderr,"C2 FAIL %s\n",e.what());
        return 1;
    }
}
