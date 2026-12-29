#pragma once
#include "../Quartermaster/InstalledMembers.h"
#include <vector>
#if defined(AETHER_WITH_BANK_GATHER) && AETHER_WITH_BANK_GATHER
#include "../Artisan/BankGather.h"
#endif

namespace Aether {
using Id=std::uint64_t;
inline Id channel(Id seed,Id site,Id purpose){
    for(Id v:{site,purpose}){
        seed^=v;
        seed=Quartermaster::MemberRandom(seed);
    }
    return seed?seed:1;
}

// A tagged charge is attached to one physical pack node even while loose.
struct Core {
    Id item=41,revision=1;
    int joules=600;
};
struct Source {
    Id ground=0,item=0,material=0,natural=0;
    Quartermaster::ItemHistory event{};
    Id moisturePpm=0;
};
struct Custody {
    static constexpr Id Workshop=30,Bank=31,Kit=32,Staff=900,Maker=9,Guest=10;
    Quartermaster::PackGraph graph{};
    Core core;
    std::array<Source,4> sources{};
    static constexpr std::array<Id,6> parts{41,42,43,44,45,46}; // core, lens, seat, wire, grip, insulation
    Id parent(Id item)const{
        auto n=Quartermaster::FindPack(graph,item);
        return n<Quartermaster::MaxPackNodes?graph.Nodes[n].Parent:0;
    }
    bool held(Id item)const{
        return parent(item)==Maker||(parent(item)==Staff&&parent(Staff)==Maker);
    }
    bool complete(Id shaft)const{
        if(!shaft||parent(shaft)!=Staff||!held(Staff))return false;
        for(Id part:parts)if(parent(part)!=Staff)return false;
        return true;
    }
    bool move(Id item,Id from,Id to){
        if(parent(item)!=from||!from)return false;
        auto result=Quartermaster::MovePack(graph,{graph.World,graph.Revision,item,to,true,true,true});
        if(result.Status!=Quartermaster::PackResult::Ready)return false;
        graph=result.Graph;return true;
    }
    // Host must supply the current graph and the same registered source.
    // All validation is performed before publishing either image.
    bool gather(Id item,Id revision,Id operation,bool inReach,bool allowed){
        using namespace Quartermaster;
        if(!item||!operation||!allowed||!inReach||revision!=graph.Revision)return false;
        for(auto& source:sources){
            if(!source.ground||source.item!=item||source.event.History||parent(item)!=source.ground)continue;
            const auto& form=graph.Nodes[FindPack(graph,item)].Shell;
            ItemHistory event{graph.World,1000+item,item,source.material,1,source.ground,source.natural,Maker,HistoryKind::Gathered};
            event.Facts={KnownMass|KnownLength,Id(form.MassGrams),Id(form.EnvelopeMm[0]),0,0};
            if(item==103){event.Facts.Known|=KnownMoisture;event.Facts.MoisturePpm=source.moisturePpm;}
            if(!ValidItemHistory(event))return false;
#if defined(AETHER_WITH_BANK_GATHER) && AETHER_WITH_BANK_GATHER
            const Artisan::LooseSource loose{graph.World,source.natural,1,source.ground,item,source.material,
                item==core.item?Artisan::Family::Stone:Artisan::Family::Timber,false};
            const Artisan::GatherFocus focus{Maker,Maker,true,allowed,inReach,true,true};
            return Artisan::CollectLoose({loose,revision,operation,Maker,Maker},loose,focus,graph,event,
                [&](const auto&,const PackGraph& next,const ItemHistory& accepted){
                    auto retired=loose;retired.Retired=true;++retired.Revision;
                    if(!Artisan::MatchesRetirement(retired,accepted))return false;
                    graph=next;source.event=accepted;return true;
                });
#else
            if(!move(item,source.ground,Maker))return false;
            source.event=event;return true;
#endif
        }
        return false;
    }
    bool assemble(Id shaft,bool remove){
        Custody pending=*this;
        if(parent(Staff)!=Maker||!pending.move(shaft,remove?Staff:Maker,remove?Maker:Staff))return false;
        for(Id part:parts){
            const Id loose=part==core.item?Maker:Kit;
            if(!pending.move(part,remove?Staff:loose,remove?loose:Staff))return false;
        }
        ++pending.core.revision;
        *this=pending;return true;
    }
    static Custody stockFor(Id world,Id seed,Id site=0){
        using namespace Quartermaster;
        Custody result;
        auto& g=result.graph;g.World=world;g.Revision=1;
        const PackLimits room{15000,80000,{1800,400,300},{1800,400,300}};
        for(Id root:{Workshop,Bank,Kit,Maker,Guest})
            g.Nodes[g.Count++]={root,0,{100,100,{100,100,100}},room,true};
        g.Nodes[g.Count++]={Staff,Maker,{50,2500,{1450,50,50}},room,true};
        for(Id twig:{101,102})g.Nodes[g.Count++]={twig,Bank,{720,1200,{1400,38,38}}};
        for(Id part:parts)g.Nodes[g.Count++]={part,part==41?Workshop:Kit,{40,20,{50,20,20}}};
        const Id place=site?site:7;
        result.sources={Source{Workshop,41,71,channel(seed,place,41)},
            Source{Bank,101,70,channel(seed,place,101)},Source{Bank,102,70,channel(seed,place,102)}};
        if(site){
            const PackLimits socket{40,20,{50,20,20},{50,20,20}};
            g.Nodes[g.Count++]={48,Workshop,{900,900,{120,120,120}},socket,true};
            g.Nodes[g.Count++]={54,0,{1000,1000,{200,100,50}},room,true};
            g.Nodes[g.Count++]={55,Kit,{750,720,{600,40,30}}};
            for(Id station:{53,305,306})g.Nodes[g.Count++]={station,0,{500,900,{200,200,200}},room,true};
            g.Nodes[g.Count++]={52,Kit,{2900,7000,{480,220,140}}};
            g.Nodes[g.Count++]={307,305,{500,250,{100,50,50}}};
            return result;
        } // No practice receiver, repair, chemistry or cargo stock.
        const PackLimits hold{100000,100000,{500,500,500},{500,500,1000}};
        for(Id support:{299,300,305,306})g.Nodes[g.Count++]={support,0,{100,100,{100,100,100}},hold,true};
        for(Id box:{301,302,303,304})g.Nodes[g.Count++]={box,299,{25000,15625,{250,250,250}}};
        g.Nodes[g.Count++]={307,305,{500,250,{100,50,50}}};
        g.Nodes[g.Count++]={400,0,{1200,4000,{300,300,300}},room,true};
        for(Id repair:{401,402,403})g.Nodes[g.Count++]={repair,Kit,{150,200,{100,50,50}}};
        return result;
    }
};
}
