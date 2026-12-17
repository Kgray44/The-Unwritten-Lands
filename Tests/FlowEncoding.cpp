// Confluence C0. Same inland station quadrature as Discharge.cpp. Treat
// each point as a prospective vertex, independent of the mesh tessellation.
#include "../Source/UnwrittenLands/CoastDischarge.h"
#include "../Source/UnwrittenLands/CoastRunoff.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace Coast;
enum Transport { RG8_2, RG8_4, SN16_8, UV16, UV32, Count };
constexpr const char* Names[Count]={"RG8_2","RG8_4","SN16_8","UV16","UV32"};

double Decode(int mode,double value)
{
    if (mode==RG8_2 || mode==RG8_4)
    {
        const double span=mode==RG8_2 ? 4. : 8.;
        // Creek.cpp builds a linear float. UE FColor uses round-to-nearest
        // with a positive half-step bias and no sRGB transfer on creation.
        const float c=std::clamp(float(.5+value/span),0.f,1.f);
        return (int(.5f+c*255.f)/255.-.5)*span;
    }
    if (mode==SN16_8)
        return std::nearbyint(std::clamp(value/8.,-1.,1.)*32767.)*(8./32767.);
    const double x=double(float(value));
    if (mode==UV32 || x==0.) return x;
    // Model finite binary16 under default nearest-even rounding, including
    // the subnormal bucket. No nonfinite or overflow inputs are supported.
    assert(std::abs(x)<=65504.);
    int exponent=0;
    (void)std::frexp(x,&exponent);
    const double step=std::ldexp(1.,std::max(-24,exponent-11));
    return std::nearbyint(x/step)*step;
}

// Replay the requested gain before the last radial clamp only. The gain
// and common discharge already depend on Cap. This is not a new solution.
double Demand(const Rill& river,const Discharge& budget,double along)
{
    int i=1;
    while (i+1<river.Count && river.Path[i].Along<along) ++i;
    const auto& a=river.Path[i-1];
    const auto& b=river.Path[i];
    const double t=std::clamp((along-a.Along)/(b.Along-a.Along),0.,1.);
    const int last=budget.End*Discharge::Subdivisions-1;
    const double f=std::min(double(last),(i-1+t)*Discharge::Subdivisions);
    const int k=int(f);
    return Mix(budget.Gains[k],budget.Gains[std::min(k+1,last)],f-k);
}

struct Error
{
    double sum2=0.,peak=0.,station=0.,meanAbs=0.,worst=0.;
    int sign=0,sign5=0;
    void Add(double x,double y,double dx,double dy,double u,double v,double area)
    {
        const double e=std::hypot(dx-x,dy-y);
        sum2+=e*e;
        peak=std::max(peak,e);
        const double along=x*u+y*v,decoded=dx*u+dy*v;
        if (along*decoded<0.)
        {
            ++sign;
            if (std::abs(along)>.05) ++sign5;
        }
        station+=area*(decoded-along);
    }
    void Finish(double flux)
    {
        assert(flux>0.);
        const double relative=std::abs(station)/flux;
        meanAbs+=relative;
        worst=std::max(worst,relative);
        station=0.;
    }
};

