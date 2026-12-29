#pragma once
#include "Reach.h"

namespace Aether {
// A terrain preflight, never a support permit. World XY centimetres relative
// to the brass, as in FallLine. Keep the upright mill frame axis-aligned.
// Envelope includes the 140 cm spar, rotating paddles and upper crossbar.
struct MillLedge {
    using Point=FallLine::Point;
    static constexpr int halfX=36,halfY=72,height=240;
    enum class Stop {Unknown,Wet,Uneven,Far,Buried,Approach,Open};
    Stop stop=Stop::Unknown;
    Point centre,stance;
    int spread=0,reach=0,checked=0,wet=0,uneven=0;
    bool left=false;
    bool near(Point feet)const{
        return stop==Stop::Open&&feet.valid()&&feet.distance(stance)<=55&&
            std::abs(feet.z-stance.z)<=20&&std::abs(feet.x-centre.x)>=halfX+35;
    }
    std::string page(Point feet)const{
        std::ostringstream out;
        out<<(left?"Left":"Right")<<" bank looking downstream · "<<checked<<" beds · "
           <<wet<<" wet · "<<uneven<<" uneven\n";
        if(stop==Stop::Unknown)return out.str()+"Incomplete ground samples. No placement.";
        out<<"Centre "<<centre.x<<","<<centre.y<<" cm from brass";
        if(stop==Stop::Wet)return out.str()+". Water under the frame.";
        out<<" · relief "<<spread<<" cm";
        if(stop==Stop::Uneven)return out.str()+". Feet span only 12 cm.";
        out<<" · inlet "<<reach<<" cm";
        if(stop==Stop::Far)return out.str()+". Beyond 350 cm.";
        if(stop==Stop::Buried)return out.str()+". Intake crosses ground.";
        if(stop==Stop::Approach)return out.str()+". No dry access beside the controls.";
        out<<"\nService side "<<stance.x<<","<<stance.y<<" cm · you "<<feet.x<<","<<feet.y;
        if(!near(feet))return out.str()+". Approach on foot and check again.";
        return out.str()+". Ground screen passed. Rock recess, collision and support rights unverified. No placement.";
    }
    static bool authorized(const Reach& field,Id actor,const FallLine::Site& site){
        const auto& m=field.model;
        return actor==Custody::Maker&&m.awake&&!m.equipped&&m.safeRules()&&field.viable()&&
            m.race.first&&m.race.site.matches(site)&&m.host==site.socket&&
            field.terrain==site.terrain&&m.stock.graph.World==site.world;
    }
    bool occupied(const Session& m)const{
        return m.works.installed&&std::abs(centre.x+32)<2*halfX&&std::abs(centre.y)<2*halfY;
    }
    std::string record(const Session& m,Point feet)const{
        auto note=page(feet);
        if(stop==Stop::Open&&near(feet)&&occupied(m))
            note+="\nOverlaps the installed practice mill. Keep this bed clear.";
        if(!m.race.second)return note+"\nWalk to the tail to check the return.";
        if(!m.race.proof)return note+"\nTail sighted. No commissioning receipt yet.";
        const auto& s=m.race.site.span;
        return note+"\nPractice receipt #"+std::to_string(m.race.proof)+" · "+
            std::to_string(s.millilitres)+" mL returned at reach "+std::to_string(s.tail)+
            ". No flow assigned to this bed.";
    }
    template<class Ground>
    static MillLedge inspect(Point lip,Point at,Ground ground){
        MillLedge p;
        if(!lip.valid()||!at.valid())return p;
        p.centre=at;
        int low=901,high=-901;
        // All nine HomeField contact positions plus the intervening bed.
        for(int x=-halfX;x<=halfX;x+=12)for(int y=-halfY;y<=halfY;y+=12){
            const auto h=ground(at.x+x,at.y+y);
            if(!h.valid||std::abs(double(h.height))>900)return p;
            if(h.wet){p.stop=Stop::Wet;return p;}
            low=std::min(low,h.height);high=std::max(high,h.height);
        }
        p.spread=high-low;
        if(p.spread>12){p.stop=Stop::Uneven;return p;}
        p.centre.z=high+5;
        const int feed=p.centre.z+30;
        p.reach=int(std::ceil(std::hypot(at.distance(lip),double(feed-lip.z))));
        if(p.reach>350){p.stop=Stop::Far;return p;}
        for(int k=1;k<20;++k){
            const double u=k*.05;
            auto h=ground(at.x+int(std::round(u*(lip.x-at.x))),at.y+int(std::round(u*(lip.y-at.y))));
            if(!h.valid)return p;
            if(h.height>=feed+u*(lip.z+10-feed)){p.stop=Stop::Buried;return p;}
        }
        p.stop=Stop::Approach;
        for(int side:{-1,1}){
            const int x=at.x+side*105;
            const auto h=ground(x,at.y),edge=ground(x,at.y+60);
            if(!h.valid||!edge.valid||h.wet||edge.wet||std::abs(double(h.height)-high)>24)continue;
            Point stand{x,at.y,h.height};
            if(!Afterrain::traverse(stand,{x,at.y+60,edge.height},ground))continue;
            p.stance=stand;p.stop=Stop::Open;break;
        }
        return p;
    }
    template<class Ground>
    static MillLedge find(const FallLine::Site& site,bool leftBank,Ground ground){
        MillLedge best;
        if(!site.valid())return best;
        const auto a=site.lip,b=site.tail;
        const double length=a.distance(b),dx=(b.x-a.x)/length,dy=(b.y-a.y)/length;
        int count=0,wetCount=0,steepCount=0;
        for(int radius=100;radius<=350;radius+=25)for(int shift=-250;shift<=250;shift+=25){
            if(radius*radius+shift*shift>350*350)continue;
            const int side=leftBank?radius:-radius;
            Point aim{a.x+int(std::round(dx*shift-dy*side)),a.y+int(std::round(dy*shift+dx*side)),0};
            const auto p=inspect(a,aim,ground);
            ++count;wetCount+=p.stop==Stop::Wet;steepCount+=p.stop==Stop::Uneven;
            if(p.stop>best.stop||(p.stop==best.stop&&
               (p.spread<best.spread||(p.spread==best.spread&&p.reach<best.reach))))best=p;
        }
        best.left=leftBank;best.checked=count;best.wet=wetCount;best.uneven=steepCount;
        return best;
    }
};
}
