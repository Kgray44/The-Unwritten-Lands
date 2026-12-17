// C2. Resample Windward's freshwater sections between production fit stations.
// Compare identical geometry and signed velocities with and without upstream memory.
#include "Reach.h"
#include "../../Source/UnwrittenLands/CoastDischarge.h"
#include "../../Source/UnwrittenLands/CoastRunoff.h"
#include <cassert>
#include <cstdio>

using namespace Confluence::ReachLab;
using Coast::Discharge;
using Coast::Mix;
static_assert(Lanes==Discharge::Strips);

namespace
{
Jet Momentum(const Profile& p)
{
    double sum=0.,y=0.,cross=0.;
    for (int i=0;i<Lanes;++i)
    {
        const auto& a=p.Line[i];
        if (a.Along<=0.) continue;
        const double q=a.Depth*a.Along;
        sum+=q*a.Along;
        y+=q*a.Along*p.Offset(i);
        cross+=q*a.Left;
    }
    assert(sum>0.);
    return {y/sum,std::atan2(cross,sum)};
}

struct Metrics
{
    double Peak=0., Error=0., Travel=0., Last=0.;
    int Inside=0, Outside=0, Over=0, Count=0;
    void Read(const Profile& p,double turn,double q)
    {
        double peak=0.;
        for (const auto& a:p.Line)
            peak=std::max(peak,std::hypot(a.Along,a.Left));
        Peak=std::max(Peak,peak);
        Over+=peak>Discharge::Cap+1.e-8;
        Error=std::max(Error,std::abs(p.Discharge()/q-1.));
        const double centre=Momentum(p).Y;
        if (Count++) Travel+=std::abs(centre-Last);
        Last=centre;
        if (std::abs(turn)>.01 && std::abs(p.Fastest())>.08)
        {
            if (turn*p.Fastest()>0.) ++Inside; else ++Outside;
        }
    }
    void Print(const char* name) const
    {
        std::printf("%-9s peak %.4f over %d/%d maxQerr %.5f centroidTravel %.3f in/out %d/%d\n",
                    name,Peak,Over,Count,Error,Travel,Inside,Outside);
    }
};

// Refit the signed profile under the same vector ceiling as the game.
// Reject unattainable flux rather than feeding it into the next station.
bool Fit(Profile& p,double q)
{
    Discharge::Section s;
    for (const auto& a:p.Line) s.Add(p.Width*a.Depth/Lanes,a.Along,a.Left);
    const double gain=s.Fit(q);
    if (!(gain>0. && std::abs(s.Flow(gain)/q-1.)<1.e-4)) return false;
    for (auto& a:p.Line)
    {
        const double scale=std::min(gain,Discharge::Cap/std::max(1.e-9,std::hypot(a.Along,a.Left)));
        a.Along*=scale;
        a.Left*=scale;
    }
    return true;
}

Metrics Survey(Coast::U32 seed,int divisions,int version)
{
    Coast::Field f{seed,512.,84.};
    std::vector<double> h(257*257);
    for (int k=0;k<257*257;++k)
    {
        const double x=4.*(k%257-128),y=4.*(k/257-128);
        const double z=Coast::TerrainHeight(f,version,x,y);
        if (version==7) assert(z==Coast::TerrainHeight(f,6,x,y));
        h[k]=100.*z;
    }
    auto height=[&](int k){return h.at(k);};
    auto land=[&](double x,double y){
        auto face=Coast::RillFace(x*.25,y*.25);
        int k=(face.Y+128)*257+face.X+128;
        return face.At(h.at(k),h.at(k+face.Step),h.at(k+257*face.Step))*.01;
    };
    Coast::Rill r;
    r.Build(f,Coast::TraceCreek(f,version,true,height),height,true,true,Coast::HasJoinedBed(version));
    Coast::Rill original=r;
    original.SmoothBed=false;
    Discharge d;
    d.Build(f,r,land);
    assert(d.Rate>0. && d.End>1);
    Metrics game,local,raw,bounded;
    Jet state{};
    double previous=0.,prevX=0.,prevY=0.,shift=0.;
    int opposite=0,rejected=0,dry=0,changed=0;
    double maxCut=0.;
    for (int i=0;i<d.End;++i)
    {
        const auto a=r.Path[i],b=r.Path[i+1];
        const double length=b.Along-a.Along;
        const double dx=(b.X-a.X)/length,dy=(b.Y-a.Y)/length;
        for (int j=0;j<divisions;++j)
        {
            const double t=(j+.5)/divisions;
            const double distance=Mix(a.Along,b.Along,t);
            const double turn=Mix(r.Turn[i],r.Turn[i+1],t);
            Profile p;
            p.Width=2.*(Mix(r.Width[i],r.Width[i+1],t)+.1);
            p.Ds=distance-previous;
            // Use the actual change of section frame exactly once per join.
            if (i && !j) p.Curvature=std::atan2(prevX*dy-prevY*dx,prevX*dx+prevY*dy)/p.Ds;
            previous=distance;
            for (int k=0;k<Lanes;++k)
            {
                const double x=Mix(a.X,b.X,t)-dy*p.Offset(k),y=Mix(a.Y,b.Y,t)+dx*p.Offset(k);
                auto v=r.Vertex(f,x,y,land(x,y));
                if (version==7)
                {
                    auto was=original.Vertex(f,x,y,land(x,y));
                    assert((was.Depth>0.)==(v.Depth>0.) && v.Gravel==was.Gravel && v.Wet==was.Wet);
                    if (was.Depth<=0.)
                    {
                        ++dry;
                        assert(was.Bed==v.Bed && was.Depth==v.Depth);
                    }
                    else
                    {
                        assert(std::abs((v.Bed+v.Depth)-(was.Bed+was.Depth))<1.e-10);
                        maxCut=std::max(maxCut,std::abs(v.Bed-was.Bed));
                        changed+=std::abs(v.Bed-was.Bed)>.0001;
                    }
                }
                if (v.Depth<=0.) continue;
                d.Apply(r,v,1,r.Count-1);
                p.Line[k]={v.Depth,.035,dx*v.VX+dy*v.VY,dx*v.VY-dy*v.VX};
            }
#ifdef SURVEY_DETAIL
            if (std::abs(p.Discharge()/d.Rate-1.)>.05)
            {
                const int index=i*Discharge::Subdivisions+int(t*Discharge::Subdivisions);
                const int last=d.End*Discharge::Subdivisions-1;
                std::printf("%u %d/%d t %.2f err %+.4f length %.2f turn %.3f g %.2f %.2f %.2f %.2f\n",
                    seed,i,d.End,t,p.Discharge()/d.Rate-1.,length,turn,d.Gains[std::max(0,index-1)],
                    d.Gains[index],d.Gains[std::min(last,index+1)],d.Gains[std::min(last,index+2)]);
            }
#endif
            game.Read(p,turn,d.Rate);
            Profile noHistory=p;
            noHistory.Redistribute(d.Rate,{},false);
            Profile carried=p;
            carried.Redistribute(d.Rate,state,true);
            raw.Read(carried,turn,d.Rate);
            if (!Fit(noHistory,d.Rate) || !Fit(carried,d.Rate))
            {
                state=Momentum(p);
                ++rejected;
                continue;
            }
            local.Read(noHistory,turn,d.Rate);
            bounded.Read(carried,turn,d.Rate);
            state=Momentum(carried);
            shift=std::max(shift,std::abs(state.Y-local.Last));
            const double u=noHistory.Fastest(),v=carried.Fastest();
            opposite+=u*v<0. && std::min(std::abs(u),std::abs(v))>.08;
        }
        prevX=dx;
        prevY=dy;
    }
    std::printf("v%d seed %u divisions %d Q %.4f rejected %d opposite %d maxShift %.3f dry %d changed %d maxBed %.4f\n",
                version,seed,divisions,d.Rate,rejected,opposite,shift,dry,changed,maxCut);
    if (version==7) assert(dry && changed && maxCut<=.08500001);
    game.Print("game");
    local.Print("local");
    raw.Print("pre-fit");
    bounded.Print("carry");
    assert(!game.Over && !bounded.Over && !local.Over && bounded.Count>0);
    assert(bounded.Error<1.e-4 && local.Error<1.e-4 && raw.Error<1.e-10);
    assert(bounded.Count+rejected==game.Count);
    return game;
}
}

int main()
{
    Profile blocked;
    blocked.Width=1.;
    blocked.Line[0]={.05,.035,1.,0.};
    assert(!Fit(blocked,1.));
    assert(!Coast::HasJoinedBed(5) && !Coast::HasJoinedBed(6) && Coast::HasJoinedBed(7));
    double oldPeak=0.,newPeak=0.;
    for (auto seed:{1166u,109u,31u,456u,3328u})
        for (int divisions:{5,10})
        {
            const auto old=Survey(seed,divisions,6);
            const auto next=Survey(seed,divisions,7);
            assert(old.Count==next.Count);
            oldPeak=std::max(oldPeak,old.Error);
            newPeak=std::max(newPeak,next.Error);
        }
    std::printf("overall max relative flow error %.6f -> %.6f\n",oldPeak,newPeak);
    assert(newPeak<oldPeak && newPeak<.1);
}
