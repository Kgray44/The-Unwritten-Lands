#pragma once
#include "Aether/WingCell.h"
#include <cassert>

namespace Glide {
struct Reading { double kg,work,impulse,height; };
inline Reading pass(Aether::Session& s,int hz,double rain){
    Aether::WingCell cell;
    auto rig=Kestrel::StockRig();
    rig.MassKg+=cell.payload(s);
    Kestrel::MovementState state{Kestrel::Equipped(1,2,3)};
    state.Equipment.Mode=Kestrel::Phase::Loaded;state.Equipment.Open=1;
    Kestrel::Vec v{14,0,-1};
    const double dt=1./hz;
    double height=20;
    for(int i=0;i<2*hz;++i){
        Kestrel::FrameInput f{1,2,3,unsigned(i+1),7,i*dt,dt,v*100,{},1.2,
            {true,true,true,true,true,false},{0.,i>hz?.3:0.,1}};
        auto proposal=Kestrel::ProposeMovement(rig,state,f);
        assert(proposal.Valid);
        if(!i){
            auto blocked=f;blocked.Allowed.Clear=false;
            const auto fold=Kestrel::ProposeMovement(rig,state,blocked);
            assert(fold.Valid&&fold.Next.Equipment.Mode==Kestrel::Phase::Folded);
            assert(!cell.thrust(s,fold,blocked,rig.MassKg,rain).Length());
        }
        auto assist=cell.thrust(s,proposal,f,rig.MassKg,rain);
        assert(!cell.thrust(s,proposal,f,rig.MassKg,rain).Length());
        assert(!assist.z);
        state=proposal.Next;
        v=v+((proposal.AccelerationCmS2+assist)*.01-Kestrel::Vec{0,0,9.81})*dt;
        height+=v.z*dt;
    }
    return {rig.MassKg,cell.work,cell.wakeNs.Length(),height};
}
}
