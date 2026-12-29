#pragma once
#include "FirstLight.h"

namespace Aether {
// Local bookmarks point to the current working leaf. They carry no
// inventory, guest grant, target, payment or instruction to cast.
struct Ribbons {
    struct Leaf { const char* name; const char* words; };
    static constexpr Leaf leaves[]={
        {"light","lamp lantern wick"}, {"autumn","wind leaves breath"},
        {"whisper","wind reeds"}, {"gust","wind push"}, {"updraft","wind lift glider"},
        {"tailwind","wind sail"}, {"still","wind calm"}, {"vortex","wind turn"},
        {"cushion","wind slow"}, {"tempest","wind storm"},
        {"pulse slow","water echo"}, {"pulse even","water echo"}, {"pulse quick","water echo"},
        {"dew stitch","water garden roots"}, {"mark path","petal trail"},
        {"sound pool","water depth"}, {"light pool","water stars"},
        {"perform","score music lamp"}, {"expose","score sunprint print"},
        {"check arch","wayfold travel"}, {"weave arch","wayfold travel"}, {"step through","wayfold travel"}
    };
    static const Leaf* lookup(std::string_view op){
        for(const auto& item:leaves)if(op==item.name)return &item;
        return nullptr;
    }
    static std::string hint(const Session& m,std::string_view op){
        if(!m.sketch)return "Sketch the brass winding.";
        if(op=="dew stitch"||op=="mark path")return m.fall.learned?"":"Compare three pulses and sketch the strongest.";
        if(op=="light pool")return m.pool.size()>=3?"":"Sound a pool and mark three stars.";
        if(op=="perform"||op=="expose"){
            if(!m.score.selected)return "Seal or select a score.";
            if(op=="expose"&&!Sunprint::recipe(m.score.live()))return "Select a three-row Sunprint.";
        }
        if(op=="step through"&&!m.arch.active)return "Weave a passage first.";
        if(op.ends_with(" arch")&&m.path.count<3)return "Mark three dry petals.";
        return {};
    }
    static std::string label(const Session& m,const std::string& op){
        if(op.empty())return "untied";
        auto missing=hint(m,op);
        if(!missing.empty())return op+" · "+missing;
        std::ostringstream out;
        out<<op<<" · ";
        if(op=="light")out<<m.book.light.name<<" v"<<m.book.light.revision<<" · "<<m.book.light.watts
            <<" W · bind up to "<<std::min(300,m.book.light.request())<<" J";
        else if(op=="perform"||op=="expose")out<<m.score.live().name<<" #"<<m.score.selected<<" · "<<m.score.live().cost<<" J at lamp";
        else if(op=="light pool")out<<20*m.pool.watts()<<" J at sounding";
        else if(op=="sound pool"||op=="mark path")out<<"3 J on site";
        else if(op=="dew stitch")out<<"4 J + 100 mL + nutrient";
        else if(op.starts_with("pulse "))out<<"2 J at wheel";
        else if(op=="step through")out<<m.arch.reserved<<" J held · "<<m.arch.wait<<" s to open";
        else if(op.ends_with(" arch"))out<<"check round trip at end petal";
        else {
            Air preview;
            preview.draft=m.air.draft;
            int available=600;
            if(!preview.start(op,available))return op+" · revise draft";
            if(op=="autumn")out<<preview.draft.name<<" v"<<preview.draft.revision<<" · ";
            out<<preview.power()<<" W × "<<preview.life<<" s · "<<preview.power()*preview.life
               <<(preview.anchored?" J upfront":" J maximum");
            if(!m.weather)out<<" · weather off";
            if(preview.power()>m.peak)out<<" · above peak";
        }
        return out.str();
    }
    static std::string page(const Session& m,std::string query={}){
        if(!m.awake||!m.sketch)return {};
        std::ostringstream out;
        if(!query.empty()){
            if(query.size()>32)return "Search up to 32 letters.";
            for(auto& ch:query)if(ch>='A'&&ch<='Z')ch+=32;
            for(auto leaf:leaves)if((std::string(leaf.name)+" "+leaf.words).find(query)!=std::string::npos)
                out<<label(m,leaf.name)<<"\n";
            return out.str().empty()?"Try light, wind, water, score or travel.":out.str();
        }
        if(m.stock.complete(m.shaft))out<<"Shaft #"<<m.shaft<<" · core #"<<m.stock.core.item<<" · "<<m.stock.core.joules<<" J\n";
        else out<<"Assemble staff, seat core and fit focus.\n";
        for(int i=0;i<3;++i)out<<(m.ribbon==i+1?"◆ ":"◇ ")<<i+1<<"  "<<label(m,m.ties[i])<<"\n";
        return out.str();
    }
    static bool edit(std::string_view c){return c.starts_with("ribbon ")||c.starts_with("draw ");}
    static Result change(Session& m,const std::string& c){
        const bool draw=c.starts_with("draw ");
        const size_t i=draw?5:7;
        if(!m.awake||!m.sketch||c.size()<=i||c[i]<'1'||c[i]>'3')return {false,"Sketch first. Choose ribbon 1, 2 or 3."};
        const int slot=c[i]-'1';
        if(draw){
            if(c.size()!=6||m.ties[slot].empty())return {false,"Tie this ribbon first."};
            const auto why=hint(m,m.ties[slot]);
            if(!why.empty())return {false,why};
            m.ribbon=slot+1;
            return {true,label(m,m.ties[slot])};
        }
        if(c.size()<10||c[8]!=' ')return {false,"Try ribbon 1 light."};
        auto op=c.substr(9);
        if(op=="clear")op.clear();
        else {
            if(!lookup(op))return {false,"Find a field spell first."};
            auto why=hint(m,op);
            if(!why.empty())return {false,why};
        }
        m.ties[slot]=op;
        if(m.ribbon==slot+1)m.ribbon=0;
        return {true,page(m)};
    }
    static int next(const Session& m){
        for(int n=0;n<3;++n){
            int i=(m.ribbon+n)%3;
            if(!m.ties[i].empty()&&hint(m,m.ties[i]).empty())return i+1;
        }
        return 0;
    }
};
// Selection is never a durable input. Re-arm after travel or interruption.
struct RibbonHand {
    std::string op,label;
    Id staff=0,stock=0,rules=0,core=0;
    void reset(){*this={};}
    Result pick(Session& m,int slot){
        reset();
        if(slot<1||slot>3||!m.awake||!m.sketch)return {false,"Tie a ribbon in the Grimoire."};
        if(m.ties[slot-1]=="step through"&&m.arch.wait)return {false,"Wait for the arch to open."};
        if(m.mote||m.aiming||(m.air.left&&!m.air.anchored)||m.works.feeding)
            return {false,"Release the current channel first."};
        if(!m.stock.complete(m.shaft))return {false,"Fit the original core and focus first."};
        auto result=m.submit(m.log.size()+1,"draw "+std::to_string(slot));
        if(!result.ok)return result;
        op=m.ties[slot-1];label=result.reason;
        staff=m.bench.staff.Revision;stock=m.stock.graph.Revision;rules=m.revision;core=m.stock.core.revision;
        return {true,label+(m.equipped?" · confirm in world":" · confirm equip first")};
    }
    std::string intent(const Session& m)const{
        if(op.empty()||!m.awake||!m.sketch||!m.ribbon||m.ties[m.ribbon-1]!=op||
           !m.stock.complete(m.shaft)||m.stock.graph.Revision!=stock||staff!=m.bench.staff.Revision||
           rules!=m.revision||m.stock.core.revision!=core||Ribbons::label(m,op)!=label)return {};
        return m.equipped?op:"equip";
    }
};
}
