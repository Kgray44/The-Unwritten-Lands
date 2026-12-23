// Standalone C++17. Compile with EXPLORER_TEST_MAIN. No engine or renderer.
#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerDrape.h"
#include <cassert>
#include <cstdio>
#include <cstring>

int main()
{
    using namespace ExplorerDrape;
    constexpr int Hem=Cloth::N-Cloth::W/2-1;
    {
        Cloth loadedSheet;
        int corrected=0;
        float worstReset=0.f, worstFit=0.f, peakStep=0.f, velocityError=0.f;
        for (float wind : {-620.f,0.f,575.f})
        for (float wet : {0.f,.5f,1.f})
        for (float speed : {0.f,430.f,760.f})
        {
            Frame load;
            load.Wind={wind,210.f,0.f};
            load.Velocity.x=speed;
            load.Gust=.64f;
            load.HemGust=.87f;
            loadedSheet.Fit(116,86,wet);
            for (int i=0;i<125;++i) loadedSheet.Advance(load,i==0);
            const auto old=loadedSheet.Position, prev=loadedSheet.Previous;
            const float travel=loadedSheet.TravelPhase,eddy=loadedSheet.EddyPhase;
            loadedSheet.FitPack(load);
            assert(!std::memcmp(&old,&loadedSheet.Position,sizeof(old)));
            load.Pack=true;
            loadedSheet.FitPack(load);
            assert(travel==loadedSheet.TravelPhase && eddy==loadedSheet.EddyPhase);
            for (int k=0;k<Cloth::N;++k)
            {
                const auto p=loadedSheet.Position[k];
                const float shift=(p-old[k]).Square();
                if (shift>0.f) ++corrected;
                if (k<Cloth::W || old[k].z<=load.Hips.z+2.f || std::abs(old[k].y)>=18.f)
                    assert(shift==0.f);
                const auto loss=(p-loadedSheet.Previous[k])-(old[k]-prev[k]);
                velocityError=std::max(velocityError,std::sqrt(loss.Square()));
                assert(loss.Square()<1.e-8f && loadedSheet.Moisture[k]==wet);
            }
            worstReset=std::max(worstReset,std::sqrt((old[Hem]-loadedSheet.Rest[Hem]).Square()));
            worstFit=std::max(worstFit,std::sqrt((old[Hem]-loadedSheet.Position[Hem]).Square()));
            for (int i=0;i<60;++i)
            {
                if (i==30) load.Pack=false;
                const Point prior=loadedSheet.Position[Hem];
                loadedSheet.Advance(load);
                const float step=std::sqrt((prior-loadedSheet.Position[Hem]).Square());
                assert(std::isfinite(step) && step<20.f);
                peakStep=std::max(peakStep,step);
            }
        }
        assert(corrected>0 && worstFit==0.f && worstReset>1.f);
        std::printf("PACK_CHANGE PASS 27 loads corrected=%d max_instant_hem_cm reset=%.3f fit=%.3f max_hem_step_cm=%.3f max_verlet_delta_error_cm=%.8f\n",
            corrected,worstReset,worstFit,peakStep,velocityError);
    }
}
#endif
