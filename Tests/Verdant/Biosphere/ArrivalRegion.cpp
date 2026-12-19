// Offline only. Never publish this diagnostic roster as an authority grant.
#if !defined(_MSC_VER) || defined(NDEBUG)
#error Use x64 MSVC with assertions and /fp:precise
#endif
#include "RegionStock.h"
#include "RegionChecks.h"
#include "Verdant/Arbor/Broadleaf.h"
#include <memory>
#include <ranges>
#include <string>

using XY=std::pair<int,int>;
using Patch=V::PatchKey;

static bool Opening(XY p)
{
    return p.first>=0 && p.first<3 && p.second>=-1 && p.second<1;
}
static bool Arrival(XY p)
{
    return p.first>=-1 && p.first<3 && p.second>=-2 && p.second<2;
}

struct Cost
{
    std::vector<double> Quanta;
    std::array<double,5> Stages{};
    int Visits=0;
    double Peak=0.,Total=0.;
    void Print(const char* name,std::size_t bytes)
    {
        auto a=Quanta;
        std::sort(a.begin(),a.end());
        assert(!a.empty());
        std::fprintf(stderr,"%s bytes=%zu visits=%d steps=%zu ms=%.4f max_visit=%.4f p99_us=%.3f max_us=%.3f"
            " index=%.4f grow=%.4f trees=%.4f herbs=%.4f group=%.4f\n",
            name,bytes,Visits,a.size(),Total,Peak,1000.*a[(a.size()*99-1)/100],1000.*a.back(),
            Stages[0],Stages[1],Stages[2],Stages[3],Stages[4]);
    }
    template<class Job,class Tick>
    void Measure(Job& job,const Tick& tick)
    {
        // Cooperative slice, not a bound on the cost of one live query.
        for (int n=0;n<8000 && job.State()<R::Phase::Ready;)
        {
            const auto start=Clock::now();
            for (int i=0;i<64 && job.State()<R::Phase::Ready && ElapsedMs(start)<.85;++i)
            {
                const auto step=job.State();
                const auto t=Clock::now();
                tick();
                const auto dt=ElapsedMs(t);
                Stages.at(int(step))+=dt;
                Quanta.push_back(dt);
                ++n;
            }
            const double dt=ElapsedMs(start);
            Peak=std::max(Peak,dt);
            Total+=dt;
            ++Visits;
        }
        assert(job.State()>=R::Phase::Ready);
    }
};

struct Draw
{
    std::map<std::pair<unsigned,unsigned>,int> Families;
    int Max=0;
    std::array<unsigned,4> Tris{};
    explicit Draw(const R::RegionalBatch& rows,bool variants)
    {
        for (const auto& p:rows.Trees())
        {
            const auto* mesh=R::LibraryTree::MeshFor(p.Form);
            assert(mesh);
            const auto* crown=variants ? R::LibraryTree::CrownFor(p.Form,p.Id) : nullptr;
            Max=std::max(Max,++Families[{p.Form,crown ? crown->Slot : 0u}]);
            for (int i=0;i<4;++i) Tris[i]+=crown ? crown->Triangles[i] : mesh->Triangles[i];
        }
    }
    void Print(const char* name) const
    {
        std::fprintf(stderr,"%s families=%zu largest=%d triangles=%u/%u/%u/%u\n",
            name,Families.size(),Max,Tris[0],Tris[1],Tris[2],Tris[3]);
    }
};

