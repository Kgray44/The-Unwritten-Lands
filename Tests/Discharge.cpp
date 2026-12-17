#include "../Source/UnwrittenLands/CoastDischarge.h"
#include "../Source/UnwrittenLands/CoastRunoff.h"
#include <cassert>
#include <vector>
#include <cstdio>
using namespace Coast;

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Discharge::Section thin,wide;
    for (int i=0;i<16;i++)
    {
        double speed=i==0 ? -.3 : .8;
        thin.Add(.02,speed,0.);
        wide.Add(.04,speed,0.);
    }
    const double half=thin.Fit(.23),full=wide.Fit(.23);
    assert(std::abs(half-2.*full)<1.e-10);
    assert(std::abs(thin.Flow(half)-wide.Flow(full))<1.e-10);
    assert(ChannelScale(0.,WetAreaGain(0.))==1.);
    assert(std::abs(ChannelScale(1.,WetAreaGain(.24))-1.2)<1.e-10);
    for(U32 seed : {1166u,109u,31u,456u,3328u})
    {
        Field f{seed,512.,84.};
        std::vector<double> h(257*257);
        for(int k=0;k<257*257;k++) h[k]=100.*TerrainHeight(f,5,4.*(k%257-128),4.*(k/257-128));
        auto height=[&](int k){return h.at(k);};
        auto land=[&](double x,double y){
            auto q=RillFace(x*.25,y*.25);int k=(q.Y+128)*257+q.X+128;
            return q.At(h[k],h[k+q.Step],h[k+257*q.Step])*.01;
        };
        Rill r;
        r.Build(f,TraceCreek(f,5,true,height),height,true,true);
        Discharge d;
        d.Build(f,r,land);
        assert(d.Rate>0. && d.End>1);
        double lo=100.,hi=0.,err=0.,peak=0.,raw=0.;
        int count=0,reverse=0;
        double wetError=0.,oldWetError=0.,wetPeak=0.;
        for(int i=0;i<d.End;++i)
        for(double t : {.16,.5,.83})
        {
            const auto a=r.Path[i],b=r.Path[i+1];
            const double u=(b.X-a.X)/(b.Along-a.Along),v=(b.Y-a.Y)/(b.Along-a.Along);
            double flux=0.,area=0.,before=0.;
#ifdef RIVER_PROFILE
            double fastest=0.;
#endif
            double rain=0.,partial=0.,oldRain=0.;
            const double halfWidth=Mix(r.Width[i],r.Width[i+1],t)+.16;
            const double delta=2.*halfWidth/103.;
            for(int j=0;j<103;++j)
            {
                double off=(j+.5)*delta-halfWidth;
                double x=Mix(a.X,b.X,t)-v*off,y=Mix(a.Y,b.Y,t)+u*off;
                auto p=r.Vertex(f,x,y,land(x,y));
                if(p.Depth<=0.)continue;
                area+=p.Depth*delta;
                before+=p.Depth*delta*(p.VX*u+p.VY*v);
                const auto was=p;
                d.Apply(r,p,1,r.Count-1);
                assert(std::hypot(p.VX,p.VY)<=1.976 && p.Bed==was.Bed && p.Depth==was.Depth);
                assert(std::abs(p.VX*was.VY-p.VY*was.VX)<1.e-9);
                flux+=p.Depth*delta*(p.VX*u+p.VY*v);
#ifdef RIVER_PROFILE
                fastest=std::max(fastest,p.VX*u+p.VY*v);
#endif
                const double rise=.03*std::round(std::min(1.,p.Depth/.11)*255.)/255.;
                const double through=delta*(p.VX*u+p.VY*v);
                const double ratio=WetAreaGain(p.Depth);
                rain+=(p.Depth+rise)*through*ChannelScale(1.,ratio);
                partial+=(p.Depth+.5*rise)*through*ChannelScale(.5,ratio);
                oldRain+=(p.Depth+rise)*through*1.2;
                reverse+=p.VX*u+p.VY*v<-.01;
            }
            assert(area>0. && flux>0.);
#ifdef RIVER_PROFILE
            std::printf("PROFILE %u %.5f %.6f %.5f %.5f %.5f %.5f\n",seed,Mix(a.Along,b.Along,t),
                (a.Z-b.Z)/(b.Along-a.Along),area,flux/area,fastest,Mix(r.Turn[i],r.Turn[i+1],t));
#endif
            assert(std::abs(partial/flux-Supply(.5))<.001);
            assert(std::abs(rain/flux-1.35)<.001);
            double e=std::abs(rain/(d.Rate*Supply(1.))-1.);
            wetError+=e;
            wetPeak=std::max(wetPeak,e);
            oldWetError+=std::abs(oldRain/(d.Rate*Supply(1.))-1.);
            lo=std::min(lo,area);hi=std::max(hi,area);
            double error=std::abs(flux/d.Rate-1.);
            err+=error;peak=std::max(peak,error);raw+=std::abs(before/d.Rate-1.);
            ++count;
        }
        printf("%u %d stations target %.4f m3/s area %.3f..%.3f m2 speed %.3f..%.3f m/s mean %.3f peak %.3f raw %.3f reverse %d\n",seed,count,d.Rate,lo,hi,d.Rate/hi,d.Rate/lo,err/count,peak,raw/count,reverse);
        assert(err<raw && err/count<.03 && peak<.16 && reverse>0);
        printf("full rain target %.5f mean error %.3f -> %.3f peak %.3f\n",
               d.Rate*Supply(1.),oldWetError/count,wetError/count,wetPeak);
        assert(wetError<oldWetError && wetError/count<.02 && wetPeak<.16);
    }
}
