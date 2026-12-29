#pragma once
#include "Manuscript.h"

namespace Aether {
// A score is a finite, feed-forward timeline on one installed lantern.
// The only clock is active world time. No script, references or callbacks
// can cross the paper-copy boundary.
struct SpellScore {
    struct Cue {
        int start=0;
        std::string kind;
        int seconds=0,value=0,turn=0;
        bool optical()const{return kind=="lamp";}
        bool on(int t)const{return t>=start&&t<start+seconds;}
        int flow()const{return kind=="spire"?100:kind=="fan"?200:0;}
        bool water()const{return flow()||kind=="dew"||kind=="chime";}
        int lane()const{return optical()?0:water()?2:1;}
        int watts()const{
            if(water())return flow()?2:kind=="dew"?4:0;
            return optical()?value:kind=="whisper"?1:10;
        }
        // A valve uses one opening pulse. Gravity supplies the jet.
        int rate(int t)const{return on(t)&&(!flow()||t==start)?watts():0;}
        int remaining(int t)const{
            const int duration=flow()?1:seconds;
            return watts()*std::clamp(start+duration-t,0,duration);
        }
        bool read(std::istream& in){
            if(!(in>>start>>kind)||start<0||start>=60)return false;
            if(optical()||kind=="ring"){
                if(!(in>>value)||value<1||value>30)return false;
            }else if(!water()&&kind!="still"&&kind!="whisper"&&kind!="vortex"&&kind!="cushion")return false;
            if(!(in>>seconds)||seconds<1||seconds>60-start)return false;
            if(water())return flow()?seconds<=10:seconds==1;
            if(kind=="ring")return (in>>turn)&&Pattern{"Ring",value,seconds,turn}.valid();
            return optical()?value*seconds<=300:seconds<=12;
        }
        std::string text()const{
            std::ostringstream o;
            o<<start<<" "<<kind<<" ";
            if(value)o<<value<<" ";
            o<<seconds;
            if(turn)o<<" "<<turn;
            return o.str();
        }
    };
    struct Sheet {
        std::string name;
        std::vector<Cue> cues;
        int duration=0,cost=0,peak=0,complexity=0;
        bool copied=false;
        int load(int t)const{
            int w=0;
            for(const auto& c:cues)w+=c.rate(t);
            return w;
        }
        int remaining(int t)const{
            int j=0;
            for(const auto& c:cues)j+=c.remaining(t);
            return j;
        }
        bool hydraulic()const{
            for(const auto& c:cues)if(c.water())return true;
            return false;
        }
        const Cue* waterAt(int t)const{
            for(const auto& c:cues)if(c.water()&&c.on(t))return &c;
            return nullptr;
        }
        std::string code()const{
            std::string s=(hydraulic()?"score2 ":"score1 ")+name;
            for(const auto& c:cues)s+=" "+c.text();
            return s;
        }
        bool append(const Cue& c){
            if(cues.size()>=6||(!cues.empty()&&c.start<cues.back().start))return false;
            for(const auto& prior:cues)if(prior.lane()==c.lane()&&prior.on(c.start))return false;
            if(cost+c.remaining(0)>600||code().size()+1+c.text().size()>90)return false;
            cues.push_back(c);
            duration=std::max(duration,c.start+c.seconds);
            cost+=c.remaining(0);
            complexity+=c.kind=="ring"?c.seconds*c.value:c.seconds;
            for(int i=c.start;i<c.start+c.seconds;++i)peak=std::max(peak,load(i));
            return true;
        }
        std::string refusal(const RuleSet& r)const{
            if(cues.empty())return "Add a cue.";
            if(!r.links||!r.alteration)return "World forbids anchored spells.";
            if(peak>r.peak)return "Combined peak exceeds world watts.";
            if(complexity>r.complexity)return "Reduce radius or duration for this world.";
            for(const auto& c:cues)if(c.lane()==1&&!r.weather)return "Local air disabled.";
            return {};
        }
    };
    Sheet draft;
    std::vector<Sheet> library;
    int selected=0;
    int age=0,oldWatts=0,returned=0;
    std::uint64_t socket=0,source=0;
    bool running()const{return socket!=0;}
    const Sheet& live()const{return library[selected-1];}
    static bool editCommand(const std::string& s){
        return s.starts_with("replace cue ")||s.starts_with("arrange ")||s.starts_with("score ")||s.starts_with("cue ")||s=="undo cue"||
            s=="seal score"||s=="discard score"||s.starts_with("select score ")||
            s.starts_with("revise score ")||s.starts_with("learn score1 ")||s.starts_with("learn score2 ");
    }
    // Simple starts with the two already learned patterns. Keep the
    // geometry, spin and intensity and trim Light to the wind envelope.
    bool arrange(const std::string& name,const LightPlan& light,const Pattern& wind){
        if(running()||!draft.name.empty()||!Pattern{name}.valid()||!light.valid(30)||!wind.valid())return false;
        Sheet next;
        next.name=name;
        if(!next.append({0,"lamp",std::min({wind.duration,light.seconds,300/light.watts}),light.watts})||
           !next.append({0,"ring",wind.duration,wind.radius,wind.spin}))return false;
        draft=next;return true;
    }
    bool edit(const std::string& s){
        if(running())return false;
        if(s.starts_with("replace cue ")){
            std::istringstream in(s.substr(12));
            int index;
            Cue replacement;
            if(!(in>>index)||index<1||index>int(draft.cues.size())||!replacement.read(in)||
               s!="replace cue "+std::to_string(index)+" "+replacement.text())return false;
            Sheet next;
            next.name=draft.name;
            for(int i=0;i<int(draft.cues.size());++i)
                if(!next.append(i+1==index?replacement:draft.cues[i]))return false;
            draft=next;return true;
        }
        if(s=="discard score"){draft={};return true;}
        if(s=="undo cue"&&!draft.cues.empty()){
            Sheet next;
            next.name=draft.name;
            for(size_t i=0;i+1<draft.cues.size();++i)next.append(draft.cues[i]);
            draft=next;return true;
        }
        if(s.starts_with("score ")&&draft.name.empty()&&Pattern{s.substr(6)}.valid()){
            draft.name=s.substr(6);return true;
        }
        if(s.starts_with("cue ")&&!draft.name.empty()){
            std::istringstream in(s.substr(4));
            Cue c;
            return c.read(in)&&"cue "+c.text()==s&&draft.append(c);
        }
        for(int i=1;i<=int(library.size());++i){
            if(s=="select score "+std::to_string(i)){selected=i;return true;}
            if(s=="revise score "+std::to_string(i)&&draft.name.empty()){
                draft=library[i-1];draft.copied=false;return true;
            }
        }
        if(library.size()>=12)return false;
        if(s=="seal score"&&!draft.cues.empty()){
            library.push_back(draft);selected=int(library.size());draft={};return true;
        }
        if((!s.starts_with("learn score1 ")&&!s.starts_with("learn score2 "))||s.size()>96)return false;
        std::istringstream in(s.substr(13));
        Sheet next;
        if(!(in>>next.name)||!Pattern{next.name}.valid())return false;
        while(!in.eof()){
            Cue c;
            if(!c.read(in)||!next.append(c))return false;
        }
        if(next.cues.empty()||"learn "+next.code()!=s)return false;
        next.copied=true;library.push_back(next);
        return true; // Never auto-select or activate an import.
    }
    std::string page(const RuleSet& r,int depth,int core)const{
        std::ostringstream o;
        o<<"Spellcraft   /   lantern scores\n";
        for(int i=1;i<=int(library.size());++i){
            const auto& p=library[i-1];
            o<<(i==selected?"* ":"  ")<<i<<" "<<p.name<<(p.copied?" (copy)":"")<<"   "<<p.refusal(r)<<"\n";
        }
        auto describe=[&](const Sheet& p){
            o<<p.cost<<" J   ·   "<<p.peak<<" W peak   ·   "<<p.duration<<" s";
            if(!running()&&core<p.cost)o<<"   ·   short by "<<p.cost-core<<" J";
            o<<"\n";
            int ordinal=0;
            if(depth>=1)for(const auto& c:p.cues){
                o<<++ordinal<<". "<<c.start<<"–"<<c.start+c.seconds<<" s  "<<c.kind<<"   "<<c.watts()<<" W";
                if(c.flow())o<<" opening only   "<<c.flow()*c.seconds<<" mL";
                if(c.kind=="dew")o<<"   100 mL to roots";
                if(c.kind=="chime")o<<"   needs 1 J in the cup";
                if(c.kind=="ring")o<<"   "<<c.value<<" m "<<(c.turn==1?"clockwise":"counterclockwise")
                    <<"   front at +2 s "<<Pattern{"Ring",c.value,c.seconds,c.turn}.front(2)<<" m";
                o<<"\n";
            }
            if(depth>=2){
                o<<"Budget "<<p.complexity<<"/"<<r.complexity<<"   ·   core to socket, watts per second\n";
                for(int t=0;t<p.duration;++t)o<<(t&&t%12==0?"\n":" ")<<p.load(t);
                o<<"\n"<<p.code()<<"\n";
            }
        };
        if(selected)describe(live());
        if(!draft.name.empty()){
            o<<"Draft "<<draft.name<<"   "<<draft.refusal(r)<<"\n";
            describe(draft);
        }
        if(running())o<<"Binding "<<socket<<"   ·   core "<<source<<"   ·   "<<age<<" s   ·   "
            <<live().remaining(age)<<" J left including current light. End score to recover.\n";
        else if(returned)o<<"Recovered "<<returned<<" J.\n";
        return o.str();
    }
    // Evaluate the exact receiver projection on paper, including Living
    // Air's profile, without constructing a second Session or changing it.
    std::string rehearse(const std::string& command,const RuleSet& rules)const{
        int t;
        std::istringstream in(command);
        std::string verb;
        if(!(in>>verb>>t)||t<0||t>60||command!="rehearse "+std::to_string(t))
            return "Choose a whole second from 0 to 60.";
        const bool useDraft=!running()&&!draft.name.empty();
        if(!useDraft&&!selected)return "Choose a score or sketch a draft.";
        const auto& sheet=useDraft?draft:live();
        if(sheet.cues.empty()||t>sheet.duration)return "Choose a time on the timeline.";
        SpellScore trial;
        trial.library.push_back(sheet);
        trial.selected=1;trial.age=t;
        Air flow;
        int light=0,watts=0;
        trial.project(flow,light,watts);
        std::ostringstream o;
        o<<"Rehearsal "<<sheet.name<<" at "<<t<<" s   ·   "<<sheet.load(t)<<" W   ·   "
         <<sheet.remaining(t)<<" J left   ·   lamp "<<watts<<" W\n";
        if(flow.left){
            o<<flow.kind;
            if(flow.kind=="autumn")o<<" front "<<flow.pulse.front(flow.life-flow.left)<<" m";
            const auto air=flow.sample({1,1,60,{2,0,0},1,0,0,0,1},{6,0,1},true);
            if(air.Valid)o<<"   ·   open air 6 m east, 1 m up, ambient 2 m/s east\n"
                          <<air.Wind.x<<" "<<air.Wind.y<<" "<<air.Wind.z<<" m/s east, north, up\n";
        }
        o<<sheet.refusal(rules);
        return o.str();
    }
    // Each output is a view of the same prepaid interval. Reconstruct
    // directly at the new time even if every intervening cue has ended.
    void project(Air& air,int& lamp,int& watts){
        lamp=0;watts=oldWatts;air.left=0;air.anchored=false;
        if(age>=live().duration){socket=0;return;}
        for(const auto& c:live().cues)if(!c.water()&&c.on(age)){
            int left=c.start+c.seconds-age;
            if(c.optical()){watts=c.value;lamp=left*watts;}
            else{
                air.kind=c.kind=="ring"?"autumn":c.kind;
                air.pulse=c.kind=="ring"?Pattern{live().name,c.value,c.seconds,c.turn,selected}:air.draft;
                air.anchored=true;air.life=c.seconds;air.left=left;
            }
        }
    }
};
}
