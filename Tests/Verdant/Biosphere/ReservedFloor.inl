// Compare to the frozen no-event early A32 control, without rolling
// that control a second time. Compare lower layers with all signed v2
// proposals, before and after final contact filtering.
assert(!valid(frame,packet));
#ifdef BIOSPHERE_RELEASE134
#include "ReleaseStudy.inl"
#else
const auto reserved=early.Resolve(fresh).value();
#endif
std::map<EventId,W::Stem> control;
std::ifstream archive(place+"-Control.txt");
assert(archive);
unsigned lostDirect=0,unchangedRows=0;
double shootTread=1000.,shootResume=1000.,shootCross=1000.,shootStand=1000.,shootEvent=1000.;
std::uint64_t orderStamp=14695981039346656037ull;
for (;;)
{
    W::Stem row{};
    double crownM=0.;
    if (!(archive>>row.Id)) break;
    assert(archive>>row.Form>>row.X>>row.Y>>row.Z>>row.Scale>>row.Yaw>>crownM);
    assert(control.emplace(row.Id,row).second);
    orderStamp=((orderStamp^row.Id)*1099511628211ull^row.Form)*1099511628211ull;
    for (auto d:granted)
        if (std::hypot(d.X-row.X,d.Y-row.Y)<=d.R+crownM+Plan::Gap) {++lostDirect;break;}
}
assert(archive.eof() && orderStamp==(wildTrial?0x40f540447cc70282ull:corrieTrial?0x7dd1c1ec42907622ull:0x5fe0ad95c6769b2bull));
assert(lostDirect==(wildTrial?4u:corrieTrial?0u:2u));
auto rightsStamp=prefixReceipt;
#ifdef BIOSPHERE_PRIORITY
const auto& retained135=prior135;
rightsStamp.Word(mask135.Value);
#else
const auto& retained135=s.Prior;
#endif
rightsStamp.Word(reserved.size());
std::ofstream occupied(name+"PreviewBounds.csv");
occupied<<"Kind,Id,Form,Ordinal,X,Y,RadiusM,Realized\n"<<std::setprecision(17);
for (const auto& d:retained135)
    occupied<<"initial,0,0,0,"<<d.X<<','<<d.Y<<','<<d.R<<",1\n";
for (const auto& d:packet)
    occupied<<"event,"<<d.Event<<','<<d.Form<<','<<d.Ordinal<<','<<d.X<<','<<d.Y<<','<<d.RadiusM<<",1\n";
for (const auto& q:reserved)
{
    const auto& t=q.Plant;
    const double radius=q.Crown+Plan::Gap;
#ifdef BIOSPHERE_SPRAYS
    const auto label136=Sprays136::Form(t.Form)?"spray,":"A32,";
    occupied<<label136<<t.Id
#else
    occupied<<"A32,"<<t.Id
#endif
            <<','<<t.Form<<",0,"<<t.X<<','<<t.Y<<','<<radius<<",1\n";
    probeAlternative("A32",t.Id,t.Form,t.X,t.Y,radius,true);
    rightsStamp.Word(t.Id);rightsStamp.Word(t.Form);rightsStamp.Disc(t.X,t.Y,radius);
    rightsStamp.Scalar(t.Z);rightsStamp.Scalar(t.Yaw);rightsStamp.Scalar(t.Scale);
    if (auto it=control.find(t.Id);it!=control.end())
    {
        const auto& a=it->second;
        assert(a.Form==t.Form && a.X==t.X && a.Y==t.Y && a.Z==t.Z && a.Yaw==t.Yaw && a.Scale==t.Scale);
        ++unchangedRows;
    }
    for (const auto& d:granted)
        shootEvent=std::min(shootEvent,std::hypot(t.X-d.X,t.Y-d.Y)-radius-d.R);
    shootTread=std::min(shootTread,segment(t.X,t.Y,0.,68.,0.)-radius);
    shootResume=std::min(shootResume,segment(t.X,t.Y,47.718,56.558,3.463)-radius);
    shootCross=std::min(shootCross,segment(t.Y,t.X,0.,3.463,47.718)-radius);
    shootStand=std::min(shootStand,std::hypot(t.X-eye.Eye.X,t.Y-eye.Eye.Y)-radius);
}
assert(shootEvent>0. && std::min({shootTread,shootResume,shootCross})>.44);
std::printf("shoots %s kept=%u lost=%zu direct=%u gained=%zu min_event=%.6f route=%.3f/%.3f/%.3f "
            "stand=%.3f full=%016llx\n",name.c_str(),unchangedRows,control.size()-unchangedRows,lostDirect,
            reserved.size()-unchangedRows,shootEvent,shootTread,shootCross,shootResume,shootStand,rightsStamp.Value);

