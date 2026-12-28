#include "Quartermaster/PassiveMoistureTrace.h"
#include <cassert>
#include <iostream>
#include <initializer_list>
using namespace Quartermaster;
using namespace Quartermaster::PassiveMoisture;
int main(){
    unsigned plots=0,samples=0;
    for(std::uint64_t seconds:{1ull,2ull,7ull,8ull,9ull,60ull,3600ull,604800ull})
    for(std::int64_t initial:{0ll,250000ll,1000000ll,2000000ll})
    for(std::int64_t ambient:{0ll,500000ll,2000000ll})
    for(std::int64_t tau:{1ll,300ll,86400ll,31622400ll}){
        MoistureState start;start.World=1;start.Item=2;start.Time=100;start.DryGrams=987;start.Ppm=initial;
        MoistureInterval interval;interval.World=1;interval.Item=2;interval.Start=100;interval.End=100+seconds;
        interval.PassivePpm=interval.KilnPpm=ambient;interval.PassiveTau=interval.KilnTau=tau;
        const auto plan=AdvanceMoisture(start,interval,true);assert(plan.Status==MoistureResult::Applied);
        const auto original=plan.State;
        for(int step=0;step<=8;++step){
            const auto plot=Trace(original,step);assert(plot&&plot->Cursor()&&plot->Last==int(std::min<std::uint64_t>(8,seconds)));
            assert(plot->Focus==step%(plot->Last+1)&&plot->Samples[0].Ppm==initial&&plot->Samples[plot->Last].Ppm==original.Ppm);
            for(int n=0;n<=plot->Last;++n){
                const auto at=plot->Samples[n];
                assert(at.Second==seconds*std::uint64_t(n)/std::uint64_t(plot->Last));
                assert(at.WaterUg==original.DryGrams*at.Ppm&&at.Ppm>=std::min(initial,ambient)&&at.Ppm<=std::max(initial,ambient));
                if(n){const auto prev=plot->Samples[n-1];assert(at.Second>prev.Second);assert(initial<=ambient?at.Ppm>=prev.Ppm:at.Ppm<=prev.Ppm);}
                ++samples;
            }
            ++plots;
        }
        assert(plan.State==original);
        assert(!Trace(start,0)&&!Trace(original,-1)&&!Trace(original,9));
        auto bad=original;bad.Ppm=2000001;assert(!Trace(bad,0));
        bad=original;bad.Last.ControlSafe=true;assert(!Trace(bad,0));
        bad=original;bad.Last.KilnWatts=1;assert(!Trace(bad,0));
        bad=original;++bad.Revision;assert(!Trace(bad,0));
    }
    Plot forged;forged.Last=99;forged.Focus=99;assert(!forged.Cursor());
    std::cout<<"PASS "<<plots<<" passive interval plots, "<<samples<<" exact original-datum sample stops, wet/dry transitions and powered/stale/malformed refusal\n";
}