// Copy only accepted proposals, never the opening into the extension.
// Keep a buffer of grouped rows and a separate footprint for each tile.
struct Roster
{
    R::RegionalBatch Rows;
    int LocalGroups=0;
    std::size_t Bytes() const
    {
        return sizeof(*this)+Rows.Stems.capacity()*sizeof(R::Tree)+Rows.Herbs.capacity()*sizeof(Plant);
    }
    void Add(const R::RegionalBatch& b)
    {
        LocalGroups+=int(b.Groups().size());
        Rows.Physical+=b.Physical;
        Rows.Stems.insert(Rows.Stems.end(),b.Stems.begin(),b.Stems.end());
        Rows.Herbs.insert(Rows.Herbs.end(),b.Herbs.begin(),b.Herbs.end());
    }
    void Finish()
    {
        std::ranges::sort(Rows.Stems,{},[](const auto& p){return std::pair{p.Form,p.Id};});
        std::ranges::sort(Rows.Herbs,{},[](const auto& h){return std::pair{h.Kind,h.Id};});
        Rows.Used=0;
        for (int n=0;n<int(Rows.Stems.size());++n)
        {
            const auto form=Rows.Stems[n].Form;
            if (!n || Rows.Stems[n-1].Form!=form)
                Rows.Families.at(Rows.Used++)={form,n,0};
            ++Rows.Families.at(Rows.Used-1).Count;
        }
    }
    void Print(const char* name) const
    {
        const R::PilotProof proof(Rows);
        std::fprintf(stderr,"%s trees=%zu proxies=%d herbs=%zu per_patch_groups=%d bytes=%zu"
            " ids=%016llx trunks=%016llx full=%016llx\n",name,Rows.Stems.size(),Rows.Physical,
            Rows.Herbs.size(),LocalGroups,Bytes(),proof.Ids,proof.Trunks,proof.Full);
        Draw(Rows,false).Print("parent");
        Draw(Rows,true).Print("with_a4");
    }
    // Existing writer cap is per plant family and includes all retained
    // rows, not just the stock points intersecting this region.
    bool Fits(const RegionStock& s) const
    {
        std::array<int,SpeciesCount> counts{};
        for (int k=0;k<SpeciesCount;++k) counts[k]=s.Plants[k+5].Num();
        for (const auto& h:Rows.Herbs) ++counts.at(int(h.Kind));
        std::fprintf(stderr,"occupied");
        for (int n:counts) std::fprintf(stderr," %d",n);
        std::fprintf(stderr,"\n");
        return std::ranges::max(counts)<=8192;
    }
};

// Offline comparison only. A receipt is not authority. In particular an
// empty 207 (2,-2) still has sixteen resolved habitat tiles and must be
// explicitly present before a complete region can be considered.
struct Extension
{
    unsigned Digest;
    int Trees,Bodies,Herbs,Groups;
    Key Ids,Trunks,Full;
};
constexpr Extension Expected[]={
    {0x1d843395,68,49,1866,6,0x384b37b821d9e54eull,0x0e3a0b14b0a317d3ull,0x3dab8d86b454ddb7ull},
    {0xbf9257ba,26,22,1179,6,0x2b657cfbb459d1beull,0x1b29e484f1ece578ull,0x52ba0822b9513cf7ull},
    {0x88e632a1,40,37,1511,5,0xae3bbaabf4a5f0e2ull,0x06697e157cf3ea4bull,0x48ecaf2889c4ababull}
};
constexpr XY Added[]={{-1,-2},{0,-2},{1,-2},{2,-2},{-1,-1},{-1,0},{-1,1},{0,1},{1,1},{2,1}};
struct Staging
{
    const R::RegionalGrant Frozen;
    const Extension& Ref;
    Roster Extra;
    std::array<bool,10> Seen{};
    std::array<std::array<HerbMix,16>,10> Habitat{};
    explicit Staging(const R::RegionalGrant& g,const Extension& ref):Frozen(g),Ref(ref)
    {
        assert(g.Valid() && g.Base.Terrain==Ref.Digest);
        Extra.Rows.Stems.reserve(Ref.Trees);
        Extra.Rows.Herbs.reserve(Ref.Herbs);
    }
    bool Accept(const R::RegionalGrant& now,const R::RegionalBatch& b)
    {
        const auto& p=b.Patch;
        const XY xy{p.X,p.Y};
        const auto i=std::size_t(std::ranges::find(Added,xy)-std::begin(Added));
        if (now!=Frozen || b.Input!=now.Base || !R::PatchTile(b.Input,p,0) ||
            i==std::size(Added) || Seen[i] ||
            Extra.Rows.Stems.size()+b.Trees().size()>std::size_t(Ref.Trees) ||
            Extra.Rows.Herbs.size()+b.Plants().size()>std::size_t(Ref.Herbs)) return false;
        Seen[i]=true;
        Extra.Add(b);
        Habitat[i]=b.HabitatMix;
        return true;
    }
    bool Matches(const R::RegionalGrant& now,const R::PilotBatch* live) const
    {
        if (!now.Valid() || now!=Frozen || !live || std::ranges::find(Seen,false)!=Seen.end()) return false;
        auto ticket=now.Base;
        ticket.Rules=R::Revision;
        if (live->Input!=ticket) return false;
        const auto& rows=Extra.Rows;
        if (rows.Physical!=Ref.Bodies || int(rows.Stems.size())!=Ref.Trees ||
            int(rows.Herbs.size())!=Ref.Herbs || rows.Used!=Ref.Groups) return false;
        for (const auto& patch:Habitat)
            for (const auto& h:patch) if (h.Revision!=1) return false;
        const R::PilotProof proof(rows);
        return proof.Ids==Ref.Ids && proof.Trunks==Ref.Trunks && proof.Full==Ref.Full;
    }
};

