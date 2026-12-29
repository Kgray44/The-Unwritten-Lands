#pragma once
#include "../Engineering/Forge.h"
#include "Receiver.h"
#include "Custody.h"
namespace Aether {
// A bench-scale sector of the tower. Fixture dimensions in centimetres.
// The observer turns the crank by hand. Only the display draws the cell.
struct Observatory {
    int bearing=0,aurora=0,turns=0;
    bool clash=false;
    Id repairedBy=0,operatorId=0;
    static bool fits(double offset){
        using namespace Ingenuity::Forge;
        auto shaft=Make(Kind::Shaft),race=Make(Kind::Bearing);
        shaft.Pos={0,-40,142};race.Pos={35,-40+offset,142};
        return Compare(shaft,race).Status==State::Good;
    }
    auto mesh()const{
        using namespace Ingenuity::Forge;
        auto driver=Make(Kind::Gear,20),ring=Make(Kind::Gear,20);
        driver.Pos={0,-40,142};ring.Pos={0,0,142};
        driver.Spin=turns*Tau/12.;
        ring.Spin=(clash?0.:Tau/40.)-driver.Spin;
        return Compare(driver,ring);
    }
    const char* fault(const Circuit& c)const{
        if(aurora)return "Optical display already funded.";
        if(!bearing)return "Seat the bearing.";
        if(mesh().Status!=Ingenuity::Forge::State::Good)return "Teeth clash. Use phase.";
        if(bearing<2)return "Replace the broken crystal.";
        if(bearing<3||!c.contact||c.separationCm>c.cutCm)return "Open conductor.";
        if(c.cell.Tripped)return "Breaker open.";
        if(bearing<4||turns!=3)return "Ring off index. Turn or align.";
        if(c.cell.StoredJ<40)return "Cell needs 40 J.";
        return nullptr;
    }
    int repair(const std::string& cmd,Custody& stock,Circuit& dc){
        if(aurora)return -1;
        if(cmd=="bearing"&&!bearing&&fits(0)&&stock.move(401,32,400)){
            repairedBy=Custody::Maker;bearing=1;return 0;
        }
        if(!bearing)return -1;
        if(cmd=="jam gears"||cmd=="phase"){clash=cmd=="jam gears";return 0;}
        if(cmd=="seat"&&bearing==1&&stock.move(402,32,400)){bearing=2;return 0;}
        if(cmd=="wire"&&bearing==2&&stock.move(403,32,400)){bearing=3;return 0;}
        if((cmd=="turn ring"||cmd=="align")&&bearing>=3){
            auto next=*this;
            const int count=cmd=="turn ring"?1:(3-turns+12)%12;
            for(int i=0;i<count;++i){
                const auto contact=next.mesh();
                if(contact.Status!=Ingenuity::Forge::State::Good||contact.Ratio!=-1.)return -1;
                next.turns=(next.turns+1)%12;
            }
            turns=next.turns;bearing=turns==3?4:3;return 0;
        }
        if(cmd=="aurora"&&!fault(dc)){
            dc.cell.StoredJ-=40;aurora=40;operatorId=Custody::Maker;return 0;
        }
        return -1;
    }
};
}
