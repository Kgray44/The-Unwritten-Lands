#pragma once
#include "Works.h"
#include <iomanip>

namespace Aether {
// A reversible siphon between the same two square-metre reservoirs.
// A spring on the chime catches part of the falling jet above the lip.
// The remaining head dissipates in spray, throttle and basin.
struct Kingfisher {
    int flow=0, left=0;
    Id passedMl=0,raisedMl=0,paidJ=0,struckJ=0;
    double springJ=0,dropJ=0,liftJ=0,heatJ=0;
    static bool action(std::string_view c){
        return c=="fan spray"||c=="spire spray"||c=="stop spray"||c=="return spray"||c=="ring cup";
    }
    static double head(const Works& w,int ml){
        // Signed volume toward the basin. Use the midpoint of both levels.
        return (w.fallMm-30)*.001+(w.headerMl-w.basinMl-ml)*1.e-6;
    }
    static double height(const Works& w,int ml){
        return std::clamp(head(w,ml)*(ml==100?.70:.20),0.,.90);
    }
    static int price(const Works& w,int ml){
        return int(std::ceil(ml*.001*Works::gravity*head(w,-ml)/.70));
    }
    // Select the largest stroke the regulator can power in one second.
    // Recheck the quoted cost at commit even if the book is still open.
    static int portion(const Works& w,int watts){
        if(!w.balanced()||w.fallMm<100||w.fallMm>12000)return 0;
        for(int ml:{200,100,50})
            if(w.basinMl>=ml&&w.headerMl<=30000-ml&&price(w,ml)<=watts)return ml;
        return 0;
    }
    static bool room(const Works& w,int ml,int held){
        return (ml==100||ml==200)&&(held==0||held==100)&&w.fallMm<=12000&&
            w.installed&&w.sensor&&!w.jam&&w.balanced()&&w.fallMm>=100&&
            w.headerMl>=ml+held&&w.basinMl<=30000-ml;
    }
    void stop(){flow=left=0;}
    bool start(const Works& w,int ml,int held){
        if(left||!room(w,ml,held))return false;
        flow=ml;left=10;return true;
    }
    void run(Works& w,Id seconds,int held){
        // At most ten strokes even after a long absence.
        while(left&&seconds){
            if(!room(w,flow,held)){stop();break;}
            const double gross=flow*.001*Works::gravity*head(w,flow);
            const double apex=height(w,flow);
            const double catchJ=apex>=.20?std::min(6.-springJ,flow*.001*Works::gravity*apex*.60):0.;
            dropJ+=gross;springJ+=catchJ;heatJ+=gross-catchJ;
            w.wasteJ+=gross-catchJ;
            w.headerMl-=flow;w.basinMl+=flow;++w.waterRevision;passedMl+=flow;
            --seconds;
            if(!--left||!room(w,flow,held))stop();
        }
    }
    int pump(Works& w,int watts,int joules){
        const int ml=portion(w,watts),cost=price(w,ml);
        if(left||!w.installed||!w.sensor||w.jam||!ml||cost<1||cost>watts||cost>joules)return 0;
        const double lift=ml*.001*Works::gravity*head(w,-ml);
        w.headerMl+=ml;w.basinMl-=ml;++w.waterRevision;
        raisedMl+=ml;paidJ+=cost;liftJ+=lift;heatJ+=cost-lift;w.wasteJ+=cost-lift;
        return cost;
    }
    bool ring(Outing& s){
        if(s.vibrationJ||springJ<1)return false;
        s.vibrationJ=int(springJ);springJ-=s.vibrationJ;struckJ+=s.vibrationJ;
        return true;
    }
    std::string leaf(const Works& w,const Outing& s,int watts,bool sketch=true)const{
        std::ostringstream o;
        o<<std::fixed<<std::setprecision(2)<<"Kingfisher   /   A cup hangs 20 cm above the basin.\n";
        for(int ml:{200,100}){
            const double apex=height(w,ml);
            o<<(flow==ml?"* ":"  ")<<(ml==200?"fan spray     ":"spire spray   ")<<ml<<" mL/s   "
             <<100*apex<<" cm   "<<(apex>=.20?"catches":"below lip")<<"\n";
        }
        o<<"Equip to shape a ten-second spray for 2 J. Stow to watch. Stop spray to conserve water.\n"
         <<"Spring "<<springJ<<" / 6 J   ·   ring cup at 1 J   ·   bell "<<s.vibrationJ<<" s\n"
         <<"Head released "<<dropJ<<" J   ·   lift "<<liftJ<<" J   ·   pump paid "<<paidJ
         <<" J   ·   heat "<<heatJ<<" J   ·   struck "<<struckJ<<" J\n";
        if(const int ml=portion(w,watts))
            o<<"Return spray with staff   ·   "<<ml<<" mL for "<<price(w,ml)<<" J\n";
        else if(w.basinMl>=50)o<<"Check peak power and header space for the return stroke.\n";
        if(sketch&&left){
            const int rows=int(std::ceil(10*height(w,flow)));
            for(int i=rows;i>0;--i){
                int offset=(rows-i)*(flow==100?1:2);
                o<<std::string(18-offset,' ')<<"/"<<std::string(2*offset,' ')<<"\\"
                 <<(i==2?"   cup":"")<<"\n";
            }
            o<<"        ~ ~ ~ ~ ~ ~ ~ ~ ~ ~   "<<left<<" s remaining\n";
        }
        return o.str();
    }
};
}