static void SameOpening(const R::PilotBatch& original,const R::RegionalBatch& b)
{
    const auto x=b.Patch.X,y=b.Patch.Y;
    assert(Opening({x,y}));
    const auto owns=[&](const auto& p){return V::Owner(p.X)==x && V::Owner(p.Y)==y;};
    assert(std::ranges::equal(original.Trees() | std::views::filter(owns),b.Trees()));
    assert(std::ranges::equal(original.Plants() | std::views::filter(owns),b.Plants()));
    for (int slot=0;slot<16;++slot)
    {
        const auto& prior=original.HabitatMix[(x*2+y+1)*16+slot];
        assert(prior.Revision==1 && prior.Counts==b.HabitatMix[slot].Counts);
    }
}

struct Routes:RouteGaps
{
    double Southwest=1.e6;
    void Disk(double x,double y,double r)
    {
        Add(x,y,r);
        const double q=std::clamp((x+y)*.5,-24./std::sqrt(2.),0.);
        Southwest=std::min(Southwest,std::hypot(x-q,y-q)-(.44+r));
    }
    void Report(const char* name) const
    {
        Print(name);
        std::fprintf(stderr,"southwest_24m=%.6f\n",Southwest);
    }
};

static void Corridors(const RegionStock& s,const Roster& original,const Roster& extra)
{
    Routes stock,main,delta;
    for (const auto& p:s.Trees)
    {
        const double tilt=std::abs(std::sin(p.Roll*std::numbers::pi/180.));
        stock.Disk(p.X,p.Y,std::hypot(.04*p.SX,.02*p.SY)+4.165*p.SZ*tilt+.16*std::max({p.SX,p.SY,p.SZ}));
    }
    for (int i=0;i<s.Boulders;++i)
    {
        const auto& p=s.Stones[i];
        stock.Disk(p.X,p.Y,p.R);
    }
    stock.Report("retained");
    std::vector<R::ArrivalCapsule> bodies;
    double between=1.e6;
    for (const auto* block:{&original,&extra})
    {
        auto& gaps=block==&original ? main : delta;
        for (const auto& p:block->Rows.Trees()) if (p.Intent==R::Collision::ExistingProxy)
        {
            const auto body=R::ArrivalDetail::Body(p);
            assert(R::ArrivalDetail::Valid(body));
            gaps.Disk(body.X,body.Y,body.Radius);
            for (const auto& q:bodies) between=std::min(between,R::ArrivalDetail::Gap(body,q));
            bodies.push_back(body);
        }
        assert(gaps.Starts>0. && gaps.Road>0. && gaps.Turn>0. && gaps.Lateral>0.);
    }
    main.Report("opening");
    delta.Report("extra");
    assert(between>0. && int(bodies.size())==original.Rows.Physical+extra.Rows.Physical);
    std::fprintf(stderr,"nearest_new_capsules=%.6f\n",between);
}

