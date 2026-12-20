#pragma once
#include "ProvinceRelief.h"

namespace Terra::Province::Detail
{
// Priority flood over the six physical edges of the rendered triangles.
// Use bounded integer millimetre buckets and one temporary index per
// inland vertex. Grid ownership is independent of processing order.
struct Routing
{
    static constexpr int MaxMm=260000;
    std::vector<int> Order,Head;
    bool Drain(Grid& g,Budget& cost)
    {
        Order.clear();
        Head.assign(MaxMm+1,-1);
        const auto push=[&](int k,Cell& v){
            const int z=std::max(0,v.Mm);
            v.Area=unsigned(Head[z]+1);
            Head[z]=k;
        };
        unsigned dry=0;
        for (int k=0;k<Width*Width;++k)
        {
            auto& v=g[k];
            if (v.Mm>MaxMm) return false;
            if (v.To==Sea || v.To==Channel)
            {
                // Only shoreline cells are needed as ocean outlets.
                v.Area=v.To==Channel?1u:0u;
                if (v.To==Channel || v.CoastDm>=-40)
                    push(k,v);
                continue;
            }
            if (k%Width==0 || k%Width==Width-1 || k<Width || k>=Width*(Width-1)) return false;
            ++dry;
            v.To=0;
        }
        Order.reserve(dry);
        for (int level=0;level<=MaxMm;++level)
        while (Head[level]>=0)
        {
            const int k=Head[level];
            auto& v=g[k];
            Head[level]=int(v.Area)-1;
            v.Area=v.To==Sea?0u:1u;
            if (v.To==9)
            {
                // A popped dry vertex always has a strictly lower exit.
                // Equal grades use the canonical edge order.
                int best=0;
                for (int i=0;i<6;++i)
                {
                    const auto& b=g[k+Edges[i]];
                    if (!b.To || b.To==9) continue;
                    const int descent=(v.Mm-b.Mm)*(i<4?1000:707);
                    if (descent>best) {best=descent;v.To=std::uint8_t(i+1);}
                }
                if (!best) return false;
                Order.push_back(k);
            }
            if (k%Width==0 || k%Width==Width-1 || k<Width || k>=Width*(Width-1)) continue;
            for (int d:Edges)
            {
                auto& n=g[k+d];
                if (n.To) continue;
                n.To=9;
                if (n.Mm<=level)
                {
                    if (level==MaxMm) return false;
                    const int rise=level+1-n.Mm;
                    cost.FillM3+=.001*rise;
                    n.LooseMm=std::uint16_t(std::min(65535,n.LooseMm+rise));
                    n.Mm=level+1;
                }
                push(k+d,n);
            }
        }
        if (Order.size()!=dry) return false;
        for (auto i=Order.rbegin();i!=Order.rend();++i)
        {
            const auto& v=g[*i];
            auto& b=g[*i+Edges[v.To-1]];
            if (b.Mm>=v.Mm) return false;
            b.Area+=v.Area;
        }
        cost.RoutingBytes=(Order.capacity()+Head.capacity())*sizeof(int);
        return true;
    }

