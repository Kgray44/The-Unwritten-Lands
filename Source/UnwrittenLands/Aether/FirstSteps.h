#pragma once
#include "FirstLight.h"
#include <charconv>

namespace Aether {
// The journal recommends one ordinary action. It cannot grant focus,
// move an item, advance a clock or submit the recommendation.
struct FirstSteps {
    std::string action,reason;
    static bool edit(std::string_view c){
        return c.starts_with("follow ")||c.starts_with("study ");
    }
    static FirstSteps next(const Session& m){
        if(!m.host||!m.awake||!m.bank)return {};
        const auto& s=m.stock;
        if(!m.inspected)return {"inspect","Look for the falling pebble. Face the broken brass on dry ground."};
        if(!m.sketch)return {"sketch","Trace the winding while the loose stone is still in its seat."};
        if(m.bound){
            if(m.equipped)return {"stow","The socket carries its own charge. Lower the staff."};
            return {"",m.lamp?"Leave it burning. Save and return, or unbind to recover what remains.":
                "The socket is dark. Unbind at the lamp for ordinary use."};
        }
        if(m.leadCm||m.arch.active||m.works.feeding||m.air.left||m.wingMounted||m.trail.armed||m.trail.seconds)
            return {"","Finish other loads, unplug the line or release the harness first."};
        if(!s.sources[0].event.History){
            if(s.parent(41)!=Custody::Workshop)return {"","The original crystal is missing."};
            return {"recover","Light follows the spiral. Take the loose stone once, or leave it here."};
        }
        if(!s.held(41))return {"","Bring the original core back to the pack first."};
        if(!m.shaft){
            const auto item=m.first.branch;
            if(!item)return {"","Choose scarred or smooth. The fitting kit is supplied."};
            if(s.parent(item)==Custody::Bank&&!s.sources[item-100].event.History)
                return {"gather "+std::to_string(item),item==101?"Face the scarred loose branch.":"Face the smooth loose branch."};
            if(m.picked!=item||s.parent(item)!=Custody::Maker||
               !Quartermaster::PickMembers(m.bench.wood,{&item,1},true).Count)
                return {"","Choose this exact eligible piece in the pack. Protected pieces stay put."};
            for(Id part:Custody::parts)if(part!=41&&s.parent(part)!=Custody::Kit)
                return {"","Return the missing fitting to the kit."};
            if(m.first.manual||m.winding.stage){
                switch(m.winding.stage){
                    case 0:return {"shape","At the brass, trace the curve. Cancel returns the dry fit."};
                    case 1:return {"mount","Set the brass seat against the curve."};
                    case 2:return {"wind","Follow the spiral with the supplied copper."};
                    case 3:return {"grip","Wrap insulation and leather. The pieces are still loose."};
                }
            }
            return {"assemble","At the brass, fit the selected wood, core, lens, seat, wire, grip and insulation."};
        }
        if(!s.held(m.shaft)||!s.held(Custody::Staff))return {"","Return the staff to its maker."};
        if(!s.complete(m.shaft)){
            if(m.equipped)return {"stow","Lower the walking stick before repair."};
            if(s.parent(41)==Custody::Maker)return {"seat core","Seat the original crystal."};
            if(s.parent(42)==Custody::Kit)return {"fit focus","Restore the lens from the tray."};
            return {"","Check every fitting before release."};
        }
        if(auto fault=m.winding.fault())return {"",fault};
        if(m.book.light.watts>m.peak)return {"","Reduce Light to the world peak first."};
        if(!m.mote&&s.core.joules<m.book.light.watts)return {"","Recharge at the mill or reduce the draw."};
        if(!m.equipped)return {"equip","Raise the staff. No charge leaves the core yet."};
        if(!m.selected)return {"light","Read the chosen Light edition and the burn estimate."};
        if(!m.mote)return m.aiming?FirstSteps{"cast","Confirm once in open space. The free mote draws from the core."}:
            FirstSteps{"aim","Point into clear air. A blocked tip stops the release."};
        if(m.mote==1){
            if(!m.first.learned())return {"steer","Watch for two active seconds to measure Light, or guide it straight to the lantern."};
            return {"steer","Stow to plan a longer burn in the book, or steer now at the lamp."};
        }
        if(m.mote==2)return {"bind","At the lantern, transfer only what fits. Handheld draw stops."};
        return {"","Wait for the companion to release the light."};
    }
    static bool measured(const Session& m){
        return m.first.learned()&&m.first.wood==m.shaft&&m.shaft>=101&&m.shaft<=103&&
            m.first.history==m.bench.history[m.shaft-100].History&&m.stock.complete(m.shaft);
    }
    static int rate(const Session& m,int seconds){
        if(!measured(m)||seconds<1||seconds>300)return 0;
        return std::min({m.first.paid/2,m.peak,std::min(m.stock.core.joules,300)/seconds});
    }
    static std::string page(const Session& m){
        if(!m.host||!m.awake||!m.bank)return {};
        const auto step=next(m);
        std::ostringstream ink;
        ink<<"First Light   /   "<<(step.action.empty()?"field notes":step.action)<<"\n"<<step.reason<<"\n";
        if(!m.sketch)return ink.str();
        const auto& s=m.stock;
        const auto wood=m.shaft?m.shaft:m.picked;
        if(wood>=101&&wood<=103)
            ink<<"Cherry #"<<wood<<" · origin "<<s.sources[wood-100].natural<<" · history "<<m.bench.history[wood-100].History<<"\n";
        if(s.held(41)){
            ink<<"Core #41 · gather "<<s.sources[0].event.History<<" · "<<s.core.joules<<" J\n";
            const auto& p=m.book.light;
            const int budget=std::min({s.core.joules,p.request(),300});
            if(!m.bound)ink<<p.name<<" v"<<p.revision<<" · "<<p.watts<<" W · if bound now "<<budget<<" J / "<<double(budget)/p.watts<<" s\n";
        }
        if(m.mote==1&&m.first.branch&&!m.first.learned())ink<<"Watch the free mote · "<<m.first.seconds<<" / 2 s\n";
        if(m.first.learned()){
            ink<<"Measured on #"<<m.first.wood<<" · "<<m.first.paid<<" J in 2 s = "<<m.first.paid/2<<" W\n";
            if(!m.bound&&!measured(m))ink<<"Measure the new assembly before planning.\n";
            if(!m.bound&&measured(m)){
                for(int t:{60,120,300})if(int w=rate(m,t))
                    ink<<t<<" s · "<<w<<" W · "<<t*w<<" J\n";
                ink<<"Stow to inscribe. A free mote still costs charge before binding.\n";
            }
        }
        if(m.bound)ink<<"Binding "<<m.binding<<" · edition "<<m.lampEdition<<" · "<<m.lamp<<" J at "<<m.burnW()<<" W\n";
        return ink.str();
    }
    static Result change(Session& m,const std::string& c){
        if(!m.host||!m.awake||!m.bank)return {false,"Choose an active shore."};
        if(c=="follow off"){m.first.branch=0;return {true,"Field guidance closed."};}
        if(c=="follow scarred"||c=="follow smooth"||c=="follow hand scarred"||c=="follow hand smooth"){
            if(!m.safeRules()||m.winding.stage)return {false,"Cancel the dry fit or finish the channel first."};
            m.first.branch=c.ends_with("scarred")?101:102;
            m.first.manual=c.starts_with("follow hand ");
            return {true,page(m)};
        }
        int seconds=0;
        if(!c.starts_with("study ")||c.size()<7||c.size()>9||
           std::from_chars(c.data()+6,c.data()+c.size(),seconds).ec!=std::errc{}||
           c!="study "+std::to_string(seconds)||seconds<1||seconds>300)return {false,"Choose 1 to 300 whole seconds."};
        if(!measured(m)||m.winding.fault()||!m.sketch||m.equipped||m.bound||!m.safeRules())
            return {false,"Measure one free mote for two seconds on this fitted staff. Stow and free the socket."};
        const int watts=rate(m,seconds);
        if(!watts)return {false,"Not enough charge for even 1 W. Shorten the burn."};
        auto book=m.book;
        if(!book.edit("duplicate",m.air.draft,m)||!book.edit("inscribe Homecoming "+std::to_string(watts)+" "+
           std::to_string(seconds),m.air.draft,m))return {false,"Keep a free copy slot and check world power."};
        m.book=std::move(book);
        return {true,"Earlier edition copied. "+page(m)};
    }
};
}
