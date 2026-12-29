#pragma once
#include "SpellScore.h"
#include "FallStudy.h"
#include "Kingfisher.h"

namespace Aether {
// An unpublished receiver image. Preview and commit take the same steps.
// The score contains only instructions. Head, water, nutrients and the
// spring always belong to the receiving workshop.
struct Rainwright {
    Works station;
    Outing lot;
    FallStudy field;
    Kingfisher cup;

    const char* settle(const SpellScore::Sheet& sheet,int age,Id seconds,const Custody& stock,Id clock){
        if(!field.learned||!station.installed||stock.parent(52)!=53||!station.divertedMl)
            return "Fit the wheel, store local water and learn Dew Stitch.";
        if(!station.balanced()||station.jam||!station.sensor||station.signal||cup.left)
            return "Stop the siphon, check water, release the brake and connect the probe.";
        auto advance=[&](Id n){
            station.wasteJ+=std::min<Id>(lot.vibrationJ,n)+std::min<Id>(lot.projection,n);
            lot.advance(n);
        };
        const int count=int(std::min<Id>(seconds,sheet.duration-age));
        for(int i=0;i<count;++i){
            advance(1);
            const int t=age+i;
            const auto* c=sheet.waterAt(t);
            if(!c)continue;
            if(c->flow()){
                if(!cup.start(station,c->flow(),0))return "Check the pressure head, header volume and basin capacity.";
                if(t==c->start)station.wasteJ+=2;
                // One real, metered stroke. The score owns future timing.
                cup.run(station,1,0);
                cup.stop();
            }else if(c->kind=="dew"){
                if(!field.irrigate(station,lot,stock,clock+i))
                    return "Dew needs 100 mL, a clear garden inlet, nutrients and a receptive shoot.";
            }else if(!cup.ring(lot)){
                return "Cup needs 1 J and a quiet bell. Try a taller or longer jet before the strike.";
            }
        }
        advance(seconds-count);
        return station.balanced()?nullptr:"Water balance changed.";
    }
    std::string report()const{
        std::ostringstream o;
        o<<std::fixed<<std::setprecision(3)
         <<"Header "<<station.headerMl<<" mL   ·   basin "<<station.basinMl<<" mL   ·   roots "<<station.rootMl<<" mL\n"
         <<"Shoot "<<lot.plot.VolumeCm3<<" cm³   ·   nutrients "<<lot.nutrients<<"   ·   spring "<<cup.springJ
         <<" J   ·   bell "<<lot.vibrationJ<<" s   ·   struck "<<cup.struckJ<<" J\n"
         <<"Drop "<<cup.dropJ<<" J   ·   spray heat "<<cup.heatJ<<" J   ·   root head "<<field.liftJ<<" J\n";
        return o.str();
    }
};
}