    // Conservative weathering in descending order. Loose grains move
    // before the rock beneath. Transport uses the same erosion exponents
    // as Terra::Erosion::Move, limited by the receiver and dry bank apron.
    void Erode(Grid& g,const Chart& c,Budget& cost) const
    {
        const auto hold=[&](int k,const Cell& v){
            return v.To>=Sea || v.CoastDm<60 || v.Damp>100 ||
                (std::abs(k%Width-Half-c.Start.X)<12. && std::abs(k/Width-Half-c.Start.Y)<12.);};
        for (auto i=Order.rbegin();i!=Order.rend();++i)
        {
            auto& a=g[*i];
            if (hold(*i,a)) continue;
            const int to=*i+Edges[a.To-1];
            auto& b=g[to];
            if (hold(to,b)) continue;
            const double grade=(a.Mm-b.Mm)*(a.To<=4?.001:.00070710678);
            const double weather=1.-.77*Unit(a.Hard);
            const double power=.042*std::sqrt(double(a.Area))*std::max(0.,grade-.025);
            const double slide=.21*std::max(0.,grade-.64);
            const int water=int(1000.*std::min(.27,power*weather));
            const int rock=int(1000.*std::min(.35,slide*(.58+.42*weather)));
            const int mm=std::min({water+rock,(a.Mm-b.Mm)/7,65535-int(b.LooseMm)});
            if (mm<=0) continue;
            const int loose=std::min(int(a.LooseMm),mm);
            const int swept=std::min(int(a.TalusMm),loose);
            const int gravel=swept+std::min(mm-loose,rock);
            a.Mm-=mm;
            a.LooseMm=std::uint16_t(a.LooseMm-loose);
            a.TalusMm=std::uint16_t(a.TalusMm-swept);
            b.Mm+=mm;
            b.LooseMm=std::uint16_t(b.LooseMm+mm);
            b.TalusMm=std::uint16_t(b.TalusMm+gravel);
            cost.FluvialM3+=.001*(mm-gravel);
            cost.TalusM3+=.001*gravel;
        }
    }
};

inline double Convergence(double area)
{
    return Coast::Ramp(0.,11.,std::log2(std::max(1.,area)));
}
inline bool Fields(Grid& g,Network& water,Budget& cost)
{
    using Coast::Ramp;
    for (int k=0;k<Width*Width;++k)
    {
        auto& a=g[k];
        if (a.To==Sea) {cost.SeaOutletM2+=a.Area;continue;}
        ++cost.LandM2;
        if (a.To==Channel)
        {
            const auto p=water.Project(k%Width-Half,k/Width-Half).Receiving();
            water.Line[p.Reach][p.StationIndex].AreaM2+=a.Area;
            cost.RiverM2+=a.Area;
        }
        const int dzx=g[k+1].Mm-g[k-1].Mm,dzy=g[k+Width].Mm-g[k-Width].Mm;
        const double grade=.0005*std::sqrt(double(dzx)*dzx+double(dzy)*dzy);
        const double basin=.001*(g[k-1].Mm+g[k+1].Mm+g[k-Width].Mm+g[k+Width].Mm-4*a.Mm);
        const double fill=Ramp(.02,.28,.001*(a.LooseMm-a.TalusMm));
        const double coarse=Ramp(.05,.36,.001*a.TalusMm);
        const double high=Ramp(84.,144.,.001*a.Mm);
        const double cliff=Ramp(.39,1.03,grade);
        const double concave=Ramp(-.10,.21,basin);
        const double cover=Ramp(1.,9.,.001*a.Mm);
        const double exposed=.23+.45*high+.20*cliff-.13*concave+.19*Unit(a.Hard)
            +.16*(1.-Ramp(2.,66.,.1*a.CoastDm))-.00006*dzx/(1.+grade);
        const double rock=.04+.13*Unit(a.Hard)+.74*cliff+.36*high+.28*coarse-.19*fill;
        const double soil=.88-.14*Unit(a.Hard)+.18*fill+.10*concave-.73*cliff-.44*high-.24*coarse;
        a.Exposure=Pack(exposed);
        a.Soil=Pack(soil*(.42+.58*cover));
        a.Rock=Pack(rock);
        a.Damp=Pack(.30+.30*Convergence(a.Area)+.31*Unit(a.Damp)+.16*concave+
            .13*fill-.18*Unit(a.Exposure)-.12*cliff);
    }
    // A side-channel station owns a subset of the local area at the
    // matching main ordinal, never another independent source. Keep its
    // cumulative subtotal available for the owner's split and rejoin.
    std::uint32_t side=0;
    for (int j=0;j<int(water.Line[3].size());++j)
    {
        auto& s=water.Line[3][j];
        water.Line[0][water.Bar.Split+j].AreaM2+=s.AreaM2;
        side+=s.AreaM2;s.AreaM2=side;
    }
    // Each wet cell owns its own square metre exactly once. Include the
    // branch sum at the main station only, never in upstream samples.
    for (int r:{1,2,0})
    {
        std::uint32_t area=0;
        for (auto& s:water.Line[r]) {area+=s.AreaM2;s.AreaM2=area;}
        if (r) water.Line[0][water.Join[r]].AreaM2+=area;
    }
    return cost.RiverM2==water.Line[0].back().AreaM2 &&
        cost.LandM2==cost.RiverM2+cost.SeaOutletM2 &&
        water.Line[1].back().AreaM2 && water.Line[2].back().AreaM2;
}
}
