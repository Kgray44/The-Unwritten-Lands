#pragma once
#include <string>
#include "Keepsake.h"
#include "../Artisan/Workshop.h"
#include <sstream>
#include <string_view>

namespace Aether {
// Practice-only grinding attachment. 413 is the processing cup.
// No generated-site grant exists for these ingredients.
struct InkPress {
    struct Leaf {
        Id lot=0,receipt=0,source=0;
        int dose=0,left=0;
        std::string text;
    };
    std::array<Leaf,2> leaves{};
    Artisan::BatchJob job{};
    Id lot=0,source=0,ready=0;
    int pages=0,turnJ=0,driveLoss=0,pulses=0,emitted=0,recipe=1;
    bool open=false;
    bool active()const{return lot!=0;}
    bool glowing()const{return open&&(leaves[0].left||leaves[1].left);}
    void advance(Id seconds){
        if(open)for(auto& leaf:leaves){
            const int used=int(std::min<Id>(seconds,leaf.left));
            leaf.left-=used;emitted+=used;
        }
    }
    static bool action(std::string_view c){
        return c=="reserve ink"||c=="release ink"||c=="grind slow"||c=="grind fast"||
            c=="blend ink"||c=="charge ink"||c=="print ink"||c=="guide ink"||
            c=="open folio"||c=="close folio"||c=="ink1 short"||c=="ink1 long";
    }
    static bool admitted(const Custody& stock,Id host,Id world,Id first){
        using namespace Quartermaster;
        if(host||!world||world!=stock.graph.World||(first!=420&&first!=424)||
           ValidateGraph(stock.graph)!=PackResult::Ready)return false;
        for(Id item:std::array<Id,8>{410,411,412,413,first,first+1,first+2,first+3}){
            const auto k=FindPack(stock.graph,item);
            if(k>=MaxPackNodes)return false;
            const auto& node=stock.graph.Nodes[k];
            if(node.Pinned||node.Sealed)return false;
            if(item<420){
                if(!node.Container||node.Parent)return false;
            }else{
                const int grams=item==first?10:item==first+1?2:1;
                if(node.Container||node.Shell.MassGrams!=grams||node.Shell.VolumeCm3!=grams)return false;
            }
        }
        return true;
    }
    static bool canPrint(Custody copy,Id first){
        for(Id i=first;i<first+3;++i)if(!copy.move(i,413,412))return false;
        return true;
    }
    static bool blend(Custody& pack,Keepsake& ink,int& heat,Id first){
        // Reuse the original recipe in a private candidate. No intermediate
        // handoff to the bench can be observed or claimed by another action.
        return pack.move(first+2,413,30)&&pack.move(first+3,413,30)&&
            ink.craft("mix",false,pack,heat)==0&&canPrint(pack,first);
    }
    std::string_view next(const Keepsake& ink)const{
        if(!active())return "reserve ink";
        if(!job.Done)return job.ProgressJ==12?"grind slow":"grind fast";
        if(!ink.inkG)return "blend ink";
        if(ink.inkJ<recipe*8)return "charge ink";
        return "print ink";
    }
    // The caller commits the entire site, graph, clock gate and debit together.
    const char* step(std::string_view c,Custody& pack,Keepsake& ink,int& heat,Id now,Id serial,
                     Id host,Id world,int peak,const std::string& note){
        if(host||!world||pack.graph.World!=world)return "No ordinary ink lot or processing grant.";
        if(c=="open folio"||c=="close folio"){
            if(!pages||open==(c=="open folio"))return "Check the printed leaves and cover.";
            for(const auto& leaf:leaves)if(leaf.lot)
                for(Id i=leaf.lot;i<leaf.lot+3;++i)if(pack.parent(i)!=412)return "Return the original pages.";
            open=!open;return nullptr;
        }
        if(c=="ink1 short"||c=="ink1 long"){recipe=c=="ink1 short"?1:2;return nullptr;}
        if(c=="guide ink")c=next(ink);
        if(!active()&&ink.batch>=2)return "Both lots spent. Open the folio.";
        const Id first=active()?lot:420+4*ink.batch;
        if(!admitted(pack,host,world,first)||!pack.sources[0].event.History)
            return "Check the issued lot, locks, vessel and crystal history.";
        if(c=="reserve ink"){
            if(active()||ink.inkG||ink.inkJ||!pack.move(first+2,30,413)||!pack.move(first+3,30,413))
                return "Finish the active lot or check the two loose fragments.";
            auto proof=pack;auto test=ink;int sink=heat;
            if(!blend(proof,test,sink,first))return "Need 13 g cup, carrier, binder, residue tray and page room.";
            lot=first;source=pack.sources[0].event.History;
            job={};job.World=world;job.Id=serial;job.Master=413;job.MasterRevision=pack.graph.Revision;
            job.Count=1;job.RequiredJ=16;
            return nullptr;
        }
        if(!active()||!Artisan::ValidBatchJob(job)||job.World!=world||source!=pack.sources[0].event.History||
           job.Master!=413||!job.MasterRevision||job.MasterRevision>pack.graph.Revision)
            return "Reserve ink with the original crystal first.";
        if(c=="release ink"){
            if(job.LastSequence||!pack.move(lot+2,413,30)||!pack.move(lot+3,413,30))
                return "Grinding is irreversible. Resume this lot with guide ink.";
            lot=source=0;job={};return nullptr;
        }
        if(now<ready)return "Advance 1 before the next step.";
        auto& energy=pack.core.joules;
        if(c=="grind slow"||c=="grind fast"){
            if(job.Done)return "Ground. Blend ink next.";
            const int work=c=="grind fast"?8:4;
            const int cost=work*5/4;
            if(work>job.RequiredJ-job.ProgressJ)return "Only 4 J remain. Grind slow.";
            if(cost>peak||cost>energy)return "Check peak and core. Slow needs 5 J, fast 10 J.";
            using namespace Ingenuity;
            constexpr std::array shafts{ShaftSpec{1,1.},ShaftSpec{2,1.}};
            constexpr std::array links{ShaftLink{1,2,Coupling::Gear,12,12,.8}};
            constexpr Transmission mill(shafts,links);
            static_assert(mill.Valid());
            const std::array loads{ShaftLoad{2,4.}};
            const auto paid=mill.Work(work/4.,cost,loads);
            if(!paid.Valid||paid.InputJ!=cost||paid.UsefulJ!=work)return "Transmission refused the stroke.";
            auto trial=pack;auto test=ink;int sink=heat;
            const bool output=blend(trial,test,sink,first);
            const Artisan::WorkGrant grant{world,job.Id,job.LastSequence+1,413,job.MasterRevision,work,paid};
            auto proposal=Artisan::AdvanceBatch(job,grant,{true,pack.parent(413)==0,
                pack.parent(lot+2)==413,pack.parent(lot+3)==413,output,paid.Valid});
            if(proposal.Status!=Artisan::JobStatus::Advanced&&proposal.Status!=Artisan::JobStatus::CompletedUnit)
                return "Check both clamped fragments and receiving space.";
            job=proposal.Job;energy-=cost;turnJ+=work;driveLoss+=cost-work;heat+=cost;ready=now+1;
            return nullptr;
        }
        if(!job.Done)return "Finish the 16 J grind.";
        if(c=="blend ink"){
            if(!blend(pack,ink,heat,lot))return "Check carrier, binder, cup, page and residue room.";
            return nullptr;
        }
        if(!ink.inkG||pack.parent(lot+3)!=411||!canPrint(pack,lot))return "Blend first and clear the page.";
        if(c=="charge ink"){
            if(energy<10||peak<10||ink.inkJ>=16||ink.craft("expose",false,pack,heat)!=10)
                return "Need 10 W, 10 J and space for an 8 J exposure.";
            energy-=10;++pulses;ready=now+1;
            return nullptr;
        }
        if(c!="print ink"||pages>=2||ink.craft("write",false,pack,heat)!=0)return "Charge before printing.";
        leaves[pages++]={lot,serial,source,ink.inkJ,ink.inkJ,note.empty()?"The line stays legible.":note};
        ink.inkJ=0;lot=source=0;job={};open=false;
        return nullptr;
    }
    std::string page(const Keepsake& ink)const{
        std::ostringstream o;
        o<<"Scribe's mill · supplied practice lots · ink1 "<<(recipe==1?"short":"long")<<"\n";
        if(active())o<<"Lot "<<lot<<" · job "<<job.Id<<" · grind "<<(job.Done?16:job.ProgressJ)
            <<"/16 J · cup "<<(ink.inkG?13:2)<<" g · stored "<<ink.inkJ<<" J\n";
        o<<"Drive "<<turnJ+driveLoss<<" J = "<<turnJ<<" J grinding + "<<driveLoss
            <<" J loss · exposure "<<pulses*10<<" J · "<<emitted<<" J light emitted\n";
        o<<"Paper "<<ink.pageG<<" g · residue "<<ink.residueG<<" g · "<<(open?"open":"covered")<<"\n";
        for(const auto& leaf:leaves)if(leaf.lot)o<<"Lot "<<leaf.lot<<" · print #"<<leaf.receipt<<" · crystal history "
            <<leaf.source<<" · "<<leaf.left<<"/"<<leaf.dose<<" s · "<<leaf.text<<"\n";
        if(active()||ink.batch<2)o<<"Guide ink → "<<next(ink)<<" · wait one second after powered steps.";
        else o<<"Open folio to compare. Close folio to shield the remaining glow.";
        return o.str();
    }
};
}
