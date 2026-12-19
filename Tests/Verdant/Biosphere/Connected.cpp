// Build on Core b3c02b41 including Uplands and Arbor Broadleaf.
// The three actual signed Coves are comparison fields only. The production
// entry rejects every one. No synthetic producer, terrain, stock or water.
#include "PassageAudit.h"
#include "UplandFixture.h"
#include "Verdant/Biosphere/ConnectedPlan.h"
#include "Verdant/Arbor/Broadleaf.h"
#include <cstdio>
#include <chrono>
#include <memory>
#include <string_view>
#include <string>
#ifdef NDEBUG
#error Keep assertions enabled
#endif

namespace V=Terra::Valley;
using Clock=std::chrono::steady_clock;
using Section=V::PatchKey;
struct StudyGrant:R::RegionalGrant
{
    bool Valid() const
    {
        return Fresh && BuildToken && FootprintRevision && CompleteStock && NoOtherLayers &&
            Base.Valid() && V::Arrival::Matches(Base.Tile.Field,8,Base.TerrainRevision,unsigned(Base.Terrain));
    }
    bool operator==(const StudyGrant&) const=default;
};

struct Original: R::PilotMasks<PassageStand,Owner,R::RootIndex<true>>
{
    R::Habitat Refine(double,double,R::Habitat h) const {return h;}
};
struct Stats
{
    int Trees=0,Physical=0,Herbs=0,Maple=0,Birch=0,Young=0;
    int Floor=0,Meadow=0,Wet=0;
    void Add(const R::Tree& p)
    {
        ++Trees;
        Physical+=int(p.Intent==R::Collision::ExistingProxy);
        Maple+=int(p.Form==202 || p.Form==203);
        Birch+=int(p.Form==302);
        Young+=int(p.Form==201 || p.Form==301);
    }
    void Add(const Plant& h)
    {
        ++Herbs;
        Floor+=int(h.Kind<=Herb::Sapling);
        Meadow+=int(h.Kind>=Herb::Yarrow && h.Kind<=Herb::Fescue);
        Wet+=int(h.Kind==Herb::Sedge || h.Kind==Herb::Reed);
    }
    void Print(const char* label) const
    {
        std::fprintf(stderr,"%s trees=%d proxies=%d maple=%d birch=%d saplings=%d herbs=%d floor=%d meadow=%d wet=%d\n",
            label,Trees,Physical,Maple,Birch,Young,Herbs,Floor,Meadow,Wet);
    }
};
// Independent of RootIndex, spatial hash and stock query cutoffs. Read
// every retained position, including points outside the proposed patch.
// Skip pairs only when their gap cannot reduce the minimum, capped at 5 m.
struct Screens
{
    double Floor=5.,Rock=5.,Shingle=5.,Fir=5.,Bank=5.;
    void Inspect(const PassageStand& s,const R::RegionalBatch& batch)
    {
        const double west=batch.Patch.X*48.,south=batch.Patch.Y*48.;
        const auto test=[&](double x,double y,double radius,double& gap){
            const double reach=radius+1.25+gap;
            if (x<west-reach || x>west+48.+reach || y<south-reach || y>south+48.+reach) return;
            for (const auto& p:batch.Trees()) gap=std::min(gap,std::hypot(x-p.X,y-p.Y)-radius-p.Root);
            for (const auto& h:batch.Plants()) gap=std::min(gap,std::hypot(x-h.X,y-h.Y)-radius-h.Space);
        };
        for (const auto& p:batch.Trees())
        {
            assert(p.Root>0. && p.Root<=1.25);
            Bank=std::min(Bank,s.BankDistance(p.X,p.Y)-4.35-p.Root);
        }
        for (const auto& h:batch.Plants())
        {
            assert(h.Space>0. && h.Space<=1.25);
            Bank=std::min(Bank,s.BankDistance(h.X,h.Y)-4.35-h.Space);
        }
        for (int k=5;k<31;++k)
        {
            if (k==21 || k==22) continue;
            for (const auto& t:s.Plants[k])
            {
                const auto p=t.GetLocation()*.01;
                test(p.X,p.Y,RetainedRadius(k,t.GetScale3D().GetAbs()),Floor);
            }
        }
        for (int i=0;i<int(s.Stones.size());++i)
        {
            const auto& p=s.Stones[i];
            test(p.X,p.Y,p.R,i<s.Boulders ? Rock : Shingle);
        }
        for (const auto& p:s.Trees) test(p.X,p.Y,.5,Fir);
        assert(Floor>=0. && Rock>=0. && Shingle>=0. && Fir>=0. && Bank>0.);
    }
};
struct Stored
{
    std::map<Key,R::Tree> Trees;
    std::map<Key,Plant> Herbs;
    std::array<HerbMix,16> Mix;
    std::array<R::Habitat,16> Sites;
    void Take(const R::RegionalBatch& batch)
    {
        int first=0,count=0;
        for (const auto& group:batch.Groups())
        {
            assert(group.First==first && group.Count>0);
            Key previous=0;
            for (const auto& p:batch.Trees().subspan(first,group.Count))
            {
                assert(p.Form==group.Form && previous<p.Id && Trees.emplace(p.Id,p).second);
                assert(R::Approach(p) && p.Id==R::TrunkId(p.I,p.J));
                assert(V::Owner(p.X)==batch.Patch.X && V::Owner(p.Y)==batch.Patch.Y);
                count+=int(p.Intent==R::Collision::ExistingProxy);
                previous=p.Id;
            }
            first+=group.Count;
        }
        assert(first==int(batch.Trees().size()) && count==batch.Physical);
        Mix=batch.HabitatMix;
        Sites=batch.Centers;
        std::array<std::array<int,SpeciesCount>,16> counts{};
        for (const auto& h:batch.Plants())
        {
            assert(Herbs.emplace(h.Id,h).second && Access(h.X,h.Y,h.Pad));
            assert(V::Owner(h.X)==batch.Patch.X && V::Owner(h.Y)==batch.Patch.Y);
            const int i=int(std::floor(h.X/12.))-4*batch.Patch.X,j=int(std::floor(h.Y/12.))-4*batch.Patch.Y;
            ++counts.at(4*j+i).at(int(h.Kind));
        }
        for (int n=0;n<16;++n)
        {
            assert(Mix[n].Revision==1 && Sites[n].Ground.Valid());
            for (int k=0;k<SpeciesCount;++k) assert(Mix[n].Counts[k]==counts[n][k]);
        }
    }
    void Check(const Stored& a) const
    {
        assert(Trees==a.Trees && Herbs==a.Herbs);
        for (int i=0;i<16;++i)
        {
            assert(Mix[i].Counts==a.Mix[i].Counts && Sites[i].Grove==a.Sites[i].Grove);
            assert(Sites[i].Ground.Patch.Canopy==a.Sites[i].Ground.Patch.Canopy);
        }
    }
    void Seam(const Stored& a) const
    {
        for (const auto& [id,p]:Trees)
        {
            for (const auto& [key,q]:a.Trees) if (&a!=this || id!=key)
                assert(id!=key && !R::Compete(p,q));
            for (const auto& [key,h]:a.Herbs) assert(std::hypot(p.X-h.X,p.Y-h.Y)>=p.Root+h.Space);
        }
        for (const auto& [id,h]:Herbs)
            for (const auto& [key,q]:a.Herbs) if (&a!=this || id!=key)
                assert(id!=key && !Overlap(h,q));
    }
};

