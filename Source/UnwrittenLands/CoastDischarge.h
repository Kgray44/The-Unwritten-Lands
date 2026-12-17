#pragma once
#include "CoastRill.h"
#include <vector>

namespace Coast
{
// Steady freshwater discharge, in cubic metres per second. Fit the
// depth-weighted signed flux, so the jet pays for water returning in
// eddies. Keep directions, the bank boundary and the vertex encoding.
struct Discharge
{
    static constexpr int Subdivisions=5, Strips=48;
    static constexpr double Cap=1.975;
    std::array<double,BendCapacity*Subdivisions> Gains{};
    double Rate=0.;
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
    void Build(const Field& field,const Rill& river,const Ground& ground)
    {
        // Stop the budget before the tidal overlap. A receding wave can
        // change storage there even while the feeder stream is steady.
        End=0;
        Rate=.85;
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
                if (!(s.Raw>0. && s.Area>.001)) { End=0; Rate=0.; return; }
                Rate=std::min(Rate,.84*s.Flow(32.));
                profiles.push_back({s.Raw,s.Peak});
            }
            ++End;
        }
        if (!End || !(Rate>0.)) { End=0; Rate=0.; return; }
        for (int i=0;i<End;++i)
            for (int j=0;j<Subdivisions;++j)
            {
                const int k=i*Subdivisions+j;
                const double gain=Rate/profiles[k].Raw;
                Gains[k]=gain*profiles[k].Peak<=Cap ? gain :
                    Sample(field,river,ground,i,double(j)/Subdivisions).Fit(Rate);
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
        const double scale=std::min(gain,Cap/std::max(1.e-9,speed));
        v.VX*=scale;
        v.VY*=scale;
        return scale;
    }
};
}
