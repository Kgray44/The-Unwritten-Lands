#include "FirstLight.h"
#include <charconv>
#include <sstream>

namespace Aether {
Bench::Bench(){
    using namespace Quartermaster;
    for(Id i=0;i<3;++i){
        wood.Members[i]={{100+i,1000+i},i==0};
        history[i]={1,1000+i,100+i,70,1,3000,4000+i,9,HistoryKind::Gathered};
        history[i].Facts={KnownMass|KnownLength,720,1400,0,0};
    }
}
bool Bench::fit(Id item,bool remove){
    using namespace Quartermaster;
    if(item<100||item>102)return false;
    auto& prior=history[item-100];
    InstallationOrder order{1,900,staff.Revision,wood.Revision,2,2000+staff.Revision,staff.Revision+1,5000,9};
    order.Observed=prior.Facts;
    InstallationAccess access{true,true,true,true};
    auto plan=remove?RemoveMember(wood,staff,prior,order,access):
        InstallMember(wood,staff,PickMembers(wood,{&item,1},true),prior,order,access);
    if(plan.Status!=PackResult::Ready)return false;
    prior=plan.Event; wood=plan.Stack; staff=plan.Assembly;
    return true;
}
static Result no(const char* why){return {false,why};}
static Result yes(const char* why){return {true,why};}
Result Session::submit(Id serial,const std::string& cmd,Focus focus,Id actor){
    if(actor!=9)return no("This staff belongs to another explorer.");
    if(!serial||serial>log.size()+1)return no("Out of order.");
    if(serial<=log.size()){
        const auto& r=log[serial-1];
        return r.command==cmd?Result{true,r.message}:no("Conflicting receipt.");
    }
    if(log.size()>=8192||cmd.size()>96||cmd.find_first_of("\r\n")!=std::string::npos)
        return no("Practice journal limit.");
    auto result=apply(cmd,focus);
    if(result.ok)log.push_back({cmd,result.reason});
    return result;
}
Result Session::apply(const std::string& c,Focus f){
    if(c=="natural"||c=="stow"||c=="cancel"){
        aiming=false; mote=0;
        if(c!="cancel")equipped=selected=false;
        if(c=="natural")awake=false;
        return yes("Channel closed.");
    }
    if(c=="awakening"){awake=true;return yes("Follow the bank at dusk.");}
    if(!awake)return no("Ordinary play. Choose awakening for this trial.");
    if(c=="bank"){bank=true;return yes("A pebble drops. Inspect the broken brass. Cherry #101 scarred, #102 smooth, #100 protected.");}
    if(c=="prepared"&&!crystal&&!inspected){
        if(!bench.fit(101))return no("Bench refused.");
        crystal=bank=true;shaft=101;core=600;
        return yes("Practice supply: fitted cherry staff, core #41.");
    }
    if(!bank)return no("Visit bank first.");
    if(c.starts_with("advance ")){
        Id seconds=0;
        const auto end=c.data()+c.size();
        auto p=std::from_chars(c.data()+8,end,seconds);
        if(p.ec!=std::errc{}||p.ptr!=end||seconds>1000000000)return no("Expected whole seconds, 0 to 1e9.");
        elapsed+=seconds;
        if(bound)lamp-=int(std::min<Id>(lamp,seconds*5));
        if(mote){core-=int(std::min<Id>(core,seconds*5));if(!core)mote=0;}
        return yes("Settled at 5 W per light.");
    }
    if(!f.near)return no("Move closer.");
    if(!f.clear)return no("Blocked from staff tip.");
    if(c=="inspect"){inspected=true;return yes(crystal?"Empty setting.":"Loose crystal. Sketch the winding.");}
    if(c=="sketch"&&inspected){sketch=true;return yes("Ink plate: Light. Recover crystal and gather a branch.");}
    if(c=="recover"&&sketch&&!crystal){crystal=true;core=600;return yes("Core #41 recovered once.");}
    if(c=="recharge"&&crystal&&!mote){
        int amount=std::min(600-core,reserve);
        if(!amount)return no("Core full or supply empty.");
        reserve-=amount;core+=amount;return yes("Practice cradle transferred reserve.");
    }
    if(c=="disassemble"&&shaft&&!equipped){
        if(!bench.fit(shaft,true))return no("Stock conflict.");
        shaft=0;return yes("Branch returned. Core detached.");
    }
    if(c=="gather 100")return no("Protected keepsake.");
    if((c=="gather 101"||c=="gather 102")&&!shaft){picked=c.back()=='1'?101:102;return yes("Branch selected for assembly.");}
    if(c=="assemble"&&!shaft&&crystal&&bench.fit(picked)){
        shaft=picked;picked=0;return yes("Chosen cherry, supplied copper, brass and leather. Select Light.");
    }
    if(c=="equip"&&shaft){equipped=true;return yes("Walking staff ready.");}
    if(c=="light"&&equipped){selected=true;return yes("Light: 5 W. Aim at lantern.");}
    if(c=="unbind"&&bound){
        if(core+lamp>600)return no("No room for residual charge.");
        core+=lamp;lamp=0;bound=false;return yes("Charge recovered.");
    }
    if(!equipped||!selected)return no("Need equipment and Light, or missing workshop step.");
    if(c=="invite"&&mote==1){mote=3;return yes("Awaiting simulated companion.");}
    if(c=="accept"&&mote==3){mote=4;return yes("Orbit.");}
    if((c=="decline"&&mote==3)||(c=="revoke"&&mote==4)){mote=1;return yes("Free above water.");}
    if(!f.aimed)return no("Face the socket.");
    if(c=="aim"&&!mote){aiming=true;return yes("Clear. Release with cast.");}
    if(c=="cast"&&aiming&&core>=5){aiming=false;mote=1;return yes("A golden light leaves the tip.");}
    if(c=="steer"&&mote==1){mote=2;return yes("Mote beside brass socket.");}
    if(c=="bind"){
        if(bound)return no("Socket occupied.");
        if(mote!=2)return no("Steer a free light here.");
        lamp=std::min(core,300);core-=lamp;bound=true;binding=log.size()+1;mote=0;
        return yes("Bank lantern #7 now draws only its own reserve.");
    }
    return no(core?"Unavailable step. Try help.":"Core empty.");
}
std::string Session::status()const{
    if(!awake)return "Natural";
    return "Cherry #"+std::to_string(shaft)+" core #41 "+std::to_string(core)+" J | lamp #7 binding "+
        std::to_string(binding)+" "+std::to_string(lamp)+" J ("+std::to_string(lamp/5)+" s) | "+std::to_string(elapsed)+" s";
}
// Bounded practice journal. Replay only accepted deterministic local changes, never external effects.
std::string Session::save()const{
    std::string out="AE1\n";
    for(auto& r:log)out+=r.command+"\n";
    return out+"END "+std::to_string(log.size())+"\n";
}
bool Session::restore(const std::string& data){
    if(data.size()>900000)return false;
    Session next;
    std::istringstream in(data);
    std::string line;
    if(!std::getline(in,line)||line!="AE1")return false;
    while(std::getline(in,line)){
        if(line.starts_with("END ")){
            if(next.save()!=data)return false;
            *this=std::move(next);return true;
        }
        if(!next.submit(next.log.size()+1,line).ok)return false;
    }
    return false;
}
}