// Exercise the live API, including tombstones and rejection paths, on
// the real Uplands (-1,-1) footprint. No second placement authority.
template<class Verify>
void Retention(const R::RegionalGrant& grant,const V::World& w,PassageStand& s,const Section& p,
               const Stored& accepted,const Verify& check)
{
    assert(!accepted.Trees.empty() && !accepted.Herbs.empty());
    const auto physical=std::find_if(accepted.Trees.begin(),accepted.Trees.end(),[](const auto& row){
        return row.second.Intent==R::Collision::ExistingProxy;
    });
    assert(physical!=accepted.Trees.end());
    for (const auto cut:{physical->first,accepted.Herbs.begin()->first})
    {
        auto edited=grant;
        ++edited.Base.Edits;
        ++edited.FootprintRevision;
        Owner current{edited.Base,cut};
        auto trial=std::make_unique<R::ConnectedPlan>();
        const auto verify=[&](const R::Ticket& t,const auto& row){
            assert(current.Current(t));
            return R::Check(row,[&](double x,double y)->std::optional<R::Contact>{return s.Sample(x,y,1.);});
        };
        for (int n=0;n<4000 && trial->State()!=R::Phase::Ready && trial->State()!=R::Phase::Fallback;++n)
            trial->Advance(edited,p,w,s,current,verify);
        const auto* result=trial->Resolve(edited,p,s,current);
        assert(result && !trial->Resolve(grant,p,s,current));
        Stored held;
        held.Take(*result);
        Stored expected=accepted;
        assert(expected.Trees.erase(cut)+expected.Herbs.erase(cut)==1);
        assert(held.Trees==expected.Trees && held.Herbs==expected.Herbs);
    }
    for (int mode=0;mode<9;++mode)
    {
        auto trial=std::make_unique<R::ConnectedPlan>();
        auto live=grant;
        auto section=p;
        Owner current{live.Base};
        int calls=0;
        const auto validate=[&](const R::Ticket& ticket,const auto& row){
            ++calls;
            if (mode==0 && calls==3) return R::Admission::Wet;
            if (mode==1 && calls==3) return R::Admission::Missing;
            return check(ticket,row);
        };
        for (int n=0;n<4000 && trial->State()!=R::Phase::Ready && trial->State()!=R::Phase::Fallback;++n)
        {
            if (n==1)
            {
                if (mode==2) ++live.BuildToken;
                if (mode==3) current.Missing=true;
                if (mode==4) ++section.Digest;
                if (mode==5) live.CompleteStock=false;
                if (mode==6) s.Plants[24].push_back(s.Plants[24].front());
                if (mode==7) live.NoOtherLayers=false;
                if (mode==8) ++live.FootprintRevision;
            }
            trial->Advance(live,section,w,s,current,validate);
        }
        if (mode==6) s.Plants[24].pop_back();
        assert(trial->State()==R::Phase::Fallback && !trial->Resolve(grant,p,s,current));
        if (mode<2) assert(calls==3 && trial->Failure()==R::Hold::Live &&
            trial->ContactFailure()==(mode ? R::Admission::Missing : R::Admission::Wet));
    }
}

