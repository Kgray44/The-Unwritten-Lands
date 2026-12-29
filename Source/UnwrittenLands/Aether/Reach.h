#pragma once
#include "FirstLight.h"
#include <memory>
#include "../Verdant/CanopyWind.h"
namespace Aether {
// Centimetres in island space. Stable identity comes from owner IDs,
// never from this survey, actor pointers or the order of loaded objects.
struct BankPoint {
    int x=0,y=0,z=0;
    bool operator==(const BankPoint&)const=default;
};
struct Shore {
    BankPoint lamp,crystal,twig,water;
    bool operator==(const Shore&)const=default;
    bool valid()const{
        for(auto p:{lamp,crystal,twig,water}){
            for(auto n:{p.x,p.y,p.z})if(n < -2000000||n>2000000)return false;
            if(std::hypot(double(p.x)-lamp.x,double(p.y)-lamp.y)>1600||
                std::abs(double(p.z)-lamp.z)>300)return false;
        }
        return std::hypot(crystal.x-twig.x,crystal.y-twig.y)>=60&&
               std::hypot(water.x-lamp.x,water.y-lamp.y)>=200;
    }
};
// Sample the entire 60 cm stroke, both 70 cm tips and the two
// approaches at the same offsets as the installed shore presentation.
// Weather and physics sweeps are separate, live owner checks.
template<class Sample>
bool courierFooting(const Shore& site,Sample sample){
    if(!site.valid())return false;
    for(int x:{-64,-49})for(int y=-105;y<=105;y+=15){
        if(x==-49&&std::abs(y)>30)continue;
        BankPoint at{site.crystal.x+x,site.crystal.y+y,site.crystal.z};
        const auto p=sample(at);
        if(!p.valid||p.wet||std::abs(double(p.height)-at.z)>5.)return false;
    }
    return true;
}
// Local bending response in degrees. Keep the island-wide material
// vector untouched. This uses the same gain as the crown owner.
inline Kestrel::Vec reedLean(double east,double north,double flex){
    if(!std::isfinite(east)||!std::isfinite(north)||!std::isfinite(flex)||flex<0||flex>1)return {};
    const double speed=std::hypot(east,north);
    if(!std::isfinite(speed)||speed<.001)return {};
    const auto gain=Verdant::Wildwood::CrownGain(speed,flex);
    const auto angle=std::min(42.,speed*gain*flex*2.);
    return {east/speed*angle,north/speed*angle,0};
}
struct SurveyPoint {bool valid=false,wet=false;int height=0;};
template<class Sample>
bool survey(BankPoint lamp,Id key,Sample sample,Shore& result){
    // Seed only rotates the search. Never advance the terrain stream.
    if(!key)return false;
    for(int i=0;i<16;++i){
        const double angle=((key%16+i)%16)*Kestrel::Pi/8;
        auto at=[&](int r,int side){
            return BankPoint{lamp.x+int(std::round(r*std::cos(angle)-side*std::sin(angle))),
                lamp.y+int(std::round(r*std::sin(angle)+side*std::cos(angle))),lamp.z};
        };
        for(int r=240;r<=1440;r+=120){
            auto water=at(r,0);
            auto hit=sample(water);
            if(!hit.valid)break;
            if(!hit.wet)continue;
            water.z=hit.height;
            auto stone=at(r-120,-55),branch=at(r-120,70);
            auto a=sample(stone),b=sample(branch);
            if(!a.valid||!b.valid||a.wet||b.wet||std::abs(a.height-b.height)>35)break;
            stone.z=a.height;branch.z=b.height;
            Shore candidate{lamp,stone,branch,water};
            if(candidate.valid()){result=candidate;return true;}
            break;
        }
    }
    return false;
}

struct Reach {
    Session model;
    Shore shore{};
    Id terrain=0;
    int millis=0;
    // A dormant binding may share the flame switch, never lose its host
    // while it still holds a payment. The caller resolves the exact GUID.
    bool holdsLantern(bool structural)const{
        return model.host&&model.bound&&(model.awake||structural)&&
            (model.lamp>0||model.score.running()||model.bird.flying());
    }
    bool liveSocket(Id world,Id key,bool placed,bool dark,bool room,bool collision,
                    double dx,double dy,double dz)const{
        return model.awake&&world&&world==model.stock.graph.World&&key&&key==model.host&&
            placed&&dark&&room&&collision&&std::abs(dx)<=1.&&std::abs(dy)<=1.&&std::abs(dz)<=1.;
    }
    int separation()const{
        const auto& a=shore.crystal;const auto& b=shore.lamp;
        return int(std::ceil(std::hypot(double(a.x)-b.x,double(a.y)-b.y,double(a.z)-b.z-5.)));
    }
    // Compare the same packet over the actual route without reserving
    // light or advancing the world. Sight and depth are checked on send.
    std::string skyPage()const{
        const auto& s=model;
        const auto& p=s.pool;
        if(!p.owner)return p.leaf();
        std::ostringstream page;
        if(!s.bird.flying())page<<p.leaf()<<"\n";
        else page<<"Poolglass #"<<p.identity<<"   ·   core #"<<p.source<<"   ·   "
                 <<p.charge<<" J aloft   ·   "<<p.spent<<" J emitted\n";
        page<<s.bird.leaf(p,s.path);
        if(!s.bird.flying()&&s.bound&&p.charge){
            for(bool pair:{false,true}){
                auto preview=s.bird;
                if(!preview.launch(s.path,p,separation(),pair,s.log.size()+1,s.binding,300))continue;
                const int due=p.charge-preview.total*preview.rate();
                page<<(pair?"Twins":"Solo")<<"   ·   "<<preview.total<<" s to lantern   ·   "<<due<<" J available";
                if(due>300-s.lamp)page<<"   ·   wait for "<<due+s.lamp-300<<" J of room";
                if(preview.rate()>s.peak)page<<"   ·   peak too low";
                page<<"\n";
            }
        }
        return page.str();
    }
    bool viable()const{
        return (!model.race.first||model.race.site.terrain==terrain)&&(!model.bird.flying()||model.bird.span==separation())&&model.works.spar.valid(model.stock)&&model.host&&model.bank&&shore.valid()&&(!model.leadCm||model.leadCm==separation())&&
            model.inventory(true).Status==Quartermaster::HistoryStatus::Complete&&
            Quartermaster::ValidateGraph(model.stock.graph)==Quartermaster::PackResult::Ready;
    }
    bool open(Id seed,Id world,Id digest,Id socket,Shore site){
        if(!world||!socket||!site.valid())return false;
        Session fresh(seed,world,socket);
        if(!fresh.submit(1,"awakening").ok||!fresh.submit(2,"bank").ok)return false;
        model=std::move(fresh);shore=site;terrain=digest;millis=0;return true;
    }
    // Host supplies the same terrain revision as the standing survey.
    // No fall, save or stock publication may happen after a failed callback.
    template<class Publish>
    bool settleTree(Id digest,const CherryDelivery& d,Publish publish){
        if(!digest||digest!=terrain||model.equipped||!viable())return false;
        return model.receive(d,[&](const auto& receipt,const Session& next){
            Reach staged=*this;staged.model=next;
            const auto bytes=staged.bytes();
            Reach restored;
            return !bytes.empty()&&restored.read(bytes,model.origin,model.stock.graph.World,terrain,model.host)&&
                restored.model.cut==receipt&&publish(receipt,bytes);
        });
    }
    // One private response from this installed socket. The world owner
    // resolves the actual lamp and viewer before authorizing the pulse.
    std::optional<double> bearing(Id socket,Id binding,Id wearer,double dx,double dy,bool present){
        if(model.score.running()||!present||!socket||socket!=model.host||wearer!=9||binding!=model.binding||
           !std::isfinite(dx)||!std::isfinite(dy))return {};
        const double cm=std::hypot(dx,dy);
        if(cm<1||cm>3000||!model.submit(model.log.size()+1,"lamp bearing").ok)return {};
        return std::atan2(dy,dx)*180./Kestrel::Pi;
    }
    // Caller owns the explorer position, dry footing, clearance and water readings.
    template<class Read>
    Result weave(Id actor,Id serial,Focus f,Poolglass::Point feet,const std::string& op,Read read,bool clearFlight=false){
        if(actor!=Custody::Maker||(!Poolglass::action(op)&&!Swallow::send(op)&&!Swallow::drawing(op))||!serial||!viable())
            return {false,"Only the maker can change the pool."};
        if(serial<=model.log.size()){
            const auto& r=model.log[serial-1];
            if(r.command=="sky1 "+op||(Swallow::send(op)&&r.command.starts_with("sky1 "+op+" "))||(op=="sound pool"&&r.command.starts_with("sky1 sound pool ")))
                return {true,r.message};
            return {false,"Conflicting study receipt."};
        }
        if(serial!=model.log.size()+1||!feet.valid()||!f.allowed||!f.near||!f.aimed||!f.clear||
           (f.expectedCore&&f.expectedCore!=model.stock.core.revision)||
           (f.expectedStaff&&f.expectedStaff!=model.bench.staff.Revision)||
           (f.expectedStock&&f.expectedStock!=model.stock.graph.Revision)||
           (f.expectedRules&&f.expectedRules!=model.revision))return {false,"Check sight, staff, permission and reach."};
        if(op=="sound pool")return model.drawPool(op,Poolglass::find(feet,read));
        const auto& p=model.pool;
        if(!p.owner||feet.distance(p.site.bank)>55||std::abs(feet.z-p.site.bank.z)>20)
            return {false,"Return to your sounding place. Read the book for its bearing."};
        if(Swallow::send(op)&&!clearFlight)return {false,"Check the original lamp and every petal."};
        if(op=="light pool"||Swallow::send(op))for(int i=0;i<9;++i)if(p.selected(i)||(op=="send twins"&&(Swallow::drawing(model.bird.wing)&(1<<i)))){
            const int cm=read(p.site.east(i),p.site.north(i));
            if(cm<3||cm>500)return {false,"Water missing or blocked. Redraw the affected stars."};
        }
        return model.drawPool(op,{},Swallow::send(op)?separation():0);
    }
    // Only a trusted site owner supplies the local ground and swept clearance.
    // The terminal survey and Island use the same placement and cost checks.
    template<class Sample,class Clear>
    Result petal(Id actor,Id serial,Focus f,int x,int y,Sample sample,Clear clear){
        const auto& route=model.path;
        if(actor==Custody::Maker&&serial&&serial<=model.log.size()){
            const auto& prior=model.log[serial-1];
            if(prior.command.starts_with("petal1 "+std::to_string(x)+" "+std::to_string(y)+" "))
                return {true,prior.message};
            return {false,"Conflicting petal receipt."};
        }
        if(actor!=Custody::Maker||serial!=model.log.size()+1||!f.allowed||!f.clear||!f.near||!f.aimed||
           (f.expectedCore&&f.expectedCore!=model.stock.core.revision)||
           (f.expectedStock&&f.expectedStock!=model.stock.graph.Revision)||
           (f.expectedStaff&&f.expectedStaff!=model.bench.staff.Revision)||
           (f.expectedRules&&f.expectedRules!=model.revision)||!viable()||
           !Afterrain::Mark{x,y,0}.valid())return {false,"Check the staff, site, permission and reach."};
        const auto ground=sample(x,y);
        const Afterrain::Mark target{x,y,ground.height};
        const auto from=route.count?route.points[route.count-1]:Afterrain::Mark{};
        if(!ground.valid||ground.wet||!route.fits(target))
            return {false,"Choose dry ground 1.5 to 4 m from the last mark. Leave space around earlier petals."};
        if(!Afterrain::traverse(from,target,sample)||!clear(from,target))
            return {false,"A ledge, water or obstruction breaks the path. No charge spent."};
        return model.recordPetal(target);
    }
    // The host rechecks the whole corridor and reserves the destination
    // synchronously. A failed receiver cannot publish the staged receipt.
    template<class Sample,class Clear,class Transfer>
    Result passage(Id actor,Id serial,Focus f,Afterrain::Mark at,int body,const std::string& op,
                   Sample sample,Clear clear,Transfer transfer){
        const auto& m=model;
        const auto& p=m.path;
        const bool step=op=="step through";
        if(!Wayfold::action(op)||actor!=Custody::Maker||!serial||!f.allowed||!m.awake||!viable())
            return {false,"Only the traveller may choose passage."};
        if(serial<=m.log.size()){
            const auto& old=m.log[serial-1];
            if(op!="check arch"&&old.command.starts_with(std::string(step?"arch1 step ":"arch1 open ")+std::to_string(body)+" "))
                return {true,old.message};
            return {false,"Conflicting receipt."};
        }
        if(serial!=m.log.size()+1||!at.valid()||!f.clear||!f.near||!f.aimed||p.count<3||p.count>8||
           !m.links||!m.alteration||(f.expectedCore&&f.expectedCore!=m.stock.core.revision)||
           (f.expectedStaff&&f.expectedStaff!=m.bench.staff.Revision)||
           (f.expectedStock&&f.expectedStock!=m.stock.graph.Revision)||(f.expectedRules&&f.expectedRules!=m.revision))
            return {false,"Check permissions, staff, reach and three dry marks."};
        const int end=at==p.points[0]?0:at==p.points[p.count-1]?1:-1;
        if(end<0)return {false,"Stand on the first or last mark."};
        for(int i=1;i<p.count;++i){
            auto a=p.points[i-1],b=p.points[i];
            if(!Afterrain::traverse(a,b,sample)||!clear(a,b))
                return {false,"Wet, obstructed or unloaded route. No passage."};
        }
        if(op=="check arch"){
            if(m.arch.active)return {true,m.arch.page()};
            Wayfold quote;
            if(!quote.quote(p,m.stock,m.shaft,body,end,m.peak))return {false,"Check lens, pack and marks."};
            return {true,"Round trip estimate. "+quote.page()};
        }
        auto staged=std::make_unique<Session>(m);
        auto result=staged->recordArch(step,body,end);
        if(!result.ok)return result;
        if(step&&!transfer(m.arch.to))return {false,"Landing refused. Charge held. Try again or fold arch."};
        model=std::move(*staged);
        return result;
    }
    // The terrain owner supplies the span, footing and sight result.
    // A journal entry alone never authorizes a water withdrawal.
    Result gauge(Id actor,Id serial,const FallLine::Site& seen,bool lower,FallLine::Point feet,
                 Focus sight,bool dry){
        auto& m=model;
        if(actor!=Custody::Maker||!serial||!sight.allowed||!m.awake||!viable()||seen.terrain!=terrain||
           seen.world!=m.stock.graph.World||seen.socket!=m.host)return {false,"Wrong survey owner or site."};
        if(serial<=m.log.size()){
            const auto& old=m.log[serial-1];
            if(old.command==seen.note(lower,feet))return {true,old.message};
            return {false,"Conflicting survey receipt."};
        }
        if(!dry||!sight.near||!sight.aimed||!sight.clear||serial!=m.log.size()+1||
           (sight.expectedRules&&sight.expectedRules!=m.revision)||
           (sight.expectedStock&&sight.expectedStock!=m.stock.graph.Revision)||
           !m.recordGauge(seen,lower,feet))return {false,"Stow. Face the correct reach from dry ground within 2.25 m. Check the first reading."};
        return {true,m.log.back().message};
    }
    bool command(const std::string& action,Focus sight={}){
        if(action=="lamp bearing")return false;
        if(action.starts_with("wire "))return false;
        auto cmd=action=="lay pair"?"wire "+std::to_string(separation()):action;
        return model.submit(model.log.size()+1,cmd,sight).ok;
    }
    // Sweep every remaining span, including on a long frame. Never
    // consume the next interval if the passive latch cannot be recorded.
    template<class Clear>
    bool clearRoute(int direction,Clear clear)const{
        const int at=model.works.rail.stop;
        if((direction!=1&&direction!=-1)||at<0||at>4||at+direction<0||at+direction>4)return false;
        const int end=direction>0?4:0;
        for(int i=at;i!=end;i+=direction)if(!clear(i,i+direction))return false;
        return true;
    }
    template<class Clear>
    bool interlock(Clear clear){
        const int d=model.works.rail.direction;
        return !d||clearRoute(d,clear)||command("stop cart");
    }
    bool tick(Id ms,bool connected=true){
        if(!connected&&(model.watering()||model.arch.active))return true;
        if(!connected&&!model.mote&&!model.air.left&&!model.trail.seconds&&model.elapsed>=model.works.rail.nextHook&&!model.works.active(model.site))return true;
        if(!model.awake||(!(model.arch.active&&model.arch.wait)&&!model.score.running()&&!model.mote&&(!model.lamp||model.watch.closed())&&model.elapsed>=model.pool.ready&&!(model.pool.charge&&model.links&&model.alteration&&model.peak>=model.pool.watts())&&!model.air.left&&!model.trail.seconds&&!model.lineLive()&&!model.coilLive()&&model.elapsed>=model.works.rail.nextHook&&!model.spray.left&&!model.works.active(model.site))){millis=0;return true;}
        if(ms>1000000000000ULL)return false;
        const Id total=ms+millis;
        if(total>=1000&&!command((connected?"advance ":"dormant ")+std::to_string(total/1000)))return false;
        millis=int(total%1000);return true;
    }
    std::optional<Kestrel::Vec> wind(Kestrel::Vec position,Kestrel::Vec ambient,
            double exposure,double ground,double seconds)const{
        if(!model.awake||!model.air.left||!(exposure>=0&&exposure<=1)||
           !position.Finite(1e6)||std::hypot(position.x,position.y)>30.)return {};
        auto sampled=model.air.sample({model.stock.graph.World,model.revision,seconds,ambient,
            1.,0,0,ground,1.},position,true,millis*.001);
        if(!sampled.Valid)return {};
        return ambient+(sampled.Wind-ambient)*exposure;
    }
    // Canonical bytes under the Waymark owner's 64 KiB aggregate budget.
    std::string bytes()const{
        if(!viable()||!model.canBookmark()||model.equipped)return {};
        std::string out="BEND1 "+std::to_string(terrain)+" "+std::to_string(millis);
        for(auto p:{shore.lamp,shore.crystal,shore.twig,shore.water})
            for(int n:{p.x,p.y,p.z})out+=" "+std::to_string(n);
        out+="\n"+model.save();
        return out.size()<=32748?out:std::string{};
    }
    bool read(const std::string& data,Id seed,Id world,Id digest,Id socket){
        if(data.size()>32748||!socket||!data.starts_with("BEND1 "))return false;
        auto line=data.find('\n');
        if(line==std::string::npos||line>192)return false;
        Reach pending;
        std::istringstream in(data.substr(6,line-6));
        if(!(in>>pending.terrain>>pending.millis)||pending.terrain!=digest||
            pending.millis<0||pending.millis>=1000)return false;
        auto& s=pending.shore;
        for(auto p:{&s.lamp,&s.crystal,&s.twig,&s.water})if(!(in>>p->x>>p->y>>p->z))return false;
        auto& m=pending.model;
        if(!m.restore(data.substr(line+1))||m.origin!=seed||m.host!=socket||
            m.stock.graph.World!=world||pending.bytes()!=data)return false;
        *this=std::move(pending);return true;
    }
};
}
