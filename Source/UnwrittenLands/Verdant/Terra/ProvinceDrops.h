#pragma once
#include "ProvinceEstuary.h"

namespace Terra::Province::Detail
{
// Regrade the existing surveyed centreline before sampling a single cell.
// Keep the last join, every station address and the outlet datum fixed.
// Tail is upstream of the first join on the main and of each branch end.
inline bool Headwaters(Network& water,const Relief& land)
{
    using Coast::Ramp;
    if (water.FallsRevision || !water.Form.Revision) return false;
    for (int r=0;r<3;++r)
    {
        auto& path=water.Line[r];
        const int limit=r?int(path.size())-1:water.Join[1];
        if (limit<10) return false;
        const double reach=path[limit].AlongM;
        const auto after=[&](double m){
            return int(std::lower_bound(path.begin(),path.begin()+limit,m,
                [](const Station& p,double v){return p.AlongM<v;})-path.begin());};
        const auto rock=[&](const Station& p,double& hard){
            double flake,grit,roll;
            return land.Rock(p.X,p.Y,land.Map.Coast(p.X,p.Y),hard,flake,grit,roll);};
        // Prefer a resistant, naturally falling spur with straight
        // shoulders. Rank in integers and retain the earlier station on ties.
        int top=-1,best=-1000000;
        double stone=0.;
        for (int i=3;i+4<limit;++i)
        {
            const auto& p=path[i];
            const auto& q=path[i+1];
            const double run=q.AlongM-p.AlongM;
            if (p.AlongM<std::max(84.,.20*reach) || q.AlongM>reach-104. ||
                run<2.05 || run>3.85 || land.Map.Coast(p.X,p.Y)<86. ||
                std::hypot(p.X-land.Map.Start.X,p.Y-land.Map.Start.Y)<108.) continue;
            const auto& a=path[i-3];
            const auto& b=path[i+4];
            const double alignment=((b.X-a.X)*(q.X-p.X)+(b.Y-a.Y)*(q.Y-p.Y))/
                                   ((b.AlongM-a.AlongM)*run);
            if (alignment<.964) continue;
            double hard,inlet,downstream;
            const double z=rock(p,hard);
            const double fall=(rock(a,inlet)-rock(b,downstream))/(b.AlongM-a.AlongM);
            const double drop=std::clamp(fall,-.4,1.);
            const double buttress=Ramp(0.,24.,z-p.StageM);
            const int score=int(std::round(10000.*(.8*hard+.16*inlet+.04*downstream+.57*drop+.33*buttress+1.7*(alignment-1.))));
            if (score>best) {top=i;stone=hard;best=score;}
        }
        if (top<0) return false;
        const int foot=top+1;
        const int pool=after(path[foot].AlongM+3.8+2.6*stone);
        if (pool>=limit) return false;
        const int tail=after(path[pool].AlongM+12.+9.*stone);
        const double lift=std::round(1000.*((r?4.1:5.4)+4.8*stone))*.001;
        const int centre=after(6.+4.*stone);
        if (centre<=0 || centre>=top) return false;
        const int exit=after(path[centre].AlongM+13.+4.*stone);
        if (tail>=limit || exit>=top || path[tail].AlongM>reach-56.) return false;
        water.Drops[r]={top,foot,pool,tail,lift};
        water.Springs[r]={centre,exit};

        // A shallow, gently draining bowl expands from the spring vent,
        // necks down to the old grade, then runs over the resistant lip.
        const double outlet=path[exit].StageM;
        const double head=path[centre].AlongM,end=path[exit].AlongM;
        const double lip=path[top].AlongM,base=path[foot].AlongM;
        const double deep=path[pool].AlongM,finish=path[tail].AlongM;
        const double yaw=land.F.Noise(path[pool].X,path[pool].Y,32.,2844);
        const double drift=land.F.Noise(path[centre].X,path[centre].Y,26.,2845);
        for (int i=0;i<tail;++i)
        {
            auto& p=path[i];
            const double s=p.AlongM;
            double skew=0.;
            if (i<exit)
            {
                const double bowl=Ramp(0.,head,s)*(1.-Ramp(head,end,s));
                const double width=(3.2+2.7*(1.-stone))*bowl;
                p.StageM=outlet+.006*(end-s);
                p.HalfWidthM+=width;
                p.DepthM+=(.85+.62*(1.-stone))*bowl;
                skew=.32*width*drift;
            }
            if (i<=top)
            {
                const double throat=Ramp(lip-13.,lip,s);
                p.StageM+=lift;
                p.HalfWidthM=Coast::Mix(p.HalfWidthM,std::max(1.95,.82*p.HalfWidthM),throat);
                p.DepthM=Coast::Mix(p.DepthM,.78,throat);
            }
            else
            {
                const double scour=(.61+.39*Ramp(base,deep,s))*(1.-Ramp(deep,finish,s));
                const double width=(1.45+.21*lift)*scour;
                p.HalfWidthM+=width;
                p.DepthM+=(1.34+.22*lift)*scour;
                skew=.37*width*yaw;
            }
            p.LeftM=p.HalfWidthM+skew;
            p.RightM=p.HalfWidthM-skew;
        }
        for (int i=1;i<=limit;++i)
            if (!(path[i-1].StageM>path[i].StageM && path[i].DepthM>0. &&
                  path[i].LeftM>0. && path[i].RightM>0.)) return false;
    }
    water.FallsRevision=1;
    return true;
}
}
