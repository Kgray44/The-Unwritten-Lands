#pragma once
#include "Verdant/Relics/WindfallScene.h"
#include "../Zephyr/StormSite.h"
#ifdef RELICS_SCAR_SECTION
#include "ScarTest.h"
#endif

namespace Nurse=Verdant::Relics::NurseLog;
static void CommunityTest(const V::World& w,const W::Canopy& trees,const F::Candidates& sites,
    const std::vector<Deadwood::Item>& physical,const Rights& fixed,const Rights& other,
    const std::vector<Nurse::Growth>& realized,const W::CanopyLayer& early)
{
    const auto log=std::find_if(physical.begin(),physical.end(),[](const auto& item){
        return item.Event==Nurse::Treefall;
    });
    if (sites.Frame.Expected!=Nurse::Wood)
    {
        assert(log==physical.end());
        return;
    }
    assert(log!=physical.end());
    const auto available=[&](const Nurse::Volume& v,std::uint64_t t){
        const auto& c=v.Centre;
        return t==Token+1 && v.LowM<c.Z && c.Z<v.HighM && other(c.X,c.Y,v.RadiusM) &&
               fixed(c.X,c.Y,v.RadiusM);
    };
    const auto visible=[&](const Nurse::Growth& g,std::uint64_t t){
        return t==Token+1 && std::count(realized.begin(),realized.end(),g)==1;
    };
    const auto survey=[&](const auto& packet,const auto& item,std::uint64_t t){
        return Nurse::SurveySite(w,trees,t,packet,item,fixed,available,visible);
    };
    const auto site=survey(sites,*log,Token+1);
    assert(site && site->Past.Decay>.95 && site->Scar.RadiusM==Nurse::Radius);
    assert(!survey(sites,*log,Token));
    auto shifted=*log;
    shifted.Pose.Side.Z+=.00001;
    assert(!survey(sites,shifted,Token+1));
    auto changed=sites;
    for (auto& e:changed.Logs) if (e.Id==log->Event) e.Keel.back().ClearanceM+=.001;
    assert(!survey(changed,*log,Token+1));
    const auto hidden=[](const Nurse::Growth& g,std::uint64_t){return g.Code!=412;};
    assert(!Nurse::SurveySite(w,trees,Token+1,sites,*log,fixed,available,hidden));
    for (unsigned blocked=0;blocked<4;++blocked)
    {
        unsigned count=0;
        const auto obstacle=[&](const Nurse::Volume&,std::uint64_t)->std::optional<bool>{
            if (count++==blocked) return {};
            return true;
        };
        assert(!Nurse::SurveySite(w,trees,Token+1,sites,*log,fixed,obstacle,visible));
        assert(count==blocked+1);
    }
    const auto permits=[&](const Nurse::Plate::Key& key,Nurse::Use use,const Nurse::Volume& v){
        const auto& c=v.Centre;
        if (key.Surface!=23 || !available(v,key.Token)) return false;
        if (use==Nurse::Use::Debris)
            return early.ClearEvent(Token,c.X,c.Y,v.RadiusM,v.LowM,v.HighM,true)==true;
        return true;
    };
    // Never convert an unknown or an arbitrary refusal into a decoration.
    // Keep the original failed route, with the actual fixed root present.
    constexpr auto only=Nurse::Purpose::Deadwood;
    unsigned soil=0,approach=0,blocked=0,litter=0;
    const auto measured=[&](const Nurse::Plate::Key& k,Nurse::Use use,const Nurse::Volume& v){
        const bool pass=permits(k,use,v);
        if (use==Nurse::Use::Entrance)
        {
            if (!pass)
            {
                assert(!fixed(v.Centre.X,v.Centre.Y,v.RadiusM));
                blocked|=1u<<approach;
            }
            ++approach;
        }
        else if (use==Nurse::Use::SoilContact) ++soil;
        else ++litter;
        return pass;
    };
    assert(!Nurse::Assemble(w,trees,sites,*site,23,permits));
    const auto built=Nurse::Assemble(w,trees,sites,*site,23,measured,only);
    std::cerr<<"Deadwood soil="<<soil<<" approach="<<approach<<" blocked="<<blocked<<" debris="<<litter<<"\n";
    assert(soil==1 && approach==10 && blocked==7 && litter==10);
    assert(built && !built->Cavity && built->SoilMesh.Grade<=.23 && built->SoilMesh.Residual<=.018);
    assert(!Nurse::Assemble(w,trees,sites,*site,24,permits,only));
    StormSite::Check(w,trees,sites,*built);
    for (bool overrule:{true,false})
    {
        unsigned n=0;
        const auto invalid=[&](Nurse::Plate::Key k,Nurse::Use u,const Nurse::Volume& v){
            if (u==Nurse::Use::Entrance && n++==(overrule ? 0u : 3u)) return overrule;
            return permits(k,u,v);
        };
        assert(!Nurse::Assemble(w,trees,sites,*site,23,invalid,only));
    }
#ifdef RELICS_SCAR_SECTION
    CheckScarSection(*built);
#endif
    const auto& p=site->Scar.Centre;
    const auto key=built->SoilMesh.Stamp;
    const auto floor=built->SoilMesh.At(key,p.X,p.Y);
    assert(floor && std::abs(p.Z-floor->Height-.016)<1.e-8);
    for (const auto& pad:Verdant::Relics::Art::PlateFeet)
    {
        const auto q=site->Pose.At(pad.X,pad.Y);
        const auto hit=built->SoilMesh.At(key,q.X,q.Y);
        if (hit) assert(std::abs(hit->Height-q.Z)<1.e-8);
    }
    for (unsigned i=0;i<built->Drift.size();++i)
        assert(built->Drift[i].EventId==log->Event && built->Drift[i].Ordinal==Verdant::Relics::Slots+i);
    const auto& last=built->Drift.back();
    for (bool denyLane:{true,false})
    {
        const auto veto=[&](Nurse::Plate::Key stamp,Nurse::Use use,const Nurse::Volume& v)->std::optional<bool>{
            if (denyLane ? use==Nurse::Use::Entrance : v.Centre==last.Pose.Origin) return {};
            return permits(stamp,use,v);
        };
        assert(!Nurse::Assemble(w,trees,sites,*site,23,veto,only));
    }
    auto reversed=realized;
    std::reverse(reversed.begin(),reversed.end());
    const auto reverse=[&](const Nurse::Growth& g,std::uint64_t){return std::count(reversed.begin(),reversed.end(),g)==1;};
    const auto replay=Nurse::SurveySite(w,trees,Token+1,sites,*log,fixed,available,reverse);
    assert(replay==site && Nurse::Assemble(w,trees,sites,*replay,23,permits,only)==built);
    std::cout<<"Soil grade="<<built->SoilMesh.Grade<<" debris="<<built->Drift.size()<<" ";
    std::cout<<std::setprecision(12)<<"NurseLog "<<log->Event<<" decay="<<site->Past.Decay<<" moss="
             <<site->Past.Moss<<" fungi="<<site->Past.Fungi<<" scar "<<p.X<<" "<<p.Y<<" "<<p.Z
             <<" holds=4 growth=3 PASS\n";
}