static void Record(unsigned seed,const R::RegionalBatch& b)
{
    const XY pos{b.Patch.X,b.Patch.Y};
    const R::PilotProof proof(b);
    const Draw parent(b,false),a4(b,true);
    Routes gaps;
    int maple=0,birch=0,young=0,wet=0;
    for (const auto& p:b.Trees())
    {
        maple+=int(p.Form==202 || p.Form==203);
        birch+=int(p.Form==302);
        young+=int(p.Form==201 || p.Form==301);
        if (p.Intent==R::Collision::ExistingProxy)
        {
            const auto q=R::ArrivalDetail::Body(p);
            gaps.Disk(q.X,q.Y,q.Radius);
        }
    }
    for (const auto& h:b.Plants()) wet+=int(h.Kind==Herb::Sedge || h.Kind==Herb::Reed);
    const char* area=Opening(pos) ? "opening" : Arrival(pos) ? "extra" : "survey";
    std::printf("%u,%08x,%d,%d,%s,%zu,%d,%d,%d,%d,%zu,%d,%zu,%zu,%d,%u,%u,%u,%u,",
        seed,b.Patch.Digest,pos.first,pos.second,area,b.Stems.size(),b.Physical,maple,birch,young,
        b.Herbs.size(),wet,parent.Families.size(),a4.Families.size(),parent.Max,
        parent.Tris[0],parent.Tris[1],parent.Tris[2],parent.Tris[3]);
    if (b.Physical) std::printf("%.4f",std::min({gaps.Road,gaps.Turn,gaps.Lateral}));
    std::printf(",%016llx,%016llx,%016llx\n",proof.Ids,proof.Trunks,proof.Full);
}

static void Poses(const Roster& roster,const char* region,unsigned digest,FILE* out)
{
    for (const auto& p:roster.Rows.Trees())
        std::fprintf(out,"%08x,%016llx,%u,%d,%d,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%s\n",
            digest,p.Id,p.Form,p.I,p.J,p.X,p.Y,p.Z,p.Yaw,p.Scale,p.Root,p.Crown,region);
}

