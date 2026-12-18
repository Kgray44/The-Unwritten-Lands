#pragma once
#include "CoastCreek.h"
#include "CoastLandform.h"
#include "CoastDrainage.h"
#include "CoastCurrent.h"
#include "CoastObstacle.h"
#include "Performance/Reach/Terms.h"
#include <span>

namespace Coast
{
// Reuse a (d+1)^2 scratch grid across patches. Each row supplies the top
// edge of the next. First visits stay in the original corner order, so a
// shared vertex always samples the same reach as the full lattice walk.
template<class RangeType,class EmitNode,class EmitFace>
inline void RillPatch(int x,int y,int d,int* ids,const RangeType& range,
                      const EmitNode& node,const EmitFace& face)
{
    const int stride=d+1;
    for (int j=0;j<d;++j)
    for (int i=0;i<d;++i)
    {
        const int u=x*d+i,v=y*d+j;
        const int a=j*stride+i,b=a+1,c=a+stride,e=c+1;
        if (!i && !j) ids[a]=node(u,v,range,true);
        if (!j) ids[b]=node(u+1,v,range,true);
        if (!i) ids[c]=node(u,v+1,range,true);
        ids[e]=node(u+1,v+1,range,i+1==d || j+1==d);
        face(ids[a],ids[c],ids[b]);
        face(ids[b],ids[c],ids[e]);
    }
}

// The subdivision divides each original collision triangle exactly. Only
// cells touching a reach are visited, even on a two-kilometre island.
// Metres throughout, except for the input height sampler in centimetres.
struct RillVertex
{
    double Depth=-.06, Along=0., Cross=0., VX=0., VY=0., Bed=0., Gravel=0., Wet=0., Eddy=0.;
    double Impact=0.;
};
struct Rill
{
    std::array<RillPoint,BendCapacity> Path{};
    std::array<double,BendCapacity> Width{},Turn{},Stone{},Apron{};
    std::array<double,BendCapacity> HalfTurnTangent{},FlowFocus{};
    std::span<const ChannelRock> Rocks{};
    bool Shelves=false, SmoothBed=false;
    int Count=0;
    double Cell=0., Pitch=0.;
    int Divisions=0;
    static constexpr double MaxWidth=3.85; // half width
    static constexpr double MaxDepth=.64;
    static constexpr double Margin=MaxWidth+3.8;

