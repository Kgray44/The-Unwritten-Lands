#pragma once
#include "FirstLight.h"
#include "../Engineering/WalkInstall.h"

namespace Aether {
// Contact charger on an isolated pack. No independent clock or copy of
// the cell. The board owner re-aims at the positive terminal each frame.
struct WorkshopTap {
    using Hit=Ingenuity::Forge::Spatial::WalkInstall;
    using Board=Ingenuity::Forge::Spatial::Workbench;
    using Right=Ingenuity::Forge::Spatial::Grant;
    Hit contact{};
    Id core=0,rules=0;
    double since=0,last=0;
    void reset(){*this={};}
    const char* hold(Board& w,Right grant,const Hit& hit,Session& s,double now){
        namespace S=Ingenuity::Forge::Spatial;
        auto& c=w.C;auto& p=c.Power;
        auto refuse=[&](const char* reason){reset();return reason;};
        if(!std::isfinite(now)||now<0||hit.Mode!=Hit::Tool::Start||hit.Source||
           !hit.Item||hit.Item!=p.CellId||hit.Pin!=0||
           hit.Seen!=S::Detail::Mark(grant,c)||hit.Gate.Status!=S::Result::Available||
           S::Detail::Check(grant,c,w.Blade,true).Status!=S::Result::Available||
           w.Previewed.Key.Sequence||w.Previewed.Ghost||w.Previewed.Lead)
            return refuse("Aim at the stationary workshop battery post 0. Release any wire.");
        const int i=c.Built.Index(p.CellId);
        int posts=0;
        for(int n=0;n<c.Built.Wires;++n){
            const auto& wire=c.Built.Cables[n];
            if(wire.A==p.CellId)posts|=1<<wire.From;
            if(wire.B==p.CellId)posts|=1<<wire.To;
        }
        if(!c.Network.Valid||i<0||i!=c.Network.Motor.Cell||posts!=3||
           !((hit.Target-c.Built.Parts[i].Post(0)).Norm()<.001)||p.Trip||p.HeightM||
           !(std::abs(p.Balance(c.Network))<1.e-6)||!(p.StoredJ>=10.))
            return refuse("Charge the wired pack to 10 J, ground the load and open both switches.");
        if(!s.canTakePulse())return refuse("Stow the staff with its seated core. Leave 8 J free.");
        if(!contact.Item||!contact.Same(hit)||s.stock.core.revision!=core||s.revision!=rules||
           now<last||now-last>.25){
            contact=hit;core=s.stock.core.revision;rules=s.revision;since=last=now;
            return "Keep contact for one second. 10 J input, 8 J to the crystal.";
        }
        last=now;
        if(now-since<1.)return nullptr;
        // 10 J at 12 V over 1 s, below the pack's discharge limit.
        // Converter and internal resistance together dissipate 2 J.
        static_assert(10.<=Ingenuity::Forge::Copper::PackDC::Volts*Ingenuity::Forge::Copper::PackDC::DischargeA);
        s.takePulse();
        p.StoredJ-=10.;p.HeatJ+=2.;p.ExportedJ+=8.;
        ++c.Revision;w.Refresh(grant);reset();
        return "Battery -10 J. Crystal +8 J. Charger heat 2 J.";
    }
};
}