void Survey(U32 seed)
{
    Field field{seed,512.,84.};
    std::vector<double> terrain(257*257);
    for (int k=0;k<257*257;++k)
        terrain[k]=100.*TerrainHeight(field,5,4.*(k%257-128),4.*(k/257-128));
    auto height=[&](int k){return terrain.at(k);};
    auto land=[&](double x,double y)
    {
        const auto q=RillFace(x*.25,y*.25);
        const int k=(q.Y+128)*257+q.X+128;
        return q.At(height(k),height(k+q.Step),height(k+257*q.Step))*.01;
    };
    Rill river;
    river.Build(field,TraceCreek(field,5,true,height),height,true,true);
    Discharge budget;
    budget.Build(field,river,land);
    assert(budget.End>1 && budget.Rate>0.);
    Error errors[2][Count]{};
    int stations=0,points=0,limited=0,dryOutside=0,rainOutside=0,rainFast=0;
    double requested=0.,dryPeak=0.,rainPeak=0.,rainAxis=0.;
    for (int i=0;i<budget.End;++i)
    for (double t : {.16,.5,.83})
    {
        const auto& a=river.Path[i];
        const auto& b=river.Path[i+1];
        const double u=(b.X-a.X)/(b.Along-a.Along),v=(b.Y-a.Y)/(b.Along-a.Along);
        const double width=Mix(river.Width[i],river.Width[i+1],t)+.16;
        const double step=2.*width/103.;
        double flux[2]{};
        for (int j=0;j<103;++j)
        {
            const double off=(j+.5)*step-width;
            const double x=Mix(a.X,b.X,t)-v*off,y=Mix(a.Y,b.Y,t)+u*off;
            auto p=river.Vertex(field,x,y,land(x,y));
            if (p.Depth<=0.) continue;
            const double demand=Demand(river,budget,p.Along)*std::hypot(p.VX,p.VY);
            budget.Apply(river,p,1,river.Count-1);
            const double speed=std::hypot(p.VX,p.VY);
            const double axis=std::max(std::abs(p.VX),std::abs(p.VY));
            assert(std::abs(speed-std::min(Discharge::Cap,demand))<1.e-9);
            const double wet=ChannelScale(1.,WetAreaGain(p.Depth));
            const double rise=.03*std::round(std::min(1.,p.Depth/.11)*255.)/255.;
            ++points;
            limited+=demand>Discharge::Cap;
            dryOutside+=axis>2.;
            rainOutside+=axis*wet>2.;
            rainFast+=speed*wet>2.;
            requested=std::max(requested,demand);
            dryPeak=std::max(dryPeak,speed);
            rainPeak=std::max(rainPeak,speed*wet);
            rainAxis=std::max(rainAxis,axis*wet);
            for (int rain=0;rain<2;++rain)
                flux[rain]+=step*(p.Depth+rain*rise)*(p.VX*u+p.VY*v)*(rain ? wet : 1.);
            for (int mode=0;mode<Count;++mode)
            {
                const double dx=Decode(mode,p.VX),dy=Decode(mode,p.VY);
                errors[0][mode].Add(p.VX,p.VY,dx,dy,u,v,p.Depth*step);
                errors[1][mode].Add(p.VX*wet,p.VY*wet,dx*wet,dy*wet,u,v,(p.Depth+rise)*step);
            }
        }
        ++stations;
        for (int rain=0;rain<2;++rain)
            for (auto& e:errors[rain]) e.Finish(flux[rain]);
    }
    assert(points>0 && dryOutside==0 && dryPeak<=Discharge::Cap+1.e-9);
    assert(rainPeak<=Discharge::Cap*Supply(1.)+1.e-9);
    assert(errors[0][RG8_2].peak<=std::sqrt(2.)*2./255.+1.e-6);
    assert(errors[0][UV16].peak<=std::sqrt(2.)/2048.+1.e-6);
    std::printf("FIELD seed=%u stations=%d points=%d target=%.7f limited=%d demand=%.5f dry_max=%.5f rain_max=%.5f rain_axis=%.5f dry_out=%d rain_out=%d rain_fast=%d\n",
        seed,stations,points,budget.Rate,limited,requested,dryPeak,rainPeak,rainAxis,dryOutside,rainOutside,rainFast);
    for (int rain=0;rain<2;++rain)
    for (int mode=0;mode<Count;++mode)
    {
        const auto& e=errors[rain][mode];
        std::printf("CODEC seed=%u rain=%d mode=%s rms_mps=%.9g peak_mps=%.9g sign=%d sign5=%d mean_abs_Q_pct=%.9g max_abs_Q_pct=%.9g\n",
            seed,rain,Names[mode],std::sqrt(e.sum2/points),e.peak,e.sign,e.sign5,100.*e.meanAbs/stations,100.*e.worst);
    }
}
}

int main()
{
    assert(std::abs(Decode(RG8_2,0.)-2./255.)<1.e-14);
    assert(Decode(RG8_2,-3.)==-2. && Decode(RG8_4,4.5)==4.);
    assert(Decode(UV16,-3.125)==-3.125 && Decode(SN16_8,0.)==0.);
    assert(Decode(UV16,1.+1./2048.)==1.);
    for (unsigned seed : {1166u,109u,31u,456u,3328u}) Survey(seed);
}
