#include "../Source/UnwrittenLands/CoastDischarge.h"
#include <cassert>
#include <cstdio>

using namespace Coast;

int main()
{
    int cases=0,stationCount=0,skipped=0;
    for (double radius : {256.,512.,1024.})
    for (U32 seed : {1166u,109u,31u,456u,3328u})
    {
        Field f{seed,radius,84.};
        const double cell=radius/128.;
        std::vector<double> h(257*257);
        for(int k=0;k<257*257;k++)
            h[k]=100.*TerrainHeight(f,5,cell*(k%257-128),cell*(k/257-128));
        auto height=[&](int k){return h.at(k);};
        int reads=0;
        auto land=[&](double x,double y){
            ++reads;
            auto q=RillFace(x/cell,y/cell);
            int k=(q.Y+128)*257+q.X+128;
            return q.At(height(k),height(k+q.Step),height(k+257*q.Step))*.01;
        };
        Rill river;
        river.Build(f,TraceCreek(f,5,true,height),height,true,true);
        Discharge result;
        result.Build(f,river,land);
        const int actual=reads;
        int end=0;
        double rate=.85;
        constexpr int divisions=Discharge::Subdivisions;
        for (;end+1<river.Count && river.Path[end+1].Z>.75;++end)
        {
            for (int j=0;j<divisions;++j)
            {
                const auto s=Discharge::Sample(f,river,land,end,double(j)/divisions);
                if (!(s.Raw>0. && s.Area>.001)) { rate=0.; break; }
                rate=std::min(rate,.84*s.Flow(32.));
            }
            if (!rate) break;
        }
        if (!end || rate<=0.) { end=0; rate=0.; }
        assert(end==result.End && rate==result.Rate);
        if (!end) continue;
        const int baseline=2*end*divisions*Discharge::Strips;
        assert(actual<=baseline);
        for (int i=0;i<end;++i)
        for (int j=0;j<divisions;++j)
        {
            const auto s=Discharge::Sample(f,river,land,i,double(j)/divisions);
            assert(s.Fit(rate)==result.Gains[i*divisions+j]);
        }
        ++cases;
        stationCount+=end*divisions;
        skipped+=baseline-actual;
        printf("%.0f %u stations %d reads %d/%d\n",radius,seed,end*divisions,actual,baseline);
    }
    assert(cases>=5 && skipped>0);
    printf("PASS %d valid routes, %d exact gains, skipped %d ground reads\n",cases,stationCount,skipped);
}