    template<class HeightCm>
    void Build(const Field& field, const CreekRoute& route, const HeightCm& height,bool shelves=false,
               bool drain=false,bool smoothBed=false)
    {
        Shelves=shelves;
        SmoothBed=smoothBed;
        Rocks={};
        Count=0;
        if (route.Count<2 || route.Count>CreekRoute::Capacity ||
            !(field.Radius>=256. && field.Radius<=1024.)) return;
        Cell=field.Radius/128.;
        Divisions=int(std::ceil(Cell/.255));
        Pitch=Cell/Divisions;
        std::array<RillPoint,CreekRoute::Capacity> source{};
        for (int i=0; i<route.Count; ++i)
        {
            const CreekPoint& point=route.Points[i];
            int k=point.Index;
            RillPoint p{(k%257-128)*Cell,(k/257-128)*Cell,height(k)*.01,point.DistanceM};
            if (i)
            {
                const auto& a=source[i-1];
                p.X=Mix(a.X,p.X,point.Fraction);
                p.Y=Mix(a.Y,p.Y,point.Fraction);
                p.Z=Mix(a.Z,p.Z,point.Fraction);
                if (!(p.Z<a.Z && p.Along>a.Along)) return;
                // Keep the dry arrival and deep-water recovery area intact.
                const double length=p.Along-a.Along;
                const double dx=(p.X-a.X)/length,dy=(p.Y-a.Y)/length;
                const double at=std::clamp(-a.X*dx-a.Y*dy,0.,length);
                if (std::hypot(a.X+at*dx,a.Y+at*dy)<6.+MaxWidth) return;
            }
            source[i]=p;
        }
        auto ground=[&](double x,double y)
        {
            const double i=x/Cell,j=y/Cell;
            const int X=int(std::floor(i)),Y=int(std::floor(j)),k=(Y+128)*257+128+X;
            const double u=i-X,v=j-Y;
            return .01*(u+v<=1. ? height(k)*(1.-u-v)+u*height(k+1)+v*height(k+257)
                : height(k+258)*(u+v-1.)+(1.-v)*height(k+1)+(1.-u)*height(k+257));
        };
        if (drain)
            Count=FitCourse(field,source.data(),route.Count,Path.data(),
                [&](const RillPoint* line,double* offsets,int n){ return Bends::Drain(line,offsets,n,ground); });
        else
            Count=BendCourse(field,source.data(),route.Count,Path.data());
        if (Count<2) { Count=0; return; }
        for (int i=0;i<Count;++i)
        {
            const auto& p=Path[i];
            const auto& a=Path[std::max(0,i-1)];
            const auto& b=Path[std::min(Count-1,i+1)];
            const double grade=(a.Z-b.Z)/(b.Along-a.Along);
            const double reach=p.Along/Path[Count-1].Along;
            // Use the same fracture beds, vegetation moisture and cove
            // exposure as the surrounding island. Size grows downstream.
            const double u=p.X*512./field.Radius,v=p.Y*512./field.Radius;
            const auto outcrop=LandformV3::ExposureAt(field,u,v);
            const double moisture=field.Noise(p.X,p.Y,52.,12);
            const double hardness=field.Noise(u,v,97.,142);
            const double load=Ramp(.08,.98,reach)*(.72+.35*Ramp(85.,340.,Path[Count-1].Along));
            const double energy=Ramp(.012,.117,grade);
            const double open=Ramp(-.65,.64,field.Noise(p.X,p.Y,19.,197));
            Width[i]=std::clamp(.87+load*(.88+1.47*open)+.19*moisture-.29*energy
                +.37*field.Noise(p.X,p.Y,6.4,179)+.15*field.Noise(p.X,p.Y,2.3,180),.72,MaxWidth-.09);
            Stone[i]=Ramp(.06,.92,.32*hardness+.35*outcrop.Rock-.26*moisture+
                .41*energy+.66*load+.38*field.Noise(p.X,p.Y,9.,202));
            Apron[i]=.28+Stone[i]*(.64+.53*Width[i])+.36*load;
            // Leave the dry recovery circle and an interpolation margin.
            const double room=std::hypot(p.X,p.Y)-7.2;
            Width[i]=std::min(Width[i],room-1.42);
            Apron[i]=std::min(Apron[i],std::min(3.,room-Width[i]-.72));
            if (!i || i==Count-1)
            {
                Turn[i]=HalfTurnTangent[i]=0.;
                continue;
            }
            const double x=p.X-a.X,y=p.Y-a.Y,ux=b.X-p.X,uy=b.Y-p.Y;
            Turn[i]=std::clamp(2.*std::atan2(x*uy-y*ux,x*ux+y*uy)/(b.Along-a.Along),-.6,.6);
            // tan(theta/2) = sin(theta)/(1+cos(theta)). BendCourse rejects
            // folded reaches, so the incoming and outgoing edges cannot oppose.
            HalfTurnTangent[i]=(x*uy-y*ux)/((p.Along-a.Along)*(b.Along-p.Along)+x*ux+y*uy);
        }
        // Cut below the lower bank, keeping freeboard for a wet-weather
        // rise. Bound the grade in both directions without lifting a point.
        for (int i=0;i<Count;++i)
        {
            auto& p=Path[i];
            const auto& a=Path[std::max(0,i-1)];
            const auto& b=Path[std::min(Count-1,i+1)];
            const double dx=b.X-a.X,dy=b.Y-a.Y,span=std::hypot(dx,dy);
            double low=ground(p.X,p.Y);
            for (int k=-5;k<=5;++k)
            {
                const double offset=(Width[i]+.36)*k/(5.*span);
                low=std::min(low,ground(p.X-offset*dy,p.Y+offset*dx));
            }
            const double drop=.21+.075*Stone[i]+.045*Width[i];
            p.Z=std::max(0.,low-drop*Ramp(0.,.85,low));
            if (i) p.Z=std::min(p.Z,a.Z-std::min(.004*(p.Along-a.Along),.12*a.Z));
        }
        for (int i=Count-2;i>=0;--i)
            Path[i].Z=std::min(Path[i].Z,Path[i+1].Z+.72*(Path[i+1].Along-Path[i].Along));

        // Only drainage-fitted courses receive this redistribution. Use the
        // finished waterline over several edges so one short step cannot
        // produce a stripe across the river. Fade before the tidal overlap.
        for (int i=0;i<Count;++i)
        {
            const auto& a=Path[std::max(0,i-2)];
            const auto& b=Path[std::min(Count-1,i+2)];
            FlowFocus[i]=drain ? Ramp(.75,1.55,Path[i].Z)*CurrentFocus((a.Z-b.Z)/(b.Along-a.Along)) : 0.;
        }
    }