std::map<WoodlandFixture::Cell,std::vector<Hold>> protectedSites;
std::map<WoodlandFixture::Cell,unsigned> cells;
unsigned highCell=0;
const auto track=[&](Hold d,bool extraHold){
    if (extraHold) protectedSites[{bin(d.X),bin(d.Y)}].push_back(d);
    const auto u=int((d.X+512.)*.25),v=int((d.Y+512.)*.25);
    highCell=std::max(highCell,++cells[{u,v}]);
};
for (auto d:retained135) track({d.X,d.Y,d.R},false);
for (auto d:granted) track(d,true);
for (const auto& q:reserved) track({q.Plant.X,q.Plant.Y,q.Crown+Plan::Gap},true);
const auto entryHigh=highCell;
assert(entryHigh<=128);
#ifdef BIOSPHERE_RELEASE134
const auto epoch=release134+1;
#else
const auto epoch=fresh+1;
#endif
W::Regeneration floor2;
W::Thicket brush2;
W::AdvanceGrowth young2;
W::DryShade shade2;
W::Brakes brakes2;
const auto started=Clock::now();
const auto priorN=retained135.size()+reserved.size()+granted.size();
assert(floor2.Begin(c,w,epoch,priorN));
for (auto d:retained135) assert(floor2.Keep(d.X,d.Y,d.R));
for (auto d:granted) assert(floor2.Keep(d.X,d.Y,d.R));
for (const auto& q:reserved) assert(floor2.Keep(q.Plant.X,q.Plant.Y,q.Crown+Plan::Gap));
const auto indexTime=Milliseconds(started);
const auto advance=[&](auto& nextPlan,const auto& process){
    double worst=0.;
    unsigned slices=0;
    const auto begin=Clock::now();
    while (!nextPlan.Ready())
    {
        const auto time=Clock::now();
        assert(process());
        worst=std::max(worst,Milliseconds(time));
        ++slices;
    }
    std::printf(" %u:%.3f/%.3f",slices,Milliseconds(begin),worst);
};
std::printf("rebuild %s held=%zu bucket=%u index=%.3f",name.c_str(),priorN,entryHigh,indexTime);
advance(floor2,[&]{return floor2.Step(c,w,epoch,16);});
assert(brush2.Begin(c,w,epoch,floor2));
advance(brush2,[&]{return brush2.Step(c,w,epoch,floor2,16);});
assert(young2.Begin(c,w,epoch,floor2,brush2));
advance(young2,[&]{return young2.Step(c,w,epoch,floor2,brush2,16);});
assert(shade2.Begin(c,w,epoch,floor2,brush2,young2));
advance(shade2,[&]{return shade2.Step(c,w,epoch,floor2,brush2,young2,4);});
assert(brakes2.Begin(c,w,epoch,floor2,brush2,young2,shade2,true));
advance(brakes2,[&]{return brakes2.Step(c,w,epoch,floor2,brush2,young2,shade2,s,4);});
const double elapsed=Milliseconds(started);
const auto bytes=floor2.Bytes()+brush2.Bytes()+young2.Bytes()+shade2.Bytes()+brakes2.Bytes();
std::printf(" total_ms=%.3f layers_bytes=%zu extra_bytes=%zu\n",elapsed,bytes,
            early.Bytes()+baseline.Bytes()+packet.capacity()*sizeof(ER::Part)+granted.capacity()*sizeof(Hold));

