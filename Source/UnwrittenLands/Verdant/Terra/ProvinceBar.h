#pragma once
#include "ProvinceStreams.h"

namespace Terra::Province::Detail
{
// One optional depositional reach. The chord gives a common normal and
// a strictly increasing longitudinal coordinate. Offsetting along it
// cannot fold either side into itself, even on the curved main course.
inline bool LocateBar(Network& w,const Chart& c,const Grid& land)
{
    if (!w.FallsRevision || !w.Form.Revision || !w.Line[3].empty()) return false;
    const auto& main=w.Line[0];
    const double begin=main[w.Join[2]].AlongM+64.;
    const double end=main[w.Mouth].AlongM-std::max(w.Form.Left.RunM,w.Form.Right.RunM)-52.;
    const double length=79.+24.*Coast::Unit(c.Seed,0,0,2850);
    const double spread=14.6+3.4*Coast::Unit(c.Seed,0,0,2851);
    const double skew=.44*Coast::Unit(c.Seed,0,0,2852)-.22;
    if (!(end-begin>=length)) return false;
    int best=-10000000;
    std::vector<Station> candidate;
    for (int i=w.Join[2]+1;i<w.Mouth;++i)
    {
        const auto& a=main[i];
        if (a.AlongM<begin || a.AlongM+length>end) continue;
        int finish=i+1;
        while (finish<w.Mouth && main[finish].AlongM-a.AlongM<length) ++finish;
        const auto& b=main[finish];
        if (finish>=w.Mouth || b.AlongM>end || b.StageM<3.) continue;
        const double len=b.AlongM-a.AlongM;
        const double dx=b.X-a.X,dy=b.Y-a.Y,run=std::hypot(dx,dy);
        if (run<.970*len) continue;
        for (int hand:{-1,1})
        {
            bool valid=true;
            double cost=0.;
            candidate.clear();
            double prior=-1.;
            for (int j=i;j<=finish;++j)
            {
                const auto& p=main[j];
                const double progress=((p.X-a.X)*dx+(p.Y-a.Y)*dy)/run;
                if (j>i && progress-prior<.78*(p.AlongM-main[j-1].AlongM)) {valid=false;break;}
                prior=progress;
                Station s=p;
                s.AreaM2=0;
                if (j>i && j<finish)
                {
                    const double t=(p.AlongM-a.AlongM)/len;
                    const double offset=hand*spread*4.*t*(1.-t)*(1.+skew*(2.*t-1.));
                    s.X-=dy*offset/run;s.Y+=dx*offset/run;
                    const double side=Coast::Ramp(0.,10.,len*std::min(t,1.-t));
                    const double width=2.02+.58*t+.15*skew;
                    s.HalfWidthM=Coast::Mix(p.HalfWidthM,width,side);
                    const double drift=hand*.31*side*(1.-2.*t);
                    s.LeftM=s.HalfWidthM+drift;
                    s.RightM=s.HalfWidthM-drift;
                    s.DepthM=Coast::Mix(p.DepthM,.87+.18*t,side);
                }
                if (!(Inside(s.X,s.Y) && c.Coast(s.X,s.Y)>80. &&
                      std::hypot(s.X-c.Start.X,s.Y-c.Start.Y)>86.)) {valid=false;break;}
                for (int h=0;h<3;++h)
                {
                    const auto& lip=w.Line[h][w.Drops[h].Upper];
                    if (std::hypot(s.X-lip.X,s.Y-lip.Y)<72.) valid=false;
                }
                const auto& sample=land[Key(int(std::round(s.X)),int(std::round(s.Y)))];
                const double excavation=.001*sample.Mm-s.StageM+s.DepthM;
                cost+=std::max(0.,excavation)+1.25*Unit(sample.Hard);
                if (excavation>9. || sample.To==Sea) {valid=false;break;}
                s.AlongM=candidate.empty()?0.:candidate.back().AlongM+
                    std::hypot(s.X-candidate.back().X,s.Y-candidate.back().Y);
                candidate.push_back(s);
            }
            if (!valid || candidate.size()<4) continue;
            const int score=int(std::round(10000.*(8.*(run/len-1.)-cost/double(candidate.size()))));
            if (score>best)
            {
                best=score;w.Line[3]=candidate;
                w.Bar={i,finish,hand};
            }
        }
    }
    if (w.Line[3].empty()) return false;
    const int first=int(w.Segments.size());
    w.Append(3);
    w.Index(first);
    return true;
}

// Lower the floodplain only after the control bake's two drainage passes.
// Preserve the complete main thalweg stencil and all three source bowls.
// Grade both banks into the existing floor. Leave a low, coarse armoured
// lens in the interchannel zone, paying for its cover from the cut.
inline bool InciseBar(Network& w,const Chart& c,Grid& g)
{
    if (!LocateBar(w,c,g)) return false;
    int x0=Half,x1=-Half,y0=Half,y1=-Half;
    for (const auto& s:w.Line[3])
    {
        x0=std::min(x0,int(std::floor(s.X))-22);x1=std::max(x1,int(std::ceil(s.X))+22);
        y0=std::min(y0,int(std::floor(s.Y))-22);y1=std::max(y1,int(std::ceil(s.Y))+22);
    }
    if (x0<=-Half || y0<=-Half || x1>=Half || y1>=Half) return false;
    const Coast::Field noise{c.Seed,Half,175.};
    auto& form=w.Bar;
    int newWet=0,gravel=0;
    for (int y=y0;y<=y1;++y)
    for (int x=x0;x<=x1;++x)
    {
        const auto all=w.Project(x,y);
        const auto& m=all.Arms[0];const auto& s=all.Arms[3];
        if (s.Reach!=3 || s.Bank()>=15. || m.Distance<=1.5) continue;
        if (m.Reach!=0 || all.Arms[1].Distance<32. || all.Arms[2].Distance<32.) return false;
        auto& p=g[Key(x,y)];
        if (p.To==Sea || p.CoastDm<=200) return false;
        const double old=.001*p.Mm;
        const double bank=s.Bank();
        const double rock=noise.Noise(x,y,4.8,2854);
        const double ripple=noise.Noise(x,y,13.,2855);
        double z=old,layer=0.;
        if (bank<0.)
        {
            const double t=std::clamp(s.Distance/s.Radius,0.,1.);
            z=s.Stage-s.Depth*(1.-t*t)*(1.+.12*rock*t);
            if (bank<=-.28 && p.To!=Channel) {p.To=Channel;++newWet;}
        }
        else
        {
            const double edge=Coast::Ramp(0.,3.4,bank);
            const double outer=s.Stage+.16*bank+(.46+.18*ripple+.08*rock)*edge;
            z=Coast::Mix(outer,old,Coast::Ramp(3.8,14.8,bank));
            if (form.Hand*m.Side>0. && form.Hand*s.Side<0. && m.Bank()>0.)
            {
                const double inset=std::min(m.Bank(),bank);
                const double head=Coast::Ramp(0.,2.7,inset);
                const double lens=Coast::Ramp(0.,2.,m.Bank())*(1.-Coast::Ramp(10.,15.,bank));
                const double crest=std::max(m.Stage,s.Stage)+.075*inset+head*(.43+.19*ripple+.09*rock);
                z=Coast::Mix(z,crest,lens);
                layer=lens*head*(.14+.054*rock+.04*ripple);
            }
        }
        const int mm=std::min(p.Mm,int(std::round(1000.*z)));
        const int removed=p.Mm-mm;
        const int keep=std::min(removed,int(std::round(1000.*layer)));
        // Gross cut includes the loose fraction placed back on the bar.
        form.CutM3+=(removed+keep)*.001;
        form.RetainedM3+=keep*.001;
        if (removed)
        {
            p.Mm=mm;
            p.LooseMm=std::uint16_t(std::max(0,int(p.LooseMm)-removed-keep)+keep);
            p.TalusMm=std::uint16_t(std::max(0,int(p.TalusMm)-removed-keep)+
                int(keep*(.81+.09*rock)));
            gravel+=keep>20;
        }
        p.Damp=std::max(p.Damp,Pack(1.-Coast::Ramp(0.,15.,bank)));
    }
    return newWet>0 && gravel>0 && form.CutM3>form.RetainedM3 && form.RetainedM3>0.;
}
}