    // Concentrate the fast thread on sustained descents before fitting
    // discharge. The same signed fit still pays for slower banks and eddies.
    void FocusRapids()
    {
        for (int i=0;i<Count;++i)
        {
            const auto& a=Path[std::max(0,i-2)];
            const auto& b=Path[std::min(Count-1,i+2)];
            const double span=b.Along-a.Along;
            if (span>0.)
                FlowFocus[i]+=5.*Ramp(.75,1.55,Path[i].Z)*Ramp(.045,.32,(a.Z-b.Z)/span);
        }
    }

    // Callback accepts integer coordinates in the fine grid. A cell can
    // occur twice around a bend. Callers cache shared corners by coordinate.
    template<class Visit>
    void Cells(const Visit& visit) const
    {
        for (int i=1; i<Count; ++i)
        {
            const auto& a=Path[i-1];
            const auto& b=Path[i];
            int x0=int(std::floor((std::min(a.X,b.X)-Margin)/Pitch));
            int x1=int(std::ceil((std::max(a.X,b.X)+Margin)/Pitch));
            int y0=int(std::floor((std::min(a.Y,b.Y)-Margin)/Pitch));
            int y1=int(std::ceil((std::max(a.Y,b.Y)+Margin)/Pitch));
            for (int y=y0;y<y1;++y)
            for (int x=x0;x<x1;++x) visit(x,y);
        }
    }