template<class Grant>
void Run(const V::World& w)
{
    using Job=R::ConnectedDetail::Work<Grant>;
    const unsigned seed=w.Field.Seed;
    const bool upland=w.Producer==V::Uplands::Producer;
    PassageStand s(w,TerrainCheck{});
    const R::Ticket base{{11,9,2,seed},w.Digest,1,1,1,upland ? R::ConnectedRevision : R::Revision,
        w.Producer,R::Palette::Expanded,{w.Field,8,0,0,1,1}};
    Grant grant{};
    static_cast<R::RegionalGrant&>(grant)={base,9,16,true,true,true};
    assert(grant.Valid() && static_cast<const R::RegionalGrant&>(grant).Valid()==upland);
    std::fprintf(stderr,"input=%u digest=%08x fir=%zu rocks=%d shingle=%zu course=%d/%d flow=%zu\n",
        seed,w.Digest,s.Trees.size(),s.Boulders,s.Stones.size()-s.Boulders,s.Course.Num(),s.River.Count,s.Obstacles.size());
    Owner owner{base};
    const auto verify=[&](const R::Ticket& t,const auto& p){
        assert(owner.Current(t));
        return R::Check(p,[&](double x,double y)->std::optional<R::Contact>{
            auto q=s.Sample(x,y,1.);
            if (q.Z<1.2) return {};
            return q;
        });
    };
    std::vector<Section> sections;
    for (int y=-6;y<=5;++y)
    for (int x=-3;x<=2;++x)
        if ((y>=-2 && y<=2) || (x>=1 && x<=2)) sections.push_back({seed,w.Digest,w.Producer,8,x,y,4});
    const Section first{seed,w.Digest,w.Producer,8,-1,-1,4};
    auto live=std::make_unique<R::ConnectedPlan>();
    R::RegionalGrant denied=grant;
    if (upland) denied.Fresh=false;
    assert(live->Advance(denied,first,w,s,owner,verify)==R::Phase::Fallback && live->Failure()==R::Hold::Input);
    auto stock=std::make_unique<R::RootIndex<true>>();
    Status status=Status::Pending;
    for (int i=0;i<128 && status==Status::Pending;++i) status=stock->Advance(s);
    assert(status==Status::Ready && stock->Stable(s) && stock->Count()>10000);
    const Original original{{s,*stock,owner}};
    auto plan=std::make_unique<R::Plan>();
    auto cache=std::make_unique<R::PatchSlots>();
    Stats before,after;
    std::map<std::pair<int,int>,Stored> saved;
    std::map<std::string_view,int> crowns;
    std::vector<double> quantum;
    double total=0.;
    RouteGaps gaps;
    Screens screens;
    Stats approach;
    int changedTrees=0,changedHerbs=0,matched=0;
    std::puts("Digest,Id,Form,I,J,X,Y,Z,Yaw,Scale,Root,Crown");
    for (bool reverse:{false,true})
    {
        auto job=std::make_unique<Job>(reverse);
        if (reverse) std::reverse(sections.begin(),sections.end());
        for (auto section:sections)
        {
            if (reverse) section.SpacingM=1;
            if (job->State()==R::Phase::Ready) assert(job->Next(section));
            for (int step=0;step<4000 && job->State()!=R::Phase::Ready && job->State()!=R::Phase::Fallback;++step)
            {
                assert(!job->Resolve(grant,section,s,owner));
                const auto start=Clock::now();
                job->Advance(grant,section,w,s,owner,verify);
                if (!reverse)
                {
                    const double dt=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
                    quantum.push_back(dt);
                    total+=dt;
                }
            }
            const auto* b=job->Resolve(grant,section,s,owner);
            if (!b) std::fprintf(stderr,"failed patch %d,%d hold %d contact %d\n",section.X,section.Y,
                int(job->Failure()),int(job->ContactFailure()));
            assert(b && job->CompletedTiles()==16 && job->Indexed()==stock->Count());
            auto stale=grant;
            ++stale.FootprintRevision;
            assert(!job->Resolve(stale,section,s,owner));
            Stored rows;
            rows.Take(*b);
            const std::pair key{section.X,section.Y};
            assert(!job->Next(section));
            if (reverse) {rows.Check(saved.at(key));continue;}
            if (upland) screens.Inspect(s,*b);
            const bool opening=section.X>=0 && section.X<3 && section.Y>=-1 && section.Y<=0;
            int kept=0,flowers=0;
            for (int slot=0;slot<16;++slot)
            {
                const auto t=R::PatchTile(base,section,slot);
                assert(t);
                plan->Reset();
                for (int i=0;i<20;++i)
                    assert(plan->Advance(*t,w,original,cache.get())==(i==19 ? Status::Ready : Status::Pending));
                const auto* prior=plan->Resolve(*t,original);
                assert(prior);
                for (const auto& p:prior->Trees())
                {
                    if (!opening) before.Add(p);
                    if (rows.Trees.contains(p.Id) && rows.Trees.at(p.Id)==p) ++kept;
                    else {assert(!opening);++changedTrees;}
                }
                for (const auto& h:prior->Layer.Plants())
                {
                    if (!opening) before.Add(h);
                    if (rows.Herbs.contains(h.Id) && rows.Herbs.at(h.Id)==h) ++flowers;
                    else {assert(!opening);++changedHerbs;}
                }
            }
            if (opening)
            {
                assert(kept==int(rows.Trees.size()) && flowers==int(rows.Herbs.size()));
                ++matched;
            }
            std::set<std::pair<unsigned,unsigned>> groups;
            for (const auto& [id,p]:rows.Trees)
            {
                if (!opening) after.Add(p);
                else approach.Add(p);
                if (p.Intent==R::Collision::ExistingProxy)
                {
                    const auto body=R::ArrivalDetail::Body(p);
                    gaps.Add(body.X,body.Y,body.Radius);
                }
                const auto* variation=R::LibraryTree::CrownFor(p.Form,p.Id);
                if (!opening && variation) ++crowns[variation->Name];
                groups.emplace(p.Form,variation ? variation->Slot : 0u);
                std::printf("%08x,%016llx,%u,%d,%d,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g\n",
                    w.Digest,p.Id,p.Form,p.I,p.J,p.X,p.Y,p.Z,p.Yaw,p.Scale,p.Root,p.Crown);
            }
            for (const auto& [id,h]:rows.Herbs) (opening ? approach : after).Add(h);
            if (opening || section==first || (section.X==1 && section.Y==-2) || (section.X==2 && std::abs(section.Y)>=5))
                std::fprintf(stderr,"patch=%d,%d trees=%zu physical=%d herbs=%zu groups=%zu variants=%zu\n",
                    section.X,section.Y,rows.Trees.size(),b->Physical,rows.Herbs.size(),b->Groups().size(),groups.size());
            saved.emplace(key,std::move(rows));
        }
        if (!reverse)
        {
            std::sort(quantum.begin(),quantum.end());
            std::fprintf(stderr,"seed=%u patches=%zu stock=%d bytes=%zu quanta=%zu total_ms=%.3f p99_us=%.2f max_us=%.2f\n",
                seed,sections.size(),job->Indexed(),job->Bytes(),quantum.size(),total*.001,
                quantum[(quantum.size()*99-1)/100],quantum.back());
        }
    }
    for (const auto& [key,rows]:saved)
        for (const auto& [other,adjacent]:saved)
            if (std::abs(key.first-other.first)<=1 && std::abs(key.second-other.second)<=1) rows.Seam(adjacent);
    assert(matched==6 && changedTrees>0 && changedHerbs>0);
    if (upland)
    {
        Retention(grant,w,s,first,saved.at({-1,-1}),verify);
        assert(gaps.Starts>0. && gaps.Road>0. && gaps.Turn>0. && gaps.Lateral>0.);
        gaps.Print("route");
        std::fprintf(stderr,"min_gaps_m floor=%.8f rock=%.8f shingle=%.8f fir=%.8f bank=%.8f\n",
            screens.Floor,screens.Rock,screens.Shingle,screens.Fir,screens.Bank);
        const int expectedTrees=seed==205 ? 320 : seed==207 ? 167 : 216;
        assert(approach.Trees+after.Trees==expectedTrees);
    }
    approach.Print("opening");
    before.Print("original");
    after.Print("regional");
    std::fprintf(stderr,"changed_old_rows trees=%d herbs=%d ",changedTrees,changedHerbs);
    for (auto [name,n]:crowns) std::fprintf(stderr,"%s=%d ",name.data(),n);
    std::fprintf(stderr,"\n");
}

int main(int argc,char** argv)
{
    if (argc!=2) return 1;
    const std::string_view arg(argv[1]);
    for (const unsigned seed:{1166u,31u,109u,205u,207u,222u})
        if (std::to_string(seed)==arg)
        {
            const Coast::Field field{seed,512.,84.};
            if (seed>=205 && seed<=222) Run<R::RegionalGrant>(V::Uplands::Generate(field));
            else Run<StudyGrant>(V::GenerateCove(field));
            return 0;
        }
    return 1;
}
