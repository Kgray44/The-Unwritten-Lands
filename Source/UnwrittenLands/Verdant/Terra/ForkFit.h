#pragma once
#include "Forks.h"
#include "../../CoastRunoff.h"
#include <memory>

namespace Terra::Valley::Forks
{
enum class Leg { Upper,Branch,Lower };

struct Port
{
    int Station=-1; // zero-based Discharge supply index
    double X=0.,Y=0.,DownX=0.,DownY=0.,HalfM=0.,TargetM3s=0.,ErrorM3s=0.;
};

struct Channel
{
    Coast::Rill River;
    Coast::Discharge Budget;
    Port Boundary;
    std::vector<Coast::ChannelRock> Obstacles;
};

struct Junction
{
    int Index=-1;
    double X=0.,Y=0.,StageM=0.,BedM=0.;
    int UpperM2=0,BranchM2=0,LowerLocalM2=0;
    double UpperM3s=0.,BranchM3s=0.,MergedM3s=0.,OutletM3s=0.;
    double Scale=0.,MaxResidualM3s=0.;
};

// The Rill spans point into the owning Channels. Never move, copy or
// retain a reach independently of the complete immutable result.
struct Fitted
{
    Fitted()=default;
    Fitted(const Fitted&)=delete;
    Fitted& operator=(const Fitted&)=delete;
    Coast::U32 Seed=0,Digest=0;
    Channel Upper,Branch,Lower;
    Junction Join;
};

namespace Merge
{
inline double Parent(const World& w,double x,double y)
{
    const auto t=Coast::RillFace(x/Step,y/Step);
    const int k=Index(128+t.X,128+t.Y);
    return .01*t.At(w.HeightCm(k),w.HeightCm(k+t.Step),w.HeightCm(k+Width*t.Step));
}

inline bool Verified(const Network& n)
{
    const auto& w=n.Terrain;
    if (!n.Valid() || w.Field.Radius!=Half || w.Field.Relief!=84. ||
        n.Upper.Line.Count+n.Lower.Line.Count!=w.Course.Count+1) return false;
    auto digest=Coast::Scramble(w.Field.Seed^Recipe);
    for (const auto& node:w.Nodes) digest=Coast::Scramble(digest^Coast::U32(node.Cm));
    if (digest!=w.Digest) return false;
    const auto plan=Basin::Divide(w.Field.Seed);
    const auto main=Basin::Trace(w,Basin::Source(w,plan.StartX,plan.Sign*plan.MainY(plan.StartX)));
    if (!main.Count || main.Count!=w.Course.Count) return false;
    const auto side=Basin::Trace(w,Basin::Source(w,plan.BranchX,plan.Sign*plan.SideY(plan.BranchX)),&main);
    const int split=n.Upper.Line.Count-1;
    if (side.Count<8 || split<8 || split>main.Count-7 || w.HeightCm(n.Join)<180. ||
        side.Count!=n.Branch.Line.Count || main.Points[split].Index!=n.Join ||
        side.Points[side.Count-1].Index!=n.Join) return false;
    const auto same=[](const auto& a,const auto& b,double offset){
        return a.Index==b.Index && a.Fraction==b.Fraction && a.DistanceM-offset==b.DistanceM;
    };
    for (int i=0;i<main.Count;++i)
    {
        auto& p=main.Points[i];
        if (!same(p,w.Course.Points[i],0.) ||
            (i<=split && !same(p,n.Upper.Line.Points[i],0.)) ||
            (i>=split && !same(p,n.Lower.Line.Points[i-split],main.Points[split].DistanceM))) return false;
    }
    for (int i=0;i<side.Count;++i) if (!same(side.Points[i],n.Branch.Line.Points[i],0.)) return false;
    int incoming=0;
    for (const auto* reach:{&n.Upper,&n.Branch,&n.Lower})
    {
        Coast::Catchment check;
        check.Gather(reach->Line,[&](int k){return w.HeightCm(k);});
        if (reach==&n.Lower)
        {
            check.Cells[0]-=incoming;
            check.Total-=incoming;
        }
        else
        {
            if (check.Total*Step*Step!=w.Nodes[reach->Line.Points[reach->Line.Count-2].Index].AreaM2)
                return false;
            incoming+=check.Total;
        }
        if (check.Cells[0]<=0 || check.Cells!=reach->Local.Cells || check.Count!=reach->Local.Count ||
            check.Total!=reach->Local.Total) return false;
    }
    return (incoming+n.Lower.Local.Cells[0])*Step*Step==w.Nodes[n.Join].AreaM2 &&
        (incoming+n.Lower.Local.Total)*Step*Step==w.Nodes[main.Points[main.Count-2].Index].AreaM2;
}

// Pin three endpoint tangents to the same fall and width. Lower only,
// never raise a fitted stage. A single downstream vertex owns the knot.
inline bool Align(Fitted& fit,const Network& n)
{
    auto& a=fit.Upper.River;
    auto& b=fit.Branch.River;
    auto& lower=fit.Lower.River;
    auto& j=fit.Join;
    if (a.Count<3 || b.Count<3 || lower.Count<4) return false;
    const int u=a.Count-1,v=b.Count-1;
    j.Index=n.Join; j.X=X(n.Join); j.Y=Y(n.Join);
    constexpr double grade=.02;
    j.StageM=std::min({a.Path[u].Z,b.Path[v].Z,lower.Path[0].Z,lower.Path[1].Z+grade*lower.Path[1].Along})-.06;
    if (!(j.StageM>1.)) return false;
    const double width=std::clamp(std::hypot(a.Width[u],b.Width[v]),1.,Coast::Rill::MaxWidth-.09);
    for (auto* r:{&a,&b,&lower})
    {
        const bool down=r==&lower;
        const int end=down?0:r->Count-1,next=down?1:end-1;
        auto& at=r->Path[end];
        if (at.X!=j.X || at.Y!=j.Y) return false;
        at.Z=j.StageM;
        r->Path[next].Z=j.StageM-grade*(r->Path[next].Along-at.Along);
        if (down)
        {
            for (int i=2;i<r->Count;++i)
            {
                const auto& prev=r->Path[i-1];
                r->Path[i].Z=std::min(r->Path[i].Z,prev.Z-std::min(.004*(r->Path[i].Along-prev.Along),.12*prev.Z));
            }
        }
        else for (int i=next-1;i>=0;--i)
            r->Path[i].Z=std::min(r->Path[i].Z,r->Path[i+1].Z+.72*(r->Path[i+1].Along-r->Path[i].Along));
        for (int i=0;i<r->Count;++i)
        {
            const auto& p=r->Path[i];
            if (i && !(p.Z<=r->Path[i-1].Z && p.Along>r->Path[i-1].Along)) return false;
            r->Width[i]=Coast::Mix(width,r->Width[i],Coast::Ramp(0.,15.,std::abs(p.Along-at.Along)));
            const auto& back=r->Path[std::max(0,i-2)];
            const auto& front=r->Path[std::min(r->Count-1,i+2)];
            r->FlowFocus[i]=Coast::Ramp(.75,1.55,p.Z)*Coast::CurrentFocus((back.Z-front.Z)/(front.Along-back.Along));
        }
        r->FocusRapids();
        const auto p=r->Vertex(n.Terrain.Field,j.X,j.Y,.01*n.Terrain.HeightCm(j.Index));
        if (&a==r) j.BedM=p.Bed;
        if (!(p.Depth>0. && std::abs(p.Bed-j.BedM)<1.e-7 &&
            std::abs(p.Bed+p.Depth-j.StageM)<1.e-7)) return false;
    }
    return true;
}

// Reserve one common mixing region. For each pair, bound both entire
// wetted segments including noise and a 25 cm face diagonal. If their
// disks can touch, at least one disk must lie wholly inside the inner ring.
inline constexpr double InteriorM=15.,CollarM=20.;
inline bool Separated(const Fitted& f)
{
    struct Disk {double X,Y,R;};
    const auto bound=[](const Coast::Rill& r,int i){
        const auto& a=r.Path[i-1];
        const auto& b=r.Path[i];
        return Disk{.5*(a.X+b.X),.5*(a.Y+b.Y),
            .5*std::hypot(a.X-b.X,a.Y-b.Y)+std::max(r.Width[i-1],r.Width[i])+.46};
    };
    const auto outside=[&](Disk d){return std::hypot(d.X-f.Join.X,d.Y-f.Join.Y)+d.R>InteriorM;};
    const auto clear=[&](const Coast::Rill& a,const Coast::Rill& b){
        for (int i=1;i<a.Count;++i)
        {
            const auto p=bound(a,i);
            if (!outside(p)) continue;
            for (int j=1;j<b.Count;++j)
            {
                const auto q=bound(b,j);
                if (std::hypot(p.X-q.X,p.Y-q.Y)<=p.R+q.R && outside(q)) return false;
            }
        }
        return true;
    };
    return clear(f.Upper.River,f.Branch.River) && clear(f.Upper.River,f.Lower.River) &&
        clear(f.Branch.River,f.Lower.River);
}

// One nominal Coast spring, shared in proportion to the two source
// subcatchments. Other cells enter once at Coast's dry specific yield.
// Match Build's 5 sections per segment, signed lanes and capacity guard.
// The lower spring IS the two incoming targets. Its own local junction
// bucket enters over the first segment rather than as a third head.
inline bool Supply(const Network& n,Fitted& fit)
{
    using Q=Coast::Discharge;
    const auto& w=n.Terrain;
    const auto ground=[&](double x,double y){return Parent(w,x,y);};
    auto& knot=fit.Join;
    knot.UpperM2=n.Upper.AreaM2();
    knot.BranchM2=n.Branch.AreaM2();
    knot.LowerLocalM2=n.Lower.AreaM2();
    const int heads=n.Upper.Local.Cells[0]+n.Branch.Local.Cells[0];
    knot.Scale=1.;
    const auto targets=[&](Channel& c,const Reach& reach,double spring,bool down){
        auto& q=c.Budget;
        const auto& r=c.River;
        const auto& basin=reach.Local;
        const auto& path=reach.Line;
        q.VelocityUnit=1.8;
        q.AreaM2=reach.AreaM2()+(down?knot.UpperM2+knot.BranchM2:0);
        while (q.End+1<r.Count && r.Path[q.End+1].Z>.75) ++q.End;
        if (q.End<2 || (!down && q.End!=r.Count-1)) return false;
        const int count=q.End*Q::Subdivisions;
        const double end=Coast::Mix(r.Path[q.End-1].Along,r.Path[q.End].Along,1.-1./Q::Subdivisions);
        q.Supply.reserve(count);
        int cell=1,prior=0;
        for (int k=0;k<count;++k)
        {
            const int i=k/Q::Subdivisions;
            const double t=double(k%Q::Subdivisions)/Q::Subdivisions;
            const double x=Coast::Mix(r.Path[i].Along,r.Path[i+1].Along,t)/end*path.Points[basin.Count-1].DistanceM;
            while (cell+1<basin.Count && x>path.Points[cell].DistanceM)
            {
                prior+=basin.Cells[cell]+(down && cell==1?basin.Cells[0]:0);
                ++cell;
            }
            const double lo=path.Points[cell-1].DistanceM,hi=path.Points[cell].DistanceM;
            const int pickup=basin.Cells[cell]+(down && cell==1?basin.Cells[0]:0);
            const double cells=prior+pickup*std::clamp((x-lo)/(hi-lo),0.,1.);
            const double nominal=spring+cells*(Step*Step*.000012);
            const auto section=Q::Sample(w.Field,r,ground,i,t);
            if (!(section.Raw>0. && section.Area>.001 && nominal>0.)) return false;
            const double capacity=std::min(.85,q.VelocityUnit*.72*section.Flow(32.));
            if (!(capacity>0.)) return false;
            knot.Scale=std::min(knot.Scale,capacity/nominal);
            q.Supply.push_back(nominal);
        }
        return true;
    };
    if (!targets(fit.Upper,n.Upper,.35*n.Upper.Local.Cells[0]/heads,false) ||
        !targets(fit.Branch,n.Branch,.35*n.Branch.Local.Cells[0]/heads,false) ||
        !targets(fit.Lower,n.Lower,fit.Upper.Budget.Supply.back()+fit.Branch.Budget.Supply.back(),true)) return false;
    for (auto* c:{&fit.Upper,&fit.Branch,&fit.Lower})
    {
        auto& q=c->Budget;
        for (int k=0;k<int(q.Supply.size());++k)
        {
            q.Supply[k]*=knot.Scale;
            if (c==&fit.Lower && !k) q.Supply[k]=fit.Upper.Budget.Rate+fit.Branch.Budget.Rate;
            const auto section=Q::Sample(w.Field,c->River,ground,k/Q::Subdivisions,double(k%Q::Subdivisions)/Q::Subdivisions);
            q.Gains[k]=section.Fit(q.Supply[k]/q.VelocityUnit);
            const double error=std::abs(section.Flow(q.Gains[k])*q.VelocityUnit-q.Supply[k]);
            if (!(error<.0001 && q.Gains[k]>0. && q.Supply[k]>0.)) return false;
            knot.MaxResidualM3s=std::max(knot.MaxResidualM3s,error);
        }
        q.Spring=q.Supply.front();
        q.Rate=q.Supply.back();
    }
    knot.UpperM3s=fit.Upper.Budget.Rate;
    knot.BranchM3s=fit.Branch.Budget.Rate;
    knot.MergedM3s=fit.Lower.Budget.Spring;
    knot.OutletM3s=fit.Lower.Budget.Rate;
    return knot.MergedM3s==knot.UpperM3s+knot.BranchM3s && knot.OutletM3s>knot.MergedM3s;
}
}

struct Rates
{
    double UpperM3s,BranchM3s,MergedM3s,OutletM3s;
    double UpperPortM3s,BranchPortM3s,InteriorPickupM3s,LowerPortM3s;
};

// A common wetness integral across the network. The downstream knot
// receives one summed target, never an additional local spring.
inline std::optional<Rates> AtWetness(const Fitted& f,double wet)
{
    const auto& j=f.Join;
    if (!(wet>=0. && wet<=1. && j.Scale>0. && j.OutletM3s>j.MergedM3s)) return {};
    const double scale=Coast::Supply(wet);
    const double a=j.UpperM3s*scale,b=j.BranchM3s*scale;
    const double u=f.Upper.Boundary.TargetM3s*scale,v=f.Branch.Boundary.TargetM3s*scale;
    const double out=f.Lower.Boundary.TargetM3s*scale;
    return Rates{a,b,a+b,j.OutletM3s*scale,u,v,std::max(0.,out-(u+v)),out};
}

struct Ground
{
    double BedM,Gravel,Wet;
    bool Mixing;
};

// Sample ONCE per canonical 25 cm bed vertex, before float packing,
// using the same parent triangle for every leg. This is the ground
// envelope and BankUV only. Mixing requires a single Core water patch.
// Never infer storage, a second velocity, or a second physical floor.
inline std::optional<Ground> Cut(const Network& n,const Fitted& f,double x,double y)
{
    const auto& w=n.Terrain;
    if (!n.Valid() || w.Field.Radius!=Half || w.Field.Relief!=84. || w.Field.Seed!=f.Seed ||
        w.Digest!=f.Digest || n.Join!=f.Join.Index ||
        !(std::abs(x)<=Half && std::abs(y)<=Half)) return {};
    // At the stretched outer ring use the canonical grid border.
    if (std::max(std::abs(x),std::abs(y))>=Half-Step)
        return Ground{w.At(x,y)->ElevationM,0.,0.,false};
    const double z=Merge::Parent(w,x,y);
    Ground g{z,0.,0.,std::hypot(x-f.Join.X,y-f.Join.Y)<=Merge::CollarM};
    for (const auto* r:{&f.Upper.River,&f.Branch.River,&f.Lower.River})
    {
        const auto p=r->Vertex(w.Field,x,y,z);
        g.BedM=std::min(g.BedM,p.Bed);
        g.Gravel=std::max(g.Gravel,p.Gravel);
        g.Wet=std::max(g.Wet,p.Wet);
    }
    return g;
}

namespace Merge
{
// Each boundary is a full cross-section of the unmodified signed fit.
// Trim the three water strips HERE. Inside these cuts only Core's one
// confluence patch may resolve stage, storage and current. Lateral supply
// from all three stubs is included once in the outgoing port target.
inline bool SetBoundary(const Network& n,Fitted& f,Channel& c,bool lower)
{
    using Q=Coast::Discharge;
    const auto& w=n.Terrain;
    const auto& r=c.River;
    const auto& q=c.Budget;
    auto& port=c.Boundary;
    if (r.Divisions!=16 || r.Pitch!=.25) return false;
    // Start at the knot and move outward. Require all subsequent
    // stations to stay out of the 15 m interior (no hairpin re-entry).
    for (int k=0;k<int(q.Supply.size());++k)
    {
        const int station=lower?k:int(q.Supply.size())-1-k;
        const int i=station/Q::Subdivisions;
        const double t=double(station%Q::Subdivisions)/Q::Subdivisions;
        const auto& a=r.Path[i];
        const auto& b=r.Path[i+1];
        const double x=Coast::Mix(a.X,b.X,t),y=Coast::Mix(a.Y,b.Y,t);
        const double d=std::hypot(x-f.Join.X,y-f.Join.Y);
        if (d<InteriorM)
        {
            if (port.Station>=0) return false;
            continue;
        }
        if (port.Station>=0) continue;
        const double half=Coast::Mix(r.Width[i],r.Width[i+1],t)+.1;
        if (d+half+.36>CollarM) return false;
        const double u=(b.X-a.X)/(b.Along-a.Along),v=(b.Y-a.Y)/(b.Along-a.Along);
        Q::Section actual;
        for (int j=0;j<Q::Strips;++j)
        {
            const double pitch=2.*half/Q::Strips;
            const double off=(j+.5)*pitch-half;
            const double px=x-v*off,py=y+u*off;
            const auto g=Cut(n,f,px,py);
            const auto p=r.Vertex(w.Field,px,py,Parent(w,px,py));
            if (!g || std::abs(g->BedM-p.Bed)>1.e-7) return false;
            actual.Add(pitch*p.Depth,u*p.VX+v*p.VY,u*p.VY-v*p.VX);
        }
        const double error=std::abs(actual.Flow(q.Gains[station])*q.VelocityUnit-q.Supply[station]);
        if (!(error<.0001)) return false;
        port={station,x,y,u,v,half,q.Supply[station],error};
    }
    return port.Station>=0;
}
}

// Resolve returns optional<vector<ChannelRock>> from the actual supported
// sites of this exact pre-tail geometry. Missing data or a failed signed
// fit rejects all three. Never retry a blocked course without obstacles.
template<class Resolve>
inline std::unique_ptr<const Fitted> Fit(const Network& n,const Resolve& resolve)
{
    if (!Merge::Verified(n)) return {};
    auto out=std::make_unique<Fitted>();
    const auto& w=n.Terrain;
    out->Seed=w.Field.Seed;
    out->Digest=w.Digest;
    const auto z=[&](int k){return w.HeightCm(k);};
    out->Upper.River.Build(w.Field,n.Upper.Line,z,true,true,true);
    out->Branch.River.Build(w.Field,n.Branch.Line,z,true,true,true);
    out->Lower.River.Build(w.Field,n.Lower.Line,z,true,true,true);
    if (!Merge::Align(*out,n) || !Merge::Separated(*out)) return {};
    const auto bind=[&](Channel& c,Leg leg){
        auto found=resolve(leg,std::as_const(c.River));
        if (!found || found->size()>128) return false;
        for (size_t i=0;i<found->size();++i)
        {
            const auto& rock=(*found)[i];
            if (!(std::abs(rock.X)<=Half && std::abs(rock.Y)<=Half && std::abs(rock.Top)<1000. &&
                rock.A>=.12 && rock.B>=.12 && std::abs(std::hypot(rock.U,rock.V)-1.)<1.e-6 &&
                std::hypot(rock.X-out->Join.X,rock.Y-out->Join.Y)>
                    Merge::CollarM+3.6*std::max(rock.A,rock.B))) return false;
            const auto same=[&](const Coast::ChannelRock& p){return p.X==rock.X && p.Y==rock.Y;};
            if (std::any_of(found->begin(),found->begin()+i,same)) return false;
            for (const auto* other:{&out->Upper,&out->Branch,&out->Lower})
                if (std::any_of(other->Obstacles.begin(),other->Obstacles.end(),same)) return false;
        }
        c.Obstacles=std::move(*found);
        c.River.Rocks=c.Obstacles;
        return true;
    };
    if (!bind(out->Upper,Leg::Upper) || !bind(out->Branch,Leg::Branch) ||
        !bind(out->Lower,Leg::Lower) || !Merge::Supply(n,*out)) return {};
    if (!Merge::SetBoundary(n,*out,out->Upper,false) || !Merge::SetBoundary(n,*out,out->Branch,false) ||
        !Merge::SetBoundary(n,*out,out->Lower,true) ||
        !(out->Lower.Boundary.TargetM3s>=out->Upper.Boundary.TargetM3s+out->Branch.Boundary.TargetM3s))
        return {};
    return out;
}
}
