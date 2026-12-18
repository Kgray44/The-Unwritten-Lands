#include "../../Source/UnwrittenLands/CoastDischarge.h"
#include <vector>
#include <cassert>
#include <cstdio>
#include <algorithm>
using namespace Coast;
int main()
{
    Field f{1166,512.,84.};
    std::vector<double> h(257*257);
    for (int k=0;k<257*257;++k) h[k]=100.*TerrainHeight(f,7,4.*(k%257-128),4.*(k/257-128));
    auto height=[&](int k){return h.at(k);};
    auto land=[&](double x,double y){
        const auto q=RillFace(x*.25,y*.25);const int k=(q.Y+128)*257+q.X+128;
        return q.At(h.at(k),h.at(k+q.Step),h.at(k+257*q.Step))*.01;
    };
    Rill home;
    const auto route=TraceCreek(f,7,true,height);
    Catchment basin;
    basin.Gather(route,height);
    printf("cells %d source %d\n",basin.Total,basin.Cells[0]);
    home.Build(f,route,height,true,true,true);
    // Recorded Windward v7 boulder transform from the creek audit.
    const ChannelRock rock{1.357278255339,-18.702580890617,-.983179303915,.182642975101,.737718562239,.647363395809,8.888827049704};
    home.Rocks={&rock,1};
    for(bool fast:{false,true})
    {
        Rill r=home;
        if(fast)r.FocusRapids();
        Discharge q;
        q.Build(f,r,land,fast,&route,&basin);
        printf("spring %.5f mid %.5f mouth %.5f\n",q.Target(0.),q.Target(q.End*.5),q.Rate);
        printf("fast=%d sections=%d supply=%.6f unit=%.4f\n",int(fast),q.End*5,q.Rate,q.VelocityUnit);
        assert(q.End==137 && (fast || std::abs(q.Rate-.22997)<.00001));
        if (fast)
        {
            assert(q.Spring>.32 && q.Rate>1.17*q.Spring && q.Rate<.41);
            assert(q.Target(q.End*.5)>q.Spring && q.Target(q.End*.5)<q.Rate);
        }
        std::vector<double> peak[3],mean[3];
        double err=0.,worst=0.;
        int reverse=0;
        for(int i=0;i<q.End;++i)
        {
            const auto& a=r.Path[i];const auto& b=r.Path[i+1];
            const double length=b.Along-a.Along;
            const double dx=(b.X-a.X)/length,dy=(b.Y-a.Y)/length;
            const double grade=(a.Z-b.Z)/length;
            const int c=grade<.05 ? 0 : grade<.20 ? 1 : 2;
            for(double t:{.16,.5,.83})
            {
                double high=0.,flux=0.,area=0.;
                const double half=Mix(r.Width[i],r.Width[i+1],t)+.16;
                for(int j=0;j<103;++j)
                {
                    const double off=half*((j+.5)*2./103.-1.);
                    const double x=Mix(a.X,b.X,t)-dy*off,y=Mix(a.Y,b.Y,t)+dx*off;
                    auto p=r.Vertex(f,x,y,land(x,y));
                    if(p.Depth<=0.)continue;
                    q.Apply(r,p,1,r.Count-1);
                    const double v=p.VX*dx+p.VY*dy;
                    const double section=p.Depth*half*2./103.;
                    assert(std::hypot(p.VX,p.VY)<=Discharge::Cap*q.VelocityUnit+1.e-9);
                    reverse+=v<-.01;
                    high=std::max(high,v);area+=section;flux+=v*section;
                }
                assert(area>0.);
                peak[c].push_back(high);mean[c].push_back(flux/area);
                err+=std::abs(flux/q.Target(i+t)-1.);
                worst=std::max(worst,std::abs(flux/q.Target(i+t)-1.));
            }
        }
        printf("mean abs flux error %.4f, worst %.4f, reverse %d\n",err/(3*q.End),worst,reverse);
        assert(err/(3*q.End)<.012 && worst<.20 && reverse>0);
        for(int c=0;c<3;++c)
        {
            std::sort(peak[c].begin(),peak[c].end());
            std::sort(mean[c].begin(),mean[c].end());
            const auto n=peak[c].size();
            if(fast && c==2) assert(n && peak[c][n/2]>3.);
            if(n)printf("%d count %zu median mean %.3f fastest lane median %.3f max %.3f\n",c,n,mean[c][n/2],peak[c][n/2],peak[c].back());
        }
    }
}