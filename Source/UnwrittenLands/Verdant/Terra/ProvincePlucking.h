#pragma once
#include "ProvinceFlow.h"
#include <atomic>

// A short episode of retreat on the *parent* triangular bed. Read the
// final drainage graph before Fields. No separate sheets or rock bodies.
// Fresh, unbranched-at-the-mouth STO2/TID1 only.
namespace Terra::Province::Plucking
{
inline constexpr std::uint32_t Revision=0x504c4331u; // PLC1
struct Tally
{
    int Blocks=0,Deposits=0;
    std::uint64_t CutL=0,TalusL=0;
    bool operator==(const Tally&) const=default;
};
using Ledger=std::array<Tally,3>;

namespace DetailPass
{
// A release cannot alter even one point on a face previously supporting
// the host's .65 walking grade. A shallow corner counts on either parity.
inline bool Wall(const Detail::Grid& g,int k,int* budget=nullptr)
{
    const auto& v=g[k];
    if (v.To<1 || v.To>6 || v.LooseMm || v.TalusMm || v.Damp<=100 ||
        v.CoastDm<=1020 || v.Mm<=2000) return false;
    for (int d:{1,-1}) for (int a:{k,k-d,k-d*Width})
    {
        const std::int64_t x=g[a+d].Mm-g[a].Mm,y=g[a+d*Width].Mm-g[a].Mm;
        const auto square=x*x+y*y;
        if (square<=650*650) return false;
        if (square<4000*4000) continue;
        if (!budget) return false; // no deposition on a steep face
        // Project all possible simultaneous cuts onto this face's old
        // gradient. Coefficients sum to zero. Only positive coefficients
        // can reduce the projection. Divide the allowed loss by their
        // combined weight so no order of releases flattens a 4:1 face.
        const auto loss=k==a ? -x-y : (k==a+d ? x:y);
        if (loss<=0) continue;
        const auto total=(std::abs(x+y)+std::abs(x)+std::abs(y))/2;
        const double limit=(double(square)-4000.*std::sqrt(double(square)))/double(total);
        *budget=std::min(*budget,int(std::max(0.,limit)));
    }
    return true;
}

struct Change { std::uint16_t Cut=0,Kept=0; };

inline bool Reach(Detail::Grid& g,const Detail::Network& water,const Detail::Chart& chart,
                  int r,Tally& out,const std::atomic_bool& stop)
{
    const auto& line=water.Line[r];
    const auto f=water.Drops[r];
    if (f.Upper<1 || f.Lower!=f.Upper+1 || f.Lower>=int(line.size())) return false;
    const auto& lip=line[f.Upper];const auto& toe=line[f.Lower];
    const double run=toe.AlongM-lip.AlongM;
    if (!(run>2. && run<4.)) return false;
    const double u=(toe.X-lip.X)/run,v=(toe.Y-lip.Y)/run;
    const int cx=int(std::floor(lip.X)),cy=int(std::floor(lip.Y));
    // 24 m release box, at most six links to the toe, one ring for
    // incoming slopes. Only change records, never a second height grid.
    constexpr int R=31,W=2*R+1;
    if (std::abs(cx)+R>=Half || std::abs(cy)+R>=Half) return false;
    std::array<Change,W*W> edits{};
    const auto edit=[&](int k)->Change&{
        return edits[(k/Width-Half-cy+R)*W+(k%Width-Half-cx+R)];};
    const auto mm=[&](int k){return g[k].Mm-edit(k).Cut+edit(k).Kept;};
    const auto next=[&](int k){return k+Detail::Edges[g[k].To-1];};
    const Coast::Field field{chart.Seed,Half,175.};
    using Coast::Ramp;
    for (int y=cy-24;y<=cy+24;++y)
    {
        if (stop.load(std::memory_order_relaxed)) return false;
        for (int x=cx-24;x<=cx+24;++x)
        {
            const double cross=u*(y-lip.Y)-v*(x-lip.X),along=u*(x-lip.X)+v*(y-lip.Y);
            if (std::abs(cross)>18. || std::abs(along)>14.) continue;
            const int k=Detail::Key(x,y);
            int budget=2100;
            if (!Wall(g,k,&budget) || std::hypot(x-chart.Start.X,y-chart.Start.Y)<64.) continue;
            const auto set=water.Project(x,y);
            const auto& a=set.Nearest();
            if (a.Reach!=r || a.Bank()>12. || a.Along<lip.AlongM-2. || a.Along>lip.AlongM+11.) continue;
            // Envelope encloses every segment of every reach. Leave all
            // bank vertices, the incident face ring and signed water contacts alone.
            const double gap=water.Clearance(x,y,0.);
            const int drop=g[k].Mm-g[next(k)].Mm;
            if (gap<=2.5 || drop<650) continue;

            // Loss of the downstream neighbour exposes a column. Adjacent
            // columns share a warped joint corridor and dipping parting.
            // Weak seams lose more of the bed ABOVE that resting plane.
            const double joint=field.Noise(x+.32*y-.17*lip.StageM,.32*y,8.,2846);
            const double slot=(cross+.29*along+1.7*joint)/4.7;
            const double crack=1.-Ramp(.18,.48,std::abs(slot-std::floor(slot)-.5));
            const double bed=(g.Z(k)-.118*y+.09*x+1.4*joint)/2.85;
            const double height=bed-std::floor(bed);
            const double edge=Ramp(2.5,4.25,gap)*(1.-Ramp(10.,12.,a.Bank()));
            const double depth=(.25+.75*crack)*(.42+1.86*height)*(1.15-.35*Detail::Unit(g[k].Hard));
            const int cut=std::min({budget,int(1000.*edge*depth),91*drop/100,
                                    g[k].Mm-int(std::ceil(1000.*(a.Stage+.30)))});
            if (cut<40) continue;
            edit(k).Cut=std::uint16_t(cut);
            out.CutL+=cut;++out.Blocks;
        }
    }

    // Millimetres on this unit lattice are litres. Let a fragment train
    // travel only along its inherited dry links. The first shallow step
    // retains a fraction. Excess is historical export, never live flux.
    for (int y=cy-24;y<=cy+24;++y) for (int x=cx-24;x<=cx+24;++x)
    {
        const int k=Detail::Key(x,y),cut=edit(k).Cut;
        if (!cut) continue;
        int h=next(k);
        for (int step=0;step<6;++step)
        {
            if (!Wall(g,h)) break;
            const int i=h%Width-Half,j=h/Width-Half;
            if (std::hypot(i-chart.Start.X,j-chart.Start.Y)<64. || water.Clearance(i,j,0.)<=2.5) break;
            const auto set=water.Project(i,j);
            if (set.Nearest().Reach!=r || set.Nearest().Bank()>12.) break;
            const int n=next(h);
            const int room=(g[h].To<=4?650:919)-(mm(h)-mm(n));
            if (room<=0) {h=n;continue;}
            auto& delta=edit(h);
            int keep=std::min({4*room/5,220-int(delta.Kept),2*cut/5});
            for (int d:Detail::Edges)
                if (g[h+d].Mm>g[h].Mm) keep=std::min(keep,mm(h+d)-mm(h)-1);
            if (keep>=2)
            {
                delta.Kept+=std::uint16_t(keep);
                out.TalusL+=keep;++out.Deposits;
            }
            break;
        }
    }
    if (out.TalusL>out.CutL || stop.load(std::memory_order_relaxed)) return false;
    // Verify the exact final endpoints of every affected drainage edge,
    // including contributors outside the release rectangle, before writing.
    for (int j=cy-30;j<=cy+30;++j) for (int i=cx-30;i<=cx+30;++i)
    {
        const int k=Detail::Key(i,j);
        if (!edit(k).Cut && !edit(k).Kept) continue;
        if (mm(k)<=mm(next(k))) return false;
        for (int d:Detail::Edges)
            if (g[k+d].To>=1 && g[k+d].To<=6 && next(k+d)==k && mm(k+d)<=mm(k)) return false;
    }
    for (int j=cy-30;j<=cy+30;++j) for (int i=cx-30;i<=cx+30;++i)
    {
        const int k=Detail::Key(i,j);const auto d=edit(k);
        if (!d.Cut && !d.Kept) continue;
        g[k].Mm=mm(k);
        g[k].LooseMm=d.Kept;g[k].TalusMm=d.Kept;
    }
    return true;
}
}

// Only call on an unpublished, freshly eroded generation. Discard the
// entire candidate on failure. Existing surfaces are never mutated.
inline bool Develop(Detail::Grid& g,const Detail::Network& water,const Detail::Chart& chart,
                    Ledger& out,const std::atomic_bool& cancel)
{
    if (!water.FallsRevision || !water.Line[3].empty()) return false;
    Ledger draft{};
    for (int r=0;r<3;++r)
        if (!DetailPass::Reach(g,water,chart,r,draft[r],cancel)) return false;
    out=draft;
    return true;
}
}