static void Run(const V::World& w,FILE* out)
{
    const auto seed=w.Field.Seed;
    PassageStand::EarlyRows prefix;
    const RegionStock s(w,prefix);
    int uploaded=0,held=0;
    for (int k=0;k<31;++k)
    {
        uploaded+=prefix[k].Num();
        held+=s.Plants[k].Num();
    }
    std::fprintf(stderr,"seed=%u terrain=%08x firs=%zu rocks=%d+%zu uploaded=%d held=%d"
        " frozen_ms=%.4f extra_index_bytes=%zu\n",seed,w.Digest,s.Trees.size(),s.Boulders,
        s.Stones.size()-s.Boulders,uploaded,held,s.BuildMs,s.ExtraBytes());
    assert(PrefixMatches(s,prefix));
    std::swap(prefix[16][0],prefix[16][1]);
    assert(!PrefixMatches(s,prefix));
    std::swap(prefix[16][0],prefix[16][1]);
    prefix[16].push_back(prefix[16][0]);
    assert(!PrefixMatches(s,prefix));
    prefix[16].pop_back();
    prefix[6][1].Scale.X+=.01;
    assert(!PrefixMatches(s,prefix));
    prefix[6][1]=s.Plants[6][1];
    prefix[6].pop_back();
    assert(!PrefixMatches(s,prefix));

    prefix[6].push_back(s.Plants[6][prefix[6].size()]);
    assert(PrefixMatches(s,prefix));
    const R::Ticket input{{7,1,5,seed},w.Digest,1,1,1,R::Revision,w.Producer,
        R::Palette::Expanded,{w.Field,8,0,0,1,1}};
    const Owner original{input};
    bool dry=false;
    const auto verify=[&](const R::Ticket&,const auto& row){
        return R::Check(row,[&](double x,double y)->std::optional<R::Contact>{
            const auto c=s.Sample(x,y,dry ? 0. : 1.);
            if (c.Z<1.2) return {};
            return c;
        });
    };
    const auto pilot=std::make_unique<R::Pilot>();
    Cost base;
    base.Measure(*pilot,[&]{pilot->Advance(input,w,s,original,verify);});
    const auto* signedRows=pilot->Resolve(input,s,original);
    const Review::Permission frozen{input,7,1,true,true,true};
    assert(Review::Inspect(frozen,frozen,w,input.World,signedRows,pilot->Indexed(),s,
        int(s.Trees.size()),s.Boulders,int(s.Stones.size())-s.Boulders));
    base.Print("opening",pilot->Bytes());

    auto t=input;
    t.Rules=R::ConnectedRevision;
    const Owner owner{t};
    const R::RegionalGrant grant{t,frozen.Build,frozen.Footprints,true,true,true};
    const auto section=[&](XY p,int spacing){
        return Patch{seed,w.Digest,w.Producer,8,p.first,p.second,spacing};
    };
    std::vector<XY> region,survey;
    // Stage the ten additions first. The six original patches are a
    // separate verification, never needed twice by the eventual writer.
    for (int pass=0;pass<3;++pass)
    for (int y=-V::Limit;y<V::Limit;++y)
    for (int x=-V::Limit;x<V::Limit;++x)
    {
        const XY p{x,y};
        if ((Opening(p) ? 1 : Arrival(p) ? 0 : 2)!=pass) continue;
        const auto a=section(p,4);
        const auto supported=[&](int n){
            const auto tile=R::PatchTile(t,a,n);
            return tile && R::InsideContactWindow(*tile);
        };
        if (supported(0) && supported(15)) (Arrival(p) ? region : survey).push_back(p);
    }
    assert(region.size()==16 && survey.size()==308);
    std::map<XY,Stored> saved;
    std::set<Key> roots;
    Screens check;
    Roster opening,combined,total;
    const auto ref=std::ranges::find(Expected,w.Digest,&Extension::Digest);
    assert(ref!=std::end(Expected));
    Staging stage(grant,*ref);
    auto& extra=stage.Extra;
    double copyMs=0.,finalizeMs=0.;
    int restarts=0;
    std::puts("Seed,Digest,X,Y,Area,Trees,Bodies,Maple,Birch,Young,Herbs,Wet,Groups,A4Groups,Largest,"
        "L0,L1,L2,L3,RoadMinM,Ids,Trunks,Full");
    for (bool reverse:{false,true})
    {
        dry=reverse;
        auto job=std::make_unique<R::ConnectedPlan>(reverse);
        auto order=region;
        if (reverse) std::reverse(order.begin(),order.end());
        else order.insert(order.end(),survey.begin(),survey.end());
        Staging reversed(grant,*ref);
        auto& current=reverse ? reversed : stage;
        Cost add,control,wide;
        add.Quanta.reserve(16384);
        control.Quanta.reserve(8192);
        for (const auto& pos:order)
        {
            const auto part=section(pos,reverse ? 1 : 4);
            auto& cost=Opening(pos) ? control : Arrival(pos) ? add : wide;
            if (job->State()==R::Phase::Ready) assert(job->Next(part));
            const auto advance=[&]{job->Advance(grant,part,w,s,owner,verify);};
            assert(!job->Resolve(grant,part,s,owner));
            cost.Measure(*job,advance);
            if (job->Failure()==R::Hold::Capacity && !Arrival(pos))
            {
                // A whole-island one-shot append is now disqualified.
                // Continue independent measurements on the same frozen
                // inventory, never a fresh capacity allowance for play.
                ++restarts;
                std::fprintf(stderr,"survey_only_capacity_stop=%d,%d\n",pos.first,pos.second);
                job=std::make_unique<R::ConnectedPlan>();
                cost.Measure(*job,advance);
            }
            const auto* b=job->Resolve(grant,part,s,owner);
            if (!b) std::fprintf(stderr,"failed=%d,%d hold=%d contact=%d\n",part.X,part.Y,
                int(job->Failure()),int(job->ContactFailure()));
            assert(b && job->CompletedTiles()==16 && job->Indexed()==held && !job->Next(part));
            auto stale=grant;
            ++stale.FootprintRevision;
            assert(!job->Resolve(stale,part,s,owner));
            Stored rows;
            rows.Take(*b);
            if (Opening(pos))
            {
                SameOpening(*signedRows,*b);
                assert(!current.Accept(grant,*b));
                if (!reverse) opening.Add(*b);
            }
            else if (Arrival(pos))
            {
                assert(!current.Accept(stale,*b));
                const auto start=Clock::now();
                assert(current.Accept(grant,*b));
                if (!reverse) copyMs+=ElapsedMs(start);
                assert(!current.Accept(grant,*b));
                if (std::ranges::find(current.Seen,false)!=current.Seen.end())
                    assert(!current.Matches(grant,signedRows));
                else
                {
                    const auto begin=Clock::now();
                    current.Extra.Finish();
                    const auto* live=pilot->Resolve(input,s,original);
                    assert(Review::Inspect(frozen,frozen,w,input.World,live,pilot->Indexed(),s,
                        int(s.Trees.size()),s.Boulders,int(s.Stones.size())-s.Boulders));
                    assert(PrefixMatches(s,prefix) && current.Matches(grant,live));
                    if (!reverse) finalizeMs=ElapsedMs(begin);
                    assert(!current.Matches(stale,live) && !current.Matches(grant,nullptr));
                    auto rebuilt=grant;
                    ++rebuilt.BuildToken;
                    assert(!current.Matches(rebuilt,live));
                    current.Seen[3]=false; // Includes the truly empty patch on 207.
                    assert(!current.Matches(grant,live));
                    current.Seen[3]=true;
                    auto& first=current.Extra.Rows.Stems.front();
                    const auto z=first.Z;
                    first.Z+=.01;
                    assert(!current.Matches(grant,live));
                    first.Z=z;
                    assert(current.Matches(grant,live));
                }
            }
            if (reverse) {rows.Check(saved.at(pos));continue;}
            if (Arrival(pos)) combined.Add(*b);
            for (const auto& p:b->Trees()) assert(roots.insert(p.Id).second);
            for (const auto& h:b->Plants()) assert(roots.insert(h.Id).second);
            total.Add(*b);
            check.Inspect(s,*b);
            Record(seed,*b);
            saved.emplace(pos,std::move(rows));
        }
        if (!reverse)
        {
            add.Print("extra",job->Bytes());
            control.Print("recheck",job->Bytes());
            wide.Print("survey",job->Bytes());
        }
    }
    assert(stage.Matches(grant,signedRows));
    std::fprintf(stderr,"copy_ms=%.4f final_sort_verify_ms=%.4f staged_bytes=%zu\n",
        copyMs,finalizeMs,sizeof(Staging)-sizeof(Roster)+extra.Bytes());
    opening.Finish();
    assert(std::ranges::equal(signedRows->Trees(),opening.Rows.Trees()));
    assert(std::ranges::equal(signedRows->Plants(),opening.Rows.Plants()));
    combined.Finish();
    total.Finish();
    opening.Print("opening");
    extra.Print("extra");
    combined.Print("arrival");
    assert(combined.Fits(s));
    const Draw parents(extra.Rows,false),crowns(extra.Rows,true);
    assert(extra.Rows.Physical<=62 && parents.Max<=32 && crowns.Max<=32 &&
        parents.Families.size()<=16 && crowns.Families.size()<=16);
    total.Print("survey_including_arrival");
    const bool fits=total.Fits(s);
    assert(fits==(restarts==0));
    std::fprintf(stderr,"all_fit=%d reindexes=%d\n",int(fits),restarts);
    Corridors(s,opening,extra);
    assert(saved.size()==324);
    int empty=0,wood=0,edges=0;
    for (const auto& [pos,rows]:saved)
    {
        empty+=int(rows.Trees.empty() && rows.Herbs.empty());
        wood+=int(!rows.Trees.empty());
        for (int j=pos.second-1;j<=pos.second+1;++j)
        for (int i=pos.first-1;i<=pos.first+1;++i)
        {
            const auto it=saved.find({i,j});
            if (it==saved.end()) continue;
            rows.Seam(it->second);
            ++edges;
        }
    }
    std::fprintf(stderr,"checked=%zu empty=%d wooded=%d directed_pairs=%d gaps=%.8f/%.8f/%.8f/%.8f/%.8f\n",
        saved.size(),empty,wood,edges,check.Floor,check.Rock,check.Shingle,check.Fir,check.Bank);
    std::fprintf(out,"Digest,Id,Form,I,J,X,Y,Z,Yaw,Scale,Root,Crown,Area\n");
    Poses(opening,"opening",w.Digest,out);
    Poses(extra,"extra",w.Digest,out);
}

int main(int argc,char** argv)
{
    if (argc!=3) return 1;
    for (const auto seed:{205u,207u,222u}) if (std::to_string(seed)==argv[1])
    {
        FILE* out=nullptr;
        if (fopen_s(&out,argv[2],"w")) return 2;
        Run(V::Uplands::Generate({seed,512.,84.}),out);
        return std::fclose(out);
    }
    return 1;
}
