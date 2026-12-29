#pragma once
#include "Custody.h"
#include "Poolglass.h"
#include "SpellScore.h"

namespace Aether {
// A private relief drawing. Only the three exposure settings travel in
// a normal score. The plate records local readings, never scene images.
struct Sunprint {
    static int transmission(int cm){return cm?5000/(20+cm):0;}
    struct Plate {
        Id survey=0,socket=0,core=0,branch=0,edition=0,start=0;
        std::array<int,9> depth{},dose{};
        int input=0;
        int received()const{
            int sum=0;
            for(int v:dose)sum+=v;
            return sum;
        }
        int legible()const{
            return int(std::count_if(dose.begin(),dose.end(),[](int v){return v>=500&&v<=1400;}));
        }
        // Fictional relief mask. The lens passes 75%, split equally across
        // one row. Opaque cells, rejected light and rounding heat the stop.
        void expose(const SpellScore::Sheet& sheet,int from,int until){
            for(int row=0;row<3;++row){
                const auto& cue=sheet.cues[row];
                const int j=cue.remaining(from)-cue.remaining(until);
                input+=1000*j;
                for(int i=row*3;i<row*3+3;++i)
                    dose[i]+=j*transmission(depth[i]);
            }
        }
        std::string page()const{
            std::ostringstream out;
            out<<"Survey #"<<survey<<"   ·   binding #"<<socket<<"   ·   core #"<<core<<"   ·   shaft #"<<branch
               <<"   ·   edition "<<edition<<"   ·   start "<<start<<" s\n";
            for(int i=0;i<9;++i){
                const int v=dose[i];
                out<<(depth[i]==0?"-":v<500?".":v>1400?"!":"*")<<depth[i]<<"cm/"<<v<<"   ";
                if(i%3==2)out<<"\n";
            }
            out<<legible()<<" clear   ·   "<<input<<" mJ in = "<<received()<<" mJ on leaf + "
               <<input-received()<<" mJ at stop\n";
            return out.str();
        }
    };
    bool mounted=false,interrupted=false;
    Plate current;
    std::vector<Plate> album;
    static bool recipe(const SpellScore::Sheet& sheet){
        return sheet.cues.size()==3&&std::all_of(sheet.cues.begin(),sheet.cues.end(),
            [](const auto& c){return c.optical();});
    }
    // Choose the most legible cells, then closest midtone, then least
    // energy. Never activate an exposure or overwrite a hand-made draft.
    static bool meter(SpellScore& score,const Poolglass& pool,const RuleSet& rules,const std::string& name){
        if(!pool.identity||pool.owner!=Custody::Maker||!pool.site.valid()||
           !score.draft.name.empty()||score.running()||!Pattern{name}.valid())return false;
        SpellScore::Sheet draft;
        draft.name=name;
        for(int row=0;row<3;++row){
            int bestCount=-1,bestError=0,bestJ=0;
            SpellScore::Cue choice;
            for(int seconds=1;seconds<=12;++seconds)for(int w=1;w<=10&&w<=rules.peak;++w){
                int count=0,error=0;
                const int j=seconds*w;
                for(int i=row*3;i<row*3+3;++i){
                    const int cm=pool.site.cm[i];
                    if(!cm)continue;
                    const int mj=j*transmission(cm);
                    count+=mj>=500&&mj<=1400;
                    error+=std::abs(mj-950);
                }
                if(count>bestCount||(count==bestCount&&(error<bestError||(error==bestError&&j<bestJ)))){
                    bestCount=count;bestError=error;bestJ=j;
                    choice={draft.duration+int(row>0),"lamp",seconds,w};
                }
            }
            if(bestCount<0||!draft.append(choice))return false;
        }
        if(!draft.refusal(rules).empty())return false;
        score.draft=std::move(draft);
        return true;
    }
    static Plate blank(const Poolglass& pool,Id binding,Id shaft,int edition,Id elapsed){
        return {pool.identity,binding,pool.source,shaft,Id(edition),elapsed,pool.site.cm};
    }
    bool start(const Poolglass& pool,Id binding,Id shaft,int edition,Id elapsed,Custody& stock){
        if(mounted||!pool.identity||pool.owner!=Custody::Maker||pool.source!=stock.core.item||
           pool.ready>elapsed||!pool.site.valid()||!stock.complete(shaft)||
           !stock.move(42,Custody::Staff,Custody::Workshop))return false;
        current=blank(pool,binding,shaft,edition,elapsed);
        interrupted=false;
        mounted=true;
        return true;
    }
    bool intact(const Custody& stock)const{
        if(stock.parent(42)!=Custody::Workshop||stock.core.item!=current.core||
           !stock.held(Custody::Staff)||stock.parent(current.branch)!=Custody::Staff)return false;
        for(auto part:Custody::parts)if(part!=42&&stock.parent(part)!=Custody::Staff)return false;
        return true;
    }
    bool finish(Custody& stock,bool complete){
        if(!intact(stock))return false;
        if(!stock.move(42,Custody::Workshop,Custody::Staff))return false;
        if(complete){
            if(album.size()==4)album.erase(album.begin());
            album.push_back(current);
        }
        interrupted=!complete;
        mounted=false;
        return true;
    }
    std::string leaf(const Poolglass& pool,const SpellScore& score,Id binding,Id shaft,Id elapsed)const{
        if(!pool.identity&&!current.survey)return {};
        std::string s="Sunprint   /   private depth atlas   ·   north first   ·   mJ\n"
            "- unread   . faint   * clear 500–1400   ! clipped\n";
        if(mounted)s+="Lens 42 in workshop   ·   developing\n"+current.page();
        else if(pool.identity&&recipe(score.draft)){
            auto forecast=blank(pool,binding,shaft,0,elapsed);
            forecast.expose(score.draft,0,score.draft.duration);
            s+="Draft proof   ·   seal before exposing\n"+forecast.page();
        }else if(pool.identity&&score.selected&&recipe(score.live())){
            auto forecast=blank(pool,binding,shaft,score.selected,elapsed);
            forecast.expose(score.live(),0,score.live().duration);
            s+="Dry proof   ·   expose at a dark bound lamp\n"+forecast.page();
        }else if(pool.identity)s+="Seal three lamp cues for north, middle and south. Try meter Amber.\n";
        if(interrupted)
            s+="Interrupted   ·   delivered light stays spent\n"+current.page();
        for(auto it=album.rbegin();it!=album.rend();++it)s+="Filed   ·   latest four kept\n"+it->page();
        return s;
    }
};
}
