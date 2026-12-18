// C2. Resample Windward's freshwater sections between production fit stations.
// Compare identical geometry and signed velocities with and without upstream memory.
#include "Reach.h"
#include "GridFit.h"
#include "../../Source/UnwrittenLands/CoastDischarge.h"
#include "../../Source/UnwrittenLands/CoastRunoff.h"
#include <cassert>
#include <cstdio>
#include <string_view>
#include <string>
#include <map>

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
        Confluence::SectionAxis axis{.6,-.8};
        assert(axis.Project(rock,x,y,at(3)*.01,r.Pitch));
        double ux=at(0),uy=at(1);
        assert(rock.Constrain(x,y,at(3)*.01,r.Pitch,ux,uy));
        const bool outside=rock.Waterline(x,y,at(3)*.01,r.Pitch,[&](double nx,double ny,double w){
            const double vx=at(0),vy=at(1),normal=nx*vx+ny*vy;
            assert(std::abs(ux-(vx-w*normal*nx))<1.e-9 && std::abs(uy-(vy-w*normal*ny))<1.e-9);
            assert(std::abs(axis.X*vx+axis.Y*vy-(.6*ux-.8*uy))<1.e-9);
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

// Compare a shared interpolated gain, the per-vertex production lookup and
// a fresh local fit. Refit both controls at the same supply, even when
// removing the rock would allow a higher discharge. Report signed errors.
template<class Ground>
void AuditSection(const Coast::Field& f,const Coast::Rill& river,const Discharge& d,
                  const Ground& land,int i,int j)
{
    const auto& rock=river.Rocks.front();
    for (bool present:{true,false})
    {
        auto r=river;
        if (!present) r.Rocks={};
        auto gains=d;
        for (int k=0;k<d.End*Discharge::Subdivisions;++k)
        {
            const auto fit=Discharge::Sample(f,r,land,k/Discharge::Subdivisions,
                double(k%Discharge::Subdivisions)/Discharge::Subdivisions);
            gains.Gains[k]=fit.Fit(d.Rate);
        }
        for (int part=0;part<3;++part)
        {
            const double t=(j+.5*part)/Discharge::Subdivisions;
            const auto& a=r.Path[i];
            const auto& b=r.Path[i+1];
            const double dist=b.Along-a.Along,dx=(b.X-a.X)/dist,dy=(b.Y-a.Y)/dist;
            const double half=Mix(r.Width[i],r.Width[i+1],t)+.1;
            const int index=i*Discharge::Subdivisions+j;
            const double gain=Mix(gains.Gains[index],gains.Gains[std::min(index+1,
                d.End*Discharge::Subdivisions-1)],.5*part);
            const auto local=Discharge::Sample(f,r,land,i,t);
            const double refit=local.Fit(d.Rate);
            for (int n:{Lanes,4*Lanes})
            {
                double actual=0.,shared=0.,fresh=0.,nearest=1.e9;
                int capped=0,wet=0;
                for (int k=0;k<n;++k)
                {
                    const double off=(k+.5)*2.*half/n-half;
                    const double x=Mix(a.X,b.X,t)-dy*off,y=Mix(a.Y,b.Y,t)+dx*off;
                    auto v=r.Vertex(f,x,y,land(x,y));
                    if (v.Depth<=0.) continue;
                    ++wet;
                    const double u=x-rock.X,w=y-rock.Y;
                    nearest=std::min(nearest,std::hypot((u*rock.U+w*rock.V)/rock.A,(w*rock.U-u*rock.V)/rock.B));
                    const double q=v.Depth*2.*half/n*(dx*v.VX+dy*v.VY);
                    const double limit=Discharge::Cap/std::max(1.e-9,std::hypot(v.VX,v.VY));
                    shared+=q*std::min(gain,limit);
                    fresh+=q*std::min(refit,limit);
                    const double used=gains.Apply(r,v,1,r.Count-1);
                    capped+=used>=limit;
                    actual+=q*used;
                }
                std::printf("section %d t %.2f s %.3f rock %d n %d nearest %.3f cap %d/%d "
                    "lookup %+.3f%% shared %+.3f%% fresh48 %+.3f%%\n",i,t,Mix(a.Along,b.Along,t),
                    int(present),n,nearest,capped,wet,100.*(actual/d.Rate-1.),
                    100.*(shared/d.Rate-1.),100.*(fresh/d.Rate-1.));
                assert(std::isfinite(actual+shared+fresh));
                if (n==Lanes && present && part==1) assert(std::abs(fresh/d.Rate-1.)<.0001);
            }
        }
    }
}

// Offline alternate gain lookup. Keep this out of the game until it also
// reduces aggregate flux error in the discretized surface.
struct MidpointFit : Discharge
{
    explicit MidpointFit(const Discharge& d):Discharge(d) {}
    std::vector<double> RockMidpoints;
    // Hold the fitted supply fixed. Across a stone's shoulders and return
    // flow, the required gain may curve sharply between the regular stations.
    // Resolve only the affected spans, once when constructing the creek.
    template<class Ground>
    int RefineRocks(const Coast::Field& field,const Coast::Rill& river,const Ground& ground)
    {
        RockMidpoints.clear();
        if (!End || river.Rocks.empty()) return 0;
        int refined=0;
        for (int i=0;i<End;++i)
        {
            const auto& a=river.Path[i];
            const auto& b=river.Path[i+1];
            const double reach=std::max(river.Width[i],river.Width[i+1])+.1;
            for (int j=0;j<Subdivisions;++j)
            {
                const int k=i*Subdivisions+j;
                if (k+1>=End*Subdivisions) break;
                const double t=(j+.5)/Subdivisions;
                const double x=Mix(a.X,b.X,t),y=Mix(a.Y,b.Y,t);
                bool nearRock=false;
                for (const auto& rock:river.Rocks)
                {
                    const double dx=x-rock.X,dy=y-rock.Y,radius=reach+3.6*std::max(rock.A,rock.B);
                    if (dx*dx+dy*dy<=radius*radius) { nearRock=true; break; }
                }
                if (!nearRock) continue;
                const auto s=Sample(field,river,ground,i,t);
                // Do not amplify an obstructed or infeasible cross-section.
                if (s.Area<=.001 || s.Raw<=0. || .84*s.Flow(32.)<Rate) continue;
                const double fitted=s.Fit(Rate);
                if (!(fitted>0. && fitted<=32. && std::abs(s.Flow(fitted)-Rate)<=.0001*Rate)) continue;
                if (RockMidpoints.empty()) RockMidpoints.resize(End*Subdivisions);
                RockMidpoints[k]=fitted;
                ++refined;
            }
        }
        return refined;
    }

    double Apply(const Coast::Rill& river,Coast::RillVertex& v,int first,int last) const
    {
        if (!End || v.Depth<=0.) return 1.;
        int i=first-1;
        while (i+1<last && river.Path[i+1].Along<v.Along) ++i;
        const auto& a=river.Path[i];
        const auto& b=river.Path[i+1];
        const double t=std::clamp((v.Along-a.Along)/(b.Along-a.Along),0.,1.);
        const double f=std::min(double(End*Subdivisions-1),(i+t)*Subdivisions);
        const int k=int(f);
        const double mid=RockMidpoints.empty() ? 0. : RockMidpoints[k];
        const double gain=mid>0. ? (f-k<.5 ? Mix(Gains[k],mid,2.*(f-k)) :
            Mix(mid,Gains[k+1],2.*(f-k)-1.)) :
            Mix(Gains[k],Gains[std::min(k+1,End*Subdivisions-1)],f-k);
        const double speed=std::hypot(v.VX,v.VY);
        const double scale=std::min(gain,Cap/std::max(1.e-9,speed));
        v.VX*=scale;
        v.VY*=scale;
        return scale;
    }
};

// Sample quarter stations not used by either fit. Integrate across both
// the continuous profiles and the 25 cm velocity triangles used at runtime.
template<class Ground>
void CheckRefinement(const Coast::Field& f,const Coast::Rill& r,const Discharge& base,
                     const Ground& land)
{
    MidpointFit trial(base);
    const int added=trial.RefineRocks(f,r,land);
    assert(added>0 && trial.Rate==base.Rate && trial.Gains==base.Gains);
    using Sample=std::array<double,6>;
    auto sample=[&](double x,double y){
        auto a=r.Vertex(f,x,y,land(x,y));
        auto b=a;
        base.Apply(r,a,1,r.Count-1);
        trial.Apply(r,b,1,r.Count-1);
        assert(std::hypot(b.VX,b.VY)<=Discharge::Cap+1.e-8);
        return Sample{a.Depth,a.VX,a.VY,b.VX,b.VY,a.Bed+a.Depth};
    };
    std::map<std::pair<int,int>,Sample> cache;
    auto node=[&](int i,int j){
        auto [it,created]=cache.try_emplace({i,j});
        if (created)
        {
            it->second=sample(i*r.Pitch,j*r.Pitch);
            for (auto& s:it->second) s=float(100.*s)*.01;
        }
        return it->second;
    };
    Confluence::GridFit grids[2];
    for (int g=0;g<2;++g) grids[g].Fit(r,base,node,g+1);
    Confluence::GridFit open;
    open.Fit(r,base,node,2,true);
    // Independently score the dry fits on the exposed ellipse. Repeat with
    // BedAt's quantized rain rise and velocity scaling on the same vertices.
    struct Score { double Sum=0.,Peak=0.,Inside=0.; int N=0; };
    Score scores[2][2][4]{};
    struct Interior { int Samples=0,Moving=0; double Before=0.,After=0.; };
    Interior inside[2]{};
    std::array<double,6> maxErr{},sum{};
    int count=0;
    for (int i=0;i<base.End;++i)
    {
        const auto& a=r.Path[i];
        const auto& b=r.Path[i+1];
        const double dx=(b.X-a.X)/(b.Along-a.Along),dy=(b.Y-a.Y)/(b.Along-a.Along);
        for (int j=0;j<2*Discharge::Subdivisions;++j)
        {
            const double t=(j+.5)/(2*Discharge::Subdivisions);
            const double x=Mix(a.X,b.X,t),y=Mix(a.Y,b.Y,t);
            const double distance=std::hypot(x-r.Rocks[0].X,y-r.Rocks[0].Y);
            if (distance>5.) continue;
            const int fringe=distance>4.;
            if (!fringe) ++count;
            const double half=Mix(r.Width[i],r.Width[i+1],t)+.1;
            constexpr int N=4*Lanes;
            std::array<double,6> q{};
            double passed[2][4]{},blocked[2][4]{};
            for (int k=0;k<N;++k)
            {
                const double off=(k+.5)*2.*half/N-half;
                const double u=x-dy*off,v=y+dx*off;
                const auto p=sample(u,v);
                const auto face=Coast::RillFace(u/r.Pitch,v/r.Pitch);
                const auto A=node(face.X,face.Y),B=node(face.X+face.Step,face.Y),C=node(face.X,face.Y+face.Step);
                const auto at=[&](int l){return face.At(A[l],B[l],C[l]);};
                const auto rise=[](double z){
                    return .03*std::round(std::clamp(float(z*100.)/11.f,0.f,1.f)*255.f)/255.;
                };
                const double rain=face.At(rise(A[0]),rise(B[0]),rise(C[0]));
                const double area=face.At(Coast::WetAreaGain(A[0]),Coast::WetAreaGain(B[0]),Coast::WetAreaGain(C[0]));
                const auto component=[&](int l){
                    const auto scaled=[&](const Sample& s,int ix,int iy){
                        const double scale=open.Scale(ix,iy);
                        assert(scale>=.75 && scale<=1.35);
                        assert(scale*std::hypot(s[1],s[2])<=Discharge::Cap+1.e-6);
                        return scale*s[l];
                    };
                    return face.At(scaled(A,face.X,face.Y),scaled(B,face.X+face.Step,face.Y),
                                   scaled(C,face.X,face.Y+face.Step));
                };
                const double vx=component(1),vy=component(2);
                double dense=0.;
                for (int g=0;g<2;++g)
                {
                    const auto flux=[&](const auto& value,int ix,int iy){
                        const double scale=grids[g].Scale(ix,iy);
                        assert(scale>=.75 && scale<=1.35);
                        assert(scale*std::hypot(value[1],value[2])<=Discharge::Cap+1.e-6);
                        return scale*(dx*value[1]+dy*value[2]);
                    };
                    dense=face.At(flux(A,face.X,face.Y),flux(B,face.X+face.Step,face.Y),flux(C,face.X,face.Y+face.Step));
                    q[4+g]+=std::max(0.,at(0))*dense;
                }
                for (int wet=0;wet<2;++wet)
                {
                    Confluence::SectionAxis axis{dx,dy};
                    const bool outside=axis.Project(r.Rocks[0],u,v,at(5)+wet*rain,r.Pitch);
                    const double gain=Coast::ChannelScale(wet,area);
                    double cx=at(1)*gain,cy=at(2)*gain;
                    const bool passable=r.Rocks[0].Constrain(u,v,at(5)+wet*rain,r.Pitch,cx,cy);
                    assert(passable==outside);
                    if (passable)
                        assert(std::abs(dx*cx+dy*cy-gain*(axis.X*at(1)+axis.Y*at(2)))<1.e-9);
                    else if (at(0)+wet*rain>0.)
                    {
                        auto& measure=inside[wet];
                        const double speed=gain*std::hypot(at(1),at(2));
                        ++measure.Samples;
                        measure.Moving+=speed>1.e-7;
                        measure.Before=std::max(measure.Before,speed);
                        measure.After=std::max(measure.After,std::hypot(cx,cy));
                        assert(cx==0. && cy==0.);
                    }
                    const double weight=std::max(0.,at(0)+wet*rain)*Coast::ChannelScale(wet,area)
                                        *2.*half/(N*base.Rate*Coast::Supply(wet));
                    auto& out=outside ? passed[wet] : blocked[wet];
                    out[0]+=weight*(dx*at(1)+dy*at(2));
                    out[1]+=weight*dense;
                    out[2]+=weight*(axis.X*at(1)+axis.Y*at(2));
                    out[3]+=weight*(axis.X*vx+axis.Y*vy);
                }
                for (int h=0;h<2;++h)
                {
                    const int l=1+2*h;
                    q[h]+=std::max(0.,p[0])*(dx*p[l]+dy*p[l+1]);
                    q[h+2]+=std::max(0.,at(0))*(dx*at(l)+dy*at(l+1));
                }
            }
            for (int wet=0;wet<2;++wet)
                for (int variant=0;variant<4;++variant)
                {
                    auto& s=scores[fringe][wet][variant];
                    const double error=std::abs(passed[wet][variant]-1.);
                    s.Sum+=error;
                    s.Peak=std::max(s.Peak,error);
                    s.Inside=std::max(s.Inside,std::abs(blocked[wet][variant]));
                    ++s.N;
                }
            if (fringe) continue;
#ifdef SURVEY_DETAIL
            std::printf("grid %.2f %+.3f %+.3f %+.3f %+.3f\n",Mix(a.Along,b.Along,t),
                q[0]*2.*half/(N*base.Rate)-1.,q[1]*2.*half/(N*base.Rate)-1.,
                q[2]*2.*half/(N*base.Rate)-1.,q[3]*2.*half/(N*base.Rate)-1.);
#endif
            for (int h=0;h<6;++h)
            {
                const double err=std::abs(q[h]*2.*half/(N*base.Rate)-1.);
                maxErr[h]=std::max(maxErr[h],err);
                sum[h]+=err;
            }
        }
    }
    assert(count>0);
    for (int wet=0;wet<2;++wet)
    {
        const auto& m=inside[wet];
        std::printf("interior wet %d samples %d moving %d peak_m_s %.6f -> %.6f\n",
            wet,m.Samples,m.Moving,m.Before,m.After);
    }
    for (int fringe=0;fringe<2;++fringe)
        for (int wet=0;wet<2;++wet)
            for (int variant=0;variant<4;++variant)
            {
                const auto& s=scores[fringe][wet][variant];
                if (!s.N) continue;
                assert(std::isfinite(s.Sum) && std::isfinite(s.Inside));
                if (variant==2) assert(s.Inside==scores[fringe][wet][0].Inside);
                if (!fringe) assert(s.N==count);
                std::printf("open fringe %d wet %d fit %d n %d mean %.5f peak %.5f inside %.5f\n",
                    fringe,wet,variant,s.N,s.Sum/s.N,s.Peak,s.Inside);
            }
    for (int g=0;g<2;++g)
        std::printf("projected rows %zu vertices %zu mean %.4f peak %.4f\n",
                    grids[g].Rows.size(),grids[g].Vertices.size(),sum[4+g]/count,maxErr[4+g]);
    std::printf("extra %d sections, %d independent sections at 192 strips\n",added,count);
    for (int h:{0,2})
        std::printf("%s mean %.4f -> %.4f peak %.4f -> %.4f\n",h ? "triangles" : "continuous",
                    sum[h]/count,sum[h+1]/count,maxErr[h],maxErr[h+1]);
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
    if (rock)
    {
        ProbeRock(f,r,d,land,*rock);
        CheckRefinement(f,r,d,land);
    }
    Metrics game,local,raw,bounded;
    int worstI=0,worstJ=0;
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
            if (std::abs(p.Discharge()/d.Rate-1.)>game.Error) { worstI=i; worstJ=j; }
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
    if (rock && divisions==Discharge::Subdivisions) AuditSection(f,r,d,land,worstI,worstJ);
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
