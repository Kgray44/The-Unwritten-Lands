#include "../../Source/UnwrittenLands/Hydrology/Section.h"
#include "../../Source/UnwrittenLands/CoastDischarge.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace Coast;
    const Field f{1166,512.,84.};
    std::vector<double> h(257*257);
    for (int k=0;k<257*257;k++) h[k]=100.*TerrainHeight(f,7,4.*(k%257-128),4.*(k/257-128));
    auto height=[&](int k){return h.at(k);};
    auto land=[&](double x,double y) {
        const auto q=RillFace(x*.25,y*.25);
        const int k=(q.Y+128)*257+q.X+128;
        return q.At(h.at(k),h.at(k+q.Step),h.at(k+257*q.Step))*.01;
    };
    const auto route=TraceCreek(f,7,true,height);
    Catchment basin;
    basin.Gather(route,height);
    Rill r;
    r.Build(f,route,height,true,true,true);
    r.FocusRapids();
    Discharge q;
    q.Build(f,r,land,true,&route,&basin);
    assert(q.End>1 && q.Spring>0. && q.Rate>q.Spring);
    const auto at=[&](double x,double y,double w){
        return Confluence::ProjectSection<RillPoint>({r.Path.data(),size_t(r.Count)},
            q.Supply,Discharge::Subdivisions,x,y,w);
    };
    int cases=0;
    for(double wet:{0.,.25,.5,.75,1.})
    {
        double previous=0.;
        for(int k=1;k<r.Count;k++)
        {
            const auto a=r.Path[k-1],b=r.Path[k];
            for(int j=0;j<=10;j++)
            {
                const double t=j*.1;
                const auto p=at(Mix(a.X,b.X,t),Mix(a.Y,b.Y,t),wet);
                assert(p.Segment>=0 && p.RateM3s>=previous-1.e-10);
                assert(std::abs(p.RateM3s-q.Target(k-1+t)*Supply(wet))<1.e-10);
                previous=p.RateM3s;
                ++cases;
            }
        }
        assert(std::abs(previous-q.Rate*Supply(wet))<1.e-10);
        std::printf("wet %.2f spring %.6f mouth %.6f\n",wet,q.Spring*Supply(wet),previous);
    }
    assert(at(0,0,-1).Segment<0 && at(NAN,0,0).Segment<0 && at(0,0,1.1).Segment<0);
    const auto original=q.Supply;
    // An artificial obstruction spanning the channel forces the fallback
    // in BuildCreek. The failed fit must expose no partial rates.
    const ChannelRock plug{r.Path[30].X,r.Path[30].Y,1.,0.,10.,10.,150.};
    r.Rocks={&plug,1};
    q.Build(f,r,land,true,&route,&basin);
    assert(!q.End && q.Supply.empty() && at(0,0,0).Segment<0);
    r.Rocks={};
    q.Build(f,r,land,true,&route,&basin);
    assert(q.Supply==original);
    q.Supply.pop_back();
    assert(at(0,0,0).Segment<0);
    q.Build(f,r,land);
    assert(q.Supply.empty() && at(0,0,0).Segment<0);
    std::printf("%d fitted rates PASS\n",cases);
}
