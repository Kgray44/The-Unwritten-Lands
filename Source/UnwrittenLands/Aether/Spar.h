#pragma once
#include "Mooring.h"
#include "../Keystone/Measurements.h"

namespace Aether {
// Two reversible uses of one intact field member. Support 53 is the
// existing station, including its paired pads. No new inventory roots.
struct Spar {
    Quartermaster::InstalledSet mount{1,53,1};
    bool courier=false,far=false,loaded=false;
    int remaining=0;
    double workJ=0,plannedJ=0;
    int escrow=0;
    Id member()const{return mount.Count?mount.Members[0].Ref.Item:0;}
    static bool action(std::string_view c){
        return c=="mount crane 101"||c=="mount crane 102"||c=="mount courier 101"||
            c=="mount courier 102"||c=="unlash"||c=="sling parcel"||c=="receive parcel"||
            c=="cross span"||c=="catch spar";
    }
    static bool fits(const Quartermaster::PackedForm& form,const Quartermaster::HistoryFacts& facts){
        auto span=Keystone::ReadLength(form.EnvelopeMm[0],Keystone::Unit::Millimetres);
        return span&&*span==1400000&&form.MassGrams==720&&form.EnvelopeMm[1]==38&&form.EnvelopeMm[2]==38&&
            (facts.Known&(Quartermaster::KnownMass|Quartermaster::KnownLength))==(Quartermaster::KnownMass|Quartermaster::KnownLength)&&facts.LengthMm==1400&&facts.MassGrams==720;
    }
    bool valid(const Custody& stock)const{
        return mount.World==stock.graph.World&&Quartermaster::ValidInstalledSet(mount)&&
            mount.Count<=1&&mount.Assembly==53&&remaining>=0&&remaining<=3&&
            (member()?((member()==101||member()==102)&&stock.parent(member())==53):
                !loaded&&!far&&!remaining&&!courier)&&loaded==(stock.parent(307)==53);
    }
    // Three paid seconds. Vertical rise, translation, passive descent.
    // The old berth stays reserved until touchdown. A catch dissipates
    // the entire packet at that berth, never returns prepaid work.
    void settle(Id seconds,double& heat){
        if(!remaining)return;
        remaining-=int(std::min<Id>(remaining,seconds));
        if(!remaining){
            far=!far;workJ+=plannedJ;plannedJ=0;
            heat+=escrow;escrow=0;
        }
    }
    int move(const std::string& c,Custody& stock,Passage& pad,int ballast,int peak){
        if(!member())return -1;
        if(c=="catch spar"&&remaining){remaining=0;return 0;}
        if(remaining||!pad.loaded||pad.occupied||pad.reserved)return -1;
        if(c=="sling parcel"&&!loaded&&pad.away==far&&stock.move(307,far?306:305,53)){
            loaded=true;return 0;
        }
        if(c=="receive parcel"&&loaded&&stock.move(307,53,far?306:305)){
            loaded=false;pad.away=far;pad.cancelTrip();++pad.destinationRevision;
            return 0;
        }
        if(c!="cross span"||(!courier&&ballast<1000))return -1;
        const auto index=Quartermaster::FindPack(stock.graph,307);
        if(index>=stock.graph.Count)return -1;
        const double cargo=loaded?stock.graph.Nodes[index].Shell.MassGrams*.001:0.;
        const double mass=(courier?.72:0.)+cargo;
        // 0.6 m stroke in one second, triangular velocity, peak 1.2 m/s.
        // Crane has a stationary jib, courier also lifts its own spar.
        const double useful=mass*(9.81*.4+.5*1.2*1.2);
        const int cost=int(std::ceil(useful/.75))+(courier?6:3);
        if(cost>peak||mass*9.81>15||(!courier&&cargo*9.81*.6>ballast*.001*9.81*.35))return -1;
        plannedJ=useful;escrow=cost;remaining=3;
        return cost;
    }
};
}
