#pragma once
#include "CoastRill.h"
#include <vector>

namespace Coast
{
// Steady freshwater discharge, in cubic metres per second. Fit the
// depth-weighted signed flux, so the jet pays for water returning in
// eddies. Keep directions, the bank boundary and the vertex encoding.
struct Catchment
{
    // Each dry vertex represents one grid cell. Walk uphill only from
    // traced channel cells and admit a neighbour only when its steepest
    // descending edge drains here. Sinks and other watersheds contribute
    // nothing. Match TraceCreek's diagonal split and tie order.
    std::array<int,CreekRoute::Capacity> Cells{};
    int Count=0,Total=0;
    template<class HeightCm>
    void Gather(const CreekRoute& route,const HeightCm& height)
    {
        Cells.fill(0);
        Total=0;
        Count=std::max(0,route.Count-1); // omit the submerged outlet
        if (!Count) return;
        constexpr int N=257;
        std::vector<unsigned char> reach(N*N);
        std::vector<int> queue;
        for (int j=0;j<Count;++j)
        {
            const int k=route.Points[j].Index;
            reach[k]=static_cast<unsigned char>(j+1);
            queue.push_back(k);
        }
        constexpr int edges[]={-1,1,-N,N,1-N,N-1,N+1,-N-1};
        for (size_t n=0;n<queue.size();++n)
        {
            const int k=queue[n];
            ++Cells[reach[k]-1];
            for (int d:edges)
            {
                const int p=k+d;
                if (p%N<=0 || p%N>=N-1 || p/N<=0 || p/N>=N-1 || reach[p]) continue;
                const double top=height(p);
                if (top<=height(k)) continue;
                int to=p;
                double best=0.;
                for (int e:edges)
                {
                    const double z=height(p+e);
                    if (std::abs(e)==N+1)
                    {
                        const int side=e>0?1:-1;
                        const double mid=.5*(height(p+side)+height(p+side*N));
                        if (!(z>0. && z<mid && mid<top)) continue;
                    }
                    const double fall=(top-z)/(std::abs(e)==N || std::abs(e)==1 ? 1. : std::sqrt(2.));
                    if (fall>best) { best=fall; to=p+e; }
                }
                if (to==k) {reach[p]=reach[k];queue.push_back(p);}
            }
        }
        Total=int(queue.size());
    }
};

// Spring plus a steady lateral contribution per square metre of
// connected ground. A common capacity factor keeps every reach feasible.
// The existing wetness integral modulates the resulting base flow.
struct Discharge
{
    static constexpr int Subdivisions=5, Strips=48;
    static constexpr double Cap=1.975;
    // Keep the signed vertex range. One velocity unit drives the physical
    // grid, material advection, foam, obstacle impulses and outlet supply.
    double VelocityUnit=1.;
    std::array<double,BendCapacity*Subdivisions> Gains{};
    double Rate=0., Spring=0., AreaM2=0.;
    std::vector<double> Supply;
    double Target(double station) const
    {
        if (Supply.empty()) return Rate;
        const double f=std::clamp(station*Subdivisions,0.,double(Supply.size()-1));
        const int i=int(f);
        return Mix(Supply[i],Supply[std::min(i+1,int(Supply.size())-1)],f-i);
    }
    int End=0;

    struct Lane { double Flux, Limit; };
    struct Section
    {
        std::array<Lane,Strips> Lanes{};
        int Count=0;
        double Area=0., Raw=0., Peak=0.;
        void Add(double area,double along,double across)
        {
            if (!(area>0.)) return;
            Area+=area;
            const double speed=std::hypot(along,across);
            if (speed<1.e-8) return;
            const double flux=area*along;
            Lanes[Count++]={flux,Cap/speed};
            Peak=std::max(Peak,speed);
            Raw+=flux;
        }
        double Flow(double gain) const
        {
            double sum=0.;
            for (int i=0;i<Count;++i)
                sum+=Lanes[i].Flux*std::min(gain,Lanes[i].Limit);
            return sum;
        }
        double Fit(double target) const
        {
            if (!(Raw>0.)) return 0.;
            const double simple=target/Raw;
            if (simple*Peak<=Cap) return simple;
            double low=0.,high=32.;
            for (int pass=0;pass<19;++pass)
            {
                const double mid=(low+high)*.5;
                if (Flow(mid)<target) low=mid; else high=mid;
            }
            return (low+high)*.5;
        }
    };

    template<class Ground>
    static Section Sample(const Field& field,const Rill& river,const Ground& ground,int i,double t)
    {
        const auto& a=river.Path[i];
        const auto& b=river.Path[i+1];
        const double length=b.Along-a.Along;
        const double dx=(b.X-a.X)/length,dy=(b.Y-a.Y)/length;
        const double x=Mix(a.X,b.X,t),y=Mix(a.Y,b.Y,t);
        const double half=Mix(river.Width[i],river.Width[i+1],t)+.1;
        const double pitch=2.*half/Strips;
        Section s;
        for (int j=0;j<Strips;++j)
        {
            const double off=(j+.5)*pitch-half;
            const double u=x-dy*off,v=y+dx*off;
            const auto p=river.Vertex(field,u,v,ground(u,v),std::max(1,i-3),i+5);
            s.Add(pitch*p.Depth,dx*p.VX+dy*p.VY,dx*p.VY-dy*p.VX);
        }
        return s;
    }

