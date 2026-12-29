#include "FirstLight.h"
#include "Ribbons.h"
#include "FirstSteps.h"
#include "../Engineering/ForgeDrive.h"
#include <charconv>
#include "Slipway.inl"
#include "LiftShop.inl"
#include <sstream>

namespace Aether {
bool Works::meshed(bool brake){
    using namespace Ingenuity::Forge;
    Layout layout;
    auto put=[&](Kind k,double x,double y,int teeth=20,double angle=0.){
        auto part=Make(k,teeth);
        part.Pos={x,y,142.};part.Spin=angle;
        return layout.Put(part);
    };
    if(!put(Kind::Bearing,35,-80)||!put(Kind::Shaft,0,-80)||!put(Kind::Flywheel,-17,-80)||
       !put(Kind::Gear,0,-80,40)||!put(Kind::Bearing,35,-20)||!put(Kind::Shaft,0,-20)||
       !put(Kind::Gear,0,-20,20,Tau/40.)||!put(Kind::Generator,-27,-20))return false;
    Train train;
    return !brake&&train.Build(layout,-1,1)&&train.Valid&&train.Ratios[7]==-2.;
}
Bench::Bench(){
    using namespace Quartermaster;
    for(Id i=0;i<1;++i){
        wood.Members[i]={{100+i,1000+i},i==0};
        history[i]={1,1000+i,100+i,70,1,3000,4000+i,9,HistoryKind::Gathered};
        history[i].Facts={KnownMass|KnownLength,720,1400,0,0};
    }
}
bool Bench::fit(Id item,bool remove){
    using namespace Quartermaster;
    if(item<100||item>103)return false;
    auto& prior=history[item-100];
    InstallationOrder order{wood.World,900,staff.Revision,wood.Revision,2,2000+staff.Revision,staff.Revision+1,5000,9};
    order.Sequence=std::max(order.Sequence,prior.Sequence+1);
    order.Observed=prior.Facts;
    InstallationAccess access{true,true,true,true};
    auto plan=remove?RemoveMember(wood,staff,prior,order,access):
        InstallMember(wood,staff,PickMembers(wood,{&item,1},true),prior,order,access);
    if(plan.Status!=PackResult::Ready)return false;
    prior=plan.Event; wood=plan.Stack; staff=plan.Assembly;
    return true;
}
// Retain the original cut and both residual streams. Reload reconstructs
// accepted custody only. It must never execute the owner's fall a second time.
bool Session::recordCut(const Artisan::HarvestProposal& p){
    const auto& o=p.Order;
    const auto valid=[](std::int64_t g){return g>=0&&g<=50000000;};
    if(p.Status!=Artisan::HarvestStatus::Ready||p.DetachedId!=103||o.World!=stock.graph.World||
       !o.Generation||!o.Revision||o.CutHeightMm<1||o.CutHeightMm>18599||
       o.HeadingDegrees<0||o.HeadingDegrees>=360||o.KerfMm<=0||o.KerfMm>100||
       o.CutHeightMm+o.KerfMm>18600||!valid(p.StumpDry)||!p.StumpDry||!valid(p.StumpWater)||
       !valid(p.ChipsDry)||!valid(p.ChipsWater)||!valid(p.TrunkDry)||!valid(p.TrunkWater)||
       p.TrunkDry+p.TrunkWater!=720||p.StumpDry+p.TrunkDry+p.ChipsDry>50000000||
       !admit(o.Member,int(p.TrunkWater)))return false;
    std::ostringstream out;
    out<<"cut1 "<<o.Member<<" "<<o.Generation<<" "<<o.Revision<<" "<<o.CutHeightMm<<" "
       <<o.HeadingDegrees<<" "<<o.KerfMm<<" "<<p.StumpDry<<" "<<p.TrunkDry<<" "
       <<p.ChipsDry<<" "<<p.StumpWater<<" "<<p.TrunkWater<<" "<<p.ChipsWater;
    cut=p;log.back().command=out.str();return true;
}
bool Session::shelter(std::optional<Exposure> sample){
    if(!sample||sample->rainPermille<250||!host||!awake||!alteration||!works.installed||
       !works.watching||!works.sensor||works.signal||site.wardJ<10||!site.rainG||
       log.size()>=6800||save().size()>18000)return false;
    const auto stamp=sample->stamp("dome");
    if(works.packet.transfer(stamp,site,site.wardJ,works.wasteJ)!=0)return false;
    works.watching=false;works.signal=1;works.turning=false;
    log.push_back({"gutter1 "+std::to_string(sample->crossCmS)+" "+std::to_string(sample->rainPermille),
        "Garden ward sent one gram to the gutter."});
    return true;
}
bool Session::impound(Confluence::Stroke s){
    if(!host||!awake||!alteration||!sketch||!works.installed||!safeRules()||!s.valid()||
       works.jam||works.signal||s.dropMm<100||log.size()>=6800||save().size()>18000)return false;
    auto w=works;
    if(w.divertedMl&&(w.inlet!=s.inlet||w.tail!=s.tail||s.dropMm<w.fallMm))return false;
    if(!w.divertedMl){w.inlet=s.inlet;w.tail=s.tail;w.fallMm=s.dropMm;}
    w.headerMl+=s.millilitres;w.divertedMl+=s.millilitres;++w.waterRevision;
    if(!w.balanced())return false;
    w.signal=1;w.turning=false;works=w;
    log.push_back({"tank1 "+std::to_string(s.inlet)+" "+std::to_string(s.tail)+" "+
        std::to_string(s.millilitres)+" "+std::to_string(s.dropMm),"Stored at inlet."});
    return true;
}
bool Session::millReceipt(Id installation,Id microJ,int irrigation){
    if(!host||!installation||(waterBoard&&waterBoard!=installation)||!awake||!alteration||!safeRules()||
       !works.installed||works.jam||works.signal||works.headerMl<5000+(path.held()?100:0)||works.basinMl>25000||
       !microJ||microJ>500000000||irrigation<0||irrigation>200||irrigation%100||
       log.size()>=6800||save().size()>18000)return false;
    auto w=works;
    // Mean head over five litres. Floor is below the surveyed inlet by
    // the full 30 mm tank depth. No benefit from subsequent higher water.
    const double head=(w.fallMm-30)*.001+(w.headerMl-w.basinMl-5000)*1.e-6;
    const double gross=5*9.80665*head;
    if(microJ*1.e-6+irrigation*.003>gross*.8+1.e-6)return false;
    w.headerMl-=5000;w.basinMl+=5000-irrigation;w.gardenMl+=irrigation;
    ++w.waterRevision;w.signal=1;w.turning=true;
    w.wasteJ+=gross-microJ*1.e-6-irrigation*.001*9.80665*.2;
    if(!w.balanced())return false;
    if(spray.left&&!Kingfisher::room(w,spray.flow,path.held()?100:0))spray.stop();
    works=w;waterBoard=installation;millMicroJ+=microJ;
    log.push_back({"wheel2 "+std::to_string(installation)+" "+std::to_string(microJ)+" "+
        std::to_string(irrigation),"Workshop first, garden second."});
    return true;
}
bool Session::recordGauge(const FallLine::Site& seen,bool lower,FallLine::Point feet){
    if(!host||!awake||!bank||equipped||!safeRules()||works.spar.remaining||
       seen.world!=stock.graph.World||seen.socket!=host||log.size()>=6800||save().size()>18000||
       !race.observe(seen,lower,feet,log.size()+1))return false;
    log.push_back({seen.note(lower,feet),race.page()});
    return true;
}
bool Session::runWheel(Confluence::Stroke stroke,bool surveyed){
    if(surveyed&&(!race.accepts(stroke)||stock.parent(52)!=53||equipped||works.spar.remaining||
       leadCm||!works.sensor||works.automatic||works.feeding))return false;
    if(!host||!awake||!sketch||!alteration||!works.installed||works.signal||!safeRules()||
       !stroke.valid()||!Works::meshed(works.jam)||log.size()>=6800||save().size()>18000)return false;
    auto next=site.dc;
    if(next.transfer(true)!=34||next.cell.Tripped||next.cell.StoredJ>300)return false;
    if(surveyed){
        const double stored=next.cell.StoredJ-site.dc.cell.StoredJ,loss=next.heat-site.dc.heat;
        if(!(stored>0&&loss>=0&&std::abs(stored+loss-34.)<1.e-7))return false;
        race.proof=log.size()+1;race.stored=stored;race.loss=loss;
    }
    site.dc=next;
    works.wasteJ+=stroke.grossJ()-34.;
    works.turning=true;works.signal=1;
    routedMl+=stroke.millilitres;lastRun=stroke;
    log.push_back({(surveyed?"runner2 ":"runner1 ")+std::to_string(stroke.inlet)+" "+std::to_string(stroke.tail)+" "+
        std::to_string(stroke.millilitres)+" "+std::to_string(stroke.dropMm),"Water returned downstream."});
    return true;
}
bool Session::admit(Id member,int water){
    if(!host||!awake||!bank||!safeRules()||member<=900||water<0||water>480||stock.parent(103))return false;
    for(const auto& source:stock.sources)if(source.natural==member)return false;
    auto& graph=stock.graph;
    if(graph.Count>=graph.Nodes.size())return false;
    graph.Nodes[graph.Count++]={103,Custody::Bank,{720,1200,{1400,38,38}}};
    ++graph.Revision;
    stock.sources[3]={Custody::Bank,103,70,member};
    stock.sources[3].moisturePpm=Id(water)*1000000/(720-water);
    if(!collect(103))return false;
    log.push_back({"settled "+std::to_string(member)+" "+std::to_string(water),"Cherry delivered."});
    return true;
}
bool Session::collect(Id item){
    auto pending=stock;
    if(!pending.gather(item,pending.graph.Revision,log.size()+1,true,true))return false;
    if(item!=stock.core.item){
        const auto& event=pending.sources[item-100].event;
        auto stack=bench.wood;
        if(stack.Count>=stack.Members.size())return false;
        stack.Members[stack.Count++]={{item,event.History}};
        ++stack.Revision;
        std::sort(stack.Members.begin(),stack.Members.begin()+stack.Count,[](const auto& a,const auto& b){return a.Ref.Item<b.Ref.Item;});
        if(!Quartermaster::ValidMemberStack(stack))return false;
        bench.wood=stack;
        bench.history[item-100]=event;
    }
    if(host)for(const auto& source:pending.sources)
        if(source.item==item)archive.push_back(source.event);
    stock=pending;
    return true;
}
bool Session::fit(Id item,bool remove){
    auto next=bench;
    if(!next.fit(item,remove))return false;
    const auto& event=next.history[item-100];
    if(host&&(archive.size()>=Quartermaster::MaxHistoryTrace-3||
        Quartermaster::TraceOrigins(event,archive,true).Status!=Quartermaster::HistoryStatus::Complete))return false;
    if(!stock.assemble(item,remove))return false;
    if(host)archive.push_back(event);
    bench=next;return true;
}
static Result no(const char* why){return {false,why};}
static Result yes(const char* why){return {true,why};}
bool Session::orbitEvent(const std::string& choice){
    if(!host||!awake||!equipped||!mote||log.size()>=8191||
       (choice!="invite"&&choice!="accept"&&choice!="decline"&&choice!="revoke"))return false;
    auto result=apply(choice,{});
    if(!result.ok)return false;
    log.push_back({"orbit "+choice,result.reason});
    if(choice=="invite")invitation=log.size();
    if(mote==1)invitation=0;
    return true;
}
Result Session::buildHull(const std::string& c){
    if(host||deck.busy()||deck.charging||site.suspendedJ||lift.invited||!safeRules()||
       !alteration||equipped||winding.stage)return no("Stow, clear the rig and check construction rights.");
    if(!yard.intact(stock))return no("Inspect timber history and support before working.");
    if(lift.blocked&&c!="return log")return no("Clear the marked span first.");
    for(Id box=301;box<=304;++box)if(stock.parent(box)==300)return no("Unload the old cradle first.");
    auto y=yard;
    auto material=stock;
    auto d=deck;
    auto berth=static_cast<const Mooring&>(site);
    if(LiftShop::action(c)){
        if(d.built||!y.shop.active())return no("Start with loft log. Pack the fitted hull before servicing.");
        if(c=="prove coils"&&(!shaft||!stock.complete(shaft)||winding.fault()||peak<10))
            return no("Stow a working staff rated for 10 W.");
        if(!y.make(c,material,origin))return {false,y.shop.report()};
    }else if(c=="rig hull"||c=="ridge hull"){
        if(y.shop.active()&&!y.shop.proved)return no("Test the assembled coils first.");
        if(y.step!=Slipway::Ready||d.built||!y.intact(stock)||!shaft||!stock.complete(shaft)||
           winding.fault()||peak<10)return no("Need carved hull, rudder and a working staff.");
        for(Id part:{Yard::Hull,Yard::Blade,Yard::Kit})
            if(!material.move(part,Yard::Rack,Yard::Frame))return no("Missing parts or blocked fitting station.");
        y.step=Slipway::Mounted;
        berth.mass=y.kilograms(material);
        const double stern=Yard::wet(material,Yard::Blade)*.001;
        berth.liftRight=9.81*(berth.mass*.5-stern*.4);
        berth.liftLeft=berth.mass*9.81-berth.liftRight;
        berth.inertia=y.yawInertia+stern*1.6*1.6+12.*(9.+2.25)/12.;
        d.hullCorrection=berth.inertia-berth.mass*(9.+2.25)/12.;
        d.extent=2.4;
        if(!d.command(c=="rig hull"?"rig deck":"rig ridge",berth,lift.source))
            return no("No supported launch patch.");
    }else if(c=="pack hull"){
        if(y.step!=Slipway::Mounted||d.x||d.y||d.light||d.shade||y.check||
           !d.command("strike deck",berth,lift.source))return no("Return empty to the slipway. Check catches and lights.");
        for(Id part:{Yard::Hull,Yard::Blade,Yard::Kit})
            if(!material.move(part,Yard::Frame,Yard::Rack))return no("Rack blocked.");
        berth.mass=100;berth.inertia=150;berth.liftLeft=berth.liftRight=490.5;
        d.extent=1.7;d.hullCorrection=0;d.ridge=false;d.groundCm=0;
        y.step=Slipway::Ready;
    }else if(c=="reset catches"){
        if(!y.check||y.step!=Slipway::Mounted||lift.source<5)return no("No tripped catches or need 5 J for proof pulse.");
        lift.source-=5;deck.heat+=5;yard.check=false;
        return yes("Both catches reset. 5 J proof pulse dissipated.");
    }else if(c=="haul home"){
        const double r=std::hypot(d.x,d.y);
        if(y.step!=Slipway::Mounted||r<=0)return no("Ground the hull away from home first.");
        const double length=std::min(1.,r);
        const double x=d.x*(1.-length/r),z=d.y*(1.-length/r);
        int ground=d.groundCm;
        // Ground recovery uses human work on rollers, never rig regeneration.
        for(int i=1;i<=10;++i){
            const int h=d.ridge?ridgeGround(d.x+(x-d.x)*i*.1,d.y+(z-d.y)*i*.1,d.extent):0;
            if(h<0)return no("No landing support. Fly back by a different route.");
            const double rise=(h-ground)*.01,run=length*.1;
            const auto haul=Artisan::EstimateHaul({berth.mass,.22,0.,.75},
                {std::atan2(rise,run),.4,.2,1200,1200,std::hypot(run,rise),true,true},Artisan::CarrierKind::Roller);
            if(haul.Status!=Artisan::HaulStatus::Ready&&!(run<.01&&rise==0))
                return no("Recovery line limit. Fly closer to the berth.");
            y.handlingJ+=run<.01&&rise==0?.035*berth.mass*9.81*run:haul.WorkJ;
            ground=h;
        }
        d.x=x;d.y=z;d.groundCm=ground;
    }else if(d.built||!y.make(c,material,origin))return no("Check the yard sequence, measured stock and supports.");
    if(!y.intact(material))return no("Timber history or mass mismatch.");
    stock=material;yard=y;deck=d;static_cast<Mooring&>(site)=berth;
    return {true,yard.report(stock)};
}
Result Session::changeSpar(const std::string& c){
    using namespace Quartermaster;
    auto spar=works.spar;
    if(!host||!works.installed||works.rail.fitted||works.jam||equipped||winding.stage||
       !spar.valid(stock)||stock.parent(52)!=53)return no("Stow, clear the track and check the installed wheel.");
    auto next=stock;
    if(c.starts_with("mount ")||c=="unlash"){
        const bool remove=c=="unlash";
        const bool courier=c.starts_with("mount courier");
        if(remove?!spar.member()||spar.remaining||spar.loaded||spar.carryingCore()||spar.far:
            spar.member()||site.reserved||site.occupied||!site.loaded||(!courier&&site.bermG<1000))
            return no("Empty the home berth. A crane needs 1000 g of banked soil.");
        const Id item=remove?spar.member():(c.back()=='1'?101:102);
        auto& prior=bench.history[item-100];
        const auto index=FindPack(stock.graph,item);
        if(index>=stock.graph.Count||!Spar::fits(stock.graph.Nodes[index].Shell,prior.Facts)||
           archive.size()>=MaxHistoryTrace-4)return no("Need a measured loose 1400 mm branch with complete history.");
        InstallationOrder order{stock.graph.World,53,spar.mount.Revision,bench.wood.Revision,1,
            50000+spar.mount.Revision,prior.Sequence+1,host,Custody::Maker,prior.Facts};
        const InstallationAccess access{true,true,true,true};
        auto plan=remove?RemoveMember(bench.wood,spar.mount,prior,order,access):
            InstallMember(bench.wood,spar.mount,PickMembers(bench.wood,{&item,1},true),prior,order,access);
        if(plan.Status!=PackResult::Ready||TraceOrigins(plan.Event,archive,true).Status!=HistoryStatus::Complete||
           !next.move(item,remove?53:Custody::Maker,remove?Custody::Maker:53))
            return no("Protected, installed or unavailable. Check pack space.");
        spar.mount=plan.Assembly;spar.courier=courier;
        if(!spar.valid(next))return no("Stock mismatch.");
        archive.push_back(plan.Event);prior=plan.Event;bench.wood=plan.Stack;
        if(picked==item)picked=0;
        stock=next;works.spar=spar;
        return yes(remove?"Whole spar returned to your stack.":"Intact spar secured at the mill.");
    }
    if(c=="sling core"&&(leadCm||trail.armed||trail.seconds||wingMounted))
        return no("Isolate the lamp, wing and walking gear first.");
    auto pad=site;
    const int cost=spar.move(c,next,pad,site.bermG,peak);
    if(cost<0&&(c=="sling core"||c=="lower core"||c=="dock core"))
        return no("Use an empty courier. Lift a loose core at home or a coupled one across the span. Lower at source or dock after travel.");
    if(cost<0||!spar.valid(next))return no("Check pad, parcel, peak power and ballast.");
    if(cost>works.buffer)return no("Feed the mill first.");
    works.buffer-=cost;
    if(c=="catch spar"){works.wasteJ+=spar.escrow;spar.escrow=0;spar.plannedJ=0;}
    works.spar=spar;stock=next;site=pad;
    if(c=="sling core")return yes("Core secured. Cross the span or lower it here.");
    if(c=="lower core"||c=="dock core")return yes(spar.far?"Crystal seated at regulator. Charge from the cell or crank.":"Core returned. Seat it in your staff.");
    return {true,"Station accepted. "+std::to_string(cost)+" J drawn."};
}
bool Session::acceptWing(const std::string& code){
    if(!host||!awake||!assistance||!links||!alteration||equipped||!safeRules()||pool.charge||
       pool.owner!=Custody::Maker||!Swallow::fits(pool,code)||log.size()>=6700||save().size()>17500)return false;
    bird.wing=code;bird.artist=Custody::Guest;
    log.push_back({"partner1 "+code,"Second wing copied."});
    return true;
}
void Session::homeward(Id seconds){
    if(!bird.flying()){
        if(links&&alteration&&peak>=pool.watts())pool.settle(seconds);
        burn(seconds);
        return;
    }
    const int part=int(std::min<Id>(seconds,bird.total-bird.age));
    burn(part);
    bird.age+=part;
    pool.charge-=part*bird.rate();
    pool.spent+=part*bird.rate();
    if(!bird.flying()){
        bird.delivered=pool.charge;lamp+=pool.charge;pool.charge=0;
        burn(seconds-part);
    }
}
Result Session::drawPool(const std::string& op,const Poolglass::Sounding& view,int span){
    auto reject=[](const char* s){return Result{false,s};};
    if(!host||!awake||!sketch||!safeRules()||!equipped||!stock.complete(shaft)||wingMounted||
       (!Poolglass::action(op)&&!Swallow::send(op)&&!Swallow::drawing(op))||
       log.size()>=8192||(op!="fold pool"&&(log.size()>=6800||save().size()>18000)))
        return reject("Equip the assembled staff and end active channels.");
    auto& core=stock.core;
    const bool placing=op=="sound pool";
    const bool recover=op=="fold pool"||op=="clear pool";
    if(!recover&&(!alteration||!links||winding.fault()))return reject("Check winding, links and world rules.");
    if(!placing&&(!pool.owner||pool.owner!=Custody::Maker||pool.source!=core.item))
        return reject("Return with the original core.");
    std::ostringstream entry;
    entry<<"sky1 "<<op;
    if(placing){
        if(pool.owner||!view.valid()||core.joules<3||peak<3||works.signal)
            return reject("Find three wet squares within reach. Allow one second and 3 J. Clear earlier studies first.");
        pool.site=view;pool.owner=Custody::Maker;pool.source=core.item;pool.identity=log.size()+1;
        entry<<" "<<view.bank.x<<" "<<view.bank.y<<" "<<view.bank.z<<" "<<view.x<<" "<<view.y;
        for(int cm:view.cm)entry<<" "<<cm;
        core.joules-=3;++core.revision;works.wasteJ+=3;pool.ready=elapsed+1;
    }else if(Swallow::send(op)){
        if(watch.engaged()||!bound||peak<(op=="send twins"?3:1)||
           !bird.launch(path,pool,span,op=="send twins",log.size()+1,binding,300-lamp))
            return reject("Check petals, wing, lamp room and energy. Close the guide lens before sending.");
        entry<<" "<<span;
    }else if(op=="fold pool"){
        if(!pool.charge||core.joules>600-pool.charge)return reject("No light to recover or insufficient core room.");
        if(bird.flying()){bird.total=bird.age;bird.socket=0;}
        core.joules+=pool.charge;++core.revision;pool.charge=0;
    }else if(pool.charge)return reject("Fold the light before editing.");
    else if(op=="clear pool"){pool={};bird={};}
    else if(Swallow::drawing(op)){
        if(!Swallow::fits(pool,op))return reject("Pick three wet squares with exactly one shared star.");
        bird.wing=op;bird.artist=Custody::Maker;
    }
    else if(const int mask=Poolglass::edition(op)){
        for(int i=0;i<9;++i)if((mask&(1<<i))&&!pool.site.cm[i])
            return reject("This shape extends beyond the water. Your study is unchanged.");
        pool.stars=mask;pool.ripple=op[7]=='r';
    }
    else if(op=="ripple")pool.ripple=!pool.ripple;
    else if(op=="light pool"){
        const int watts=pool.watts();
        if(pool.size()<3||watts>peak||core.joules<20*watts||elapsed<pool.ready||works.signal)
            return reject("Choose three or more stars. Check peak and reserve. Wait one second.");
        pool.charge=20*watts;pool.spent=0;
        core.joules-=pool.charge;++core.revision;
    }else{
        const int i=op.back()-'1';
        if(!pool.site.cm[i]||(!pool.selected(i)&&pool.size()>=6))return reject("Choose a measured square, six stars at most.");
        pool.stars^=1<<i;
    }
    if(!bird.wing.empty()&&!Swallow::fits(pool,bird.wing)){bird.wing.clear();bird.artist=0;}
    const std::string note=op=="clear pool"?"Pool cleared.":pool.leaf()+"\n"+bird.leaf(pool,path);
    log.push_back({entry.str(),note});
    return {true,note};
}
void Session::burn(Id seconds){
    if(!bound||!lamp)return;
    if(watch.engaged()){watch.burn(seconds,lamp);return;}
    const int rate=burnW();
    const int spent=int(std::min<Id>(lamp,seconds*rate));
    // The lamp has priority in the last partial interval.
    if(guiding())path.guideJ+=spent/rate;
    lamp-=spent;
}
Result Session::recordArch(bool step,int body,int end){
    if(path.count<3||path.count>8||!host||!awake||!fall.learned||!equipped||!stock.complete(shaft)||!links||!alteration||
       wingMounted||winding.fault()||log.size()>=8180)return no("Equip the original staff and check link permissions.");
    if(step){
        if(!arch.intact(stock)||arch.wait||Wayfold::load(stock,body)!=arch.grams||
           arch.from!=path.points[end?path.count-1:0])return no("Wait for the arch and check the traveller and pack.");
        arch.deliver();
    }else{
        Wayfold next;
        if(!safeRules()||works.active(site)||pool.charge||trail.armed||trail.seconds||leadCm||bound||
           log.size()>=6700||save().size()>17500||!next.quote(path,stock,shaft,body,end,peak))
            return no("Wait for the last mark, unbind the lamp and end other loads.");
        if(stock.core.joules<next.reserved)return {false,"Short of charge. "+next.page()};
        stock.core.joules-=next.reserved;++stock.core.revision;
        next.active=true;arch=next;
    }
    const auto stamp=std::string("arch1 ")+(step?"step ":"open ")+std::to_string(body)+" "+std::to_string(end);
    log.push_back({stamp,arch.page()});
    return {true,log.back().message};
}
Result Session::recordPetal(Afterrain::Mark p){
    if(!host||!awake||!alteration||!links||!fall.learned||!equipped||!safeRules()||
       !stock.complete(shaft)||winding.fault()||wingMounted||works.signal||works.spar.remaining||
       peak<3||stock.core.joules<3||log.size()>=6700||save().size()>17500)
        return {false,"Learn Dew Stitch, equip a sound staff and allow 3 J and one clear second."};
    if(bird.flying())return {false,"Wait for delivery."};
    if(!path.fits(p))return {false,"Close the lens. Leave 1.5 to 4 m between marks. Avoid old petals and steep banks."};
    path.points[path.count++]=p;
    stock.core.joules-=3;++stock.core.revision;
    works.wasteJ+=3;works.signal=1;works.turning=false;
    std::ostringstream line;
    line<<"petal1 "<<p.x<<" "<<p.y<<" "<<p.z;
    const auto note="Petal "+std::to_string(path.count)+" drawn. 3 J spent. Ink study · "+path.form(path.count-1);
    log.push_back({line.str(),note});
    return {true,note};
}
std::string Session::waterPage()const{
    const bool draft=!score.running()&&!score.draft.name.empty();
    if(!draft&&!score.selected)return {};
    const auto& sheet=draft?score.draft:score.live();
    if(!sheet.hydraulic())return {};
    Rainwright trial{works,site,fall,spray};
    const int age=score.running()?score.age:0;
    std::string out="Rainwright   /   local workshop\n"+trial.report();
    if(const auto* error=trial.settle(sheet,age,sheet.duration-age,stock,elapsed))
        return out+"Forecast blocked. "+error+"\n";
    return out+"Forecast at close\n"+trial.report();
}
std::string Session::rehearsal(const std::string& command)const{
    auto result=score.rehearse(command,*this);
    if(!result.starts_with("Rehearsal "))return result;
    const auto& sheet=!score.running()&&!score.draft.name.empty()?score.draft:score.live();
    if(!sheet.hydraulic())return result;
    const int age=score.running()?score.age:0;
    std::istringstream in(command.substr(9));
    int t=0;in>>t;
    if(t<age)return "Water already delivered. Choose the current or a later second.";
    Rainwright trial{works,site,fall,spray};
    if(const auto* error=trial.settle(sheet,age,t-age,stock,elapsed))return result+"\n"+error;
    return result+"\n"+trial.report();
}
Result Session::submit(Id serial,const std::string& cmd,Focus focus,Id actor){
    if(host){
        // The solo world never accepts developer provisioning, role play
        // commands, simulated receivers or injection of free charge.
        static constexpr const char* allowed[]={"awakening","natural","bank","inspect","sketch","recover",
            "whisper","tailwind","still","vortex","cushion","tempest","unplug line","gather 101","gather 102","shape","mount","wind","grip","assemble","disassemble",
            "equip","stow","light","aim","cast","steer","bind","unbind","cancel","detach core",
            "fold arch","open path","close path","pour path","erase path","lamp bearing","shed rain","prime soles","clear trail","charge wing","release wing","enable jet","disable jet","seat core","remove focus","fit focus","crank","couple","uncouple","autumn","updraft","gust","pin","favorite","duplicate"};
        if(!Nightwatch::action(cmd)&&!Cuff::action(cmd)&&!TwinLoad::action(cmd)&&!FirstSteps::edit(cmd)&&!Ribbons::edit(cmd)&&!cmd.starts_with("meter ")&&!SpellScore::editCommand(cmd)&&cmd!="perform"&&cmd!="end score"&&cmd!="expose"&&!cmd.starts_with("fairwind ")&&!cmd.starts_with("exposure ")&&!cmd.starts_with("learn ")&&!Works::recognizes(cmd)&&!Kingfisher::action(cmd)&&!FallStudy::action(cmd)&&!cmd.starts_with("recall ")&&!cmd.starts_with("wire ")&&!cmd.starts_with("rules ")&&std::find(std::begin(allowed),std::end(allowed),cmd)==std::end(allowed)&&
           !cmd.starts_with("advance ")&&!cmd.starts_with("dormant ")&&!cmd.starts_with("inscribe ")&&!cmd.starts_with("edit ")&&
           !cmd.starts_with("note ")&&!cmd.starts_with("choose ")&&!cmd.starts_with("keep ")&&
           !cmd.starts_with("release "))return no("Unavailable in this world.");
    }
    if(actor!=practiceActor(cmd))return no("This staff belongs to another explorer.");
    if(!serial||serial>log.size()+1)return no("Out of order.");
    if(serial<=log.size()){
        const auto& r=log[serial-1];
        return r.command==cmd?Result{true,r.message}:no("Conflicting receipt.");
    }
    if(!focus.allowed)return no("Permission denied.");
    if(focus.expectedPattern&&focus.expectedPattern!=Id((cmd=="perform"||(host&&cmd=="expose"))?score.selected:book.light.revision))return no("Stale pattern.");
    if(focus.expectedRules&&focus.expectedRules!=revision)return no("Rules changed.");
    if(focus.expectedStock&&focus.expectedStock!=stock.graph.Revision)return no("Stale custody.");
    if(focus.expectedCore&&focus.expectedCore!=stock.core.revision)return no("Stale crystal.");
    if(focus.expectedStaff&&focus.expectedStaff!=bench.staff.Revision)return no("Stale staff revision.");
    if(log.size()>=8160&&deck.busy()&&!cmd.starts_with("advance ")&&cmd!="lost footing"&&cmd!="land ship"&&cmd!="leave deck")return no("Land and leave before saving.");
    if(log.size()>=8188&&deck.busy()&&cmd!="lost footing"&&cmd!="land ship"&&cmd!="leave deck")
        return no("Release the helm with lost footing.");
    if(log.size()>=8160&&cmd.starts_with("board deck "))return no("Journal full.");
    if(log.size()>=8192||cmd.size()>96||cmd.find_first_of("\r\n")!=std::string::npos)
        return no("Practice journal limit.");
    // Leave room for depletion, safe shutdown and the owner envelope.
    if(host&&!cmd.starts_with("advance ")&&!cmd.starts_with("dormant ")&&
       cmd!="stop watch"&&cmd!="cancel cuff"&&cmd!="refit grip"&&cmd!="fold arch"&&cmd!="end score"&&cmd!="stop spray"&&cmd!="close path"&&cmd!="catch spar"&&cmd!="dock core"&&cmd!="lower core"&&cmd!="stop cart"&&cmd!="unplug line"&&cmd!="release pair"&&cmd!="natural"&&cmd!="unbind"&&cmd!="cancel"&&cmd!="stow"&&
       (log.size()>=6800||save().size()>18000))
        return no("Waymark journal nearly full. Finish and save this outing.");
    const auto prior=stock.core.joules;
    auto result=apply(cmd,focus);
    if(result.ok&&prior!=stock.core.joules)++stock.core.revision;
    if(result.ok){
        if(spray.left&&!Kingfisher::room(works,spray.flow,path.held()?100:0))spray.stop();
        log.push_back({cmd,result.reason});
    }
    return result;
}
Result Session::apply(const std::string& c,Focus f){
    if(!host&&site.press.active()&&(c=="mix"||c=="expose"||c=="write"))return no("Finish the reserved ink lot first.");
    if(watch.engaged()&&(c=="lamp bearing"||c=="open path"||c=="perform"||c=="expose"||c.starts_with("wire ")))
        return no("Stop watch at the lantern before sharing the socket.");
    if(cuff.active&&!Cuff::action(c)&&!c.starts_with("advance ")&&!c.starts_with("dormant ")&&c!="cancel"&&c!="stow")
        return no("Grip at the stand. Refit grip or cancel cuff first.");
    if(FirstSteps::edit(c))return FirstSteps::change(*this,c);
    if(Ribbons::edit(c))return Ribbons::change(*this,c);
    auto& core=stock.core.joules;
    const bool crystal=stock.sources[0].event.History!=0;
    if((c=="sera leave link"||c=="sera disconnect")&&site.change(c.substr(5),true))
        return yes("Trip cancelled. Nothing moved.");
    if(works.spar.remaining&&c!="catch spar"&&!c.starts_with("advance ")&&!c.starts_with("dormant ")&&c!="stow"&&c!="cancel")
        return no("Wait for touchdown or catch spar.");
    if(deck.charging){
        if(c=="isolate rig"||c=="cancel"||c=="stow"){
            deck.charging=0;return yes("Rig isolated. Unused charge stays in the core.");
        }
        if(!c.starts_with("advance "))return no("Isolate rig first.");
    }
    if(deck.busy()&&c=="lost footing"){
        if(yard.step==Slipway::Mounted&&deck.aloft)yard.check=true;
        deck.exit();return yes("Passive landing. Occupancy released.");
    }
    const bool shared=c=="invite aboard"||c=="sera accept deck"||c=="sera release deck"||c.starts_with("sera walk ");
    const bool sailing=AirDeck::control(c)||c=="spread sail"||c=="snub rope"||c=="reef sail"||c=="turn port"||c=="turn starboard"||
        c=="straight"||c.starts_with("breeze ");
    if(shared&&(!assistance||!deck.busy()))return no("Check helm and passenger consent.");
    if(sailing&&((!weather&&!AirDeck::control(c))||!deck.aloft))return no("Launch first and enable local weather.");
    if(deck.busy()&&!shared&&!sailing&&!c.starts_with("advance ")&&!c.starts_with("walk ")&&!c.starts_with("fly ")&&
       c!="launch ship"&&c!="land ship"&&c!="leave deck"&&c!="deck light"&&c!="sun blind"&&c!="open blind")
        return no("Land and leave the deck first.");
    if(c=="dock"&&site.suspendedJ){site.dock();return yes("Cradle grounded. Brake absorbed descent.");}
    if((c=="sera leave"||c=="drop"||c=="lower")&&lift.invited){
        lift.release();return yes("Load grounded by passive brake. Grips released.");
    }
    if(host&&works.rail.direction&&c=="stop cart"){
        works.rail.direction=0;
        return yes("Cart latched. Check for people and obstructions.");
    }
    if(c=="stow"||c=="cancel"){
        works.feeding=false;aiming=false;mote=0;
        if(!air.anchored)air.left=0;
        if(c=="stow")equipped=selected=false;
        winding.stage=0;
        return yes(score.running()?"Lantern score continues. Use end score at the socket.":"Channel closed.");
    }
    if(c=="fold arch"){
        if(!arch.intact(stock)||core+arch.reserved>600)return no("Check the arch and original crystal.");
        core+=arch.reserved;
        arch.returned=arch.reserved;arch.reserved=0;arch.wait=0;arch.active=false;
        return {true,arch.page()};
    }
    if(arch.active&&!c.starts_with("advance ")&&!c.starts_with("dormant ")){
        if(c=="equip"&&arch.intact(stock)){equipped=true;return yes("Staff ready for passage.");}
        return no("Fold the arch before another action.");
    }
    if(c=="end score"&&!score.running())return no("No active score to recover.");
    if(score.running()&&!c.starts_with("advance ")&&!c.starts_with("dormant ")){
        const bool interlock=watering()&&(c=="brake"||c=="disconnect probe");
        if(!interlock&&c!="end score")return no("Finish the lantern score or end score first.");
        const int remaining=score.live().remaining(score.age);
        if(!f.clear||!f.near||!f.aimed||(!atlas.mounted&&!stock.complete(shaft))||stock.core.item!=score.source||
           !stock.held(41)||binding!=score.socket||core+remaining>600)
            return no("Face the original socket with room in the original staff.");
        if(interlock&&works.propose(c,site,stock,links,elapsed)!=0)return no("Check the mill interlock.");
        if(atlas.mounted&&!atlas.finish(stock,false))return no("Restore the original lens.");
        core+=remaining;score.returned=remaining;
        score.age=score.live().duration;
        score.project(air,lamp,lampW);
        return yes("Unspent charge returned to the core.");
    }
    RuleSet proposed=*this;
    bool change=proposed.choose(c)||proposed.batch(c);
    if(!change&&profile=="custom"){
        const auto split=c.find(' ');
        if(split!=std::string::npos){
            int value=0;
            auto end=c.data()+c.size();auto r=std::from_chars(c.data()+split+1,end,value);
            if(r.ec==std::errc{}&&r.ptr==end)change=proposed.edit(c.substr(0,split),value);
        }
    }
    if(change){
        if(bird.flying())return no("Let the swallow land or fold it at the bank first.");
        if(!works.rail.docked())return no("Lower the cabin before changing world rules.");
        if(!safeRules())return no("Finish the channel, clear the crossing or lower the load first.");
        if(twin.joined){
            if(!releasePair())return no("Restore the original cradle before changing rules.");
            leadCm=0;
        }
        if(!c.starts_with("rules "))proposed.tick=std::max(tick,elapsed);
        if(path.held()&&(!proposed.links||!proposed.alteration||proposed.peak<lampW+1))path.socketBinding=0;
        spray.stop();
        ++proposed.revision;
        static_cast<RuleSet&>(*this)=proposed;
        awake=profile!="natural";
        if(!awake||!alteration||!links||peak<lampW)watch.isolate();
        if(!assistance||!awake)lift.release();
        site.cancelTrip();
        if(!awake||!alteration)trail={};
        if(!awake){wingReady=wingMounted=false;equipped=selected=false;winding.stage=0;}
        return yes(awake?"Rules applied. Follow the bank at dusk.":"Ordinary play. Anchors dormant.");
    }
    if(!awake)return no("Ordinary play. Choose awakening for this trial.");
    if((!links&&(c=="link"||c=="invite link"))||(!assistance&&c=="invite link"))return no("Linked travel disabled.");
    if(!alteration&&(c=="earth"||c=="kindle"||c=="freeze"))return no("World protection prevents this change.");
    if(!assistance&&(c=="invite"||c=="invite beam"||c=="join"))return no("Assistance disabled.");
    if(c=="bank"&&bank)return yes("The stream is quiet. The broken fitting remains.");
    if(c=="bank"){bank=true;return yes(host?"Inspect the broken brass near the water.":"A pebble drops. Inspect the broken brass. Cherry #101 scarred, #102 smooth, #100 protected.");}
    if(c=="prepared"&&!crystal&&!inspected&&!picked){
        if(!f.near||!f.clear)return no("Bench out of reach.");
        auto oldStock=stock;auto oldBench=bench;
        if(!collect(41)||!collect(101)||!fit(101)){stock=oldStock;bench=oldBench;return no("Bench refused.");}
        bank=true;shaft=101;
        return yes("Practice supply: fitted cherry staff, core #41.");
    }
    if(!bank)return no("Visit bank first.");
    const bool dormant=host&&c.starts_with("dormant ");
    if(dormant||c.starts_with("advance ")){
        Id seconds=0;
        const auto end=c.data()+c.size();
        auto p=std::from_chars(c.data()+8,end,seconds);
        if(p.ec!=std::errc{}||p.ptr!=end||seconds>1000000000)return no("Expected whole seconds, 0 to 1e9.");
        const bool waterStep=watering()&&!dormant;
        if(score.running()&&!dormant&&(binding!=score.socket||!bound||!score.live().refusal(*this).empty()))
            return no("Restore the original binding and rules.");
        if(waterStep){
            Rainwright next{works,site,fall,spray};
            if(const auto* error=next.settle(score.live(),score.age,seconds,stock,elapsed))return no(error);
            works=next.station;site=next.lot;fall=next.field;spray=next.cup;
        }
        if(atlas.mounted&&(!atlas.intact(stock)||pool.identity!=atlas.current.survey))return no("Original lens or staff missing.");
        if(!dormant&&!supply(seconds))return no("Check the regulator and lead contacts.");
        int endAge=score.age;
        if(score.running()&&!dormant){
            endAge+=int(std::min<Id>(seconds,score.live().duration-score.age));
            if(atlas.mounted){
                auto next=atlas;
                next.current.expose(score.live(),score.age,endAge);
                if(endAge==score.live().duration&&!next.finish(stock,true))
                    return no("Make room for the lens in the original staff.");
                atlas=std::move(next);
            }
        }
        if(deck.charging){
            const int pulses=int(std::min<Id>(deck.charging,seconds));
            deck.charging-=pulses;core-=10*pulses;lift.source+=8*pulses;deck.heat+=2*pulses;
        }
        const bool flying=deck.aloft;
        deck.tick(seconds,lift.source,air);
        if(yard.step==Slipway::Mounted&&flying&&!deck.stopReason.empty())yard.check=true;
        trail.seconds-=int(std::min<Id>(trail.seconds,seconds));
        if(!dormant)arch.settle(seconds);
        elapsed+=seconds;
        const bool performing=score.running();
        if(performing&&!dormant){
            score.age=endAge;
            score.project(air,lamp,lampW);
        }
        if(!performing&&!dormant){homeward(seconds);spray.run(works,seconds,path.held()?100:0);}
        if(mote){
            const int spent=int(std::min<Id>(core,seconds*book.light.watts));
            if(first.branch&&!first.learned()&&first.wood==shaft&&mote==1&&!dormant&&stock.complete(shaft)){
                const int full=std::min(2-first.seconds,spent/book.light.watts);
                first.seconds+=full;first.paid+=full*book.light.watts;
            }
            core-=spent;
            if(!core)mote=0;
        }
        if(works.installed){
            works.settle(site,core,peak,seconds);
            if(!waterStep)works.wasteJ+=std::min<Id>(site.vibrationJ,seconds)+std::min<Id>(site.projection,seconds);
        }
        if(!host)site.sail(air,seconds);
        if(!performing)air.settle(seconds,core);
        if(!waterStep)site.advance(seconds);
        lift.advance(seconds);
        return yes("World interval settled.");
    }
    if(c.starts_with("meter ")){
        if(!host||!sketch||!safeRules()||pool.ready>elapsed||!Sunprint::meter(score,pool,*this,c.substr(6)))
            return no("Check local sounding, rules, name and blank draft.");
        return yes("Metered three exposures. Review scores, adjust cues or seal score.");
    }
    if(SpellScore::editCommand(c)){
        if(!host||!sketch||!safeRules()||!(c.starts_with("arrange ")?
           score.arrange(c.substr(8),book.light,air.draft):score.edit(c)))
            return no("Check the score name, ordered times, overlapping channels, units and page limits.");
        return yes("Score page updated. Use scores to review.");
    }
    if(c=="perform"||(host&&c=="expose")){
        if(!host||!sketch||!score.selected)return no("Select a sealed lantern score first.");
        if(const auto reason=score.live().refusal(*this);!reason.empty())return no(reason.c_str());
        if(!f.near||!f.clear||!f.aimed||!bound||!binding||lamp||leadCm||path.held()||pool.charge||
           spray.left||works.active(site)||works.spar.remaining||!safeRules())
            return no("Face an unobstructed, dark bound lantern. End other loads first.");
        if(!equipped||!stock.complete(shaft)||!stock.held(41)||wingMounted||winding.fault())
            return no("Equip the complete working staff.");
        if(core<score.live().cost)return no("Insufficient core charge for the whole score.");
        if(score.live().hydraulic()){
            Rainwright trial{works,site,fall,spray};
            if(const auto* error=trial.settle(score.live(),0,score.live().duration,stock,elapsed))return no(error);
        }
        if(c=="expose"){
            if(!Sunprint::recipe(score.live()))return no("Seal exactly three lamp cues, one per row.");
            if(!atlas.start(pool,binding,shaft,score.selected,elapsed,stock))
                return no("Sound a local pool and wait one second. Check the lens.");
            equipped=selected=false;
        }
        core-=score.live().cost;
        score.socket=binding;score.source=stock.core.item;score.age=score.returned=0;score.oldWatts=lampW;
        score.project(air,lamp,lampW);
        if(atlas.mounted)return yes("Lens 42 at the workshop. End score returns lens and unused light.");
        return yes("Score anchored. Stow freely or end score at this lantern.");
    }
    if(bird.flying()&&(c=="bind"||c=="unbind"||c=="open path"||c=="erase path"))
        return no("The swallow still needs that path and socket.");
    if(!f.near)return no("Move closer.");
    if(!f.clear)return no("Blocked from staff tip.");
    if(!host&&InkPress::action(c)){
        if(!sketch||!f.aimed||!safeRules()||!alteration)return no("Sketch, face the practice mill and check world rules.");
        const bool recover=c=="release ink"||c=="open folio"||c=="close folio";
        if(!recover&&(!equipped||!stock.complete(shaft)||winding.fault()))return no("Equip the complete working staff.");
        auto pending=stock;auto lot=site;
        if(auto why=lot.press.step(c,pending,lot,lot.heatJ,elapsed,log.size()+1,host,bench.staff.World,peak,book.note))return no(why);
        stock=pending;site=lot;return {true,site.press.page(site)};
    }
    if(host&&Nightwatch::action(c)){
        if(!f.aimed)return no("Face the lantern.");
        auto next=watch;
        if(auto why=next.set(*this,c))return no(why);
        watch=next;
        return {true,watch.page(*this)};
    }
    if(host&&Cuff::action(c)){
        if(!f.aimed||equipped)return no("Stow and face the wheel stand.");
        if(auto why=cuff.change(*this,c))return no(why);
        return {true,cuff.page(*this)};
    }
    if(host&&TwinLoad::action(c)){
        if(!f.aimed||equipped||!safeRules())return no("Stow, stop active work and face the regulator.");
        if(c=="dock pair"){
            if(!leadCm||!sketch||!works.installed||works.automatic||works.feeding||works.spar.courier||
               works.jam||!works.sensor||!alteration||peak<5||wingMounted||trail.armed||trail.seconds||
               !stock.complete(shaft)||winding.fault()||stock.parent(52)!=53||stock.parent(900)!=9||
               !stock.move(41,900,48))return no("Fit wheel, lay pair and stow a sound staff. Check probe, brake and rules.");
            ++stock.core.revision;
            twin={};twin.joined=true;
        }else if(!twin.joined)return no("Dock pair first.");
        else if(c=="release pair"){
            if(!releasePair())return no("Restore the original staff.");
            return yes(leadCm?"Core back in staff. Lamp remains connected.":"Core back in staff. Pair recovered.");
        }else if(!twin.adjust(c))return no("Unknown regulator setting.");
        return {true,regulator()};
    }
    if(twin.joined&&c!="crank"&&c!="brake"&&c!="release brake"&&c!="attach probe"&&c!="disconnect probe")
        return no("Release pair at the brass before moving stock or switching loads.");
    if(!host&&Slipway::action(c)){
        if(!f.aimed)return no("Face the slipway.");
        return buildHull(c);
    }
    if(yard.step!=Slipway::Empty&&(c=="rig deck"||c=="rig ridge"||c=="strike deck"))
        return no("Yard in use. Use rig hull, ridge hull or pack hull.");
    if(yard.step==Slipway::Mounted){
        if(c=="load"||c=="trim"||c=="unload")return no("The built hull has no cargo rack.");
        if((c.starts_with("board deck ")||c=="launch ship")&&
           (yard.check||lift.blocked||!yard.intact(stock)))return no("Check span, parts and catches before boarding.");
    }
    if(!host&&!deck.busy()&&(c=="launch ship"||c=="land ship"||c=="leave deck"||
       c.starts_with("fly ")||c.starts_with("walk ")))return no("Take the helm at the centre of the deck first.");
    if(!host&&c=="charge rig"&&peak>=10&&log.size()<8160&&deck.built&&!deck.busy()&&alteration&&f.aimed&&
       safeRules()&&!equipped&&stock.complete(shaft)&&!winding.fault()&&core>=100&&lift.source<=2420){
        deck.charging=10;return yes("10 W from staff for 10 seconds. Isolate rig to stop.");
    }
    if(!host&&c=="charge rig")return no("Leave the helm and stow a sound staff with 100 J. Check rig capacity.");
    if(!host&&(c=="rig ridge"||c=="rig deck"||c=="strike deck"||c=="deck light"||c=="sun blind"||c=="open blind"||c.starts_with("board deck ")||deck.busy())){
        if(!f.aimed||!alteration||peak<10||!shaft||equipped||!stock.complete(shaft)||winding.fault()||
           lift.invited||site.suspendedJ||(air.left&&air.kind!="fairwind")||site.invited)return no("Stow a complete staff, clear the rig and check permissions.");
        auto staged=deck;
        int available=lift.source;
        if(!staged.command(c,site,available)){
            if(c=="climb")return no("Level off, centre the load and allow 5% station margin plus one climb pulse and 20 J.");
            if(c=="snub rope")return no("Need outward travel within 2 m, 35 J available and at most 300 N on the bollard.");
            return no("Check berth, supports, energy, deck edge and flight bounds.");
        }
        if(yard.step==Slipway::Mounted&&c=="sera release deck"&&deck.aloft)yard.check=true;
        deck=staged;lift.source=available;
        return {true,deck.status(available)};
    }
    if(deck.built&&(c=="hoist"||c=="invite beam"||c=="invite link"||c=="set sail"))
        return no("Strike the deck at home before using the rig.");
    if(host&&Kingfisher::action(c)){
        if(!f.aimed||!sketch||!fall.learned||!works.installed||!works.balanced())
            return no("Learn Dew Stitch and face the brass.");
        if(c=="stop spray"&&spray.left){spray.stop();return yes("Valve closed. The basin keeps the water.");}
        if(!alteration||works.jam||!works.sensor||works.signal||!safeRules())
            return no("Check the brake, probe and world rules. Let the winding settle.");
        if(c=="ring cup"){
            if(!spray.ring(site))return no("Wait for silence and catch at least 1 J above the lip.");
            return {true,"The brass trembles for "+std::to_string(site.vibrationJ)+" s."};
        }
        if(!equipped||!stock.complete(shaft)||winding.fault()||wingMounted||spray.left)
            return no("Stop spray and equip a sound staff.");
        if(c=="return spray"){
            const int cost=spray.pump(works,peak,core);
            if(!cost)return no("Need basin water, header room and sufficient staff power. Check book.");
            core-=cost;works.signal=1;works.turning=false;
            return {true,"Water returned to header for "+std::to_string(cost)+" J."};
        }
        if(c=="stop spray"||core<2||peak<2||!spray.start(works,c=="fan spray"?200:100,path.held()?100:0))
            return no("Need 2 J, unreserved water and basin room.");
        core-=2;works.wasteJ+=2;works.signal=1;works.turning=false;
        return yes("The siphon opens. Watch the cup in the book.");
    }
    if(host&&(c=="open path"||c=="close path"||c=="erase path"||c=="pour path")){
        if(!f.aimed||!safeRules())return no("Face the lantern after ending active channels.");
        if(c=="close path"&&path.held()){
            path.socketBinding=0;return yes("Lens released. Water remains in the header.");
        }
        if(c=="erase path"&&!path.held()&&path.count&&alteration){
            path={};return yes("Petals erased. The ground is untouched.");
        }
        if(!links||!alteration||!fall.learned||!works.installed||works.signal||!works.sensor||works.jam||
           works.headerMl<100||!works.balanced()||!equipped||!stock.complete(shaft)||winding.fault())
            return no("Equip the staff, check the probe and leave 100 mL in the header. Wait one second.");
        if(c=="open path"&&!path.held()&&bound&&lamp>=lampW+1&&path.count>=3&&peak>=lampW+1){
            path.socketBinding=binding;path.guideJ=0;
            return yes("Homeward light. The lamp pays 1 W extra. The lens reserves 100 mL.");
        }
        if(c=="pour path"&&path.held()){
            if(core<4||peak<4||!fall.irrigate(works,site,stock,elapsed))
                return no("Need 4 J, growth room and a nutrient. Close path to release without watering.");
            path.socketBinding=0;core-=4;works.signal=1;works.turning=false;
            return yes("The last petal unfolds. Roots +100 mL, shoot +2 cm3. Ordinary lamp draw restored.");
        }
        return no("Draw three petals and bind a lit lamp first. Close the lens before erasing.");
    }
    if(host&&FallStudy::action(c)){
        if(c=="dew stitch"&&path.held())return no("Use pour path or release the water with close path.");
        const int ms=FallStudy::interval(origin,host,works);
        if(!ms||!works.installed||!works.divertedMl||!sketch||!f.aimed||!safeRules()||!alteration)
            return no("Sketch the fitting. Fit a wheel, fill header and face the brass with a clear channel.");
        const int band=FallStudy::index(c);
        if(c.starts_with("sketch ")){
            if(!fall.complete()||fall.learned||(fall.missed&(1u<<band)))return no("Compare three readings and sketch a new hypothesis.");
            if(band==fall.strongest()){
                fall.learned=true;
                return yes("Dew Stitch learned. Equip and use dew stitch to send 100 mL to the roots.");
            }
            fall.missed|=1u<<band;
            return yes("Crossed out. A stronger echo appears on the page. No charge spent.");
        }
        if(!works.sensor||works.jam||works.signal||works.rail.direction||!equipped||!stock.complete(shaft)||
           winding.fault()||wingMounted||trail.armed||trail.seconds)
            return no("Equip a sound staff. Check probe and brake. Wait a second after each pulse.");
        const int cost=band<0?4:2;
        if(peak<cost||core<cost)return no("Check peak watts and core joules.");
        std::string note;
        if(band>=0){
            if(fall.echo[band])return no("Already recorded. Read the book without spending.");
            const auto returned=fall.sample(band,ms);
            note="First ring downstream, second upstream. "+std::to_string(returned)+" mJ returned and damped. Open the book.";
        }else{
            if(!fall.learned)return no("Compare three pulses and sketch the strongest echo.");
            if(!fall.irrigate(works,site,stock,elapsed))
                return no("Check 100 mL in the header, empty garden feed, nutrients, habitat and growth room.");
            note="A thread of water caught the leaf. Roots +100 mL, shoot +2 cm3, one nutrient used.";
        }
        core-=cost;works.signal=1;works.turning=false;
        return {true,note};
    }
    if(host&&(Works::recognizes(c)||c.starts_with("exposure "))){
        if(c.starts_with("cinder "))return no("No current weather sample.");
        if(!sketch||!f.aimed)return no("Sketch and face the brass station.");
        if(works.rail.direction&&c!="stop cart"&&c!="open breaker"&&c!="obstruct")
            return no("Stop the cart before changing the load or supply.");
        if((c=="raise cabin"||c=="lower cabin")&&elapsed<works.rail.nextHook)
            return no("Wait for the hook to latch.");
        if((c=="raise cabin"||c=="lower cabin")&&!works.rail.vertical)return no("Isolate the empty car at home and rig cabin.");
        if(c=="isolate"){works.feeding=false;return yes("Charger isolated.");}
        if(c=="feed"){
            if(!works.installed||!equipped||!stock.complete(shaft)||!safeRules()||
               winding.fault()||!core||works.buffer>=Works::capacity)return no("Fit the wheel, equip and clear the staff.");
            works.feeding=true;return yes("Feeding at the world limit. Isolate or stow to stop.");
        }
        if(c=="thermostat"&&leadCm)return no("Unplug the lamp before switching the heater.");
        if(works.feeding||mote||aiming||air.left)return no("Isolate the input and end active channels first.");
        if(!alteration&&c!="damp bell"&&c!="exit sled"&&c!="lower weight")return no("Material work disabled.");
        if(c=="charge dock"){
            auto& dc=site.dc;
            if(!works.installed||works.jam||works.signal||leadCm||equipped||stock.parent(41)!=48||
               peak<10||!safeRules()||dc.cell.Tripped||!(dc.cell.StoredJ>=10.)||
               !std::isfinite(dc.cell.StoredJ)||core>592)
                return no("Seat a core with 8 J free. Isolate the lamp, release the brake and store 10 J in the mill cell. Wait one second.");
            dc.cell.StoredJ-=10.;dc.heat+=2.;core+=8;
            works.signal=1;
            return yes("Regulator · 10 J from cell, 8 J to core, 2 J heat.");
        }
        if(Spar::action(c))return changeSpar(c);
        auto staged=works;
        auto lot=site;
        auto graph=stock;
        const int cost=staged.propose(c,lot,graph,links,elapsed);
        if(cost<0&&(c=="slide hook"||c=="return hook"))
            return no("Raise to top, bank 1000 g soil, clear pads, power the drive and wait one second between strokes.");
        if(cost<0&&(c=="depart"||c=="reverse cart"||c=="raise cabin"||c=="lower cabin"))
            return no("Check direction and clearance. Trim to keep both supports below 8 N.");
        if(cost<0&&(c=="sustain bell"||c=="damp bell"))return no("Ring first. Sustain at 1 to 6 J with a connected probe and 5 J cell charge.");
        if(cost<0&&(c=="warm plate"||c=="serve meal"))return no("Chill food and recover 20 J of room heat. Check plate and probe.");
        if(cost<0)return no("Check support, water, contact, destination and available materials.");
        if(cost>works.buffer)return no("Insufficient bench reserve. Feed from the staff.");
        if(lot.rainG+lot.runoffG+lot.snowG+lot.wetG+lot.vapourG+staged.packet.divertedG!=5||!staged.balanced()||staged.water(lot)!=5000||lot.pondG<0||lot.sinkJ<0)return no("Rejected water or heat balance.");
        staged.buffer-=cost;
        works=staged;site=lot;stock=graph;
        return {true,works.report(site)};
    }
    if(works.feeding)return no("Isolate the bench input first.");
    if(host&&!f.aimed&&(c=="inspect"||c=="sketch"||c=="recover"||c=="gather 101"||
       c=="gather 102"||c=="shape"||c=="mount"||c=="wind"||c=="grip"||c=="assemble"))
        return no("Face the piece or fitting first.");
    if(c=="inspect"){inspected=true;return yes(crystal?"Empty setting.":"Loose crystal. Sketch the winding.");}
    if(c=="sketch"&&inspected){sketch=true;return yes("Ink plate: Light. Recover crystal and gather a branch.");}
    if(c=="recover"&&sketch&&!crystal&&collect(41)){return yes("Core #41 recovered once.");}
    if(!host&&(c=="set sail"||c=="furl"||c=="port helm"||c=="starboard helm"||c=="centre helm")){
        if(!shaft||!f.aimed||!alteration)return no("Face the cradle and check permissions.");
        if(c=="set sail"||c=="furl")site.canvas=c=="set sail";
        else site.helm=c=="centre helm"?0.:c=="port helm"?-.55:.55;
        return yes("Helm set. Hoist, direct fairwind along the berth, then inspect the tether.");
    }
    if(c=="gift staff"&&!site.invited&&!site.suspendedJ&&!lift.invited&&shaft&&!equipped&&stock.move(900,9,10))return yes("Sera holds the assembled staff.");
    if(c=="sera return staff"&&stock.move(900,10,9))return yes("Staff returned intact.");
    if(stock.parent(900)!=9&&c!="unbind"&&!c.starts_with("sera "))return no("Staff held by Sera.");
    if(host&&c=="lamp bearing"){
        if(!bound||!binding||!lamp||!links||!equipped||!safeRules()||!stock.complete(shaft)||
           winding.fault()||core<2||peak<2||elapsed<compassReady)return no("No signal. Check link, core and lamp.");
        core-=2;--lamp;compassReady=elapsed+1;
        return yes("Compass pulse. Staff 2 J and lantern 1 J.");
    }
    if(host&&c=="clear trail"){
        trail={};return yes("Released. The field dissipated.");
    }
    if(host&&(c=="shed rain"||c=="prime soles")){
        if(!sketch||!safeRules()||!alteration||!f.aimed||equipped||wingMounted||
           trail.armed||trail.seconds||!stock.complete(shaft)||winding.fault()||core<15||peak<15)
            return no("Clear the field, release wing and stow a sound staff with 15 J.");
        core-=15;
        if(c=="shed rain"){trail.seconds=15;return yes("Mantle sheds 80% of rain for 15 s. Immersion still soaks.");}
        trail.armed=true;return yes("One landing assist on dry walkable ground. No fall immunity.");
    }
    if((trail.seconds||trail.armed)&&(c=="couple"||c=="charge wing"||c=="equip"||c=="detach core"||c=="remove focus"||c=="disassemble"))
        return no("Clear trail first.");
    if(host&&c=="release wing"&&wingMounted){
        wingReady=wingMounted=false;
        return yes("Harness free. Any unused winding dissipated.");
    }
    if(host&&c=="charge wing"){
        if(!sketch||!safeRules()||!alteration||peak<15||core<15||equipped||wingReady||
           !f.aimed||!f.clear||!f.near||!stock.complete(shaft)||winding.fault())
            return no("Face the bench with a sound stowed staff and 15 J. Check the winding.");
        core-=15;wingReady=wingMounted=true;
        return yes("15 J wound. One second of assist on loaded deployment. Release wing to remove.");
    }
    if(wingMounted&&(c=="equip"||c=="detach core"||c=="disassemble"||c=="remove focus"||c=="couple"))
        return no("Release wing before handling the staff.");
    if(host&&(c=="enable jet"||c=="disable jet")){
        if(!safeRules()||equipped||!sketch||!stock.complete(shaft)||!f.aimed)
            return no("Stow a complete staff and face the fitting.");
        jetEnabled=c=="enable jet";
        return yes(jetEnabled?"Stern assist enabled. Board alone, release then hold for 15 W.":"Stern assist locked.");
    }
    if(host&&c.starts_with("wire ")){
        int length=0;
        auto end=c.data()+c.size();
        auto read=std::from_chars(c.data()+5,end,length);
        if(!sketch||equipped||bound||leadCm||works.automatic||stock.parent(41)==48||works.spar.carryingCore()||!f.aimed)
            return no("Sketch, stow, uncouple and clear the socket.");
        if(read.ec!=std::errc{}||read.ptr!=end||length<10||length>500)
            return no("Two 5 m leads cannot reach this placement.");
        leadCm=length;return yes("Regulator wired to lamp. Crank to supply the cell.");
    }
    if(host&&c=="unplug line"&&leadCm){
        leadCm=0;return yes("Pair recovered. Cell retains its energy.");
    }
    if(host&&c=="couple"&&leadCm)return no("Unplug the lamp first.");
    if(host&&c=="couple"&&!equipped&&shaft&&stock.move(41,900,48)){
        ++stock.core.revision;return yes("Crystal in the regulator. Hold confirm to crank.");
    }
    if(host&&c=="uncouple"&&!equipped&&shaft&&stock.move(41,48,900)){
        ++stock.core.revision;return yes("Crystal returned to the same staff.");
    }
    if(host&&c=="crank"){
        if(leadCm&&!equipped){
            auto next=site.dc;
            if(next.transfer(true)<=0||next.cell.Tripped||next.cell.StoredJ>300)
                return no("Regulator full or breaker open.");
            site.dc=next;
            return yes("Generator charged lamp circuit. Staff isolated.");
        }
        if(stock.parent(41)!=48||equipped)return no("Stow and couple the crystal at the brass regulator.");
        if(core>=600)return no("Crystal full. Uncouple it.");
        auto next=site.dc;
        if(next.transfer(true)<=0||next.cell.Tripped)return no("Generator cannot deliver.");
        const int accepted=std::min({600-core,28,int(std::floor(next.cell.StoredJ*.8))});
        if(!accepted)return no("Charger below threshold.");
        const double spent=accepted/.8;
        next.cell.StoredJ-=spent;next.heat+=spent-accepted;
        site.dc=next;core+=accepted;
        return {true,"Hand crank +"+std::to_string(accepted)+" J. Hold for more or uncouple."};
    }
    if(c=="detach core"&&!equipped&&shaft&&stock.move(41,900,9)){++stock.core.revision;return yes("Crystal detached.");}
    if(c=="seat core"&&!equipped&&shaft&&stock.move(41,9,900)){++stock.core.revision;return yes("Crystal seated.");}
    if(c=="remove focus"&&!equipped&&shaft&&stock.move(42,900,32))return yes("Lens returned to tray.");
    if(c=="fit focus"&&!equipped&&shaft&&stock.move(42,32,900))return yes("Lens seated.");
    if(c=="unplug"||c=="connect"||c=="jam"||c=="repair"){
        if(c=="jam"||c=="repair")mill.jammed=c=="jam";
        else mill.connected=c=="connect";
        return yes("Circuit changed.");
    }
    if((c=="mill"||c=="overlap")&&crystal&&stock.held(41)&&!mote&&!air.left&&!aiming){
        int input=mill.run(core,elapsed);
        if(!input)return no("Jammed or collector depleted.");
        if(c=="overlap")mill.run(core,elapsed);
        elapsed+=10;site.advance(10);lift.advance(10);
        burn(10);
        return {true,std::string(c=="overlap"?"Shared aperture reserved. Second draw refused. ":"")+"10 s bench load received "+std::to_string(input)+" J. Cumulative lighting "+
            std::to_string(mill.lighting)+" J, loss "+std::to_string(mill.heat)+" J, buffer "+std::to_string(mill.buffer)+" J."};
    }
    if(sketch&&safeRules()&&book.edit(c,air.draft,*this))return yes("Manuscript updated.");
    if(c=="teach"&&sketch){sharedLight=book.light;air.copy=air.draft;air.shared=true;return yes("Edition copied to practice companion.");}
    if(c.starts_with("edit ")&&sketch&&!mote&&!aiming){
        std::istringstream in(c.substr(5));std::string extra;
        Pattern p;
        if(!(in>>p.name>>p.radius>>p.duration>>p.spin)||in>>extra||!p.valid()||p.radius*p.duration>complexity)return no("Use name, radius m, seconds, spin +1/-1. Area-time limit applies.");
        p.revision=air.draft.revision+1;air.draft=p;
        return yes("Autumn revision saved.");
    }
    if(c.starts_with("watts ")&&!mote&&!aiming){
        int w=0;auto end=c.data()+c.size();auto r=std::from_chars(c.data()+6,end,w);
        if(r.ec!=std::errc{}||r.ptr!=end||w<1||w>peak)return no("Outside world peak.");
        book.light.watts=w;book.light.seconds=std::min(book.light.seconds,600/w);++book.light.revision;return yes("Light revision saved.");
    }
    if(c=="recharge"&&crystal&&stock.held(41)&&!mote&&!air.left&&!aiming){
        int amount=std::min(600-core,reserve);
        if(!amount)return no("Core full or supply empty.");
        reserve-=amount;core+=amount;return yes("Practice cradle transferred reserve.");
    }
    if(c=="disassemble"&&shaft&&!equipped){
        if(!fit(shaft,true))return no("Stock conflict.");
        shaft=0;return yes("Branch returned. Core detached.");
    }
    if(c=="shape"&&picked&&!shaft&&!winding.stage){winding.stage=1;return yes("Curvature traced. Fit a brass mount.");}
    if(c=="mount"&&winding.stage==1){winding.stage=2;return yes("Seat aligned. Wind copper.");}
    if(c=="wind"&&winding.stage==2){winding.stage=3;return yes("Copper placed. Grip and insulate.");}
    if(c=="grip"&&winding.stage==3){winding.stage=4;return yes("Leather ready. Assemble to accept.");}
    if(host&&(c.starts_with("choose ")||c.starts_with("keep ")||c.starts_with("release "))){
        if(winding.stage||equipped||shaft)return no("Finish or cancel assembly first.");
        const auto card=cherryCard(true);
        for(const auto& row:card.Rows){
            const auto ref=row.Member.Ref;
            const auto key=std::to_string(ref.Item)+" "+std::to_string(ref.History)+" "+std::to_string(card.Revision);
            if(c=="choose "+key){
                if(!row.Eligible()||stock.parent(ref.Item)!=Custody::Maker)return no("Protected or reserved.");
                picked=ref.Item;return yes("Selected exact branch.");
            }
            if(c=="keep "+key||c=="release "+key){
                const bool keep=c.starts_with("keep ");
                if(Quartermaster::SetFieldFavorite(bench.wood,card,ref,keep,true)!=Quartermaster::PackResult::Ready)
                    return no("Stock changed.");
                if(keep&&picked==ref.Item)picked=0;
                return yes(keep?"Protected from assembly.":"Released for assembly.");
            }
        }
        return no("Stale field selection.");
    }
    if(c=="gather 100")return no("Protected keepsake.");
    if(!winding.stage&&(c=="gather 101"||c=="gather 102")&&(!shaft||(host&&!equipped))){
        const Id item=c.back()=='1'?101:102;
        if(!stock.held(item)&&!collect(item))return no("Unavailable specimen.");
        if(host&&!Quartermaster::PickMembers(bench.wood,{&item,1},true).Count)return no("Protected or reserved.");
        if(shaft)return yes("Spare branch in field stack.");
        picked=item;return yes("Branch selected for assembly.");}
    if(c=="assemble"&&winding.stage&&winding.stage!=4)return no("Finish manual fit or cancel.");
    if(c=="assemble"&&!shaft&&crystal&&fit(picked)){
        winding.stage=0;
        shaft=picked;picked=0;return yes("Chosen cherry, supplied copper, brass and leather. Select Light.");
    }
    if(shaft&&!mote&&!air.left&&winding.change(c)){
        aiming=false;
        return yes(winding.fault()?winding.fault():"Winding ready.");
    }
    if((c=="aim"||c=="cast"||c=="updraft"||c=="autumn")&&winding.fault())return no(winding.fault());
    if(c=="equip"&&shaft){equipped=true;return yes("Walking staff ready.");}
    if(equipped&&!stock.complete(shaft))return no("Walking only. Stow, seat core and fit focus.");
    if(c.starts_with("drive ")){
        Coupon load;
        if(!sketch||!equipped||!safeRules()||winding.fault())return no("Sketch, equip and clear the winding.");
        if(!load.read(c.substr(6)))return no("Invalid coupon or test range.");
        if(load.watts>peak)return no("Coupon exceeds world peak.");
        if(core<load.watts)return no("Low charge.");
        core-=load.watts;couponOutput+=load.useful;couponHeat+=load.loss;
        ++elapsed;site.advance(1);
        burn(1);
        return {true,load.report()};
    }
    if(c=="light"&&equipped){selected=true;return {true,"Light "+std::to_string(book.light.watts)+" W. Aim at lantern."};}
    if(c=="unbind"&&bound){
        if(!stock.held(41))return no("Recover the crystal locally first.");
        if(core+lamp>600)return no("No room for residual charge.");
        watch.release();path.socketBinding=0;core+=lamp;lamp=0;bound=false;binding=0;return yes("Socket released. Remaining charge recovered.");
    }
    if(equipped&&!aiming&&!mote&&(c.starts_with("fairwind ")||c=="updraft"||c=="whisper"||c=="vortex"||c=="still"||c=="tempest"||
        c=="tailwind"||c=="cushion"||c=="gust"||c=="autumn")){
        if(!weather)return no("Local weather disabled.");
        if(c=="autumn"&&air.draft.radius*air.draft.duration>complexity)return no("Pattern beyond complexity limit.");
        if(winding.fault())return no(winding.fault());
        if((c=="tempest"?30:c=="whisper"?1:10)>peak)return no("Above world power limit.");
        if(c.starts_with("fairwind ")){
            const auto end=c.data()+c.size();
            int yaw=0;
            auto parsed=std::from_chars(c.data()+9,end,yaw);
            if(!f.aimed||parsed.ec!=std::errc{}||parsed.ptr!=end||yaw<0||yaw>=360)
                return no("Aim along the water. Use a bearing of 0 to 359 degrees.");
            if(!air.start("fairwind",core))return no("Need 200 J and a clear wind channel.");
            air.bearing=yaw;
            return yes("Fair wind anchored for 20 seconds. Stow, board and raise the sail.");
        }
        if(!air.start(c,core))return no("Insufficient charge or active air.");
        return yes("Air started. Advance time and sample.");
    }
    if(c=="join"&&lift.invited&&!lift.partner){lift.partner=true;return yes("Practice second grip accepted.");}
    if(c=="block span"||c=="clear span"){
        lift.blocked=c=="block span";return yes("Span surveyed.");
    }
    if(lift.raised&&(c=="turn beam"||c=="align beam"||c=="shift beam")){
        if(lift.blocked)return no("Clear the sweep first.");
        lift.pose.Turn=c=="turn beam"?1:0;
        lift.pose.X=c=="shift beam"?100:0;
        return yes(c=="align beam"?"Centered. Check both seats.":"Off axis. Check bearings.");
    }
    if(c=="invite beam"&&!lift.invited&&!lift.receipt.Transaction){lift.invited=true;return yes("Invite issued. Simulate join.");}
    if(c=="sling"&&lift.partner&&!lift.raised){lift.sling=true;return yes("Right grip at 3 m.");}
    if(c=="lift"){
        if(!lift.raise())return no("Check consent and grip. Left 613.125 N exceeds 500 N. Try sling.");
        return yes("Raised 2 m. 1962 J from rig.");
    }
    if(c=="install"&&lift.raised&&lift.blocked)return no("Clear the occupied span.");
    if(c=="install"&&lift.install(9))return yes("Bay #600 seated. Timber #505 installed once.");
    if(!mote&&!aiming&&!air.left){
        if(c=="aurora"&&site.fault(site.dc))return no(site.fault(site.dc));
        if((c=="turn ring"||c=="align")&&site.clash)return no("Teeth clash. Use phase.");
        auto next=site;
        const bool wearer=c.starts_with("sera ");
        if(!wearer&&(c=="coil"||c=="bench lamp")){
            if(site.dc.cell.Tripped)return no("Breaker open. Disconnect, reset breaker, tune and contact.");
            if(!site.dc.contact)return no("Open circuit. Restore contact.");
            if(site.dc.separationCm>site.dc.cutCm)return no("Lead cannot reach. Reroute or return cell.");
            if(c=="coil"&&!equipped)return no("Equip first.");
        }
        auto pending=stock;
        int cost=next.propose(wearer?c.substr(5):c,wearer,pending);
        if(cost>=0){
            if(cost&&winding.fault())return no(winding.fault());
            if(cost&&(!equipped||cost>core))return no("Equip and check core charge.");
            site=next;stock=pending;core-=cost;
            if(c=="coil"||c=="bench lamp"||c=="grow"){
                ++elapsed;site.advance(1);lift.advance(1);
                burn(1);
            }
            if(site.dc.cell.Tripped&&c=="coil")return yes("Overcurrent. Breaker tripped before any work.");
            return {true,"Practice receiver, "+std::to_string(cost)+" J from staff. "+site.readout()};
        }
    }
    if(c=="bind"&&(bound||leadCm))return no("Socket occupied.");
    if(!equipped||!selected)return no("Need equipment and Light, or missing workshop step.");
    if(c=="invite"&&mote==1){mote=3;return yes("Awaiting simulated companion.");}
    if(c=="accept"&&mote==3){mote=4;return yes("Orbit.");}
    if((c=="decline"&&mote==3)||(c=="revoke"&&mote==4)){mote=1;return yes("Free above water.");}
    if(!f.aimed)return no("Face the socket.");
    if(c=="aim"&&book.light.watts>peak)return no("Reduce Light watts to the world peak.");
    if(c=="aim"&&!mote&&(!air.left||air.anchored)&&book.light.watts<=peak){aiming=true;return yes("Clear. Release with cast.");}
    if(c=="cast"&&aiming&&core>=book.light.watts){
        if(first.branch&&shaft>=101&&shaft<=103&&(!first.learned()||first.wood!=shaft||
            first.history!=bench.history[shaft-100].History)){
            first.wood=shaft;first.history=bench.history[shaft-100].History;
            first.seconds=first.paid=0;
        }
        aiming=false;mote=1;return yes("A golden light leaves the tip.");
    }
    if(c=="steer"&&mote==1){mote=2;return yes("Mote beside brass socket.");}
    if(c=="bind"){
        if(mote!=2)return no("Steer a free light here.");
        lampW=book.light.watts;lampEdition=book.light.revision;lamp=std::min({core,300,book.light.request()});core-=lamp;bound=true;binding=log.size()+1;mote=0;
        return yes(host?"Lantern charged. Staff draw stopped.":"Bank lantern #7 now draws only its own reserve.");
    }
    return no(core?"Unavailable step. Try help.":"Core empty.");
}
std::string Outing::readout()const{
    std::ostringstream s;
    s<<"pond/sphere/ice "<<pondG<<"/"<<sphereG<<"/"<<iceG<<" g | patch "<<thickness()<<" mm / "<<proofG()<<" g, sled "<<(crossing?"on ice":"on rail")
        <<" | snow "<<snowG<<" g melt "<<snowHeatJ<<" J, runoff "<<runoffG<<" g, water "<<waterHeatJ<<" J"
        <<" | wet/vapour "<<wetG<<"/"<<vapourG<<" g, sink room "<<sinkJ<<" J | fire "<<fireJ<<" J | soil "<<soilG<<" g | roots "
        <<plantWaterG<<" g water | growth "<<plot.VolumeCm3<<" cm3 | cell "<<dc.cell.StoredJ
        <<" J, current "<<(dc.amps()?std::to_string(*dc.amps()):"unknown")<<" A, losses "<<dc.heat
        <<" J, lamp "<<dc.light<<" J | vibration "<<vibrationJ<<" J | ward "<<wardJ<<" J | impulse "
        <<reactionNs<<" Ns | image "<<projection<<" s | "<<(away?"far":"home")<<" | ink "<<inkG<<" g "<<inkJ<<" J "
        <<(written?"legible":"vessel")<<" page "<<pageG<<" g, residue "<<residueG<<" g"<<" | pendant "<<(gifted?"Sera":"maker")<<" "<<pendantJ<<" J petals "<<petals
        <<" s | tower "<<bearing<<"/4, ring "<<turns*30<<" deg, "<<(clash?"jam":"free")<<", sky "<<aurora<<" s | moorings "<<liftLeft<<"/"<<liftRight<<" N"
        <<" | "<<mass<<" kg, raised "<<suspendedJ<<" J, brake "<<brakeJ<<" J"
        <<" | arrival "<<(reserved?"reserved":"open request")<<", Sera "<<(guestAway?"far":"home");
    return s.str();
}
std::string Session::describeRules()const{
    std::ostringstream out;
    out<<profile<<" v"<<revision<<" at "<<tick<<" s, world owner only, applies at a safe tick. Peak "<<peak
       <<" W, radius x duration "<<complexity<<" m s, weather "<<weather<<", assist "<<assistance
       <<", links "<<links<<", alter "<<alteration<<". Reset with awakening. Natural suspends bindings.";
    return out.str();
}
std::string Session::status()const{
    if(!awake)return "Natural";
    std::ostringstream out;
    out<<profile<<" "<<peak<<" W peak";
    if(works.installed)out<<" | bench "<<works.buffer<<" J"<<(works.feeding?" feeding":"");
    if(const auto& p=works.spar;p.member())out<<(p.courier?" | courier #":" | crane #")<<p.member()
        <<(p.far?" far":" home")<<(p.carryingCore()?" carrying #41":p.loaded?" carrying #307":" empty")<<" | "<<p.remaining<<" s to latch";
    if(shaft)out<<" | cherry #"<<shaft<<(equipped?" in hand":" stowed");
    if(stock.sources[0].event.History)out<<" | core #41 "<<stock.core.joules<<" J at #"<<stock.parent(41);
    if(stock.parent(900)==10)out<<" | Sera holds staff";
    if(bound&&watch.engaged())out<<" | binding "<<binding<<" · "<<lamp<<" J · "<<burnW()<<" W · "<<watch.remaining()<<" s to cutoff";
    else if(bound)out<<(host?" | placed lantern, binding ":" | lamp #7 binding ")<<binding<<" "<<lamp<<" J ("<<double(lamp)/burnW()<<" s)";
    else if(bank)out<<(host?" | socket free":" | lamp #7 free");
    if(!host&&(site.canvas||site.suspendedJ||site.helm))
        out<<" | helm "<<site.helm<<" rad, cradle "<<site.surge<<" m, yaw "<<site.yaw
           <<" rad, work "<<site.incidentJ<<" J, damped "<<site.damperJ<<" J";
    if(trail.armed||trail.seconds)out<<" | soles "<<(trail.armed?"armed":"idle")<<", mantle "<<trail.seconds<<" s";
    if(wingMounted)out<<" | wing "<<(wingReady?15:0)<<" J, "<<wingShots<<" launches";
    if(score.running())out<<" | score "<<score.live().name<<" #"<<score.selected<<" "<<score.age<<"/"
        <<score.live().duration<<" s, "<<score.live().remaining(score.age)<<" J reserved including lamp";
    if(arch.active)out<<" | arch "<<arch.wait<<" s to open, "<<arch.reserved<<" J held, "<<arch.trips<<" passages";
    if(atlas.mounted)out<<" | lens #42 at workshop, "<<atlas.current.received()<<" mJ on leaf";
    if(watering())out<<" | spring "<<spray.springJ<<" J | nozzle "<<nozzle()<<" mL/s, roots "<<works.rootMl<<" mL, bell "<<site.vibrationJ<<" s";
    if(bird.flying())out<<" | flight "<<bird.flight<<" "<<bird.age<<"/"<<bird.total<<" s";
    else if(bird.delivered)out<<" | delivered "<<bird.delivered<<" J to #"<<bird.socket;
    if(pool.owner)out<<" | pool #"<<pool.identity<<" "<<pool.charge<<" J, "<<pool.spent<<" J emitted";
    if(!watering()&&(spray.left||spray.passedMl))out<<" | spray "<<spray.flow<<" mL/s "<<spray.left<<" s | spring "<<spray.springJ<<" J | bell "<<site.vibrationJ<<" s";
    if(path.held())out<<" | lens 100 mL, guide "<<path.guideJ<<" J";
    if(jetEnabled)out<<" | stern assist 15 W, "<<jetPulses<<" paid s";
    if(works.divertedMl)out<<" | header "<<works.headerMl<<" mL, basin "<<works.basinMl
        <<" mL, garden "<<works.gardenMl<<" mL, shaft "<<millMicroJ*1.e-6<<" J";
    if(host&&(leadCm||site.dc.cell.StoredJ>0))
        out<<" | lead "<<leadCm<<" cm / 500 cm, cell "<<site.dc.cell.StoredJ<<" J, lamp work "
           <<site.dc.light<<" J, heat "<<site.dc.heat<<" J";
    if(yard.step!=Slipway::Empty)out<<" | "<<yard.report(stock);
    if(deck.built)out<<" | "<<deck.status(lift.source);
    if(lift.invited)out<<" | rig "<<lift.source<<" J "<<(lift.raised?"holding at 10 W":"grounded");
    if(lift.bay.Count)out<<" | #505 seated in #600";
    if(air.left)out<<" | "<<air.kind<<" "<<air.left<<" s";
    out<<" | "<<elapsed<<" s";
    return out.str();
}
// Bounded practice journal. Replay only accepted deterministic local changes, never external effects.
std::string Session::save()const{
    if(deck.busy()||deck.charging||!yard.intact(stock))return {};
    std::string out=(host?"AE3 ":"AE2 ")+std::to_string(origin)+" "+std::to_string(stock.graph.World);
    if(host)out+=" "+std::to_string(host);
    out+="\n";
    for(auto& r:log)out+=r.command+"\n";
    // Detect accidental edits and torn records. This is not authentication.
    std::uint32_t sum=2166136261u;
    for(unsigned char byte:out)sum=(sum^byte)*16777619u;
    return out+"END "+std::to_string(log.size())+" "+std::to_string(sum)+"\n";
}
// A Waymark without an Aether extension stays Natural. A mismatched or
// incomplete extension may never replace the currently playable world.
bool Session::readExtension(const std::string& data,Id seed,Id world){
    if(!world)return false;
    Session candidate(seed,world);
    if(!data.empty()&&(!data.starts_with("AE2 ")||!candidate.restore(data)||
        candidate.origin!=seed||candidate.stock.graph.World!=world||!candidate.canBookmark()))return false;
    *this=std::move(candidate);return true;
}
bool Session::restore(const std::string& data){
    if(data.size()>900000)return false;
    std::istringstream in(data);
    std::string line;
    if(!std::getline(in,line))return false;
    Id seed=31,world=1,anchor=0;
    const bool legacy=line=="AE1";
    if(!legacy){
        std::istringstream header(line);std::string version;
        if(!(header>>version>>seed>>world)||!world)return false;
        if(version=="AE3"){if(!(header>>anchor)||!anchor)return false;}
        else if(version!="AE2")return false;
    }
    Session next(seed,world,anchor);
    while(std::getline(in,line)){
        if(line.starts_with("END ")){
            if(next.deck.busy()||next.deck.charging)return false;
            if(legacy){
                std::uint32_t sum=2166136261u;
                const auto end=data.rfind("END ");
                for(unsigned char byte:data.substr(0,end))sum=(sum^byte)*16777619u;
                if(data.substr(end)!="END "+std::to_string(next.log.size())+" "+std::to_string(sum)+"\n")return false;
            }else if(next.save()!=data)return false;
            *this=std::move(next);return true;
        }
        if(anchor&&(line=="relay trip"||line=="relay sample")){
            if(!next.relay(line=="relay trip"))return false;
            continue;
        }
        if(anchor&&line.starts_with("gutter1 ")){
            Exposure sample;
            std::istringstream row(line.substr(8));
            if(!(row>>sample.crossCmS>>sample.rainPermille)||!next.shelter(sample))return false;
            continue;
        }
        if(anchor&&line.starts_with("jet1 ")){
            Id craft;
            std::istringstream row(line.substr(5));
            if(!(row>>craft)||!next.jetPulse(craft))return false;
            continue;
        }
        if(anchor&&line=="pad15"){
            if(!next.canBrake())return false;
            next.spendPad();continue;
        }
        if(anchor&&line=="wing15"){
            if(!next.fireWing())return false;
            continue;
        }
        if(anchor&&line=="bow5"){
            if(!next.bowPulse())return false;
            continue;
        }
        if(anchor&&line=="workshop8"){
            if(!next.canTakePulse())return false;
            next.takePulse();continue;
        }
        if(anchor&&line.starts_with("orbit ")){
            if(!next.orbitEvent(line.substr(6)))return false;
            continue;
        }
        if(anchor&&line.starts_with("wheel2 ")){
            std::istringstream row(line.substr(7));
            Id board,paid;int ml;
            if(!(row>>board>>paid>>ml)||!next.millReceipt(board,paid,ml))return false;
            continue;
        }
        if(anchor&&line.starts_with("race1 ")){
            std::istringstream row(line.substr(6));
            FallLine::Site seen;seen.world=next.stock.graph.World;seen.socket=anchor;
            FallLine::Point feet;
            int lower;
            auto& span=seen.span;
            if(!(row>>lower>>seen.terrain>>span.inlet>>span.tail>>span.millilitres>>span.dropMm))return false;
            for(auto* point:{&seen.lip,&seen.tail,&feet})if(!(row>>point->x>>point->y>>point->z))return false;
            if(!next.recordGauge(seen,lower!=0,feet)||next.log.back().command!=line)return false;
            continue;
        }
        if(anchor&&(line.starts_with("runner1 ")||line.starts_with("runner2 ")||line.starts_with("tank1 "))){
            const bool tank=line.starts_with("tank1 ");
            std::istringstream row(line.substr(tank?6:8));
            Confluence::Stroke stroke;
            if(!(row>>stroke.inlet>>stroke.tail>>stroke.millilitres>>stroke.dropMm)||!(tank?next.impound(stroke):next.runWheel(stroke,line.starts_with("runner2 "))))return false;
            continue;
        }
        if(anchor&&line.starts_with("partner1 ")){
            if(!next.acceptWing(line.substr(9)))return false;
            continue;
        }
        if(anchor&&line.starts_with("arch1 ")){
            std::istringstream row(line.substr(6));
            std::string verb;
            int body,end;
            if(!(row>>verb>>body>>end)||(end!=0&&end!=1)||(verb!="step"&&verb!="open")||
               !next.recordArch(verb=="step",body,end).ok)return false;
            continue;
        }
        if(anchor&&line.starts_with("sky1 ")){
            Poolglass::Sounding view;
            auto op=line.substr(5);
            if(op.starts_with("sound pool ")){
                std::istringstream row(op.substr(11));
                if(!(row>>view.bank.x>>view.bank.y>>view.bank.z>>view.x>>view.y))return false;
                for(auto& cm:view.cm)if(!(row>>cm))return false;
                op="sound pool";
            }
            int span=0;
            if(op.starts_with("send ")){
                auto split=op.rfind(' ');
                std::istringstream row(op.substr(split+1));
                if(!(row>>span))return false;
                op.resize(split);
            }
            if(!next.drawPool(op,view,span).ok)return false;
            continue;
        }
        if(anchor&&line.starts_with("petal1 ")){
            std::istringstream row(line.substr(7));
            Afterrain::Mark mark;
            if(!(row>>mark.x>>mark.y>>mark.z)||!next.recordPetal(mark).ok)return false;
            continue;
        }
        if(anchor&&line.starts_with("cut1 ")){
            std::istringstream record(line.substr(5));
            Artisan::HarvestProposal p;
            auto& o=p.Order;o.World=world;p.Status=Artisan::HarvestStatus::Ready;p.DetachedId=103;
            if(!(record>>o.Member>>o.Generation>>o.Revision>>o.CutHeightMm>>o.HeadingDegrees
                >>o.KerfMm>>p.StumpDry>>p.TrunkDry>>p.ChipsDry>>p.StumpWater
                >>p.TrunkWater>>p.ChipsWater)||!next.recordCut(p))return false;
            continue;
        }
        if(anchor&&line.starts_with("settled ")){
            std::istringstream record(line.substr(8));
            Id member;int water;
            if(!(record>>member>>water)||!next.admit(member,water))return false;
            continue;
        }
        // These AE1 receiver operations changed energy or stock semantics.
        // Preserve their source rather than silently replaying different work.
        if(legacy&&(line=="coil"||line=="lift"||line=="grow"))return false;
        if(!next.submit(next.log.size()+1,line,{},practiceActor(line)).ok)return false;
    }
    return false;
}
}
