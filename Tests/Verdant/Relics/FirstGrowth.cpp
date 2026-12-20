#include "../Biosphere/PassageStand.h"
#include "Verdant/Journey.h"
#include "Verdant/Arbor/Broadleaf.h"
#include "Verdant/Relics/FirstGrowth.h"
#include "GroundFixture.h"
#include "BodiesTest.h"
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#ifdef NDEBUG
#error Enable assertions for these checks
#endif

namespace F=Verdant::Relics::FirstGrowth;
namespace W=Verdant::Biosphere::Woodland;
namespace V=Terra::Valley;
namespace Art=Verdant::Arbor::Stand;
constexpr std::uint64_t Token=917;

static std::istringstream Row(std::string s)
{
    std::replace(s.begin(),s.end(),',',' ');
    return std::istringstream(s);
}

#include "DriftTest.h"
#ifdef RELICS_SURVIVOR
#include "SurvivorTest.h"
#endif

// Input files are independent survey/rights captures for this test only.
// Generate terrain, mixed stand, parent canopy, plan and every V6 pose.
static void Check(const V::World& w,const std::string& name,const std::string& folder,
                  const std::string& live,const std::string& rebuilt,unsigned population,unsigned logs,unsigned arches)
{
    auto water=std::make_unique<PassageStand>(PassageStand::WaterOnly{},w,
        [](const auto& a,const auto& r,const auto& q){
            if (a.Producer==V::Drumlins::Producer) return V::Uplands::Inspect(a.Field,8,a,r,q).has_value();
            if (a.Producer==V::Corries::Producer) return V::Corries::Inspect(a.Field,8,a,r,q).has_value();
            return V::Aretes::Inspect(a.Field,8,a,r,q).has_value();
        });
    Rights rights;
    for (const auto& p:water->Course) rights.Add(.01*p.X,.01*p.Y,13.);
    for (const auto& p:water->Stones) rights.Add(p.X,p.Y,p.R);
    W::BeltMix stand;
    assert(stand.Build(w,.64f,rights,true));
    W::Canopy canopy;
    for (const auto& row:stand.Rows())
    {
        const auto& p=row.Tree;
        assert(canopy.Add(p));
        const auto& art=*Art::Find(p.Form);
        const double root=art.Intent==Art::Collision::ExistingProxy ? std::max(1.15,art.RootM) : art.RootM;
        rights.Add(p.X,p.Y,root*p.Scale);
    }
    assert(canopy.Freeze(w));

    std::vector<F::Mouth> mouths;
    std::ifstream survey(live+"/Offers.csv");
    std::string line,label;
    assert(std::getline(survey,line));
    while (std::getline(survey,line))
    {
        F::Mouth m;
        assert(Row(line)>>label>>m.Id>>m.TreeId>>m.Key>>m.X>>m.Y>>m.Z>>m.OutX>>m.OutY);
        if (label==name) mouths.push_back(m);
    }
    assert(mouths.size()==population);
    std::vector<Rights::Disc> prior;
    const auto root=live+"/"+name;
    std::ifstream bounds(root+"MixedPreviewBounds.csv");
    assert(std::getline(bounds,line));
    while (std::getline(bounds,line))
    {
        if (!line.starts_with("initial,")) continue;
        unsigned id,form,ordinal;
        Rights::Disc p{};
        assert(Row(line)>>label>>id>>form>>ordinal>>p.X>>p.Y>>p.R);
        prior.push_back(p);
    }
    W::Regeneration held;
    assert(!prior.empty() && held.Begin(canopy,w,Token,prior.size()));
    for (const auto& p:prior) assert(held.Keep(p.X,p.Y,p.R));
    W::CanopyLayer early(canopy,w,held);
    assert(early.Begin(stand,Token,true));

    // The survey represents host lane checks. Native live blockers remain
    // the caller's responsibility, even if the replay matches exactly.
    const auto lane=[](const F::Mouth& m){return m.Key!=0;};
    const auto clear=[&](const F::ER::Part& p){return rights(p.X,p.Y,p.RadiusM);};
    const F::Request request{3,Token,true,true,std::span<const F::Mouth>(mouths)};
    const auto attempt=[&](F::Request req){
        return F::Resolve(w,canopy,early,req,prior,rights,lane,clear);
    };
    assert(!attempt(request));
    assert(early.Inspect(Token,unsigned(canopy.Count())) && early.Inspected(Token));
    // Keep all EventV3 wood as an independent bit-exact oracle. For
    // arches, rebuild just the selected survey rows from the native lips
    // and bound the change from the previous reconstruction. This small
    // tolerance measures the two data captures only, never admission.
    std::ifstream expected(folder+"/"+name+"-Claims.txt");
    F::ER::Envelope header{};
    assert(expected>>header.Version>>header.Seed>>header.Producer>>header.Digest>>header.Snapshot
                   >>header.Groups>>header.Parts>>header.Expected);
    assert(header.Version==3 && header.Seed==w.Field.Seed && header.Producer==w.Producer &&
           header.Digest==w.Digest && header.Snapshot==canopy.Snapshot() && header.Groups==logs+arches);
    F::ER::Receipt previousReceipt;
    previousReceipt.Word(header.Version);previousReceipt.Word(header.Seed);previousReceipt.Word(header.Producer);
    previousReceipt.Word(header.Digest);previousReceipt.Word(header.Snapshot);
    previousReceipt.Word(header.Groups);previousReceipt.Word(header.Parts);
    auto native=previousReceipt;
    std::vector<F::ER::Part> oracle;
    double delta=0.;
    for (unsigned i=0;i<header.Parts;++i)
    {
        F::ER::Part d{};
        assert(expected>>d.Event>>d.Form>>d.Count>>d.Ordinal>>d.X>>d.Y>>d.RadiusM>>d.LowM>>d.HighM);
        previousReceipt.Append(d);
        if (d.Form!=454) oracle.push_back(d);
        else if (d.Ordinal==0)
        {
            assert(d.Count==24 && i==oracle.size());
            const auto m=std::find_if(mouths.begin(),mouths.end(),[&](const auto& a){return a.Id==d.Event;});
            assert(m!=mouths.end());
            const auto index=Verdant::Relics::ParentIndex(canopy,m->TreeId);
            assert(index);
            const auto arch=Verdant::Relics::Entrance(w,canopy,*index,*m,rights,454);
            assert(arch);
            const auto emit=[&](double x,double y,double r,double low,double high){
                oracle.push_back({d.Event,454,24,unsigned(oracle.size()-i),x,y,r,low,high});
                return true;
            };
            assert(arch->Bed.Sweep(emit));
            for (const auto& p:arch->Spoil) emit(p.Centre.X,p.Centre.Y,p.RadiusM,p.Centre.Z-.10,p.Centre.Z+.10);
            assert(oracle.size()==i+24);
        }
        const auto& p=oracle.at(i);
        assert(p.Event==d.Event && p.Count==d.Count && p.Ordinal==d.Ordinal && p.Form==d.Form);
        delta=std::max({delta,std::abs(p.X-d.X),std::abs(p.Y-d.Y),std::abs(p.RadiusM-d.RadiusM),
                       std::abs(p.LowM-d.LowM),std::abs(p.HighM-d.HighM)});
        native.Append(p);
    }
    expected>>std::ws;
    assert(expected.eof() && previousReceipt.Value==header.Expected && delta<1.e-11);
    std::cout<<name<<" delta="<<delta<<" native="<<std::hex<<native.Value<<std::dec<<std::endl;
    const auto batch=attempt(request);
    assert(batch && batch->Token==Token && batch->Arches.size()==arches && batch->Logs.size()==logs);
    assert(batch->Frame.Expected==native.Value && batch->Parts.size()==oracle.size());
    double separation=100.;
    for (std::size_t i=0;i<oracle.size();++i)
    {
        const auto& p=batch->Parts[i];
        const auto& d=oracle[i];
        assert(p.Event==d.Event && p.Form==d.Form && p.Count==d.Count && p.Ordinal==d.Ordinal &&
               p.X==d.X && p.Y==d.Y && p.RadiusM==d.RadiusM && p.LowM==d.LowM && p.HighM==d.HighM);
        assert(p.Event!=11724897706188556170ull);
        for (const auto& q:prior)
        {
            const double x=p.X-q.X,y=p.Y-q.Y;
            if (std::abs(x)<6. && std::abs(y)<6.)
                separation=std::min(separation,std::sqrt(x*x+y*y)-p.RadiusM-q.R);
        }
    }
    assert(separation>0. && separation<1.);
    std::cout<<name<<" minimum prior separation (m)="<<separation<<std::endl;

    std::ofstream exportParts("Tests/Verdant/Relics/Build/"+name+"-LiveClaims.txt",std::ios::binary);
    exportParts.precision(17);
    exportParts<<header.Version<<" "<<header.Seed<<" "<<header.Producer<<" "<<header.Digest<<" "
               <<header.Snapshot<<" "<<header.Groups<<" "<<header.Parts<<" "<<native.Value<<"\n";
    for (const auto& d:batch->Parts) exportParts<<d.Event<<" "<<d.Form<<" "<<d.Count<<" "<<d.Ordinal<<" "
        <<d.X<<" "<<d.Y<<" "<<d.RadiusM<<" "<<d.LowM<<" "<<d.HighM<<"\n";
    exportParts.close();
    assert(exportParts);
    // RidgeWalkFirst133B reports a stone at the feed end of the full
    // three metre lane on both visits. Replay this veto, never move it.
    constexpr std::uint64_t lost=16247572673260448576ull;
    const bool ridge=name=="Ridge";
    unsigned tested=0,station=0;
    const auto route=[&](const F::Mouth& m)->std::optional<bool>{
        if (!ridge || m.Key!=1103724533) return true;
        assert(m.Id==lost);
        const double x=m.X+Wilds::Warren::Reach*m.OutX;
        const double y=m.Y+Wilds::Warren::Reach*m.OutY;
        assert(std::abs(x+125.04169)<.000005 && std::abs(y-52.40019)<.000005);
        ++station;
        return false;
    };
    const auto available=[&](const F::ER::Part& p){
        assert(p.Event!=lost);
        ++tested;
        return clear(p);
    };
    if (ridge) assert(!F::Resolve(w,canopy,early,request,prior,rights,route,clear));
    const auto fresh=F::ResolveFresh(w,canopy,early,request,prior,rights,route,available);
    assert(fresh && tested==fresh->Parts.size() && fresh->Logs==batch->Logs);
#ifdef RELICS_SURVIVOR
    CheckSurvivor(w,canopy,*fresh,rights);
    StormSite::Neighbour(w,canopy,stand,*fresh);
#endif
    assert(fresh->Token==Token && fresh->Frame.Parts==tested && fresh->Frame.Groups==logs+arches-unsigned(ridge));
    assert(fresh->Arches.size()==arches-unsigned(ridge) && station==(ridge ? 2u : 0u));
    assert(fresh->Frame.Expected==(ridge ? 0xd83e805d757882c0ull : native.Value));
    assert(F::ER::Accept(early,Token,w,canopy,fresh->Frame,fresh->Parts,true,clear));
    if (ridge)
    {
        assert(tested==206 && fresh->Arches.front().Key==2388174875);
        assert(fresh->Arches.front()==batch->Arches.front());
        std::ofstream claims("Tests/Verdant/Relics/Build/Ridge-FreshClaims.txt",std::ios::binary);
        claims.precision(17);
        const auto& f=fresh->Frame;
        claims<<f.Version<<" "<<f.Seed<<" "<<f.Producer<<" "<<f.Digest<<" "<<f.Snapshot<<" "
              <<f.Groups<<" "<<f.Parts<<" "<<f.Expected<<"\n";
        for (const auto& p:fresh->Parts)
            claims<<p.Event<<" "<<p.Form<<" "<<p.Count<<" "<<p.Ordinal<<" "<<p.X<<" "<<p.Y<<" "
                  <<p.RadiusM<<" "<<p.LowM<<" "<<p.HighM<<"\n";
        claims.close();
        assert(claims);
    }
    const auto physical=Deadwood::Prepare(w,canopy,early,request,prior,rights,route,clear,*fresh,Token+1);
    assert(physical && physical->size()==fresh->Frame.Groups);
    for (const auto& body:*physical) Grounded(w,body);
    DriftFloor(w,name,canopy,*fresh,rights,rebuilt,*physical,early);
    auto shifted=*fresh;
    shifted.Logs[0].Bed.Pose.Origin.X+=.001;
    assert(!Deadwood::Prepare(w,canopy,early,request,prior,rights,route,clear,shifted,Token+1));
    if (ridge) assert(!Deadwood::Exact(*batch));
    assert(!Deadwood::Prepare(w,canopy,early,request,prior,rights,route,clear,*fresh,Token));
    // Veto the last part of each complete event in turn. The other
    // groups must survive intact with their original addresses and order.
    for (const auto& last:oracle)
    {
        if (last.Ordinal+1!=last.Count) continue;
        const auto deny=[&](const F::ER::Part& p){
            return p.Event!=last.Event || p.Ordinal!=last.Ordinal;
        };
        const auto subset=F::ResolveFresh(w,canopy,early,request,prior,rights,lane,deny);
        assert(subset && subset->Parts.size()+last.Count==oracle.size());
        assert(subset->Logs.size()+unsigned(last.Form!=454)==logs);
        assert(subset->Arches.size()+unsigned(last.Form==454)==arches);
        assert(subset->Frame.Expected!=native.Value);
        std::size_t index=0;
        for (const auto& d:oracle)
        {
            if (d.Event==last.Event) continue;
            const auto& p=subset->Parts.at(index++);
            assert(p.Event==d.Event && p.Form==d.Form && p.Count==d.Count && p.Ordinal==d.Ordinal &&
                   p.X==d.X && p.Y==d.Y && p.RadiusM==d.RadiusM && p.LowM==d.LowM && p.HighM==d.HighM);
        }
    }
    const auto& target=oracle.back();
    const auto atGround=[&](double x,double y,double r){
        return x!=target.X || y!=target.Y || r!=target.RadiusM;
    };
    const auto combined=F::ResolveFresh(w,canopy,early,request,prior,atGround,route,clear);
    assert(combined && combined->Parts.size()+target.Count==fresh->Parts.size());
    assert(combined->Logs.size()+1==logs && combined->Arches==fresh->Arches);
    const auto uncertain=[&](const F::ER::Part& p)->std::optional<bool>{
        if (p.Event==target.Event && p.Ordinal==target.Ordinal) return {};
        return p.Event!=oracle.front().Event;
    };
    assert(!F::ResolveFresh(w,canopy,early,request,prior,rights,lane,uncertain));
    const auto none=[](const F::ER::Part&){return false;};
    assert(!F::ResolveFresh(w,canopy,early,request,prior,rights,lane,none));
    if (arches)
    {
        const auto missing=[](const F::Mouth&)->std::optional<bool>{return {};};
        assert(!F::ResolveFresh(w,canopy,early,request,prior,rights,missing,clear));
    }
    std::cout<<name<<" selective groups="<<fresh->Frame.Groups<<" parts="<<tested
             <<" stamp="<<std::hex<<fresh->Frame.Expected<<std::dec<<" PASS\n";

    std::reverse(mouths.begin(),mouths.end());
    const auto replay=attempt(request);
    assert(replay && replay->Arches==batch->Arches && replay->Logs==batch->Logs);
    auto bad=request;
    bad.ForestVersion=2;
    assert(!F::ResolveFresh(w,canopy,early,bad,prior,rights,route,clear));
    assert(!attempt(bad));
    bad=request;
    ++bad.Token;
    assert(!F::ResolveFresh(w,canopy,early,bad,prior,rights,route,clear));
    assert(!attempt(bad));
    bad=request;
    bad.MatchingA31=false;
    assert(!attempt(bad));
    bad=request;
    bad.OrdinaryWhipAndSwitch=false;
    assert(!attempt(bad));
    bad=request;
    bad.Survey.reset();
    assert(!attempt(bad));
    std::swap(prior[0],prior[1]);
    assert(!attempt(request));
    assert(!F::ResolveFresh(w,canopy,early,request,prior,rights,route,clear));
    std::swap(prior[0],prior[1]);
    const auto unknown=[](double,double,double){return std::optional<bool>{};};
    assert(!F::Resolve(w,canopy,early,request,prior,unknown,lane,clear));
    std::size_t seen=0;
    const auto veto=[&](const F::ER::Part&)->std::optional<bool>{
        if (++seen==batch->Parts.size()) return {};
        return true;
    };
    assert(!F::Resolve(w,canopy,early,request,prior,rights,lane,veto) && seen==batch->Parts.size());
    if (arches)
    {
        const auto closed=[](const F::Mouth&){return std::optional<bool>{false};};
        assert(!F::Resolve(w,canopy,early,request,prior,rights,closed,clear));
        auto m=std::find_if(mouths.begin(),mouths.end(),[&](const auto& a){return a.Id==batch->Arches.front().Id;});
        assert(m!=mouths.end());
        const auto original=*m;
        m->Z+=.0001;
        assert(!F::ResolveFresh(w,canopy,early,request,prior,rights,route,clear));
        assert(!attempt(request));
        *m=original;
        m->OutX+=1.e-12;
        assert(!attempt(request));
        *m=original;
        ++m->TreeId;
        assert(!attempt(request));
        *m=original;
        m->Id=0;
        assert(!attempt(request));
        *m=original;
        auto duplicate=mouths;
        duplicate.push_back(original);
        bad=request;
        bad.Survey=std::span<const F::Mouth>(duplicate);
        assert(!attempt(bad));
    }
    // The owner can stage every reservation into a separate new ticket.
    // A blocker in the actual inspected prior still vetoes the transaction.
    W::Regeneration staged;
    assert(staged.Begin(canopy,w,Token+1,prior.size()+batch->Parts.size()));
    for (const auto& p:prior) assert(staged.Keep(p.X,p.Y,p.R));
    for (const auto& p:batch->Parts) assert(staged.Keep(p.X,p.Y,p.RadiusM));
    W::CanopyLayer blocked(canopy,w,staged);
    assert(blocked.Begin(stand,Token+1,true) && blocked.Inspect(Token+1,unsigned(canopy.Count())));
    bad=request;
    ++bad.Token;
    assert(!F::Resolve(w,canopy,blocked,bad,prior,rights,lane,clear));
    assert(held.Step(canopy,w,Token,1));
    assert(!F::ResolveFresh(w,canopy,early,request,prior,rights,route,clear));
    assert(!attempt(request));
    std::cout<<name<<" trees="<<canopy.Count()<<" prior="<<prior.size()<<" offers="<<population
             <<" logs="<<logs<<" arches="<<arches<<" parts="<<header.Parts
             <<" stamp="<<std::hex<<batch->Frame.Expected<<std::dec<<" PASS\n";
}

int main(int argc,char** argv)
{
#ifdef _MSC_VER
    _set_error_mode(_OUT_TO_STDERR);
    _set_abort_behavior(0,_CALL_REPORTFAULT);
#endif
    assert(argc==5);
    Geometry();
    Check(V::Drumlins::Generate({204,512.,84.}),"Wildwood",argv[1],argv[2],argv[3],15,6,3);
    Check(V::Corries::Generate({232,512.,84.}),"Corrie",argv[1],argv[2],argv[3],17,4,0);
    Check(V::Aretes::Generate({204,512.,84.}),"Ridge",argv[1],argv[2],argv[4],21,3,2);
}