    // A completed course can supply one immutable row per segment for
    // the duration of a patch walk. The immediate path remains the control.
    RillVertex Vertex(const Field& field,double x,double y,double floor,int first=1,int last=BendCapacity-1,
                      std::span<const Unwritten::Reach::FTerms> rows={},RockStrike* strike=nullptr) const
    {
        if (strike) *strike={};
        if (Count>1 && rows.size()==size_t(Count-1))
            return Project<true>(field,x,y,floor,first,last,rows.data(),strike);
        return Project<false>(field,x,y,floor,first,last,nullptr,strike);
    }

private:
    template<bool Prepared>
    RillVertex Project(const Field& field,double x,double y,double floor,int first,int last,
                       const Unwritten::Reach::FTerms* rows,RockStrike* strike=nullptr) const
    {
        RillVertex v;
        v.Bed=floor;
        double nearest=Margin*Margin, stage=0., fall=0., turn=0., half=1., expansion=0.;
        double dx=0.,dy=0.,apron=0.,stone=0.;
        int winner=0;
        double alongSegment=0.;
        for (int i=first;i<=std::min(Count-1,last);++i)
        {
            const auto& a=Path[i-1];
            const auto& b=Path[i];
            const double length=Prepared ? rows[i-1].Length : b.Along-a.Along;
            const double tx=Prepared ? rows[i-1].TX : (b.X-a.X)/length;
            const double ty=Prepared ? rows[i-1].TY : (b.Y-a.Y)/length;
            const double px=x-(Prepared ? rows[i-1].X : a.X);
            const double py=y-(Prepared ? rows[i-1].Y : a.Y);
            const double t=std::clamp(px*tx+py*ty,0.,length);
            const double u=px-t*tx,w=py-t*ty;
            const double d=u*u+w*w;
            if (d>=nearest) continue;
            nearest=d;
            dx=tx; dy=ty;
            winner=i;
            alongSegment=t;
            v.Along=a.Along+t;
            v.Cross=w*dx-u*dy;
        }
        if (nearest>=Margin*Margin || x*x+y*y<=36.) return v;
        // Only the closest segment contributes to bed shape and flow.
        {
            const int i=winner;
            const auto& a=Path[i-1];
            const auto& b=Path[i];
            const double length=b.Along-a.Along,t=alongSegment;
            stage=Mix(a.Z,b.Z,t/length);
            fall=Prepared ? rows[i-1].Fall : (a.Z-b.Z)/length;
            turn=Mix(Turn[i-1],Turn[i],t/length);
            half=Mix(Width[i-1],Width[i],t/length);
            apron=Mix(Apron[i-1],Apron[i],t/length);
            stone=Mix(Stone[i-1],Stone[i],t/length);
            expansion=Prepared ? rows[i-1].Expansion : (Width[i]-Width[i-1])/length;
        }
        // Vary the wetted perimeter independently of the broad bends. Scour
        // the outside of a turn and deposit a low bar on the inside.
        half+=.083*field.Noise(x,y,.74,198);
        const double dist=std::sqrt(nearest);
        const double bank=std::max(0.,dist-half);
        const double level=std::min(stage,floor-.035);
        // Beyond the maximum blend width, both bank masks have already
        // reached zero (bar <= 3). The uncut floor still sets dry depth.
        constexpr double MaxBlend=3.69;
        if (bank>=MaxBlend)
        {
            v.Depth=-std::clamp(floor-level,.001,.13);
            return v;
        }
        // Only the wet interior uses the joined velocity frame. Preserve
        // the dry shelf, the bank mask and the original stage everywhere.
        const auto& start=Path[winner-1];
        const auto& finish=Path[winner];
        const double length=finish.Along-start.Along;
        const double localFall=fall;
        double progress=0.;
        if (bank==0.)
        {
            // On an inside bend the nearest reach switches on the angle
            // bisector. Measure progress between those two cuts.
            const double head=std::max(0.,v.Cross*HalfTurnTangent[winner-1]);
            const double tail=std::max(0.,v.Cross*HalfTurnTangent[winner]);
            const double run=length-head-tail;
            progress=run>.01 ? std::clamp((alongSegment-head)/run,0.,1.) : alongSegment/length;
            const double reachDistance=length*std::min(progress,1.-progress);
            const int other=progress<.5 ? winner-1 : winner+1;
            const double blendLength=std::min(.75,.5*length);
            if (reachDistance<blendLength && other>0 && other<Count)
            {
                const auto& from=Path[other-1];
                const auto& to=Path[other];
                const double span=to.Along-from.Along;
                const double weight=.5*(1.-Ramp(0.,blendLength,reachDistance));
                const double ux=Mix(dx,(to.X-from.X)/span,weight);
                const double uy=Mix(dy,(to.Y-from.Y)/span,weight);
                const double norm=std::sqrt(ux*ux+uy*uy);
                if (norm>1.e-5)
                {
                    dx=ux/norm;
                    dy=uy/norm;
                }
                fall=Mix(fall,(from.Z-to.Z)/span,weight);
                expansion=Mix(expansion,(Width[other]-Width[other-1])/span,weight);
            }
        }
        const double edge=dist/half;
        const double inner=std::clamp(turn*v.Cross*3.,-1.,1.);
        const double pool=field.Noise(x,y,4.6,184);
        const double silt=field.Noise(x,y,.48,185);
        const double grit=field.Noise(x,y,.21,186);
        const double d=std::clamp(.245+.063*half+.103*pool-.085*Ramp(.03,.22,SmoothBed ? fall : localFall)
                    -.12*inner+.033*silt+.018*grit,.13,MaxDepth);
        // Incision only. No vertex may be raised above the unmodified
        // triangle, including the shallow low bank of an asymmetric valley.
        const double bar=std::clamp(apron*(1.+.38*inner+.16*pool)+.11*silt,.19,3.);
        const double blend=std::min({MaxBlend,bar+1.36,std::max(.7,std::hypot(x,y)-6.)});
        const double cut=level-d*(1.-std::min(1.,edge*edge));
        const double f=std::clamp(bank/blend,0.,1.);
        const double join=1.-std::pow(1.-f,1.38+.32*(1.-stone)-.24*inner+.07*silt);
        // Cut a low shelf into broad, sheltered gravel bars. Leave the
        // tight outer bends, narrow springs and steep rapids on their original profile.
        v.Bed=f>=1. ? floor : std::min(floor,Mix(cut,floor,join));
        v.Gravel=1.-Ramp(.055*bar,bar,bank);
        if (Shelves && bank>0. && f<1. && bar>.52 && inner>-.89 && fall<.16)
        {
            const double deposit=Ramp(.52,1.81,bar)*Ramp(-.62,.67,inner+.27)
                *(1.-Ramp(.05,.16,fall));
            // The shelf tapers back into the unmodified valley wall.
            // Limit extra incision where the surrounding relief is high.
            const double toe=std::max(0.,v.Bed-level-.04);
            const double barEnd=std::min(blend,bar+.45);
            const double shelf=1.-Ramp(std::min(.44*bar,.6*barEnd),barEnd,bank);
            const double incision=deposit*shelf*(.69*toe/(1.+1.65*toe));
            v.Bed-=incision;
            // Expose the finer mineral layer where the shelf cuts through
            // turf. Break up its edge with the bed's existing sediment fields.
            const double exposure=Ramp(.03,.10,incision)*(.58+.22*silt+.10*grit);
            v.Gravel=Mix(v.Gravel,1.,exposure);
        }
        v.Depth=bank>0. ? -std::clamp(v.Bed-level,.001,.13) : level-v.Bed;
        v.Wet=1.-Ramp(0.,std::min(bar*.75,.31+.13*silt),bank);
        if (v.Depth>0.)
        {
            const double flowHalf=half+(progress-alongSegment/length)*(Width[winner]-Width[winner-1]);
            const double flowTurn=Mix(Turn[winner-1],Turn[winner],progress);
            const double focus=Mix(FlowFocus[winner-1],FlowFocus[winner],progress);
            const auto flow=ChannelFlow(field,Mix(start.Along,finish.Along,progress),std::copysign(dist,v.Cross),
                                        flowHalf,v.Depth,fall,flowTurn,expansion,focus);
            v.VX=dx*flow.Forward-dy*flow.Left;
            v.VY=dy*flow.Forward+dx*flow.Left;
            v.Eddy=flow.Turbulence;
            for (size_t i=0;i<Rocks.size();++i)
                Rocks[i].Divert(x,y,level,v.VX,v.VY,v.Impact,strike,int(i));
        }
        return v;
    }
};

// Barycentric coordinates in the very same diagonal split as the terrain.
// A, B, C are indices in the subdivided lattice, not array offsets.
struct RillTriangle
{
    int X,Y,Step;
    double U,V;
    double At(double a,double b,double c) const { return a+U*(b-a)+V*(c-a); }
};
inline RillTriangle RillFace(double x,double y)
{
    int i=int(std::floor(x)),j=int(std::floor(y));
    double a=x-i,b=y-j;
    if (a+b<=1.) return {i,j,1,a,b};
    return {i+1,j+1,-1,1.-a,1.-b};
}
}