const auto beds2=brakes2.Resolve(c,w,epoch,floor2,brush2,young2,shade2).value();
const auto split=std::find_if(beds2.begin(),beds2.end(),[](const auto& b){return (b.Id&0xff000000u)==0xc0000000u;});
const std::size_t splitAt=std::size_t(split-beds2.begin());
std::set<EventId> distinct;
std::size_t conflicts=0,acceptedBefore=0,acceptedAfter=0,unchanged=0,changedRows=0;
double minimum=100.;
const auto compare=[&](const char* pass,std::span<const W::Bud> oldSet,std::span<const W::Bud> plants,double pad)
{
    rightsStamp.Word(plants.size());
    std::map<EventId,const W::Bud*> priorRows;
    Receipt kept;
    for (const auto& b:oldSet)
        if (Fit(s,w,b)==Keep) assert(priorRows.emplace(b.Id,&b).second);
    unsigned stable=0,changed=0;
    for (const auto& b:plants)
    {
        assert(distinct.insert(b.Id).second);
        for (int j=bin(b.Y)-1;j<=bin(b.Y)+1;++j)
        for (int i=bin(b.X)-1;i<=bin(b.X)+1;++i)
        {
            const auto it=protectedSites.find({i,j});
            if (it!=protectedSites.end()) for (auto d:it->second)
            {
                const double gap=std::hypot(d.X-b.X,d.Y-b.Y)-d.R-b.RadiusM-pad;
                minimum=std::min(minimum,gap);
                conflicts+=gap< -1.e-10;
            }
        }
        const bool keep=Fit(s,w,b)==Keep;
        occupied<<pass<<','<<b.Id<<','<<b.Code<<",0,"<<b.X<<','<<b.Y<<','<<b.RadiusM+pad<<','<<keep<<'\n';
        probeAlternative(pass,b.Id,b.Code,b.X,b.Y,b.RadiusM+pad,keep);
        rightsStamp.Word(b.Id);rightsStamp.Word(b.Code);rightsStamp.Disc(b.X,b.Y,b.RadiusM+pad);
        rightsStamp.Word(keep);
        if (!keep) continue;
        kept.Add(b);
        if (auto it=priorRows.find(b.Id);it!=priorRows.end())
        {
            if (b==*it->second) ++stable;
            else ++changed;
        }
    }
    acceptedBefore+=priorRows.size();
    acceptedAfter+=kept.Count;
    unchanged+=stable;
    changedRows+=changed;
    std::printf("delta %s %s v2=%zu v3=%u/%zu stable=%u lost=%zu gained=%u changed=%u ids=%016llx\n",
                name.c_str(),pass,priorRows.size(),kept.Count,plants.size(),stable,priorRows.size()-stable-changed,
                kept.Count-stable-changed,changed,kept.Hash);
};
compare("regrowth",prior.Resolve(c,w,tag).value(),floor2.Resolve(c,w,epoch).value(),.025);
compare("copse",brush.Resolve(c,w,tag,prior).value(),brush2.Resolve(c,w,epoch,floor2).value(),.075);
compare("juvenile",young.Resolve(c,w,tag,prior,brush).value(),young2.Resolve(c,w,epoch,floor2,brush2).value(),.055);
compare("shade",shade.Resolve(c,w,tag,prior,brush,young).value(),shade2.Resolve(c,w,epoch,floor2,brush2,young2).value(),.035);
compare("brakes",before,beds2.first(splitAt),.035);
compare("woody",all.subspan(before.size()),beds2.subspan(splitAt),.075);
occupied.close();
assert(occupied && p.Current() && c.Snapshot()==frame.Snapshot && valid(frame,packet)==false);
const auto still=extension.Resolve(c,w,tag,prior,brush,young,shade).value();
assert(still.size()==all.size() && std::equal(all.begin(),all.end(),still.begin()));
std::printf("preview %s earlier=%zu after=%zu unchanged=%zu shifted=%zu crossings=%zu separation=%.9f final=%016llx\n",
            name.c_str(),acceptedBefore,acceptedAfter,unchanged,changedRows,conflicts,minimum,rightsStamp.Value);
assert(!conflicts);
#ifdef BIOSPHERE_COMPACT
#include "CompactStudy.inl"
#endif
