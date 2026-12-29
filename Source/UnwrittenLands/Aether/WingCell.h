#pragma once
#include "FirstLight.h"
#include "../Kestrel/MovementBoundary.h"

namespace Aether {
// The staff is the detachable drive. The installed shell, shaft and
// fittings stay aboard even after the one-second winding goes dark.
struct WingCell {
    Id frame=0,rig=0,revision=0;
    double left=0,work=0;
    Kestrel::Vec wakeNs{};
    static double payload(const Session& s){
        if(!s.host||!s.awake||!s.wingMounted||!s.stock.complete(s.shaft))return 0;
        const auto& g=s.stock.graph;
        const auto pack=Quartermaster::EvaluateGraph(g);
        const auto at=Quartermaster::FindPack(g,Custody::Staff);
        if(pack.Status!=Quartermaster::PackResult::Ready||at>=g.Count)return 0;
        return pack.Gross[at]*.001;
    }
    // Called after movement, sweep and pilot ownership accept the frame.
    // A cut dissipates the tail. Flight state is never restored as input.
    Kestrel::Vec thrust(Session& s,const Kestrel::MovementProposal& step,
            const Kestrel::FrameInput& f,double kg,double rain){
        const auto& e=step.Next.Equipment;
        if(frame>=f.Frame)return {};
        if(!step.Valid||!f.Allowed.Authorized||!f.Allowed.Equipped||!f.Allowed.Airborne||!f.Allowed.Enabled||
           !Kestrel::ValidAttitude(step.Next.Wing)||step.Next.LastFrame!=f.Frame||
           e.Mode!=Kestrel::Phase::Loaded||!e.RigId||e.RigId!=f.RigId||e.World!=f.World||
           e.RigRevision!=f.RigRevision||!f.Allowed.Clear||f.Allowed.LineActive||
           !(kg>=25&&kg<=300&&rain>=0&&rain<=1&&f.Delta>0&&f.Delta<=.25)||
           !f.VelocityCmS.Finite(20000)||!f.WindMs.Finite(100)||!payload(s)||
           (rig&&(rig!=e.RigId||revision!=e.RigRevision))||!s.canFly()){
            left=0;return {};
        }
        frame=f.Frame;rig=e.RigId;revision=e.RigRevision;
        if(!left){
            if(!s.fireWing())return {};
            left=1;
        }
        const double dt=std::min(f.Delta,left);
        left-=dt;
        if(left<1.e-9)left=0;
        const auto yaw=step.Next.Wing.Yaw;
        const Kestrel::Vec axis{std::cos(yaw),std::sin(yaw),0};
        const auto speed=std::max(0.,axis.Dot(f.VelocityCmS*.01-f.WindMs));
        // 10 W dry or 5 W in heavy rain. Include finite-step kinetic
        // work and a 1 kg/s reaction stream. Residual input becomes heat.
        const auto power=10.-5.*rain;
        const auto force=std::min(2.,2*power/(speed+std::sqrt(speed*speed+2*power*(1+dt/kg))));
        work+=dt*(force*speed+.5*force*force*(1+dt/kg));
        wakeNs=wakeNs-axis*(force*dt);
        return axis*(100*force*dt/(kg*f.Delta));
    }
};
}
