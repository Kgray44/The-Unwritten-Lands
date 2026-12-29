// Included once from FirstLight.cpp following Slipway.inl.
#include "../Engineering/CopperStock.h"
#include "../Quartermaster/TransformationHistory.h"
namespace Aether {
namespace Loft {
using namespace Quartermaster;
using Yard::Rack;
using Yard::Kit;
// 805 is the folding cradle. Its shell excludes every fitted part.
constexpr Id Lathe=820,First=821,Cable=823,Cloth=825,Form=826,Swarf=828;
constexpr std::array<Id,6> inputs{Kit,First,First+1,Cable,Cable+1,Cloth};
constexpr std::array<Id,6> grams{6800,1000,1000,500,500,2580};
constexpr std::array<Id,6> kinds{91,92,92,93,93,94};
constexpr double pairOhms=20.*Ingenuity::Forge::Copper::OhmsPerM(Ingenuity::Forge::Copper::Grade::Standard);

static const ItemHistory* latest(const LiftShop& shop,Id part){
    for(auto it=shop.history.rbegin();it!=shop.history.rend();++it)
        if(it->Item==part)return &*it;
    return nullptr;
}
static bool fit(LiftShop& shop,Custody& s,Id part,bool install){
    const auto* prior=latest(shop,part);
    // Leave room for the matching removal in Quartermaster's bounded trace.
    if(install&&prior&&TraceHistory(*prior,{shop.history.data(),size_t(prior-shop.history.data())},true).Events.size()+2>MaxHistoryTrace)return false;
    if(!prior||!s.move(part,install?Rack:Kit,install?Kit:Rack))return false;
    const Id sequence=shop.history.size()+1;
    ItemHistory event{s.graph.World,86000+sequence,part,prior->Material,sequence,Rack,0,
        Custody::Maker,install?HistoryKind::Installed:HistoryKind::Removed,1};
    event.Parents[0]={part,prior->History};event.Context=Kit;event.Facts=prior->Facts;
    if(!ValidItemHistory(event))return false;
    shop.history.push_back(event);
    return true;
}
static bool turn(LiftShop& shop,Custody& s){
    using namespace Artisan;
    const int index=shop.job.Done;
    if(!shop.clamped||index>=2)return false;
    auto& g=s.graph;
    const Id part=First+index;
    const auto i=FindPack(g,part);
    if(i==MaxPackNodes||g.Nodes[i].Pinned||g.Nodes[i].Parent!=Lathe||SealedAncestor(g,Lathe))return false;
    const RadialPattern master{shop.job.Master,1,2,{{{0,45},{200,45}}}};
    const RadialPattern blank{part,1,2,{{{0,50},{200,50}}}};
    const auto profile=FitCopy(master,blank,3,2);
    if(!profile.Valid||DrumRequest(DrumPhase::Cut,{true,true,true,false,true})!=DrumAction::Engage)return false;
    // One manual 20 rad stroke. The spindle turns twice as far at 2 Nm.
    using namespace Ingenuity;
    constexpr ShaftSpec shafts[]={{1,.05},{2,.02}};
    constexpr ShaftLink drive[]={{1,2,Coupling::OpenBelt,40,20,.8}};
    constexpr ShaftLoad load[]={{2,2.}};
    const auto receipt=Transmission(shafts,drive).Work(20.,100.,load);
    const WorkGrant grant{g.World,shop.job.Id,shop.job.LastSequence+1,master.Id,1,80,receipt};
    const auto advanced=AdvanceBatch(shop.job,grant,{true,true,true,true,true,true});
    if(advanced.Status!=JobStatus::Advanced&&advanced.Status!=JobStatus::CompletedUnit)return false;
    shop.job=advanced.Job;shop.crankJ+=receipt.InputJ;shop.lossJ+=receipt.LossJ;
    if(advanced.Status==JobStatus::Advanced)return true;
    const auto out=std::llround(Yard::wet(s,part)*profile.CopyMm3/profile.BlankMm3);
    PackTransform replacement{g.World,g.Revision,part,Lathe,0,2};
    replacement.Outputs[0]={Form+index,Lathe,{out,1273,{200,90,90}}};
    replacement.Outputs[1]={Swarf+index,Lathe,{1000-out,500,{100,100,50}}};
    const auto proposal=PlanPackTransform(g,replacement,{true,true,true,true});
    if(proposal.Status!=PackResult::Ready)return false;
    const std::array<OutputHistorySpec,2> specs{{{Form+index,85000+part,92,{}},{Swarf+index,85100+part,95,{}}}};
    const auto bound=BindTransformationHistory(g,proposal.Graph,replacement,*latest(shop,part),
        {g.World,shop.job.Id,shop.history.size()+1,Lathe,Custody::Maker},specs,true,true);
    if(!bound.Ready)return false;
    for(size_t k=0;k<bound.Count;++k)shop.history.push_back(bound.Events[k]);
    g=proposal.Graph;shop.clamped=false;
    return s.move(Form+index,Lathe,Rack)&&s.move(Swarf+index,Lathe,Rack);
}
}
bool LiftShop::action(std::string_view c){
    return c=="clamp blank"||c=="release blank"||c=="turn form"||c=="wind port"||
        c=="wind starboard"||c=="reverse starboard"||c=="swap leads"||c=="lace sail"||
        c=="prove coils"||c=="retire kit";
}
bool LiftShop::open(Custody& s,Id seed){
    using namespace Loft;
    auto& g=s.graph;
    if(active()||g.Count+9>MaxPackNodes)return false;
    const PackLimits jig{10000,10000,{500,400,400},{500,400,400}};
    g.Nodes[g.Count++]={Lathe,0,{35000,50000,{700,400,400}},jig,true};
    g.Nodes[g.Count++]={Kit,Rack,{6800,50000,{1500,500,200}},jig,true};
    for(Id n:{0,1}){
        g.Nodes[g.Count++]={First+n,Rack,{1000,1571,{200,100,100}}};
        g.Nodes[g.Count++]={Cable+n,Rack,{500,500,{200,200,50}}};
    }
    g.Nodes[g.Count++]={Cloth,Rack,{2580,4000,{400,200,50}}};
    for(size_t i=0;i<inputs.size();++i){
        ItemHistory e{g.World,84000+inputs[i],inputs[i],kinds[i],1,Rack,channel(seed,g.World,inputs[i]),
            Custody::Maker,HistoryKind::Gathered};
        e.Facts={KnownMass,grams[i]};
        if(kinds[i]==93){e.Facts.Known|=KnownLength;e.Facts.LengthMm=10000;}
        history.push_back(e);
    }
    job={g.World,835,836,1,2,0,0,0,false,160};
    return true;
}
bool LiftShop::work(const std::string& c,Custody& s){
    using namespace Loft;
    if(!active()||!intact(s)||s.parent(Kit)!=Rack)return false;
    const auto& cradle=s.graph.Nodes[FindPack(s.graph,Kit)];
    if(cradle.Pinned||cradle.Sealed||SealedAncestor(s.graph,Rack))return false;
    if(c=="clamp blank"&&!clamped&&job.Done<2){
        clamped=s.move(First+job.Done,Rack,Lathe);return clamped;
    }
    if(c=="release blank"&&clamped&&!job.Active){
        if(!s.move(First+job.Done,Lathe,Rack))return false;
        clamped=false;return true;
    }
    if(c=="turn form")return turn(*this,s);
    if(job.Done!=2)return false;
    if((!pairs&&c=="wind port")||(pairs==1&&(c=="wind starboard"||c=="reverse starboard"))){
        if(!fit(*this,s,Form+pairs,true)||!fit(*this,s,Cable+pairs,true))return false;
        reversed=c=="reverse starboard";++pairs;return true;
    }
    if(c=="swap leads"&&pairs==2&&!proved){reversed=!reversed;return true;}
    if(c=="lace sail"&&pairs==2&&!sail){sail=fit(*this,s,Cloth,true);return sail;}
    if(c=="prove coils"&&sail&&!reversed&&!proved&&s.core.joules>=10){
        // Integrated bench pulse. The calibration load has 6.25 A²s
        // through both leads. The captive brake absorbs the useful work.
        const double heat=2.5*2.5*pairOhms;
        if(!(heat>=0&&heat<=2.5))return false;
        s.core.joules-=10;wireJ+=heat;brakeJ+=10-heat;proved=true;return true;
    }
    if(c=="retire kit"&&pairs){
        if(sail&&!fit(*this,s,Cloth,false))return false;
        while(pairs){
            --pairs;
            if(!fit(*this,s,Cable+pairs,false)||!fit(*this,s,Form+pairs,false))return false;
        }
        sail=reversed=proved=false;return true;
    }
    return false;
}
bool LiftShop::intact(const Custody& s)const{
    using namespace Loft;
    if(!active())return history.empty();
    if(!Artisan::ValidBatchJob(job)||job.World!=s.graph.World||job.Count!=2||job.RequiredJ!=160||job.Master!=836||job.MasterRevision!=1||job.Id!=835||
       job.LastSequence!=Id(2*job.Done+job.ProgressJ/80)||job.ProgressJ%80||
       crankJ!=100.*job.LastSequence||lossJ!=20.*job.LastSequence||
       (job.Active&&!clamped)||(job.Done==2&&clamped)||pairs<0||pairs>2||
       (pairs&&job.Done!=2)||((reversed||sail)&&pairs!=2)||(proved&&(!sail||reversed)))return false;
    if(history.size()<inputs.size()||history.size()>4096||ValidateGraph(s.graph)!=PackResult::Ready)return false;
    for(size_t k=0;k<inputs.size();++k){
        const auto& e=history[k];
        if(e.World!=job.World||e.Item!=inputs[k]||e.Material!=kinds[k]||e.Facts.MassGrams!=grams[k]||
           e.History!=84000+e.Item||!ValidItemHistory(e)||(e.Material==93&&e.Facts.LengthMm!=10000))return false;
    }
    for(int i=0;i<2;++i){
        if(Yard::wet(s,Cable+i)!=500||s.parent(Cable+i)!=(i<pairs?Kit:Rack))return false;
        if(i>=job.Done){
            if(s.parent(First+i)!=(clamped&&i==job.Done?Lathe:Rack)||Yard::wet(s,First+i)!=1000||
               s.parent(Form+i)||s.parent(Swarf+i))return false;
        }else if(s.parent(First+i)||s.parent(Form+i)!=(i<pairs?Kit:Rack)||Yard::wet(s,Form+i)!=810||
                 s.parent(Swarf+i)!=Rack||Yard::wet(s,Swarf+i)!=190)return false;
    }
    for(Id part:{Form,Form+1,Swarf,Swarf+1,Cable,Cable+1,Cloth}){
        if(!s.parent(part))continue;
        const auto* e=latest(*this,part);
        if(!e||!ValidItemHistory(*e)||e->Facts.MassGrams!=Yard::wet(s,part)||
           (e->Kind==HistoryKind::Installed)!=(s.parent(part)==Kit))return false;
        if(e->Count){
            const auto trace=TraceHistory(*e,{history.data(),size_t(e-history.data())},true);
            const auto origin=part>=Swarf?First+part-Swarf:part>=Form?First+part-Form:part;
            if(trace.Status!=HistoryStatus::Complete||trace.Events.empty()||
               trace.Events.front().Item!=origin||trace.Events.front().History!=84000+origin)return false;
        }
    }
    const auto load=LoadOf(s.graph,Kit);
    return s.parent(Cloth)==(sail?Kit:Rack)&&Yard::wet(s,Cloth)==2580&&Yard::wet(s,Kit)==6800&&
        load.Valid&&load.Contents.MassGrams==1310*pairs+2580*int(sail);
}
std::string LiftShop::report()const{
    std::ostringstream out;
    out<<"Lift shop | "<<job.Done<<"/2 forms · "<<job.ProgressJ<<"/160 J | crank "<<crankJ
       <<" J · belt heat "<<lossJ<<" J | "<<pairs<<" windings | ";
    if(job.Done<2)out<<(clamped?"turn form":"clamp blank");
    else if(!pairs)out<<"wind port";
    else if(pairs==1)out<<"wind starboard";
    else if(reversed)out<<"opposed fields · swap leads";
    else if(!sail)out<<"lace sail";
    else if(!proved)out<<"prove coils · 10 J core";
    else out<<"#805 ready · 12 kg";
    out<<" | shavings "<<190*job.Done<<" g | cable heat "<<wireJ<<" J · brake "<<brakeJ<<" J";
    if(job.Done==2)out<<" | #821 → #826 port · #822 → #827 starboard · leads #823/824 10 m each · sail #825";
    return out.str();
}
}
