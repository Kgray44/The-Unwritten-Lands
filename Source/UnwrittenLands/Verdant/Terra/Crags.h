#pragma once
#include "Drumlins.h"
#include "../../CoastDischarge.h"

namespace Terra::Valley::Crags
{
// Separate dry landscape, before Core's one fitted creek. Start from the
// completed Drumlins graph, never a live or edited world.
inline constexpr Coast::U32 Producer=0x54530108u;

namespace Rockfall
{
struct Slope
{
    int Next=-1,Loss=0,Space=0,Deposit=0,Removed=0,Blocks=0;
    double Grade=0.,Flow=0.;
    bool Locked=false,Basin=false;
};
using Land=std::vector<Slope>;
inline constexpr int Edges[]={-1,1,-Width,Width,1-Width,Width-1};

// Reserve the complete watershed of the active channel and two rings
// outside its divide. No changed point can drain into that basin, even
// through a centre diagonal. Also keep the full fit, near-landing,
// estuary, and shore stencils separate from the uphill transport.
inline void Reserve(const World& w,Land& land,bool coastal=false)
{
    std::vector<int> list;
    list.reserve(Count);
    const auto add=[&](int k){
        if (!land[k].Locked) {land[k].Locked=true;list.push_back(k);}
    };
    for (int i=0;i<w.Course.Count;++i) add(w.Course.Points[i].Index);
    for (size_t i=0;i<list.size();++i)
    {
        const int k=list[i];
        if (std::max(std::abs(X(k)),std::abs(Y(k)))>=Half) continue;
        for (int d:{-1,1,-Width,Width,1-Width,Width-1,Width+1,-Width-1})
            if (w.Nodes[k+d].Receiver==k) add(k+d);
    }
    for (int k:list) land[k].Basin=true;
    size_t begin=0;
    for (int pass=0;pass<2;++pass)
    {
        const auto end=list.size();
        for (size_t i=begin;i<end;++i)
        {
            const int k=list[i];
            for (int d:{-1,1,-Width,Width,1-Width,Width-1,Width+1,-Width-1})
                if (k+d>=0 && k+d<Count) add(k+d);
        }
        begin=end;
    }
    for (int k=0;k<Count;++k)
    {
        auto& s=land[k];
        const auto& a=w.Nodes[k];
        if (std::max(std::abs(X(k)),std::abs(Y(k)))>=Half-Step || a.ChannelM<26. ||
            (!coastal && (a.Cm<650 || a.CoastM<12.)) ||
            (X(k)>=-16 && X(k)<=68 && Y(k)>=-12 && Y(k)<=12)) s.Locked=true;
        if (a.Cm<=0) continue;
        for (int d:Edges)
        {
            const auto fall=(a.Cm-w.Nodes[k+d].Cm)/(400.*(std::abs(d)==Width || std::abs(d)==1?1.:std::sqrt(2.)));
            if (fall>s.Grade) {s.Next=k+d;s.Grade=fall;}
        }
    }
}

// Spread concentrated drainage across the adjacent wall with a long
// outside cut and short inside lip. The steepest line may cross a grid
// diagonal. The final parcel transport uses only actual mesh edges.
inline void Draws(const World& w,Land& land)
{
    using Coast::Ramp;
    for (int k=0;k<Count;++k)
    {
        const auto& s=land[k];
        if (s.Locked || s.Next<0) continue;
        const auto& a=w.Nodes[k];
        const double power=Ramp(5.6,10.3,std::log2(double(a.AreaM2)))*Ramp(.07,.43,s.Grade);
        if (power<=0.) continue;
        const int down=a.Receiver;
        const double dx=X(down)-X(k),dy=Y(down)-Y(k);
        const double inv=1./std::hypot(dx,dy);
        const double bias=w.Field.Noise(X(k),Y(k),55.,17301);
        for (int j=-2;j<=2;++j)
        for (int i=-2;i<=2;++i)
        {
            const double along=(dx*i+dy*j)*inv;
            const double cross=(dx*j-dy*i)*inv;
            const double r=std::hypot(along*.66,cross*(1.+std::copysign(.42,cross)*bias));
            auto& v=land[k+j*Width+i].Flow;
            v=std::max(v,power*(1.-Ramp(.05,1.91,r)));
        }
    }
}

inline void Weather(const World& w,Land& land)
{
    using Coast::Ramp;
    const auto& f=w.Field;
    const double strike=Drumlins::Describe(f.Seed).Strike;
    for (int k=0;k<Count;++k)
    {
        auto& s=land[k];
        if (s.Locked || s.Next<0) continue;
        const auto& a=w.Nodes[k];
        const double x=X(k),y=Y(k),z=.01*a.Cm;
        const double warp=f.Noise(x,y,56.,17302);
        const double joint=x+.32*y-.17*z+2.7*warp;
        const double cut=1.-Ramp(.01,.28,std::abs(f.Noise(joint,y*.26,15.,17303)-.16));
        const double dip=z-.118*y+.09*x+1.9*warp;
        const double band=dip/15.+.29*f.Noise(x,y,94.,17304);
        const double t=band-std::floor(band);
        const double bed=Ramp(.08,.44,t)*(1.-Ramp(.51,.88,t));
        const double soft=(1.-.75*a.Hardness)*(.06+1.34*bed);
        // Streamlined ribs follow the control's long axis. Abrade the
        // stoss slope, pluck along oblique weaknesses on the lee side.
        const double along=x+strike*y,across=y-strike*x;
        const double flute=f.Noise(along*.31,across+8.*warp,21.,17305);
        const double lee=Ramp(-.17,.53,.00125*(w.HeightCm(k-1)-w.HeightCm(k+1)+
            strike*(w.HeightCm(k-Width)-w.HeightCm(k+Width))));
        const double trough=1.-Ramp(.07,.49,std::abs(flute-.19));
        const double walk=std::hypot(x-std::clamp(x,-8.,60.),y-std::clamp(y,-4.,4.));
        const double high=Ramp(6.,22.,z)*Ramp(10.,27.,a.CoastM)*Ramp(24.,37.,a.ChannelM)*
            Ramp(7.,18.,walk);
        const double grade=Ramp(.18,.79,s.Grade);
        const double fluting=trough*(.59+1.2*lee)*Ramp(.09,.37,s.Grade);
        const double breakage=grade*(.34+2.35*soft+cut*(.45+1.84*lee));
        const double water=(.76+.64*soft)*3.38*s.Flow;
        const double focus=.97*water+1.17*breakage+1.28*fluting;
        const double request=high*std::max(0.,focus-.69)*1.38;
        const int fall=a.Cm-w.Nodes[s.Next].Cm;
        s.Loss=std::min(int(std::round(100.*request)),int(.82*(fall-1)));
        const double toe=1.-Ramp(.38,.93,s.Grade);
        const double broken=Ramp(-.75,.68,f.Noise(x,y,13.,17306));
        const double hollow=Ramp(-.14,.26,a.Curvature);
        const double keep=(.37+2.38*toe+1.76*hollow)*(.53+.82*broken)*(1.-.75*s.Flow);
        const double sink=(1.-Ramp(.3,1.8,request));
        s.Space=int(std::round(100.*high*keep*sink));
    }
    // Every dry vertex retains at least one descending mesh edge even
    // at simultaneous maximum erosion and maximum fill. No sink repair.
    for (int k=0;k<Count;++k)
    {
        const auto& s=land[k];
        if (s.Next<0) continue;
        auto& target=land[s.Next];
        target.Space=std::min(target.Space,w.Nodes[k].Cm-w.Nodes[s.Next].Cm-1-s.Loss);
    }
}

// Integer centimetre parcels. Accumulate at a break of slope, and spread
// fragments off the thalweg into slower adjacent pockets. Limit travel to
// eight downhill steps. If nothing can receive the mass, keep the rock.
inline void Carry(const World& w,Land& land)
{
    std::vector<int> order;
    order.reserve(Count);
    for (int k=0;k<Count;++k) if (land[k].Loss>=4) order.push_back(k);
    std::sort(order.begin(),order.end(),[&](int a,int b){
        if (land[a].Loss!=land[b].Loss) return land[a].Loss>land[b].Loss;
        return a<b;
    });
    for (int k:order)
    {
        auto& source=land[k];
        int p=k;
        const bool slide=source.Grade>Profile{}.Repose;
        for (int hop=0;hop<8 && source.Removed<source.Loss;++hop)
        {
            const int next=land[p].Next;
            if (next<0 || land[next].Locked) break;
            const auto parcel=[&](int dest,int limit){
                auto& b=land[dest];
                const int free=b.Space-b.Deposit;
                const int cm=std::min({free,limit,source.Loss-source.Removed});
                if (cm<2) return;
                source.Removed+=cm;
                b.Deposit+=cm;
                if (slide) b.Blocks+=cm;
            };
            const auto& d=land[next];
            const double stop=Coast::Ramp(-.21,.26,land[p].Grade-d.Grade);
            parcel(next,int((.25+.72*stop+.05*hop)*source.Loss));
            if (stop>.25 || hop>1)
            {
                for (int side:Edges)
                {
                    const int q=next+side;
                    if (land[q].Locked || land[q].Grade>.72 || land[q].Flow>.83) continue;
                    if (w.Nodes[q].Cm+land[q].Space>=w.Nodes[p].Cm-land[p].Loss) continue;
                    if (std::abs(X(p)-X(q))>Step || std::abs(Y(p)-Y(q))>Step ||
                        (X(p)-X(q))*(Y(p)-Y(q))>0) continue;
                    parcel(q,1+source.Loss/3);
                }
            }
            p=next;
        }
    }
}

// Reworking a conditioned world must never add fill. The entire marine
// surface is frozen. Each positive node must have a strictly lower mesh
// neighbour. Route also permits the opposite diagonal only if its actual
// midpoint is lower, which implies a lower incident edge. Thus every
// accepted land node already drains without a priority flood.
inline bool Reflow(World& w,Erosion::Grid& grid,const std::vector<Node>& before)
{
    if (w.Nodes.size()!=Count || before.size()!=Count || grid.size()!=Count) return false;
    for (int k=0;k<Count;++k)
    {
        auto& n=w.Nodes[k];
        n.Receiver=-1;
        n.AreaM2=0;
        n.Cm=int(std::round(100.*grid[k].Z));
        if ((n.Cm<=0 || before[k].Cm<=0) && n.Cm!=before[k].Cm) return false;
        if (n.Cm>=0 && (std::abs(X(k))==Half || std::abs(Y(k))==Half)) return false;
        grid[k].Z=n.Cm;
    }
    Erosion::Route<Width,true>(grid);
    // At most eight incoming arcs. Integer areas can be accumulated
    // exactly in any topological order, including the final ocean cell.
    std::vector<unsigned char> pending(Count);
    std::vector<int> ready;
    ready.reserve(Count);
    int dry=0;
    for (int k=0;k<Count;++k)
    {
        auto& n=w.Nodes[k];
        if (n.Cm<=0) continue;
        const int to=k+grid[k].To;
        if (w.Nodes[to].Cm>=n.Cm) return false;
        n.Receiver=to;
        n.AreaM2=Step*Step;
        ++pending[to];
        ++dry;
    }
    for (int k=0;k<Count;++k)
        if (w.Nodes[k].Cm>0 && !pending[k]) ready.push_back(k);
    for (size_t i=0;i<ready.size();++i)
    {
        const auto& n=w.Nodes[ready[i]];
        auto& next=w.Nodes[n.Receiver];
        next.AreaM2+=n.AreaM2;
        --pending[n.Receiver];
        if (pending[n.Receiver]==0 && next.Cm>0) ready.push_back(n.Receiver);
    }
    return int(ready.size())==dry;
}

inline bool Rebuild(World& w,const Land& land,int exportedCm=0)
{
    Erosion::Grid grid(Count);
    int lost=0,stored=0;
    for (int k=0;k<Count;++k)
    {
        auto& c=grid[k];
        const auto& a=w.Nodes[k];
        const auto& s=land[k];
        lost+=s.Removed;stored+=s.Deposit;
        c.Z=.01*(a.Cm-s.Removed+s.Deposit);
        const double loose=std::min(.01*s.Removed,double(a.SedimentM));
        c.Mobile=a.SedimentM-loose+.01*s.Deposit;
        c.Talus=std::max(0.,a.TalusM-loose)+.01*s.Blocks;
        c.Scour=a.ScourM+.01*s.Removed-loose;
        c.Shape={0.,a.Hardness,a.Geology};
        if (s.Removed || s.Deposit)
        {
            c.Shape=Region(w.Field,X(k),Y(k),{c.Z,true,true,a.CoastM,a.ChannelM,{}});
            w.Cost.ThermalM3+=.01*s.Blocks*Step*Step;
            w.Cost.HydraulicM3+=.01*(s.Deposit-s.Blocks)*Step*Step;
        }
    }
    if (!lost || exportedCm<0 || exportedCm>lost || lost-exportedCm!=stored) return false;
    // The long-run draw solve may convey measured sediment to sea.
    // The default still requires every centimetre to be stored locally.
    w.Cost.HydraulicM3+=.01*exportedCm*Step*Step;
    std::vector<Node> before(Count);
    before.swap(w.Nodes);
    if (!Reflow(w,grid,before)) return false;
    const auto z=[&](int k){return w.HeightCm(k);};
    const auto course=Coast::TraceCreek(w.Field,DrainageVersion,true,z);
    if (course.Count!=w.Course.Count) return false;
    for (int i=0;i<course.Count;++i)
    {
        const auto& a=course.Points[i];
        const auto& b=w.Course.Points[i];
        if (a.Index!=b.Index || a.DistanceM!=b.DistanceM || a.Fraction!=b.Fraction ||
            before[a.Index].AreaM2!=w.Nodes[a.Index].AreaM2) return false;
    }
    Detail::FieldsForRoute(w,grid,[&](int k){return before[k].ChannelM;});
    w.Digest=Coast::Scramble(w.Field.Seed^Recipe);
    for (int k=0;k<Count;++k)
    {
        auto& a=w.Nodes[k];
        const auto& old=before[k];
        if (a.Cm!=old.Cm-land[k].Removed+land[k].Deposit || (land[k].Locked && a.Cm!=old.Cm)) return false;
        if (a.Cm==old.Cm && a.Receiver==old.Receiver && a.AreaM2==old.AreaM2 &&
            !land[k].Removed && !land[k].Deposit && (a.Cm<=0 ||
            (z(k+1)==before[k+1].Cm && z(k-1)==before[k-1].Cm &&
             z(k+Width)==before[k+Width].Cm && z(k-Width)==before[k-Width].Cm))) a=old;
        w.Digest=Coast::Scramble(w.Digest^Coast::U32(a.Cm));
    }
    w.Cost.ScratchBytes=Count*(sizeof(Erosion::Cell)+sizeof(Slope)+sizeof(Node)+sizeof(int)+1);
    return true;
}
}

inline World Generate(const Coast::Field& field)
{
    auto w=Drumlins::Generate(field);
    if (!w.Valid() || w.Producer!=Drumlins::Producer) return {};
    Rockfall::Land land(Count);
    Rockfall::Reserve(w,land);
    Rockfall::Draws(w,land);
    Rockfall::Weather(w,land);
    Rockfall::Carry(w,land);
    if (!Rockfall::Rebuild(w,land)) return {};
    w.Producer=Producer;
    return w;
}
}
