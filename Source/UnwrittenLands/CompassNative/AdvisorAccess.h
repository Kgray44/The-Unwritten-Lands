#pragma once
#include "CoreMinimal.h"
#include "../Compass/Advisor.h"
#include "../ObservatoryAccess.h"
namespace Compass::Native {
// Development game only, using the already-owned Observatory. No extra
// per-frame sampler, no benchmark or recording is started by opening Compass.
struct AdvisorReading {
    bool Available=false,Recording=false,Owned=false,Historical=false;
    std::optional<Advisor::Snapshot> Reading;
};
class FAdvisorCapture {
    uint64 OwnedGeneration=0;
public:
    FAdvisorCapture()=default;FAdvisorCapture(const FAdvisorCapture&)=delete;FAdvisorCapture& operator=(const FAdvisorCapture&)=delete;
    ~FAdvisorCapture(){Stop();}
    bool Start(const Advisor::FrameGoal& goal,bool bExplicit){
        check(IsInGameThread());
#if !UE_BUILD_SHIPPING
        auto budget=Advisor::Budget(goal);
        if(!bExplicit||!budget||goal.Clock!=Advisor::Rate::Engine||OwnedGeneration)return false;
        auto* owner=Unwritten::Observatory::Session(true);
        if(!owner||owner->Read().Active()||!owner->Start(*budget,true))return false;
        OwnedGeneration=owner->Generation();return true;
#else
        (void)goal;(void)bExplicit;return false;
#endif
    }
    void Stop(){
#if !UE_BUILD_SHIPPING
        if(!OwnedGeneration)return;
        check(IsInGameThread());
        if(auto* owner=Unwritten::Observatory::Session(false);owner&&owner->Read().Active()&&owner->Generation()==OwnedGeneration)owner->Stop();
#endif
        OwnedGeneration=0;
    }
    AdvisorReading Read()const{
        check(IsInGameThread());AdvisorReading state;
#if !UE_BUILD_SHIPPING
        state.Available=true;
        if(auto* owner=Unwritten::Observatory::Session(false)){
            state.Recording=owner->Read().Active();state.Historical=!state.Recording;state.Owned=state.Recording&&OwnedGeneration&&owner->Generation()==OwnedGeneration;
            const auto summary=owner->Read().Snapshot();
            if(summary.Count){const auto now=owner->NowMs();state.Reading=Advisor::From(summary,state.Historical?summary.CapturedMs:now.Get(summary.CapturedMs));}
        }
#endif
        return state;
    }
};
}
