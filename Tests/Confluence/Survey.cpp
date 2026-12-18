// C2. Resample Windward's freshwater sections between production fit stations.
// Compare identical geometry and signed velocities with and without upstream memory.
#include "Reach.h"
#include "../../Source/UnwrittenLands/CoastDischarge.h"
#include "../../Source/UnwrittenLands/CoastRunoff.h"
#include <cassert>
#include <cstdio>
#include <string_view>
#include <string>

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

struct Station
{
    double Distance, Local, Centre, Fastest, Lead;
};
using Trace=std::vector<Station>;

// Difference in downstream speed between the fastest strips on each side.
// A near tie can move the discrete maximum without moving much water.
double Lead(const Profile& p)
{
    static_assert(Lanes%2==0);
    double right=0.,left=0.;
    for (int i=0;i<Lanes;++i)
    {
        double& speed=i<Lanes/2 ? right : left;
        speed=std::max(speed,p.Line[i].Along);
    }
    return left-right;
}

// Recreate the dry-weather velocity interpolation in AIsland::BedAt for
// points immediately outside the measured ellipse. This isolates leakage
// from the triangle sampling, without simulating moving legs or the tide.
template<class Ground>
void ProbeRock(const Coast::Field& field,const Coast::Rill& r,const Discharge& d,
               const Ground& land,const Coast::ChannelRock& rock)
{
    auto node=[&](int i,int j){
        const double x=i*r.Pitch,y=j*r.Pitch;
        auto p=r.Vertex(field,x,y,land(x,y));
        d.Apply(r,p,1,r.Count-1);
        return std::array<float,4>{float(100.*p.VX),float(100.*p.VY),
            float(100.*p.Depth),float(100.*(p.Bed+p.Depth))};
    };
    int samples=0,inward=0;
    double peak=0.,after=0.,tangent=0.;
    for (int i=0;i<720;++i)
    {
        const double angle=i*3.141592653589793/360.;
        const double a=1.00001*rock.A*std::cos(angle),b=1.00001*rock.B*std::sin(angle);
        const double x=rock.X+a*rock.U-b*rock.V,y=rock.Y+a*rock.V+b*rock.U;
        const auto face=Coast::RillFace(x/r.Pitch,y/r.Pitch);
        const auto A=node(face.X,face.Y),B=node(face.X+face.Step,face.Y),C=node(face.X,face.Y+face.Step);
        const auto at=[&](int k){return face.At(A[k],B[k],C[k]);};
        if (at(2)<2. || at(3)>.01+rock.Top*100.) continue;
        const bool outside=rock.Waterline(x,y,at(3)*.01,r.Pitch,[&](double nx,double ny,double w){
            const double vx=at(0),vy=at(1),normal=nx*vx+ny*vy;
            const double ux=vx-w*normal*nx,uy=vy-w*normal*ny;
            ++samples;
            inward+=normal<-.01;
            peak=std::max(peak,std::abs(normal));
            after=std::max(after,std::abs(nx*ux+ny*uy));
            tangent=std::max(tangent,std::abs((ux-vx)*ny-(uy-vy)*nx));
        });
        assert(outside);
    }
    std::printf("waterline wet %d inward %d peak normal %.6f -> %.9f cm/s tangent change %.3g cm/s\n",
        samples,inward,peak,after,tangent);
    assert(samples>0 && inward>0 && peak>0. && after<.001 && tangent<1.e-9);
}

Metrics Survey(Coast::U32 seed,int divisions,int version,Trace* trace=nullptr,
               const Coast::ChannelRock* rock=nullptr)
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
    if (rock) r.Rocks={rock,1};
    Coast::Rill original=r;
    original.SmoothBed=false;
    Discharge d;
    d.Build(f,r,land);
    assert(d.Rate>0. && d.End>1);
    if (rock) ProbeRock(f,r,d,land,*rock);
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
            if (trace) trace->push_back({distance,local.Last,state.Y,carried.Fastest(),Lead(carried)});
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
    if (trace) assert(rejected==0 && int(trace->size())==game.Count);
    return game;
}

void Spacing(Coast::U32 seed)
{
    Trace coarse,medium,fine;
    Survey(seed,5,7,&coarse);
    Survey(seed,15,7,&medium);
    Survey(seed,45,7,&fine);
    assert(medium.size()==3*coarse.size() && fine.size()==9*coarse.size());
    // Odd ratios place the three sample centres at identical world positions.
    // Include every upstream section when evolving the two finer traces.
    double first=0.,second=0.,peak=0.;
    int swaps=0,lateSwaps=0;
    double maxLead=0.,strongestAt=0.,maxDisagreement=0.;
    int ties=0;
    const auto opposite=[](double a,double b){
        return a*b<0. && std::min(std::abs(a),std::abs(b))>.08;
    };
    for (size_t i=0;i<coarse.size();++i)
    {
        const auto &a=coarse[i], &b=medium[3*i+1], &c=fine[9*i+4];
        for (auto sample:{b,c})
        {
            assert(std::abs(sample.Distance-a.Distance)<1.e-9);
            assert(std::abs(sample.Local-a.Local)<1.e-9);
        }
        first+=std::abs(b.Centre-a.Centre);
        second+=std::abs(c.Centre-b.Centre);
        peak=std::max(peak,std::abs(c.Centre-b.Centre));
        swaps+=opposite(a.Fastest,b.Fastest);
        assert(b.Fastest*b.Lead>=0. && c.Fastest*c.Lead>=0.);
        if (opposite(b.Fastest,c.Fastest))
        {
            ++lateSwaps;
            const double lead=std::max(std::abs(b.Lead),std::abs(c.Lead));
            if (lead>maxLead) { maxLead=lead; strongestAt=c.Distance; }
            maxDisagreement=std::max(maxDisagreement,std::abs(b.Lead-c.Lead));
            ties+=lead<=.01;
        }
    }
    const double n=double(coarse.size());
    std::printf("spacing %u n %zu mean centroid cm %.3f -> %.3f final max cm %.3f side swaps %d -> %d\n",
                seed,coarse.size(),100.*first/n,100.*second/n,100.*peak,swaps,lateSwaps);
    std::printf("margin %u within 1 cm/s on both grids %d/%d max lead %.4f m/s at %.3f m max delta %.4f m/s\n",
                seed,ties,lateSwaps,maxLead,strongestAt,maxDisagreement);
}
}

int main(int argc,char** argv)
{
    if (argc==9 && std::string_view(argv[1])=="--windward-rock")
    {
        // Pass x y u v a b top from the UE ReachAudit channel rock record.
        Coast::ChannelRock rock{std::stod(argv[2]),std::stod(argv[3]),std::stod(argv[4]),
            std::stod(argv[5]),std::stod(argv[6]),std::stod(argv[7]),std::stod(argv[8])};
        assert(rock.A>0. && rock.B>0. && std::abs(std::hypot(rock.U,rock.V)-1.)<1.e-8);
        Survey(1166,5,7,nullptr,&rock);
        return 0;
    }
    if (argc==2 && std::string_view(argv[1])=="--spacing")
    {
        for (auto seed:{1166u,109u,31u,456u,3328u}) Spacing(seed);
        return 0;
    }
    if (argc!=1) return 2;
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
