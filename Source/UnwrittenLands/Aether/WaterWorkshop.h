#pragma once
#include "FirstLight.h"
#include "RigImage.h"
#include "../Engineering/WorkshopWater.h"

namespace Aether {
// One isolated two-step transaction per accepted hold. The reservoirs live
// in the shore record. This outlet exists only inside the serial commit.
// No handle, grant, open valve or remaining work crosses that boundary.
struct WaterWorkshop {
    static bool turn(MR::Workbench& board,MR::Grant access,Ingenuity::Forge::Spatial::Stamp seen,
                     Id revision,Session& trip){
        using namespace Confluence::PortV1;
        namespace F=Ingenuity::Forge;
        const auto& w=trip.works;
        const auto& c=board.C;
        if(!trip.host||!trip.stock.graph.World||!w.balanced()||w.headerMl<5000||w.basinMl>25000||
           w.waterRevision!=revision||w.jam||w.signal||!trip.safeRules()||!trip.awake||trip.equipped||
           board.View.Seen!=seen||seen!=F::Spatial::Detail::Mark(access,c)||c.WaterClock||
           board.Previewed.Key.Sequence||board.Previewed.Ghost||board.Previewed.Lead||
           c.Power.Turning||c.Power.Electric||c.Power.Trip||c.Power.HeightM)return false;
        F::Spatial::Id wheel=0;
        for(int i=0;i<c.Built.Count;++i)if(c.Built.Parts[i].Type==F::Kind::Flywheel){
            if(wheel)return false;
            wheel=c.Built.Parts[i].Id;
        }
        auto candidate=std::make_unique<MR::Workbench>();
        candidate->C=c;candidate->Blade=board.Blade;candidate->Refresh(access);
        using U=std::uint32_t;
        auto key=[](Id id,U purpose){return StoreKey{U(id>>32),U(id),0x41455448u,purpose};};
        const auto world=key(trip.stock.graph.World,1);
        FStore high{world,key(trip.host,2),revision,w.headerMl*1000,30000000,(w.fallMm-30)*.001,1.};
        FStore low{world,key(trip.host,3),revision,w.basinMl*1000,30000000,0.,1.};
        FShaftPort port(high,low);
        F::WorkshopWater drive;
        if(!drive.Bind(*candidate,access,candidate->View.Seen,wheel,port,10))return false;
        int irrigation=0;
        double paid=0;
        for(Id tick=1;tick<=2;++tick){
            FRequest request{world,high.Id,low.Id,high.Revision,low.Revision,.5,.005,.005,0.,.8};
            auto out=drive.Advance(*candidate,access,port,tick,high,low,request);
            if(!out.Accepted||!out.Published||candidate->C.Power.Trip)return false;
            paid+=out.TakenJ;
            // The pump lifts 100 g through 20 cm per pulse, at a cost of
            // 0.30 J. Queue delivery until both turbine intervals close.
            if(w.gardenMl+irrigation<=1900&&port.TakeJ(tick,20,high,low,.30))irrigation+=100;
        }
        if(high.VolumeUL!=(w.headerMl-5000)*1000||low.VolumeUL!=(w.basinMl+5000)*1000||
           !drive.Retire(*candidate,access)||!(paid>0&&paid<=500.)||
           !MR::Detail::Balanced(candidate->C.Power))return false;
        if(!trip.millReceipt(access.Installation,Id(std::floor(paid*1.e6)),irrigation))return false;
        board.C=std::move(candidate->C);
        board.Refresh(access);
        return true;
    }
};
}
