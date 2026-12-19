// Run after the complete v2 mixed passes. Check against the unmodified
// 2e74f668 native proposals including the hidden rock and beach holds.
if (w.Digest==Route::Wildwood.Digest)
    assert(s.Prior.size()==16135+1200+215 && all.size()==21510 && total.Hash==0x31c5a59ed3517b6full);
else if (w.Digest==Route::Corrie.Digest)
    assert(s.Prior.size()==14223+854+326 && all.size()==12853 && total.Hash==0xf3fa72cde64f5667ull);
else
    assert(s.Prior.size()==15334+551+215 && all.size()==18446 && total.Hash==0xf4364d7e86970d67ull);
#include "RelicHolds.inl"
const auto guarded=[&](const Plan::Row& q,double edge)
{
    for (const auto& hold:granted)
        if (std::hypot(q.Plant.X-hold.X,q.Plant.Y-hold.Y)<=hold.R+edge) return Plan::Right::Closed;
    return contact(q,edge);
};
const auto& deck=*mixedDeck;
constexpr unsigned fresh=536;
W::Regeneration baseline;
assert(baseline.Begin(c,w,fresh,s.Prior.size()));
for (auto d:s.Prior) assert(baseline.Keep(d.X,d.Y,d.R));
W::CanopyLayer denied(p);
assert(!denied.Begin(deck,tag,false) && !denied.Resolve(tag));
W::CanopyLayer late(p),early(c,w,baseline);
assert(!late.ClearEvent(tag,0.,0.,.5,0.,1.));
assert(late.Begin(deck,tag,true) && early.Begin(deck,fresh,true));
while (!late.Inspected(tag)) assert(late.Inspect(tag,41));
#ifdef BIOSPHERE_EVENT_PREVIEW
const auto inspectStart=Clock::now();
#endif
while (!early.Inspected(fresh)) assert(early.Inspect(fresh,13));
assert(!late.ClearEvent(tag+1,0.,0.,.5,0.,1.));
assert(!early.ClearEvent(fresh,0.,0.,.5,1.,0.));
assert(!early.ClearEvent(fresh,500.,0.,.1,0.,1.));
assert(!late.ClearEvent(tag,0.,0.,.5,0.,1.).value());
#ifdef BIOSPHERE_SWEEP
#include "SweepTest.inl"
#endif
#ifdef BIOSPHERE_EVENT_PREVIEW
const double inspectMs=Milliseconds(inspectStart);
#endif
const auto runLayer=[&](W::CanopyLayer& cohort,unsigned token,const std::string& kind)
{
    const auto begin=Clock::now();
    assert(cohort.Inspected(token) && !cohort.Resolve(token));
    while (!cohort.Ready()) assert(cohort.Step(token,guarded,23));
    const auto work=Milliseconds(begin);
    assert(!cohort.Resolve(token+1) && !cohort.Inspected(token));
    assert(!cohort.ClearEvent(token,10.,10.,.4,1.,3.));
    const auto rows=cohort.Resolve(token).value();
    std::ofstream csv(name+kind+".csv");
    csv<<"Id,Parent,Form,X,Y,Z,Yaw,Scale,Root,Crown,Height,Adults10m\n"<<std::setprecision(17);
    unsigned overlaps=0,inner=0,walk=0,close=0,dense=0;
    std::uint64_t ids=14695981039346656037ull,last=0;
    std::map<unsigned,unsigned> forms;
    std::array<std::uint64_t,4> trianglesByTier{};
    for (const auto& q:rows)
    {
        const auto& b=q.Plant;
        const auto& art=*Verdant::Arbor::Midstory::Find(b.Form);
        assert(last<b.Id && !unique.contains(b.Id));
        last=b.Id;
        ids=((ids^b.Id)*1099511628211ull^b.Form)*1099511628211ull;
        ++forms[b.Form];
        for (int k=0;k<4;++k) trianglesByTier[k]+=art.Triangles[k];
        const auto nearby=p.Nearby(b.X,b.Y).value();
        const auto edge=q.Crown+Plan::Gap;
        const bool under=nearby.Room<=edge;
        overlaps+=under;
        if (kind=="Late") assert(p.ClearLow(b.X,b.Y,edge,[](const W::Stem&){return true;}).value());
        assert(nearby.RootRoom>edge && nearby.Adults>=2 && guarded(q,edge)==Plan::Right::Open);
        // Independent evaluation with unsorted, unpruned band pairs.
        if (under)
        {
            namespace CB=Verdant::Arbor::CrownBands;
            const auto* z=CB::Find(b.Form,b.Id,0.,0.,false);
            for (const auto& held:deck.Rows())
            {
                const auto& t=held.Tree;
                if (std::abs(b.X-t.X)>8. || std::abs(b.Y-t.Y)>8.) continue;
                const auto d=std::hypot(b.X-t.X,b.Y-t.Y);
                if (d>edge+Art::Find(t.Form)->CrownM*t.Scale) continue;
                const auto* a=CB::Find(t.Form,t.Id,held.Growth.Exposure,held.Growth.Maturity,held.Slope);
                assert(a && z);
                for (auto i:a->Bands) for (auto j:z->Bands)
                    assert(t.Z+i.LowM*t.Scale>b.Z+j.HighM*b.Scale+.02 ||
                           b.Z+j.LowM*b.Scale>t.Z+i.HighM*t.Scale+.02 ||
                           d>i.RadiusM*t.Scale+j.RadiusM*b.Scale+Plan::Gap);
            }
        }
        for (auto d:s.Prior)
            if (std::abs(d.X-b.X)<6.) assert(std::hypot(d.X-b.X,d.Y-b.Y)>edge+d.R);
        for (const auto& a:rows)
        {
            if (a.Plant.Id==b.Id) break;
            assert(std::hypot(a.Plant.X-b.X,a.Plant.Y-b.Y)>edge+a.Crown+Plan::Gap);
        }
        assert(std::hypot(b.X,b.Y)>std::sqrt(45.)+edge);
        assert(b.X<43.-edge || b.X>61.+edge || b.Y< -edge || b.Y>7.+edge);
        assert(b.X< -edge || b.X>68.+edge || std::abs(b.Y)>3.55+edge);
        for (int k=0;k<48;++k)
        {
            const double theta=k*std::numbers::pi/24.;
            const auto root=w.At(b.X+q.Root*std::cos(theta),b.Y+q.Root*std::sin(theta)).value();
            const auto crown=w.At(b.X+q.Crown*std::cos(theta),b.Y+q.Crown*std::sin(theta)).value();
            assert(std::abs(root.ElevationM-b.Z)<=art.ReliefM*b.Scale+1.e-9);
            assert(crown.ElevationM-b.Z<=(art.BranchM-.02)*b.Scale+1.e-9);
        }
        const bool lane=b.X>=0. && b.X<68.;
        walk+=lane && std::abs(b.Y)<24.;
        inner+=lane && std::abs(b.Y)<12.;
        close+=std::hypot(b.X-eye.Eye.X,b.Y-eye.Eye.Y)<20.;
        dense+=nearby.Adults>=5;
        csv<<b.Id<<','<<q.Parent<<','<<b.Form<<','<<b.X<<','<<b.Y<<','<<b.Z<<','<<b.Yaw<<','<<b.Scale<<','
           <<q.Root<<','<<q.Crown<<','<<b.Scale*art.HeightM<<','<<nearby.Adults<<'\n';
    }
    csv.close();
    assert(csv);
    const auto& counts=cohort.Stats();
    std::printf("layer %s %s n=%zu ids=%016llx under=%u 111=%u 112=%u 311=%u walk=%u inner=%u close=%u dense=%u ms=%.3f bytes=%zu "
                "stations=%u canopy=%u held=%u grade=%u closed=%u tris=%llu/%llu/%llu/%llu\n",name.c_str(),kind.c_str(),
                rows.size(),ids,overlaps,forms[111],forms[112],forms[311],walk,inner,close,dense,work,cohort.Bytes(),
                counts.Stations,counts.Canopy,counts.Held,counts.Grade,counts.Closed,
                trianglesByTier[0],trianglesByTier[1],trianglesByTier[2],trianglesByTier[3]);
};
#ifdef BIOSPHERE_EVENT_PREVIEW
#ifdef BIOSPHERE_SURVEY133
// The late comparison sees the entire original native v2 inventory.
// The fresh trial below alone is allowed to reserve new events first.
assert(granted.empty());
runLayer(late,tag,"Late");
#endif
#include "ReserveEvents.inl"
runLayer(early,fresh,"Preview");
#include "ReservedFloor.inl"
#else
runLayer(late,tag,"Late");
runLayer(early,fresh,"Early");
{
    W::CanopyLayer again(c,w,baseline);
    assert(again.Begin(deck,fresh,true));
    while (!again.Ready()) assert(again.Step(fresh,guarded,1));
    const auto a=again.Resolve(fresh).value(),b=early.Resolve(fresh).value();
    assert(a.size()==b.size());
    for (std::size_t k=0;k<a.size();++k)
    {
        const auto& u=a[k].Plant;
        const auto& v=b[k].Plant;
        assert(u.Id==v.Id && u.Form==v.Form && u.X==v.X && u.Y==v.Y && u.Z==v.Z &&
               u.Scale==v.Scale && u.Yaw==v.Yaw && a[k].Parent==b[k].Parent);
    }
}
#include "CoupledFloor.inl"

#ifdef BIOSPHERE_RIPARIAN
#include "RiparianTest.inl"
#endif
#endif
