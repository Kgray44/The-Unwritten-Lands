#pragma once
#include "Custody.h"
#include "Slipway.h"
#include "AirDeck.h"
#include "Trail.h"
#include "Cherry.h"
#include "../Quartermaster/HistoryCatalog.h"
#include "Coupon.h"
#include "Field.h"
#include "Winding.h"
#include "Rules.h"
#include "Rainwright.h"
#include "Sunprint.h"
#include "Wayfold.h"
#include "Works.h"
#include "TwinLoad.h"
#include "Cuff.h"
#include "Nightwatch.h"
#include "FallStudy.h"
#include "FallLine.h"
#include "Afterrain.h"
#include "Kingfisher.h"
#include "Swallow.h"
#include "../Hydrology/RunOfRiver.h"
#include <string>
#include <vector>

namespace Aether {

// One isolated practice lot. The mounted specimen is absent from the stack.
struct Bench {
    Quartermaster::MemberStack wood{1,20,1,70,1};
    Quartermaster::InstalledSet staff{1,900,1};
    Quartermaster::ItemHistory history[4]{};
    Bench();
    bool fit(Id item, bool remove=false);
};
struct Result { bool ok; std::string reason; };
struct Focus { bool clear=true, near=true, aimed=true; Id expectedStaff=0,expectedCore=0,expectedStock=0; bool allowed=true; Id expectedRules=0,expectedPattern=0; };
// The terminal can play both roles. A native connection supplies its own identity.
inline Id practiceActor(const std::string& c){
    return c.starts_with("sera ")||c=="join"||c=="accept"||c=="decline"||c=="revoke"?10:9;
}
struct Receipt { std::string command, message; };
struct Session : RuleSet {
    explicit Session(Id seed=31,Id world=1,Id anchor=0):origin(seed),host(anchor),stock(Custody::stockFor(world,seed,anchor)),lift(world){
        bench.wood.World=bench.staff.World=world;
        for(auto& h:bench.history)h.World=world;
        site.plot.World=works.spar.mount.World=world;
        if(!host)Keepsake::kit(stock.graph);
        else{
            bench.wood.Count=0;bench.wood.Members[0]={};bench.history[0]={};
            reserve=0;
        }
    }
    Id origin,host;
    Custody stock;
    std::vector<Quartermaster::ItemHistory> archive;
    Quartermaster::CatalogPage inventory(bool authorized)const{
        const Quartermaster::MemberStack* wood=&bench.wood;
        return Quartermaster::QueryHistoryCatalog(stock.graph.World,archive,{&wood,1},{},authorized&&host);
    }
    Quartermaster::FieldCard cherryCard(bool permitted)const{
        return Quartermaster::InspectFieldStack(bench.wood,archive,permitted&&host);
    }
    Artisan::HarvestProposal cut{};
    // Called only by a trusted host at settlement. Publish must atomically
    // retire the standing source and store this exact prospective journal.
    template<class Publish>
    bool receive(const CherryDelivery& delivery,Publish publish){
        auto accepted=delivery.verifySettlement(stock.graph.World,stock.graph.Revision);
        if(accepted.Status!=Artisan::HarvestStatus::Ready||!host||!awake||!bank||!safeRules()||
           !delivery.tree.Member||stock.parent(103)||save().size()>18000||log.size()>=6800)return false;
        Session next=*this;
        if(!next.recordCut(accepted)||
           !publish(accepted,next))return false;
        *this=std::move(next);
        return true;
    }
    Bench bench;
    Winding winding;
    double couponOutput=0,couponHeat=0;
    Mill mill;
    Lift lift;
    AirDeck deck;
    Slipway yard;
    Outing site;
    Works works;
    FallStudy fall;
    FallLine race;
    Afterrain path;
    Wayfold arch;
    Kingfisher spray;
    Poolglass pool;
    Swallow bird;
    Id routedMl=0;
    bool shelter(std::optional<Exposure> sample);
    Trail trail;
    template<class Accept>
    bool arrest(double kg,double down,double gap,Accept accept){
        const auto hit=trail.preview(kg,down,gap);
        if(!hit.impulse||!canBrake()||!accept(hit))return false;
        spendPad();return true;
    }
    bool jetEnabled=false,wingMounted=false,wingReady=false;
    Id wingShots=0;
    Id jetPulses=0,lastHull=0;
    Id waterBoard=0,millMicroJ=0;
    Confluence::Stroke lastRun;
    Air air;
    struct FieldTrial {
        Id branch=0,wood=0,history=0;
        int seconds=0,paid=0;
        bool manual=false;
        bool learned()const{return seconds==2;}
    } first;
    Manuscript book;
    std::array<std::string,3> ties{};
    int ribbon=0;
    SpellScore score;
    Sunprint atlas;
    std::string atlasPage()const{return atlas.leaf(pool,score,binding,shaft,elapsed);}
    bool watering()const{return score.running()&&score.live().hydraulic();}
    int nozzle()const{
        if(!watering())return spray.left?spray.flow:0;
        const auto* c=score.live().waterAt(score.age);
        return c?c->flow():0;
    }
    std::string waterPage()const;
    std::string rehearsal(const std::string& command)const;
    LightPlan sharedLight;
    int lampW=5,lampEdition=0;
    bool safeRules()const{return !cuff.active&&!arch.active&&!score.running()&&!deck.busy()&&!deck.charging&&!works.feeding&&!works.rail.direction&&!site.suspendedJ&&!lift.raised&&!site.crossing&&!mote&&!aiming&&!air.left;}
    std::string describeRules()const;
    bool awake=false, bank=false, inspected=false, sketch=false;
    bool equipped=false, selected=false, aiming=false, bound=false;
    int mote=0; // free, guided, invited, orbit
    Id compassReady=0;
    Id picked=0, shaft=0, elapsed=0, binding=0;
    int lamp=0, reserve=1200;
    bool guiding()const{return awake&&bound&&lamp>0&&path.held()&&path.socketBinding==binding;}
    int burnW()const{return watch.draw(lampW)+(guiding()?1:0);}
    // Fixed shore loom uses the regulator's one existing storage cell.
    int leadCm=0;
    TwinLoad twin;
    Cuff cuff;
    Nightwatch watch;
    std::string regulator()const{
        return twin.page(site.dc,stock.core.joules,leadCm,peak,works.sensor,works.jam);
    }
    bool releasePair(){
        if(!twin.joined||stock.parent(900)!=9||!stock.move(41,48,900))return false;
        ++stock.core.revision;
        if(!twin.lamp)leadCm=0;
        twin={};return true;
    }
    bool lineLive()const{return awake&&(!twin.joined||twin.lamp)&&leadCm&&site.dc.cell.StoredJ>0&&!site.dc.cell.Tripped;}
    bool coilLive()const{
        return awake&&leadCm&&site.dc.contact&&!site.dc.cell.Tripped&&
            twin.active(site.dc.cell.StoredJ,stock.core.joules,peak,works.sensor,works.jam);
    }
    bool supply(std::uint64_t seconds){
        if(twin.joined&&awake&&seconds){
            if(!leadCm||stock.parent(41)!=48||stock.parent(900)!=9||stock.parent(52)!=53||
               !works.installed||!alteration)return false;
            return twin.settle(site.dc,stock.core.joules,leadCm,peak,works.sensor,works.jam,seconds);
        }
        if(!lineLive()||!seconds)return true;
        auto next=site.dc;
        next.cutCm=500;next.separationCm=leadCm;
        // At most 300 J in this cradle and a 12 ohm lamp. The owner's
        // solver clips the final second when the battery empties.
        for(int n=0;seconds&&next.cell.StoredJ>0;++n,--seconds)
            if(n==40||next.transfer(false)<0)return false;
        next.cutCm=next.separationCm=250;
        site.dc=next;return true;
    }
    std::vector<Receipt> log;
    Result submit(Id serial, const std::string& command, Focus focus={}, Id actor=9);
    std::string status() const;
    std::string save() const;
    bool restore(const std::string&);
    bool readExtension(const std::string& data,Id seed,Id world);
    bool canBookmark()const{return (cuff.active||safeRules()||score.running()||arch.active)&&!lift.invited&&log.size()<8192;}
private:
    Result buildHull(const std::string& c);
    friend struct Reach;
    friend struct WingPartner;
    bool acceptWing(const std::string& code);
    Result drawPool(const std::string& op,const Poolglass::Sounding& view,int span=0);
    void homeward(Id seconds);
    Result recordArch(bool step,int body,int end);
    Result recordPetal(Afterrain::Mark p);
    void burn(Id seconds);
    Result changeSpar(const std::string& c);
    friend struct Turbine;
    friend struct WaterWorkshop;
    bool impound(Confluence::Stroke stroke);
    bool millReceipt(Id installation,Id microJ,int irrigation);
    bool runWheel(Confluence::Stroke stroke,bool surveyed=false);
    bool recordGauge(const FallLine::Site& siteSeen,bool lower,FallLine::Point feet);
    friend struct Channel;
    bool relay(bool high){
        if(!host||!awake||!sketch||!alteration||!works.installed||!works.sensor||works.feeding||
           !safeRules()||site.vibrationJ||site.dc.cell.Tripped||!(site.dc.cell.StoredJ>=11.)||
           log.size()>=6800||save().size()>18000)return false;
        site.dc.cell.StoredJ-=1;
        ++works.wasteJ;
        if(high){
            site.dc.cell.StoredJ-=10;site.vibrationJ=10;works.jam=true;spray.stop();
        }
        log.push_back({high?"relay trip":"relay sample","Float sampled."});
        return true;
    }
    bool canBrake()const{
        return host&&awake&&trail.armed&&alteration&&stock.complete(shaft)&&!winding.fault()&&
            !equipped&&!wingMounted&&log.size()<6800&&save().size()<=18000;
    }
    void spendPad(){
        trail.armed=false;
        log.push_back({"pad15","Landing pad spent."});
    }
    friend struct WingCell;
    bool canFly()const{
        return host&&awake&&wingMounted&&safeRules()&&alteration&&!equipped&&peak>=15&&
            stock.complete(shaft)&&!winding.fault();
    }
    bool fireWing(){
        if(!wingReady||!canFly()||log.size()>=6800||save().size()>18000)return false;
        wingReady=false;++wingShots;
        log.push_back({"wing15","Winding released."});
        return true;
    }
    friend struct SternDrive;
    bool jetPulse(Id craft){
        if(!craft||!jetEnabled||!host||!awake||!safeRules()||!alteration||equipped||peak<15||
           stock.parent(900)!=9||stock.core.joules<15||!stock.complete(shaft)||winding.fault()||
           log.size()>=6800||save().size()>18000)return false;
        stock.core.joules-=15;++stock.core.revision;
        ++jetPulses;lastHull=craft;
        log.push_back({"jet1 "+std::to_string(craft),"Paid stern assist."});
        return true;
    }
    friend struct BowLight;
    bool bowPulse(){
        if(!host||!awake||!sketch||!safeRules()||equipped||peak<5||stock.core.joules<5||
           stock.parent(900)!=9||!stock.complete(shaft)||winding.fault()||log.size()>=6800||save().size()>18000)return false;
        stock.core.joules-=5;++stock.core.revision;
        log.push_back({"bow5","Bow light paid for one second."});
        return true;
    }
    friend struct WorkshopTap;
    bool canTakePulse()const{
        return host&&awake&&sketch&&shaft&&!equipped&&safeRules()&&peak>=8&&
            stock.parent(900)==9&&stock.parent(41)==900&&stock.core.joules<=592&&
            log.size()<6800&&save().size()<=18000;
    }
    void takePulse(){
        stock.core.joules+=8;++stock.core.revision;
        log.push_back({"workshop8","Installed pack delivered 8 J."});
    }
    friend struct Orbit;
    Id invitation=0;
    bool orbitEvent(const std::string& choice);
    bool admit(Id member,int water);
    bool recordCut(const Artisan::HarvestProposal& receipt);
    bool collect(Id item);
    bool fit(Id item,bool remove=false);
    Result apply(const std::string&, Focus);
};
}
