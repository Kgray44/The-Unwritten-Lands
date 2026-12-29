#pragma once
#include "Custody.h"
#include <sstream>
#include <string_view>

namespace Aether {
// An optical shutter on the bound lantern. The readings below are
// historical differences, never an energy source. Only Session::lamp pays.
struct Nightwatch {
    enum class Mode { Ordinary, Bright, Low, Check, Timed, Closed };
    Mode mode=Mode::Ordinary;
    Id socket=0,binding=0,history=0;
    int edition=0,watts=0,bright=0,low=0,guess=0,observed=0,attempts=0;
    int highLeft=0,lowLeft=0,start=0,spent=0;
    Id brightReceipt=0,lowReceipt=0,confirmed=0,pending=0;
    int crossed=0;
    bool learned=false;
    static bool action(std::string_view c){
        return c=="test bright"||c=="test low"||c=="predict high"||c=="predict split"||
            c=="predict low"||c=="watch 120"||c=="watch 240"||c=="stop watch";
    }
    bool engaged()const{return mode!=Mode::Ordinary;}
    bool closed()const{return mode==Mode::Closed;}
    int remaining()const{return highLeft+lowLeft;}
    int draw(int ordinary)const{return !engaged()?ordinary:highLeft?watts:lowLeft?1:0;}
    void release(){mode=Mode::Ordinary;highLeft=lowLeft=0;}
    void isolate(){
        if(engaged()){release();mode=Mode::Closed;}
    }
    void burn(Id seconds,int& lamp){
        const int a=int(std::min<Id>(seconds,highLeft));
        const int b=int(std::min<Id>(seconds-a,lowLeft));
        const int cost=a*watts+b;
        if(cost>lamp||lamp!=start-spent){release();return;}
        highLeft-=a;lowLeft-=b;lamp-=cost;spent=start-lamp;
        if(remaining())return;
        if(mode==Mode::Bright){bright=spent;brightReceipt=pending;}
        if(mode==Mode::Low){low=spent;lowReceipt=pending;}
        if(mode==Mode::Check){
            ++attempts;observed=spent;
            learned=guess==observed&&observed==bright+low;
            if(learned)confirmed=pending;
            else crossed|=guess==2*bright?1:2;
        }
        mode=Mode::Closed;
    }
    template<class Model> bool same(const Model& m)const{
        return m.bound&&socket==m.host&&edition==m.lampEdition&&watts==m.lampW&&
            history&&history==m.stock.sources[0].event.History;
    }
    // Longest possible bright lead with at least ten joules for recovery.
    int lead(int lamp,int duration)const{
        if(!learned||bright<=low||low!=4||lamp<10+duration)return -1;
        return std::min(duration,(lamp-10-duration)/((bright-low)/4));
    }
    template<class Model> const char* set(Model& m,std::string_view c){
        if(c=="stop watch"){
            if(!engaged())return "No shutter engaged.";
            release();return nullptr;
        }
        if(!m.bound||!m.binding||!m.lamp||!m.links||!m.alteration||!m.safeRules()||
           m.path.held()||m.leadCm||m.bird.flying()||m.lampW<2||m.lampW>m.peak||
           !m.stock.complete(m.shaft)||!m.stock.sources[0].event.History||m.winding.fault()||
           m.wingMounted||!m.equipped)return "Equip a sound staff and face a lit, isolated lantern of at least 2 W. Check links and peak.";
        if(remaining())return "Wait for cutoff or stop watch first.";
        const bool trial=c=="test bright"||c=="test low";
        const bool timer=c=="watch 120"||c=="watch 240";
        if(!same(m)){
            if(!trial)return "Measure this Light edition first.";
            *this={};socket=m.host;history=m.stock.sources[0].event.History;
            edition=m.lampEdition;watts=m.lampW;
        }
        if(timer){
            const int span=c=="watch 120"?120:240;
            if(!learned)return "Verify a prediction first.";
            const int leadTime=lead(m.lamp,span);
            if(leadTime<0)return "Not enough light for the interval and 10 J reserve.";
            highLeft=leadTime;lowLeft=span-leadTime;mode=Mode::Timed;
        }else{
            if(!trial&&(!bright||!low||learned))return "Measure both four-second burns before predicting.";
            highLeft=c=="test low"?0:4;
            lowLeft=c=="test bright"?0:4;
            if(m.lamp<highLeft*watts+lowLeft||m.stock.core.joules<2||m.elapsed<m.compassReady)
                return "Wait for the pickup. Allow 2 J in the staff and enough light for the full test.";
            if(!trial)guess=c=="predict high"?2*bright:c=="predict low"?2*low:bright+low;
            mode=trial?(highLeft?Mode::Bright:Mode::Low):Mode::Check;
            m.stock.core.joules-=2;m.works.wasteJ+=2;m.compassReady=m.elapsed+1;
        }
        pending=m.log.size()+1;start=m.lamp;spent=0;binding=m.binding;
        return nullptr;
    }
    template<class Model> std::string page(const Model& m)const{
        std::ostringstream o;
        o<<"Nightwatch · ";
        if(!history)return "Nightwatch · bind Light above 1 W. Face the lantern with the staff and test bright or test low.";
        o<<"Light v"<<edition<<" · binding "<<binding<<" · crystal history "<<history<<"\n";
        o<<"Four seconds · bright "<<(bright?std::to_string(bright)+" J":"?")<<" · low "
            <<(low?std::to_string(low)+" J":"?")<<" · each reading costs 2 J in the staff\n";
        if(brightReceipt)o<<"Bright receipt #"<<brightReceipt<<" · ";
        if(lowReceipt)o<<"Low receipt #"<<lowReceipt<<" · ";
        if(confirmed)o<<"Verified #"<<confirmed<<" · ";
        if(crossed&1)o<<"High crossed out · ";
        if(crossed&2)o<<"Low crossed out · ";
        if(history)o<<"\n";
        if(attempts)o<<"Trial "<<attempts<<" · measured "<<observed<<" J · "<<(learned?"verified":"crossed out")<<"\n";
        if(!m.awake||!same(m)||!m.links||!m.alteration||m.peak<watts)return o.str()+"Archived observations. Restore the matching lamp and rules.";
        if(remaining()){
            if(mode==Mode::Check)o<<"Prediction "<<guess<<" J · ";
            o<<highLeft<<" s bright + "<<lowLeft<<" s low remaining · "<<spent<<" J used · "
                <<m.lamp-highLeft*watts-lowLeft<<" J at cutoff. Stop watch restores normal burn.";
        }else{
            if(closed())o<<"Shutter closed · "<<m.lamp<<" J left. Unbind to recover or stop watch to relight.\n";
            if(learned){
                for(int span:{120,240}){
                    const int t=lead(m.lamp,span);
                    o<<"Watch "<<span<<" s · ";
                    if(t<0)o<<"need "<<span+10<<" J";
                    else o<<t<<" s bright then "<<span-t<<" s low · keep "<<m.lamp-t*watts-(span-t)<<" J";
                    o<<"\n";
                }
            }else if(bright&&low)o<<"Four bright seconds then four low. Predict high ("<<2*bright
                <<" J), predict split ("<<bright+low<<" J) or predict low ("<<2*low<<" J).";
            else o<<(bright?"Test low.":"Test bright.");
        }
        return o.str();
    }
};
}
