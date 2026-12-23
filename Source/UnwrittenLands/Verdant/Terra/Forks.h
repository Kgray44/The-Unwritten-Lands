#pragma once
#include "Uplands.h"
#include "ValleyTiles.h"
#include "../../CoastDischarge.h"

namespace Terra::Valley::Forks
{
constexpr Coast::U32 Producer=0x54530106u;
using Course=Coast::CreekRoute;

// The end of each incoming route is the junction. Gather excludes that
// terminal point. The dry junction cell belongs solely to the lower reach.
struct Reach
{
    Course Line{};
    Coast::Catchment Local{};
    int AreaM2() const {return Step*Step*Local.Total;}
};
struct Network
{
    // Terrain.Course is the uncarved trunk. Never pass it to the old
    // single-course world builder. Use the three reaches together.
    Valley::World Terrain;
    Reach Upper,Branch,Lower;
    int Join=-1;
    bool Valid() const
    {
        const auto bounded=[](int count){return count>=2 && count<=Course::Capacity;};
        return Terrain.Valid() && Terrain.Producer==Producer && Join>=0 && Join<Count &&
            bounded(Terrain.Course.Count) && bounded(Upper.Line.Count) &&
            bounded(Branch.Line.Count) && bounded(Lower.Line.Count);
    }
private:
    friend Patch Section(const Network&,PatchKey);
    void Proximity(Site& s,double x,double y) const
    {
        s.ChannelM=std::min(Detail::RouteDistance(Terrain.Course,x,y),
            Detail::RouteDistance(Branch.Line,x,y));
        s.WaterM=std::min(s.ChannelM,s.CoastM);
    }
public:
    std::optional<Site> At(double x,double y) const
    {
        if (!Valid()) return {};
        auto p=Terrain.At(x,y);
        if (p) Proximity(*p,x,y);
        return p;
    }
    std::optional<MaterialSample> MaterialAt(double x,double y) const
    {
        return Valid()?Terrain.MaterialAt(x,y):std::nullopt;
    }
};
inline Patch Section(const Network& n,PatchKey key)
{
    if (!n.Valid()) return {};
    auto p=Valley::Section(n.Terrain,key);
    for (auto& v:p.Vertices) n.Proximity(v.Fields,.01*v.Xcm,.01*v.Ycm);
    return p;
}

namespace Basin
{
// The spur between the two headwaters is the landing. The higher valley
// sweeps in from the opposite side of the divide. Independent headwalls
// and a variable handedness change which arm opens onto the sea.
struct Plan
{
    double Sign,JoinX,MouthX,MainBank,SideBank,Offset,Angle,Grade,Extra,Ice,Bow;
    int StartX,BranchX;
    double MainY(double x) const
    {
        const double t=Coast::Ramp(-80.,JoinX,x);
        return -Coast::Mix(MainBank,Offset,t)+Bow*4.*t*(1.-t);
    }
    double SideY(double x) const
    {
        const double fall=MainY(x)+Angle*(JoinX-x);
        const double glen=SideBank+Bow*Coast::Ramp(-110.,24.,x);
        return Coast::LandformV3::SmoothMin(glen,fall,21.);
    }
};

inline Plan Divide(unsigned seed)
{
    const auto h=[&](int k){return Coast::Unit(seed,0,0,8900+k);};
    const double x=85.+19.*h(0);
    return {h(1)>.5?1.:-1.,x,x+34.+21.*h(2),37.+21.*h(3),22.+32.*h(4),
        6.+18.*h(5),1.22+.58*h(6),.058+.021*h(7),.012+.024*h(8),
        h(9),17.*h(10)-8.5,-4*(17+int(8.*h(11))),-4*(12+int(17.*h(12)))};
}

inline void Shape(Erosion::Cell& c,const Coast::Field& f,const Uplands::Plan& rim,const Plan& p,int x,int y)
{
    using Coast::Ramp;
    using Coast::Mix;
    const double across=y*p.Sign;
    const double a=f.Noise(x,y,97.,8951),b=f.Noise(x,y,29.,8952);
    const double axis=p.MainY(x),side=p.SideY(x);
    const double away=std::abs(across-axis),other=std::abs(across-side);
    const double fork=std::max(0.,p.JoinX-x);
    const double flank=std::min(away,other+std::max(0.,x-p.JoinX));
    const double distance=Uplands::Shape::Coastline(rim,x,y,across-axis,a,b);
    // One continuous longitudinal fall with two different transverse
    // sections. A convex shoulder near the divide rounds the saddle.
    const double high=p.Grade*(p.MouthX-x);
    const double trunk=(.094+.042*p.Ice)*away+.83*Ramp(0.,10.,away);
    const double feeder=p.Extra*fork+(.139-.061*p.Ice)*other+.98*Ramp(0.,9.,other)+
        std::max(0.,x-p.JoinX);
    const double bed=high+Coast::LandformV3::SmoothMin(trunk,feeder,2.6);
    const double interior=Ramp(-176.,-93.,x)*Ramp(0.,55.,distance);
    const double valley=Ramp(12.,65.+17.*a,flank);
    const double divide=Ramp(12.,28.,flank)*Ramp(6.,103.,-x);
    const double throat=Ramp(17.,46.,std::max(axis-across,across-std::max(axis,side)));
    const double relief=std::max({divide,throat,1.-interior});
    const double crest=Uplands::Shape::Interior(rim,f,x,y,across-axis,a,b);
    const double rimRise=Mix(0.,std::max(0.,crest+13.*b-bed),valley*relief);
    const double step=Ramp(6.,21.,flank)*Ramp(5.,31.,distance);
    const double fold=f.Noise(x+.4*across,y,57.,8953);
    const double plateau=bed+rimRise+step*(.34*b+.38*a+3.1*divide+1.85*fold);
    const auto exposure=Coast::LandformV3::ExposureAt(f,x,y);
    const double scarp=exposure.Cliff*(11.+5.*a)*Ramp(4.,25.,distance);
    const double beach=distance*Mix(.154,.057,exposure.Reach)+scarp;
    const double coast=Mix(beach,plateau,Ramp(2.,81.,distance));
    const double z=Mix(plateau,coast,Ramp(8.,35.,flank)+
        (1.-Ramp(8.,35.,flank))*(1.-Ramp(-176.,-126.,x)));
    c.Base={z,true,true,std::max(0.,distance),flank,{}};
    c.Shape=Region(f,x,y,c.Base);
    c.Pass=Ramp(6.,26.,flank)*Ramp(2.,19.,distance)*(.24+.76*relief);
    const double shaped=z+.69*c.Pass*c.Shape.OffsetM;
    const double shelf=Mix(shaped,-24.,Ramp(0.,96.,-distance));
    c.Z=Mix(std::max(-24.,shelf),-24.,Ramp(458.,498.,std::max(std::abs(x),std::abs(y))));
}

inline int Source(const World& w,int x,double y)
{
    const int centre=Index(128+x/Step,128+int(std::round(y/Step)));
    int k=centre;
    for (int next:{centre-Width,centre+Width}) if (w.HeightCm(next)<w.HeightCm(k)) k=next;
    return k;
}

// Walk the conditioned D8 receivers already computed on the physical
// diagonal. An arm must actually meet its trunk, never jump to it.
inline Course Trace(const World& w,int k,const Course* trunk=nullptr)
{
    Course r;
    if (w.HeightCm(k)<800.) return {};
    r.Points[r.Count++]={k,1.,0.};
    double along=0.;
    while (r.Count<Course::Capacity)
    {
        const int next=w.Nodes[k].Receiver;
        if (next<0 || next>=Count || std::max(std::abs(X(next)),std::abs(Y(next)))>476) return {};
        const double drop=w.HeightCm(k)-w.HeightCm(next);
        const double run=std::hypot(X(k)-X(next),Y(k)-Y(next));
        if (!(run<=Step*std::sqrt(2.)+1.e-9 && drop>0. && drop<=47.*run)) return {};
        const double t=std::min(1.,w.HeightCm(k)/drop);
        along+=t*run;
        r.Points[r.Count++]={next,t,along};
        if (w.HeightCm(next)<=0.)
        {
            if (!trunk && Coast::CreekOutlet(next,[&](int n){return w.HeightCm(n);})) return r;
            return {};
        }
        if (trunk)
            for (int i=0;i<trunk->Count;++i) if (next==trunk->Points[i].Index) return r;
        k=next;
    }
    return {};
}

inline bool Partition(Network& n,const Plan& p)
{
    auto& w=n.Terrain;
    const auto z=[&](int k){return w.HeightCm(k);};
    w.Course=Trace(w,Source(w,p.StartX,p.Sign*p.MainY(p.StartX)));
    if (!w.Course.Count) return false;
    auto& arm=n.Branch.Line;
    arm=Trace(w,Source(w,p.BranchX,p.Sign*p.SideY(p.BranchX)),&w.Course);
    if (arm.Count<8) return false;
    n.Join=arm.Points[arm.Count-1].Index;
    int split=0;
    while (split<w.Course.Count && w.Course.Points[split].Index!=n.Join) ++split;
    if (split<8 || split>w.Course.Count-7 || z(n.Join)<180.) return false;
    auto& up=n.Upper.Line;
    auto& low=n.Lower.Line;
    for (int i=0;i<=split;++i) up.Points[up.Count++]=w.Course.Points[i];
    for (int i=split;i<w.Course.Count;++i)
    {
        auto t=w.Course.Points[i];
        t.DistanceM-=w.Course.Points[split].DistanceM;
        low.Points[low.Count++]=t;
    }
    for (auto* r:{&n.Upper,&n.Branch,&n.Lower}) r->Local.Gather(r->Line,z);
    // Gather includes *both* upstream watersheds in its first lower
    // bucket. Remove those once. The arm endpoints themselves were dry
    // terminal nodes excluded by Gather and are one and the same point.
    const int incoming=n.Upper.Local.Total+n.Branch.Local.Total;
    auto& out=n.Lower.Local;
    out.Cells[0]-=incoming;
    out.Total-=incoming;
    return out.Cells[0]>0 && n.Upper.AreaM2()==w.Nodes[up.Points[up.Count-2].Index].AreaM2 &&
        n.Branch.AreaM2()==w.Nodes[arm.Points[arm.Count-2].Index].AreaM2 &&
        (incoming+out.Cells[0])*Step*Step==w.Nodes[n.Join].AreaM2 &&
        (incoming+out.Total)*Step*Step==w.Nodes[low.Points[low.Count-2].Index].AreaM2;
}
}

inline Network Generate(const Coast::Field& f)
{
    if (f.Radius!=Half || f.Relief!=84.) return {};
    Network n;
    auto& w=n.Terrain;
    w.Field=f;
    w.Producer=Producer;
    const auto plan=Basin::Divide(f.Seed);
    auto rim=Uplands::Describe(f.Seed);
    rim.Mouth=plan.MouthX;
    Erosion::Grid g(Count);
    for (int k=0;k<Count;++k) Basin::Shape(g[k],f,rim,plan,X(k),Y(k));
    for (int pass=0;pass<2;++pass)
    {
        Erosion::Drain<Width>(g);
        for (int i=0;i<2;++i) Erosion::Move<Width,Step>(g,Profile{},false,w.Cost);
        for (int i=0;i<2;++i) Erosion::Move<Width,Step>(g,Profile{},true,w.Cost);
    }
    w.Nodes.resize(Count);
    w.Cost.ScratchBytes=Count*(sizeof(Erosion::Cell)+3*sizeof(int)+1);
    w.Cost.TileBytes=w.Nodes.capacity()*sizeof(Node);
    for (const auto& c:g) w.Cost.BalanceErrorM3+=(c.Mobile-c.Scour)*Step*Step;
    if (!Detail::Connect(w,g) || !Basin::Partition(n,plan)) return {};
    Detail::Fields(w,g);
    w.Digest=Coast::Scramble(f.Seed^Recipe);
    for (int k=0;k<Count;++k)
    {
        auto& v=w.Nodes[k];
        w.Digest=Coast::Scramble(w.Digest^Coast::U32(v.Cm));
        if (v.Cm<=0) continue;
        const double arm=Detail::RouteDistance(n.Branch.Line,X(k),Y(k));
        if (arm>=v.ChannelM) continue;
        const auto damp=[](double d){return 1.-Coast::Ramp(2.,22.,d);};
        v.Moisture=float(std::min(1.,v.Moisture+.41*(damp(arm)-damp(v.ChannelM))));
        if (damp(arm)>.35 && v.Substrate!=Cover::Scree && v.Substrate!=Cover::Strand &&
            Coast::Ramp(4.,11.,std::log2(double(v.AreaM2)))>.28)
        {
            const double dx=.005*(w.HeightCm(k+1)-w.HeightCm(k-1))/Step;
            const double dy=.005*(w.HeightCm(k+Width)-w.HeightCm(k-Width))/Step;
            if (std::hypot(dx,dy)<.25) v.Substrate=Cover::Alluvium;
        }
        v.ChannelM=float(arm);
    }
    return n;
}
}