    template<class Ground>
    void Build(const Field& field,const Rill& river,const Ground& ground,bool rapids=false, const CreekRoute* route=nullptr,const Catchment* basin=nullptr)
    {
        // Stop the budget before the tidal overlap. A receding wave can
        // change storage there even while the feeder stream is steady.
        End=0;
        VelocityUnit=1.;
        Supply.clear();
        Spring=AreaM2=0.;
        Rate=.85;
        const bool drains=rapids && basin && route && basin->Count>1 && basin->Count==route->Count-1;
        if (drains) AreaM2=river.Cell*river.Cell*basin->Total;
        // Provisional spring flow and specific yield in m3/s and m/s.
        // The spring's own subcatchment is already in the headwater flow.
        const double lateral=river.Cell*river.Cell*.000012;
        double flow=.35;
        int reach=1;
        double factor=1.;
        double length=0.;
        for (int i=0;i+1<river.Count && river.Path[i+1].Z>.75;++i)
            length=Mix(river.Path[i].Along,river.Path[i+1].Along,1.-1./Subdivisions);
        // Uncapped profiles are linear. Retain two scalars per station
        // until the bottleneck is known, then revisit only saturated lanes.
        struct Profile { double Raw,Peak; };
        std::vector<Profile> profiles;
        profiles.reserve(std::max(0,river.Count-1)*Subdivisions);
        for (int i=0;i+1<river.Count && river.Path[i+1].Z>.75;++i)
        {
            for (int j=0;j<Subdivisions;++j)
            {
                const auto s=Sample(field,river,ground,i,double(j)/Subdivisions);
                if (!(s.Raw>0. && s.Area>.001)) { End=0; Rate=0.; Supply.clear(); return; }
                // Leave room for the centre of a steep jet to accelerate
                // before the signed material channels reach their limits.
                const double available=(rapids?.72:.84)*s.Flow(32.);
                if (drains)
                {
                    const double along=Mix(river.Path[i].Along,river.Path[i+1].Along,double(j)/Subdivisions);
                    const double x=along/length*route->Points[basin->Count-1].DistanceM;
                    while (reach+1<basin->Count && x>route->Points[reach].DistanceM)
                        flow+=lateral*basin->Cells[reach++];
                    // Spread each subcatchment across its receiving segment.
                    const double a=route->Points[reach-1].DistanceM,b=route->Points[reach].DistanceM;
                    const double q=flow+lateral*basin->Cells[reach]*std::clamp((x-a)/(b-a),0.,1.);
                    Supply.push_back(q);
                    factor=std::min(factor,std::min(.85,1.8*available)/q);
                }
                else Rate=std::min(Rate,available);
                profiles.push_back({s.Raw,s.Peak});
            }
            ++End;
        }
        if (!End || !(Rate>0.) || !(factor>0.)) { End=0; Rate=0.; Supply.clear(); return; }
        if (drains)
        {
            VelocityUnit=1.8;
            for (auto& q:Supply) q*=factor;
            Rate=Supply.back();
            Spring=Supply.front();
        }
        for (int i=0;i<End;++i)
            for (int j=0;j<Subdivisions;++j)
            {
                const int k=i*Subdivisions+j;
                const double target=drains ? Supply[k]/VelocityUnit : Rate;
                const double gain=target/profiles[k].Raw;
                Gains[k]=gain*profiles[k].Peak<=Cap ? gain :
                    Sample(field,river,ground,i,double(j)/Subdivisions).Fit(target);
            }
        if (rapids && !drains)
        {
            VelocityUnit=std::min(1.8,.85/Rate);
            Rate*=VelocityUnit;
        }
    }

    double Apply(const Rill& river,RillVertex& v,int first,int last) const
    {
        if (!End || v.Depth<=0.) return 1.;
        int i=first-1;
        while (i+1<last && river.Path[i+1].Along<v.Along) ++i;
        const auto& a=river.Path[i];
        const auto& b=river.Path[i+1];
        const double t=std::clamp((v.Along-a.Along)/(b.Along-a.Along),0.,1.);
        const double f=std::min(double(End*Subdivisions-1),(i+t)*Subdivisions);
        const int k=int(f);
        const double gain=Mix(Gains[k],Gains[std::min(k+1,End*Subdivisions-1)],f-k);
        const double speed=std::hypot(v.VX,v.VY);
        const double scale=VelocityUnit*std::min(gain,Cap/std::max(1.e-9,speed));
        v.VX*=scale;
        v.VY*=scale;
        return scale;
    }
};
}
