#include "ProvinceWater.h"
#include "Hydrology/ProvinceFork.h"
#if defined(PROVINCE_FORK_INK)
#include "UI/WayfinderII/ProvinceForkInk.h"
#endif
#include <limits>
#include <chrono>
#include <cstdlib>

namespace P=Terra::Province;

static void Overlap()
{
    P::Detail::ReachSet ends{};
    auto& m=ends.Arms[0];auto& s=ends.Arms[3];
    m.Reach=0;m.Radius=4.5;m.Distance=3.7;
    s.Reach=3;s.Radius=2.2;s.Distance=2.8;
    assert(ends.Nearest().Reach==3 && ends.Receiving().Reach==0);
    s.Distance=1.7;
    assert(ends.Receiving().Reach==3);
    m.Distance=1.7;
    assert(ends.Receiving().Reach==0);
    m.Distance=1.4;s.Distance=1.;
    assert(ends.Receiving().Reach==0);
    m.Distance=3.2;m.Radius=3.1;s.Distance=3.5;s.Radius=4.;
    assert(ends.Nearest().Reach==0 && ends.Receiving().Reach==3);
}

static void Survey(const P::Ground& g,const Verdant::Province::Chart& chart)
{
    const auto bar=g.Bar();
    assert(bar && !g.Drop(3) && !g.Headwater(3));
    const auto side=g.Course(3),main=g.Course(0);
    assert(bar->Split>g.Junction(2) && bar->Rejoin<g.Mouth() &&
        int(side.size())==bar->Rejoin-bar->Split+1);
    assert(main[bar->Split].AlongM-main[g.Junction(2)].AlongM>=64. &&
        main[g.Mouth()].AlongM-main[bar->Rejoin].AlongM>=52.+std::max(g.Estuary().Left.RunM,g.Estuary().Right.RunM));
    assert(side.front().AlongM==0. && side.back().AreaM2>0);
    std::printf("split/rejoin %d %d hand %+d side %zu length %.3f XY %.4f %.4f -> %.4f %.4f "
        "cut/retained %.3f/%.3f m3 local %u m2\n",
        bar->Split,bar->Rejoin,bar->Hand,side.size(),side.back().AlongM,
        side.front().X,side.front().Y,side.back().X,side.back().Y,bar->CutM3,bar->RetainedM3,side.back().AreaM2);
    assert(!P::Transfer::Catchment(g,-1) && !P::Transfer::Catchment(g,int(side.size())));
    std::uint32_t trunk=0,lateral=0;
    int dry=0,longest=0,streak=0,coarse=0;
    double shallow=1.e6,minDistance=1.e6,span=0.,crown=0.;
    for (int j=0;j<int(side.size());++j)
    {
        const auto& a=main[bar->Split+j];const auto& b=side[j];
        assert(a.StageM==b.StageM && std::hypot(b.X-chart.Start.X,b.Y-chart.Start.Y)>86.);
        for (int r=0;r<3;++r)
        {
            const auto line=g.Course(r);const auto drop=*g.Drop(r);
            for (int n=drop.Upper;n<=drop.Tail;++n)
                minDistance=std::min(minDistance,std::hypot(b.X-line[n].X,b.Y-line[n].Y));
        }
        if (!j || j+1==int(side.size()))
            assert(a.X==b.X && a.Y==b.Y && a.LeftM==b.LeftM && a.RightM==b.RightM && a.DepthM==b.DepthM);
        const auto subtotal=b.AreaM2-(j?side[j-1].AreaM2:0u);
        const auto local=P::Transfer::Catchment(g,j);
        assert(local && local->SideM2==subtotal && local->MainIndex==bar->Split+j &&
            local->SideIndex==j && local->MainM2+subtotal==a.AreaM2-main[bar->Split+j-1].AreaM2);
        trunk+=local->MainM2;lateral+=local->SideM2;
        if (!j) continue;
        const auto& prior=side[j-1];
        assert(prior.StageM>b.StageM && prior.AlongM<b.AlongM && prior.AreaM2<=b.AreaM2);
        const double run=b.AlongM-prior.AlongM;
        for (double k:{0.,-.35,.35})
        {
            const double x=k*(b.Y-prior.Y)/run,y=k*(prior.X-b.X)/run;
            const auto trace=P::Sections::Trace(g,{prior.X+x,prior.Y+y,prior.StageM},{b.X+x,b.Y+y,b.StageM});
            assert(trace);
            shallow=std::min(shallow,trace->MinimumM);
        }
        if (j+1==int(side.size())) continue;
        const auto along=P::Sections::Trace(g,{a.X,a.Y,a.StageM},{b.X,b.Y,b.StageM});
        assert(along);
        const auto back=P::Sections::Trace(g,{b.X,b.Y,b.StageM},{a.X,a.Y,a.StageM});
        assert(back);
        const double x=.5*(a.X+b.X),y=.5*(a.Y+b.Y);
        const auto s=g.Sample(x,y);
        const auto disk=g.Footprint(x,y,1.);
        const auto thread=g.Sample(b.X,b.Y);
        assert(s && disk && thread && thread->BankM<0. && thread->ElevationM<b.StageM);
        if (!along->FirstDryM || !back->FirstDryM || !along->Reenters || !back->Reenters ||
            s->BankM<=1. || disk->MinBankM<=0. || disk->ElevationM-disk->DropM<=b.StageM+.08)
        {
            streak=0;continue;
        }
        assert(thread->Reach==3);
        const double width=along->LengthM-*along->FirstDryM-*back->FirstDryM;
        assert(width>1.);
        span=std::max(span,width);
        crown=std::max(crown,s->ElevationM-b.StageM);
        if (s->TalusM>.02) ++coarse;
        if (!dry++) std::printf("dry bar witness main %d side %d centre %.5f %.5f %.5f "
            "stage %.5f radius 1m low gap %.4f grade %.4f\n",
            bar->Split+j,j,x,y,s->ElevationM,b.StageM,disk->ElevationM-disk->DropM-b.StageM,disk->MaxGrade);
        longest=std::max(longest,++streak);
    }
    std::printf("side +/-0.35 minDepth %.5f minFallDistance %.2f dry %d consecutive %d "
        "coarse %d maxSpan %.3f maxCrown %.3f\n",shallow,minDistance,dry,longest,coarse,span,crown);
    std::printf("paired local m2 main %u lateral %u\n",trunk,lateral);
    assert(lateral==side.back().AreaM2 &&
        trunk+lateral==main[bar->Rejoin].AreaM2-main[bar->Split-1].AreaM2);
    assert(shallow>0. && minDistance>=32. && longest>=3 && coarse && span>3. && crown>.20);
    assert(bar->CutM3>bar->RetainedM3 && bar->RetainedM3>0.);
}

