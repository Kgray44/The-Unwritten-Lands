#pragma once
#include "Verdant/Relics/Survivor.h"
#ifdef RELICS_MAPLE_PATH
#include "Verdant/Relics/TimberPath.h"
#endif

namespace SV=Verdant::Relics::Survivor;
static void CheckSurvivor(const V::World& w,const W::Canopy& trees,const F::Candidates& sites,const Rights& ground)
{
    const auto live=[](const SV::Pair& p,const F::Candidates& s){
        return p.Generation==Token+1 && s.Token==Token && p.Standing.Id==p.Fallen.Neighbour;
    };
    const auto storm=SV::Resolve(w,trees,sites,SV::StormLog,Token+1,ground,live);
    if (w.Digest!=0x845b1ddbu) {assert(!storm);return;}
    assert(storm && storm->Standing.Id==876186304598ull && storm->Standing.Form==102);
    for (const auto& e:sites.Logs)
    {
        const auto pair=SV::Resolve(w,trees,sites,e.Id,Token+1,ground,live);
        assert(pair && pair->Fallen==e && SV::Current(w,trees,sites,*pair,ground,live));
        const auto& p=pair->Standing;
        const auto& origin=e.Bed.Pose.Origin;
        assert(SV::Margin(sites,*pair,origin.X,origin.Y,0.).value()<0.);
        assert(!SV::Margin(sites,*pair,p.X,p.Y,-1.));
        if (e.Id==SV::MapleLog) assert(e.Past.Stage==Verdant::Relics::Phase::Weathered);
        if (e.Id==SV::SoftMaple) assert(e.Past.Stage==Verdant::Relics::Phase::Soft);
#ifdef RELICS_MAPLE_PATH
        namespace TP=Verdant::Relics::TimberPath;
        unsigned seen=0;
        const auto clearPath=[&](const SV::Pair& p,const TP::Lane& lane){
            assert(p==*pair && lane.Ordinal==seen++);
            return lane.X0==lane.X1 && lane.Y0==lane.Y1 && lane.LowM<lane.HighM;
        };
        const auto grant=[](const SV::Pair&,const TP::Stroke&){return std::optional<bool>{true};};
        const auto check=[&](double a,double b,const auto& path,const auto& owner){
            return TP::Inspect(w,trees,sites,*pair,a,b,ground,live,path,owner);
        };
        const auto idle=check(0.,0.,clearPath,grant);
        if (e.Id==SV::MapleLog)
        {
            assert(idle && seen==61 && idle->Start==e.Bed.Pose && idle->Finish==idle->Start &&
                idle->Landings==e.Keel && idle->MinBiteM>=.012 && idle->MaxBiteM<=.048);
            const auto yes=[](const auto&...){return true;};
            const auto no=[](const auto&...){return std::optional<bool>{false};};
            const auto stale=[](const auto&...){return std::optional<bool>{};};
            assert(!check(0.,0.,no,grant) && !check(0.,0.,stale,grant) &&
                !check(0.,0.,yes,no) && !check(0.,0.,yes,stale));
            assert(!check(-.01,0.,yes,grant) && !check(.01,0.,yes,grant) &&
                !check(0.,std::numeric_limits<double>::quiet_NaN(),yes,grant));
            // A denied swept hold cannot reach the transaction, even
            // when its endpoints satisfy the original terrain screen.
            const auto stop=[](const SV::Pair&,const TP::Lane& l){return l.Ordinal!=60;};
            const auto never=[](const auto&...){assert(false);return true;};
            assert(!check(0.,.001,stop,never));
        }
        else assert(!idle && !seen);
#endif
        auto drift=*pair;
        drift.Standing.Yaw+=.00001;
        assert(!SV::Current(w,trees,sites,drift,ground,live));
        drift=*pair;
        drift.Fallen.Bed.Pose.Up.Z+=.00001;
        assert(!SV::Current(w,trees,sites,drift,ground,live));
        drift=*pair;
        ++drift.Generation;
        assert(!SV::Current(w,trees,sites,drift,ground,live));
        std::cout<<"survivor "<<p.Id<<" standing="<<p.Form<<" fallen="<<e.Id<<" code="<<e.Code
                 <<" storm="<<e.Past.Storm<<" decay="<<e.Past.Decay<<"\n";
    }
    const auto denied=[](const auto&...){return std::optional<bool>{false};};
    const auto absent=[](const auto&...){return std::optional<bool>{};};
    assert(!SV::Current(w,trees,sites,*storm,ground,denied));
    assert(!SV::Current(w,trees,sites,*storm,ground,absent));
    assert(!SV::Current(w,trees,sites,*storm,absent,live));
    assert(!SV::Resolve(w,trees,sites,SV::StormLog,Token,ground,live));
    auto changed=sites;
    changed.Parts.front().X+=.00001; // unrelated arch still invalidates the packet
    assert(!SV::Current(w,trees,changed,*storm,ground,live));
    assert(!SV::Margin(changed,*storm,0.,0.,0.));
    changed=sites;
    for (auto& e:changed.Logs) if (e.Id==SV::StormLog) e.Past.Decay-=.01;
    assert(!SV::Resolve(w,trees,changed,SV::StormLog,Token+1,ground,live));
}
