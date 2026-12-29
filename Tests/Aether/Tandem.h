#pragma once
#include "Aether/Reach.h"
#include "Aether/SternDrive.h"
#include "Driftwood/Hydrostatics.h"

// An isolated two-seat tow tank for the Linux host. It borrows no
// generated boat and persists no passenger, hull pose or credentials.
// Only accepted work on the actual session's core survives the test.
struct Tandem {
    using Id=Aether::Id;
    Aether::SternDrive drive;
    Driftwood::Hull hull;
    Driftwood::State body;
    Id handle=0,next=0,started=0;
    double impulse=0,work=0;
    Tandem(){hull.count=2;body.keel.z=-hull.draft();}
    void clear(){drive.reset();handle=next=0;}
    bool invite(const Aether::Session& s,Id passenger,Id epoch,Id nonce){
        if(handle||!nonce)return false;
        Aether::Pilot seats{s.stock.graph.World,44,1,passenger,2,true,true,passenger,epoch};
        if(!drive.invite(s,seats,1,s.elapsed*1000))return false;
        handle=nonce;next=1;started=s.elapsed;
        return true;
    }
    bool answer(const Aether::Session& s,Id sender,Id grant,Id serial,bool accept){
        if(!handle||grant!=handle||serial!=next||sender!=drive.seat.passenger||
           (accept&&drive.accepted))return false;
        const bool ok=drive.answer(s,drive.seat,sender,drive.pending,s.elapsed*1000,accept);
        if(!ok||!accept)clear();else ++next;
        return ok;
    }
    bool run(Aether::Reach& shore,double bed,double wallX){
        if(!handle||!drive.accepted)return false;
        // Atomic one-second input. Never deliver an unpaid frame or
        // debit a rejected sweep. Ordinary seat control stays with Driftwood.
        auto candidate=shore;
        auto trial=*this;
        auto& s=candidate.model;
        if(s.elapsed!=started||s.elapsed>UINT64_MAX/1000-1){clear();return false;}
        using namespace Driftwood;
        Water cells[Contacts],blades[2];
        for(auto& point:cells)point={true,0,bed,{}, {0,0,1},{}};
        // A vertical gate crosses the entire tank. Project a conservative
        // box around the cedar lines onto its normal at each solver step.
        auto clears=[&](const State& b){
            const double extent=HalfLength*std::abs(std::cos(b.yaw))+
                Section(0).beam*std::abs(std::sin(b.yaw));
            return b.keel.x+extent<wallX;
        };
        if(!clears(body)){clear();return false;}
        Stroke strokes[2];
        for(int i=1;i<=120;++i){
            const Id time=s.elapsed*1000+i*1000/120;
            auto& motor=trial.drive;
            if(!motor.control(s,motor.seat,time,true)){clear();return false;}
            const double paid=motor.supply(s,motor.seat,time,1./120.,intake(cells));
            if(!paid){clear();return false;}
            const auto r=advance(trial.body,trial.hull,cells,strokes,blades,{},1./120.,paid);
            if(!(r.jetJ>0&&r.jetJ<=10.*paid+1.e-9&&r.ground<=0&&
                 std::abs(r.jetReactionNs.length()-r.jetN/120.)<1.e-9&&
                 clears(trial.body)&&trial.body.keel.length()<10.)){clear();return false;}
            trial.impulse+=r.jetN/120.;trial.work+=r.jetJ;
        }
        if(!candidate.command("advance 1")){clear();return false;}
        ++trial.started;
        *this=trial;shore=std::move(candidate);
        return true;
    }
};