static void Discharge(const P::Ground& g)
{
    namespace F=Confluence::Fork;
    const auto bar=*g.Bar();
    const auto a=g.Course(0),b=g.Course(3);
    F::Input key{g.ChartSignature(),g.Digest(),1,.35};
    auto rate=[](int r,int i,std::uint32_t area){return .000012*area+(r!=3 && !i?.35:0.);};
    const auto single=P::Transfer::Route(g,rate);
    assert(single);
    for (double fraction:{0.,.35,1.})
    {
        key.SideShare=fraction;
        std::size_t calls=0;
        const auto q=F::Route(g,key,[&](int r,int i,std::uint32_t area) {
            ++calls;
            return rate(r,i,area);
        });
        assert(q && q->Rows.size()==b.size() && q->Combined.AreaM2==single->AreaM2);
        assert(calls==a.size()+g.Course(1).size()+g.Course(2).size()+b.size());
        const auto& trunk=single->Line[0];
        for (std::size_t i=0;i<a.size();++i)
            assert(std::abs(q->Combined.Line[0][i].OutM3s-trunk[i].OutM3s)<1.e-10);
        for (const auto& row:q->Rows)
        {
            const int i=row.Land.MainIndex,j=row.Land.SideIndex;
            const double expected=trunk[bar.Split-1].OutM3s*fraction+.000012*b[j].AreaM2;
            assert(std::abs(expected-row.SideM3s)<1.e-10);
            assert(std::abs(trunk[i].OutM3s-expected-row.MainM3s)<1.e-10);
            if (fraction==.35)
                std::printf("FORK_FIXTURE i=%d j=%d mainXY=%.6f,%.6f sideXY=%.6f,%.6f stage=%.6f mainQ=%.9f sideQ=%.9f totalQ=%.9f\n",
                    i,j,a[i].X,a[i].Y,b[j].X,b[j].Y,a[i].StageM,row.MainM3s,row.SideM3s,trunk[i].OutM3s);
        }
    }
    for (double f:{-.01,1.01,std::numeric_limits<double>::quiet_NaN()})
    {
        key.SideShare=f;
        assert(!F::Route(g,key,rate));
    }
    key.SideShare=.35;
    for (double bad:{-1.,std::numeric_limits<double>::infinity()})
        assert(!F::Route(g,key,[&](int r,int i,std::uint32_t area){return r==3?bad:rate(r,i,area);}));
    assert(!F::Route(g,key,[&](int r,int i,std::uint32_t area)->std::optional<double>{
        if (r==3 && i==1) return {};
        return rate(r,i,area);
    }));
    ++key.Terrain;
    assert(!F::Route(g,key,rate));
}

int main(int argc,char** argv)
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const unsigned seed=argc>1?unsigned(std::strtoul(argv[1],nullptr,10)):204u;
    const auto chart=Verdant::Province::Make(seed);
#ifndef UNWRITTEN_FUNCTIONAL_ONLY
    using Clock=std::chrono::steady_clock;
    const auto start=Clock::now();
#endif
    const auto g=P::Ground::BuildBar(seed,chart);
#ifdef UNWRITTEN_FUNCTIONAL_ONLY
    std::printf("bar seed %u digest %016llx\n",seed,static_cast<unsigned long long>(g.Digest()));
#else
    const double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
    std::printf("bar seed %u digest %016llx build ms %.3f\n",seed,static_cast<unsigned long long>(g.Digest()),ms);
#endif
    if (!g.Valid()) return 2;
    Overlap();
    Survey(g,chart);
    P::Proof::Water(g,chart);
    Discharge(g);
#if defined(PROVINCE_FORK_INK)
    namespace Ink=WayfinderII::ProvinceInk;
    const auto keep=[] {return true;};
    const auto map=Ink::Survey::Read(chart,g,keep);
    if (!map) return 3;
    const auto coarse=Ink::Paint(*map,chart.Signature(),g.Digest(),nullptr,keep);
    const auto fine=Ink::PaintFork(*map,chart,g,nullptr,keep);
    const auto frame=Ink::Fork::Bind(g);
    if (!coarse || !fine || !frame || fine->Pixels.size()!=coarse->Pixels.size()) return 4;
    const auto selected=Ink::Fork::DetailRaster::Select(*frame);
    unsigned changed=0;
    for (unsigned i=0;i<fine->Pixels.size();++i)
        if (fine->Pixels[i]!=coarse->Pixels[i])
        {
            if (!selected[i]) return 5;
            ++changed;
        }
    std::printf("FORK_INK pixels=%zu changed=%u missed=%u\n",
        selected.count(),changed,unsigned(map->Missed));
    if (!changed) return 6;
#endif
}
