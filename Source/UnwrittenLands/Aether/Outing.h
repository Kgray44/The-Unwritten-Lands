#pragma once
#include "../Quartermaster/InstallationReceipt.h"
#include "../Homestead/HomeSpan.h"
#include "Receiver.h"
#if defined(AETHER_WITH_BEAM) && AETHER_WITH_BEAM
#include "../Architect/Beam.h"
#endif
#include <cmath>
#include <string>

namespace Aether {
// SI equilibrium fixture. Moving the right grip closer to the centre
// redistributes load. A passive catch is required before motion.
struct Reactions { double left,right,work; };
inline Reactions reactions(double kg,double centre,double span,double rise){
    if(!(kg>0&&kg<=10000&&centre>=0&&centre<=span&&span>0&&span<=100&&rise>=0&&rise<=100))return {};
    const double weight=kg*9.81,right=weight*centre/span;
    return {weight-right,right,weight*rise};
}
struct Lift {
    bool invited=false,partner=false,sling=false,raised=false;
    int source=2500,heat=0;
    Quartermaster::InstallationReceipt receipt{};
    Quartermaster::MemberStack rack{1,501,1,70,1};
    Quartermaster::InstalledSet bay{1,600,1};
    Quartermaster::ItemHistory prior{1,510,505,70,1,3000,4000,9,Quartermaster::HistoryKind::Gathered};
    HomeSpan::Pose pose{{3240,80,80}};
    bool blocked=false;
    explicit Lift(std::uint64_t world=1){
        rack.World=bay.World=prior.World=world;
        rack.Members[0]={{505,510}};
        prior.Facts={Quartermaster::KnownLength|Quartermaster::KnownMass,100000,3240,0,0};
    }
    void advance(std::uint64_t seconds){
        if(!raised)return;
        const int draw=int(std::min<std::uint64_t>(source,std::min<std::uint64_t>(seconds,250)*10));
        source-=draw;heat+=draw;
        if(!source)release();
    }
    bool raise(){
        if(blocked||rack.Count!=1||rack.Members[0].Ref.Item!=prior.Item||bay.Count)return false;
        const auto force=reactions(100,1.5,sling?3:4,2);
        if(!partner||raised||receipt.Transaction||source<force.work||force.left>500||force.right>500)return false;
        source-=int(std::round(force.work));raised=true;return true;
    }
    void release(){
        if(raised)heat+=1962; // passive brake, no refund
        raised=invited=partner=false;
    }
    bool install(unsigned posts){
        using namespace Quartermaster;
        if(!raised||!partner||receipt.Transaction||rack.Count!=1||bay.Count)return false;
        // Outriggers span 4 m. The actual transverse timber clears 3.24 m.
        const HomeSpan::Seat seat{1500,1620,0,100,2600};
        const HomeSpan::Opening seats{seat,seat,80,60,100,100};
#if defined(AETHER_WITH_BEAM) && AETHER_WITH_BEAM
        const Architect::Survey survey{rack.World,1,500,6,bay.Assembly,2,3,14,15,rack.Id,9,9,
            rack.Material,1,rack.Revision,bay.Revision,1,1,rack.Members[0].Ref,
            {3240,80,80},seats,{{0,0,500},0},0,1,{40},{41},{42}};
        const auto check=Architect::Inspect({survey,pose},survey,posts,[&](HomeSpan::Pose){
            return blocked?HomeSpan::Block::Collision:HomeSpan::Block::Clear;
        });
        if(!check.Fit.Ready())return false;
#else
        if(blocked||!HomeSpan::Bearing(seats,pose,posts,0).Ready())return false;
#endif
        const auto timber=prior.Item;
        InstallationOrder order{rack.World,bay.Assembly,bay.Revision,rack.Revision,2,511,2,5000,9};
        order.Observed=prior.Facts;
        auto plan=InstallMember(rack,bay,PickMembers(rack,{&timber,1},true),prior,order,{true,true,true,true});
        auto next=MakeInstallationReceipt(plan,order,77,true);
        if(!ValidInstallationReceipt(next))return false;
        receipt=next;rack=next.Stack;bay=next.Assembly;prior=next.Event;raised=false;release();return true;
    }
};

// Isolated receiving fixtures. Each accepted operation is applied to a
// candidate copy before the caller commits the cost and the changed lot.
struct Outing {
    int pondG=5000,sphereG=0,iceG=0,iceSeconds=0,sinkJ=400000;
    int soilG=2000,bermG=0,plantWaterG=0,nutrients=2;
    Circuit dc;
    Artisan::Plot plot{1,303,1,1,0,10};
    bool habitat=true;
    int heatJ=0,fireJ=0,vibrationJ=0,wardJ=0,reactionNs=0;
    int projection=0,aurora=0,bearing=0,pendantJ=0,petals=0;
    int carrierG=20,binderG=4,finesG=4,inkG=0,residueG=0,inkJ=0;
    bool written=false,gifted=false,replaced=false,away=false,clear=false,protectedPlot=true;
    bool crossing=false,occupied=false;
    int cargoKg=0,wetG=1;
    double liftLeft=490.5,liftRight=490.5;
    void advance(std::uint64_t seconds){
        auto tick=[&](int& value){value-=int(std::min<std::uint64_t>(seconds,value));};
        tick(projection);tick(aurora);tick(petals);tick(vibrationJ);
        if(written&&!inkG)tick(inkJ);
        if(!crossing&&iceG){
            tick(iceSeconds);
            if(!iceSeconds){pondG+=iceG;sinkJ+=iceG*334;iceG=0;}
        }
    }
    int propose(const std::string& c,bool wearer){
        if(wearer){
            if(c=="petals"&&gifted&&pendantJ>=5&&!petals){pendantJ-=5;petals=5;return 0;}
            if(c=="chain"&&gifted&&!replaced){replaced=true;return 0;}
            return -1;
        }
        if(c=="permit"||c=="protect"){protectedPlot=c=="protect";return 0;}
        if(c=="kindle"&&!protectedPlot&&!fireJ){fireJ=80;heatJ+=20;return 100;}
        if(c=="dry"&&fireJ>=40&&wetG){fireJ-=40;heatJ+=40;wetG=0;return 0;}
        if(c=="sphere"&&pondG>=1000&&!sphereG){pondG-=1000;sphereG=1000;heatJ+=10;return 20;}
        if(c=="return"&&sphereG){pondG+=sphereG;sphereG=0;heatJ+=10;return 0;}
        // Pre-cooled liquid at 0 C, adjacent colder sink. Gate work is
        // separate from the latent heat released to that sink.
        if(c=="freeze"&&pondG>=1000&&sinkJ>=334000&&!iceG){
            pondG-=1000;iceG=1000;iceSeconds=60;sinkJ-=334000;heatJ+=15;return 15;
        }
        if(c=="cross"&&iceG>=1000&&!crossing&&iceSeconds>10){crossing=true;return 0;}
        if(c=="exit"&&crossing){crossing=false;return 0;}
        if(c=="earth"&&!protectedPlot&&soilG>=500){soilG-=500;bermG+=500;return 10;}
        if(c=="shade"||c=="restore habitat"){habitat=c=="restore habitat";return 0;}
        if(c=="grow"&&pondG>=100&&nutrients){
            const Artisan::GrowthInterval interval{plot.World,plot.Member,plot.Generation,plot.Revision,
                plot.Epoch,plot.Epoch+1,2,2,14-plot.VolumeCm3};
            auto growth=Artisan::Grow(plot,interval,{true,true,true,true,habitat});
            if(growth.Status!=Artisan::GrowthStatus::Applied||growth.State.LastAddedCm3!=2)return -1;
            plot=growth.State;pondG-=100;plantWaterG+=100;--nutrients;return 10;
        }
        if(c=="disconnect"||c=="contact"){dc.contact=c=="contact";dc.lastA=0;return 0;}
        if(c=="sensor off"||c=="sensor on"){dc.meter=c=="sensor on";return 0;}
        if(c=="move cell"||c=="return cell"){dc.separationCm=c=="move cell"?300:250;return 0;}
        if(c=="reroute"){dc.cutCm=dc.separationCm;return 0;}
        if(c=="detune"||c=="tune"||c=="overdrive"){
            dc.turns=c=="detune"?3.:c=="tune"?13.6/3.:6.;return 0;
        }
        if(c=="reset breaker"&&!dc.contact&&dc.cell.Tripped){dc.cell.Tripped=0;return 0;}
        if(c=="coil"||c=="bench lamp")return dc.transfer(c=="coil");
        if(c=="ring"&&!vibrationJ&&dc.cell.StoredJ>=10){dc.cell.StoredJ-=10;vibrationJ=10;return 0;}
        if(c=="ward"&&!wardJ){wardJ=50;return 50;}
        if(c=="intercept"&&wardJ>=50){wardJ-=50;reactionNs+=10;heatJ+=100;return 0;} // 1 kg at 10 m/s
        if(c=="tower"&&!projection){projection=20;return 20;}
        if(c=="clear"||c=="block"){clear=c=="clear";return 0;}
        if(c=="link"&&clear&&!occupied){away=!away;clear=false;return 50;}
        if(c=="pendant"&&!pendantJ&&!gifted){pendantJ=20;return 20;}
        if(c=="gift"&&pendantJ&&!gifted){gifted=true;return 0;}
        if(c=="mix"&&!inkJ&&carrierG>=10&&binderG>=2&&finesG>=2&&!inkG){
            carrierG-=10;binderG-=2;finesG-=2;inkG=13;++residueG;return 0;
        }
        if(c=="expose"&&inkG&&inkJ<=16){inkJ+=8;heatJ+=2;return 10;}
        if(c=="write"&&inkG&&inkJ){inkG=0;written=true;return 0;}
        if(c=="bearing"&&bearing==0){bearing=1;return 0;}
        if(c=="seat"&&bearing==1){bearing=2;return 0;}
        if(c=="wire"&&bearing==2){bearing=3;return 0;}
        if(c=="align"&&bearing==3){bearing=4;return 0;}
        if(c=="aurora"&&bearing==4&&!aurora&&dc.cell.StoredJ>=40){dc.cell.StoredJ-=40;aurora=40;return 0;}
        if((c=="load"||c=="unload")&&(c=="load"?cargoKg<100:cargoKg>0)){
            cargoKg+=c=="load"?25:-25;
            // Tethered hull, tare 100 kg. Cargo is three metres from left mooring.
            liftLeft=490.5+9.81*cargoKg*.25;liftRight=490.5+9.81*cargoKg*.75;return 0;
        }
        return -1;
    }
    std::string readout()const;
};
}
