#pragma once
#include "../Engineering/WorkshopDrive.h"
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace Compass::Laboratory {
// In-memory, owner-independent specimen of the exact production Ingenuity
// workbench. Never attach a live actor, inventory, save, or external grant.
enum class MotorSpecimen { Free, Brake, Reversed };
struct MotorReading {
    std::uint64_t Tick=0;
    double HandRadS=0.,ShaftRadS=0.,MotorV=0.,MotorA=0.,TorqueNm=0.;
    double InputJ=0.,KineticJ=0.,HeatJ=0.,WindingJ=0.,LoadJ=0.,ResidualJ=0.;
    bool ContactClosed=false,ContactPending=false;
};
class MotorFixture {
    using Workbench=Ingenuity::Forge::Spatial::Workbench;
    using Grant=Ingenuity::Forge::Spatial::Grant;
    using Operation=Ingenuity::Forge::Spatial::Operation;
    using Id=Ingenuity::Forge::Spatial::Id;
    std::unique_ptr<Workbench> W;
    Grant G{1,1,Ingenuity::Forge::Spatial::Access::Edit};
    Id Motor=0,Contact=0;
    std::uint64_t Tick=0;
    bool Failed=false;
    std::vector<MotorReading> Log;
    MotorSpecimen Specimen=MotorSpecimen::Free;
    static constexpr std::uint64_t TickLimit=7200;
    bool Act(Operation Op,Id Item=0){
        using namespace Ingenuity::Forge::Spatial;
        return W->Act(G,W->View.Seen,Op,Item).Status==Result::Committed;
    }
    Id Install(const Ingenuity::Forge::Spatial::Request& Q){
        using namespace Ingenuity::Forge::Spatial;
        const auto P=W->Preview(G,W->View.Seen,Q);
        if(P.State.Status!=Result::Preview||W->Submit(G,P.Key).Status!=Result::Committed)return 0;
        return P.Item;
    }
    std::optional<MotorReading> Observe() const{
        const auto& M=W->C.Power;const auto& N=W->C.Network;
        const auto& L=W->C.Built;
        const auto Measures=W->View.Inspect(Motor).Measures;
        const auto Index=L.Index(Contact);
        if(!N.Valid||M.Trip||Index<0||!Measures.MotorV||!Measures.MotorA||!Measures.MotorNm)return {};
        MotorReading R{Tick,M.Omega,M.RotorRadS,*Measures.MotorV,*Measures.MotorA,*Measures.MotorNm,
            M.InputJ,M.Kinetic(N),M.HeatJ,M.WindingJ,M.LoadJ,M.Balance(N),L.Parts[Index].Closed,W->Blade.Pending};
        for(double V:{R.HandRadS,R.ShaftRadS,R.MotorV,R.MotorA,R.TorqueNm,R.InputJ,R.KineticJ,R.HeatJ,R.WindingJ,R.LoadJ,R.ResidualJ})
            if(!std::isfinite(V))return {};
        if(std::abs(R.ResidualJ)>1.e-6)return {};
        return R;
    }
public:
    static constexpr double StepSeconds=1./120.;
    bool Active()const{return bool(W);}
    bool Faulted()const{return Failed;}
    MotorSpecimen CurrentSpecimen()const{return Specimen;}
    const std::vector<MotorReading>& Readings()const{return Log;}
    const MotorReading* Latest()const{return Log.empty()?nullptr:&Log.back();}
    // Explicit specimen selection. Every part is placed through the same
    // production preview/commit checks as workshop geometry. All IDs live
    // inside this private Workbench and never become rewardable world items.
    bool Open(MotorSpecimen Mode,bool Confirmed){
        using namespace Ingenuity::Forge;
        using namespace Ingenuity::Forge::Spatial;
        if(!Confirmed||W||static_cast<unsigned>(Mode)>2)return false;
        W=std::make_unique<Workbench>();W->Refresh(G);
        auto Reject=[&](){W.reset();Motor=Contact=0;Failed=true;return false;};
        if(!Act(Operation::Starter))return Reject();
        const auto Generator=W->C.Built.Parts[7].Id;
        auto Plate=Make(Kind::Switch);Plate.Pos={33.,65.,190.};Contact=Install(Placement{Plate});
        auto Fit=[&](Kind K,double X){auto P=Make(K);P.Pos={X,130.,142.};return Install(Placement{P});};
        if(!Contact||!Fit(Kind::Bearing,35.)||!Fit(Kind::Shaft,0.))return Reject();
        Motor=Fit(Kind::Motor,-27.);
        if(!Motor||!Fit(Kind::Flywheel,17.)||(Mode==MotorSpecimen::Brake&&!Fit(Kind::Brake,0.)))return Reject();
        const int Reverse=Mode==MotorSpecimen::Reversed?1:0;
        if(!Install(Wire{0,Generator,Contact,0,0})||!Install(Wire{0,Contact,Motor,1,Reverse})||
           !Install(Wire{0,Motor,Generator,1-Reverse,1}))return Reject();
        if(!W->C.Network.Valid||W->C.Network.OutputJ<=0.)return Reject();
        Tick=0;Specimen=Mode;Failed=false;Log.clear();Log.reserve(TickLimit+1);
        const auto Initial=Observe();if(!Initial)return Reject();
        Log.push_back(*Initial);return true;
    }
    bool ToggleCrank(){return W&&!Failed&&Act(Operation::Crank);}
    bool ToggleContact(){return W&&!Failed&&Act(Operation::Switch,Contact);}
    // No wall-time pumping. Each click advances at most one second of the
    // exact fixed-step specimen. Stop on loss of energy reconciliation.
    unsigned Advance(unsigned Count){
        if(!W||Failed||!Count||Count>120)return 0;
        unsigned Done=0;
        while(Done<Count&&Tick<TickLimit){
            if(!W->C.Power.Turning&&!W->Blade.Pending)break;
            const double Accepted=W->Advance(G,StepSeconds);
            if(!std::isfinite(Accepted)||Accepted<0.||Accepted>StepSeconds+1.e-9){Failed=true;break;}
            ++Tick;
            const auto R=Observe();
            if(!R){Failed=true;break;}
            Log.push_back(*R);++Done;
        }
        return Done;
    }
    // Explicit reset discards only this memory-only specimen; no save path,
    // actor, active world or shared owner can be mutated.
    bool Reset(bool Confirmed){
        if(!Confirmed||!W)return false;
        const auto Mode=Specimen;W.reset();Motor=Contact=0;return Open(Mode,true);
    }
    bool Close(bool Confirmed){
        if(!Confirmed||!W)return false;
        W.reset();Motor=Contact=0;Log.clear();Tick=0;Failed=false;return true;
    }
};
}
