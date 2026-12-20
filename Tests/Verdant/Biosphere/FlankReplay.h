#pragma once
#if !defined(V3_COLONIES) || !defined(V3_OPTICS)
#error V3_FLANK requires V3_COLONIES and V3_OPTICS to include displaced plants
#endif
#if defined(V3_RISE) && !defined(V3_SPREAD)
#error V3_RISE needs its matched V3_SPREAD comparison
#endif
#include "FlankSurvey.h"
#include "ThicketSurvey.h"
#include "Verdant/Arbor/TreeGeometry.h"
#ifdef V3_BRANCHES
#include "Verdant/Biosphere/ProvinceModelMesh.h"
#endif

// One potential-only paired control on already generated ground. This
// fixture has an explicitly empty event ledger and no gameplay authority.
namespace FlankSurvey
{
namespace S=ForestSurvey;
namespace M=Verdant::Arbor::TreeModel;
#ifdef V3_BRANCHES
namespace Selected=T::MixedModels;
#ifdef V3_TRIO
inline constexpr auto Palette=Selected::Palette::Trio;
inline constexpr std::uint64_t Format=0x56334136334c3101ull;
#else
inline constexpr auto Palette=Selected::Palette::Pair;
inline constexpr std::uint64_t Format=0x56334135364c3101ull;
#endif
#else
namespace Selected=T::Individuals;
inline constexpr std::uint64_t Format=0x56334135354c3101ull;
#endif
static_assert(std::endian::native==std::endian::little && sizeof(float)==4 && sizeof(double)==8);
static_assert(M::MaxVertices[1]==8000 && M::MaxIndices[1]==24000);
struct Ledger
{
    S::Atlas Atlas;
    std::array<std::vector<Selected::Record>,S::Width*S::Width> Models;
    std::optional<Selected::Batch> operator()(const T::Ticket& k,int x,int y) const
    {
        const auto rows=Atlas(k,x,y);
        if (!rows) return {};
        Selected::Batch b{k,x,y,*rows,Models[S::K(x,y)]};
#ifdef V3_BRANCHES
        b.Set=Palette;
#endif
        return b;
    }
};

template<class Source>
unsigned Prepare(Ledger& dst,const T::Ticket& k,const Source& src,const S::Atlas& control,int x0,int y0)
{
    // The central 2x2 capture needs 4x4 herb tiles, 6x6 thicket
    // tiles and 8x8 adult tiles. Includes whole halos and empty owners.
    unsigned models=0;
    dst.Atlas.Key=k;
    for (int j=3;j>=-4;--j)
    for (int i=3;i>=-4;--i)
    {
        const int x=x0+i,y=y0+j;
        const auto previous=control(control.Key,x,y);
        assert(previous);
        auto job=std::make_unique<Selected::Plan>();
#ifdef V3_BRANCHES
        assert(job->Begin(k,control.Key,x,y,Palette));
#else
        assert(job->Begin(k,control.Key,x,y));
#endif
        while (!job->Ready()) assert(job->Step(k,src,37));
        const auto b=job->Resolve(k);
        assert(b && b->Rows.size()==previous->size() && S::Hash(*previous)==S::Hash(b->Rows));
        auto& t=dst.Atlas.Tiles[S::K(x,y)];
        auto& p=dst.Models[S::K(x,y)];
        t.Trees.assign(b->Rows.begin(),b->Rows.end());
        p.assign(b->Models.begin(),b->Models.end());
        t.Complete=true;
        const auto copy=dst(k,x,y);
        assert(copy && copy->Rows.size()==p.size());
#ifdef V3_BRANCHES
        assert(copy->Set==b->Set && Selected::Verify(k,src,*copy,Palette));
#endif
        unsigned local=0;
        for (std::size_t n=0;n<p.size();++n)
        {
            const auto& r=t.Trees[n];
#ifdef V3_BRANCHES
            const auto serial=Selected::Serial(p[n]);
            assert(bool(serial)==Selected::Required(r,Palette));
            if (!serial) continue;
            assert(copy->Matches(k,n,r.Tree.Id,serial));
#else
            assert(bool(p[n])==(r.Mount==T::Seat::Canopy101));
            if (!p[n]) continue;
            const auto& m=*p[n];
            assert(A::Verify(k,src,*copy,n,r.Tree.Id,m.Key));
            const auto serial=m.Key;
#endif
            ++local;
            std::printf("plan55 %u %d %d %llu %016llx %.17g %.17g %.17g %.17g %.17g\n",
                k.Seed,x,y,r.Tree.Id,serial,r.Tree.X,r.Tree.Y,r.Tree.Z,r.Tree.Scale,r.Tree.Yaw);
        }
        models+=local;
        std::printf("owner55 %u %d %d %zu %u %016llx\n",k.Seed,x,y,t.Trees.size(),local,S::Hash(t.Trees));
    }
    return models;
}

template<class V>
void Put(std::FILE* file,const V& value)
{
    assert(std::fwrite(&value,sizeof(value),1,file)==1);
}

// Only xyz and UV0 at rest, exact Arbor L1. 1600 trees maximum,
// each <= 208064 bytes. No writes to Content or overwrite of any file.
template<class Source>
void Geometry([[maybe_unused]] const Source& surface,const Ledger& src,const char* output,int x,int y)
{
    std::FILE* file=nullptr;
#ifdef _MSC_VER
    const auto status=fopen_s(&file,output,"wbx");
    assert(!status && file);
#else
    file=std::fopen(output,"wbx");
    assert(file);
#endif
    const auto& k=src.Atlas.Key;
    const std::uint64_t head[]={Format,k.Seed,k.Layout,k.Terrain,k.Water,k.Occupancy,
        k.Ecology,unsigned(x+16),unsigned(y+16)};
    Put(file,head);
    M::Mesh mesh;
    std::vector<std::array<float,5>> points;
    std::vector<std::uint16_t> indices;
    points.reserve(M::MaxVertices[1]);
    indices.reserve(M::MaxIndices[1]);
    unsigned count=0;
    std::uint64_t total=0;
    for (int j=y-1;j<=y;++j)
    for (int i=x-1;i<=x;++i)
    {
        const auto b=src(k,i,j);
        assert(b);
#ifdef V3_BRANCHES
        const auto paired=Selected::Certified::Bind(k,surface,*b,Palette);
        assert(paired);
#endif
        for (std::size_t n=0;n<b->Rows.size();++n)
        {
            const auto& t=b->Rows[n].Tree;
#ifdef V3_BRANCHES
            if (!Selected::Required(b->Rows[n],Palette)) continue;
            const auto tissue=paired->Emit(k,surface,n,1,mesh);
            assert(tissue && b->Binding(n)==unsigned(tissue->Material));
            assert((tissue->Material==Selected::Tissue::Spruce)==(t.Form==101));
            assert((tissue->Material==Selected::Tissue::Birch)==(t.Form==302));
            assert(tissue->Phase==double((mesh.Key>>32)&1023ull)/1024.);
#else
            if (!b->Models[n]) continue;
            const auto& model=*b->Models[n];
            assert(M::Build(model,1,mesh) && b->Matches(k,n,mesh.Id,mesh.Key) && mesh.Lod==1);
#endif
            const std::uint32_t nv=std::uint32_t(mesh.Vertices.size()),ni=std::uint32_t(mesh.Indices.size());
            assert(nv && nv<=8000 && ni && ni<=24000 && ni%3==0);
            const double pose[]={t.X,t.Y,t.Z,t.Scale,t.Yaw};
            Put(file,mesh.Id);Put(file,mesh.Key);Put(file,nv);Put(file,ni);Put(file,pose);
            points.clear();indices.clear();
            for (const auto& v:mesh.Vertices) points.push_back({v.X,v.Y,v.Z,v.U,v.V});
            for (const auto index:mesh.Indices)
            {
                assert(index<nv);
                indices.push_back(std::uint16_t(index));
            }
            assert(std::fwrite(points.data(),sizeof(float)*5,nv,file)==nv);
            assert(std::fwrite(indices.data(),sizeof(std::uint16_t),ni,file)==ni);
            ++count;
            total+=ni/3;
        }
    }
    const std::uint64_t tail[]={0,count,total};
    Put(file,tail);
    assert(std::fclose(file)==0);
    std::printf("arbor55 lod=1 trees=%u tris=%llu\n",count,total);
}

template<class Source>
struct StaticRights : S::LowerPotential<Source>
{
    std::optional<double> Nurse(const U::Key& k,double,double) const
    {
        if (!this->Current(k)) return {};
        return 0.; // explicit empty event ledger
    }
};

template<class Source,class Parents,class Rights>
void Arm(const U::Key& key,const Source& src,const S::Atlas& atlas,const Parents& parents,
         const Rights& rights,const StaticRights<Source>& masks,int x,int y)
{
    std::array<std::vector<U::Shoot>,36> tiles;
    const auto read=[&](const U::Key& k,int i,int j)->std::optional<std::span<const U::Shoot>>
    {
        const int u=i-x+3,v=j-y+3;
        if (k!=key || u<0 || v<0 || u>=6 || v>=6) return {};
        return std::span<const U::Shoot>(tiles[v*6+u]);
    };
    unsigned rows=0,groups=0,uphill=0;
    const unsigned arm=key.Release ? 6u : key.Spread ? 5u : key.Flank ? 4u : 3u;
    U::Counts cost{};
    // Accepted full envelopes, no assumption of actual leaf coverage.
    // Distance measures room to the closest adult, censored at 4 m.
    unsigned stratified[3][3][3]{}; // slope x shoulder x form group
    std::uint64_t digest=14695981039346656037ull;
    for (int step=0;step<36;++step)
    {
        const int n=key.Flank ? 35-step : step;
        const int i=n%6+x-3,j=n/6+y-3;
        auto& shoots=tiles[n];
        U::Counts work{};
        shoots=S::Bundle(key,src,parents,rights,i,j,19,&work);
        cost.Patches+=work.Patches;cost.Opening+=work.Opening;cost.Attempted+=work.Attempted;
        cost.Unsupported+=work.Unsupported;cost.Prior+=work.Prior;cost.Thin+=work.Thin;
        cost.Rival+=work.Rival;cost.Accepted+=work.Accepted;
        cost.UphillReads+=work.UphillReads;cost.Successors+=work.Successors;cost.Seated+=work.Seated;
        assert(work.Accepted==shoots.size());
        assert(work.Seated<=work.Successors && work.Successors<=work.UphillReads &&
               work.UphillReads<=work.Patches && (key.Release || !work.UphillReads));
        if (i==x && j==y)
        {
            const auto slow=S::Bundle(key,src,parents,rights,i,j,1);
            assert(slow.size()==shoots.size());
            for (std::size_t a=0;a<slow.size();++a)
            {
                const auto& p=slow[a].Tree;
                const auto& q=shoots[a].Tree;
                assert(p.Id==q.Id && p.Form==q.Form && p.X==q.X && p.Y==q.Y && p.Z==q.Z &&
                       p.Scale==q.Scale && p.Yaw==q.Yaw && slow[a].Count==shoots[a].Count);
            }
        }
    }
    for (int j=y-2;j<y+2;++j)
    for (int i=x-2;i<x+2;++i)
    {
        assert(U::Complete(key,i,j,read));
        const auto shoots=read(key,i,j);
        assert(shoots);
        for (const auto& q:*shoots)
        {
            const auto& t=q.Tree;
            const auto p=src.Land.Sample(t.X,t.Y);
            assert(p);
            U::Measurement pose{t.Id,t.Form,T::Registered::Basis(t),false};
            assert(U::Validate(key,src,parents,rights,q,pose));
            pose.Visual.Pivot.X+=.003;
            assert(!U::Validate(key,src,parents,rights,q,pose));
            S::Fold(digest,t.Id);S::Fold(digest,t.Form);
            for (double h:{t.X,t.Y,t.Z,t.Yaw,t.Scale}) S::Fold(digest,std::bit_cast<std::uint64_t>(h));
            ++rows;
            groups+=unsigned(!q.Ordinal);
            uphill+=unsigned(p->Grade>.22);
            double freeM=4.;
            assert(T::Nearby(key.Forest,t.X,t.Y,4.+q.HoldM()+T::LargestSweepM,parents,
                [&](const T::Row& adult)
                {
                    const double d=std::hypot(adult.Tree.X-t.X,adult.Tree.Y-t.Y);
                    freeM=std::min(freeM,d-adult.SweepM()-q.HoldM());
                }));
            assert(freeM>0.); // this survey has no band discounts
            const unsigned kind=t.Form==206 ? 0u :
                t.Form==111 || t.Form==112 || t.Form==311 ? 1u : 2u;
            ++stratified[p->Grade>.40 ? 2 : p->Grade>.22 ? 1 : 0][freeM>=4. ? 2 : freeM>=1. ? 1 : 0][kind];
        }
    }
    std::printf("arm55 lower=%llx flank=%d rows=%u centres=%u slopes=%u sig=%016llx\n",
        key.Lower,int(key.Flank),rows,groups,uphill,digest);
    std::printf("woodwork arm=%u centres=%u opening=%u tried=%u unsupported=%u prior=%u "
        "thin=%u competitors=%u owned=%u\n",arm,cost.Patches,cost.Opening,cost.Attempted,
        cost.Unsupported,cost.Prior,cost.Thin,cost.Rival,cost.Accepted);
    if (key.Release)
        std::printf("release arm=%u extraSamples=%u offers=%u beforeContest=%u\n",
            arm,cost.UphillReads,cost.Successors,cost.Seated);
    unsigned accounted=0;
    for (unsigned g=0;g<3;++g)
    for (unsigned d=0;d<3;++d)
    {
        const auto& n=stratified[g][d];
        accounted+=n[0]+n[1]+n[2];
        std::printf("shoulder arm=%u slope=%u free=%u stool=%u leaders=%u compact=%u\n",arm,g,d,n[0],n[1],n[2]);
    }
    assert(accounted==rows);
    S::Herbs(key,src,atlas,read,masks,x,y,arm);
}

template<class Source>
void Run(const T::Ticket& k,const Source& src,const S::Atlas& control,const char* output)
{
    Shapes();Border();
    const auto centre=src.Chart.Districts[unsigned(Verdant::Ecoregions::Family::Young)].Centre;
    const int x=std::clamp(int(std::round(centre.X/64.)),-12,12);
    const int y=std::clamp(int(std::round(centre.Y/64.)),-12,12);
    auto ledger=std::make_unique<Ledger>();
    const auto models=Prepare(*ledger,k,src,control,x,y);
    const F::Adults parents{*ledger};
    const U::Key old{k,0xdead0004,0xdead0020,true,false};
    const U::Key fresh{k,old.Events,0xdead0021,true,true};
    const StaticRights<Source> before{{src,old,false}},after{{src,fresh,false}};
    const F::Rights bias{fresh,old,after,parents};
#ifdef V3_TRIO
    // Only probe the old certificate here. Never give this positive test
    // double to a placement pass. The actual masks below keep every disc.
    const StaticRights<Source> legacy{{src,fresh,true}};
    const F::Rights withheld{fresh,old,legacy,parents};
    unsigned checked=0;
    for (int j=y-1;j<=y;++j)
    for (int i=x-1;i<=x;++i)
    {
        const auto b=(*ledger)(k,i,j);
        assert(b && b->Set==Selected::Palette::Trio);
        for (const auto& r:b->Rows) if (r.Tree.Form==302)
        {
            const auto* profile=Verdant::Arbor::CrownBands::Find(302,r.Tree.Id,
                r.Growth.Exposure,r.Growth.Maturity,true);
            assert(profile && legacy.Bands(fresh,r,*profile)==true);
            assert(withheld.Bands(fresh,r,*profile)==false);
            const auto detached=r;
            assert(!withheld.Bands(fresh,detached,*profile).has_value());
            ++checked;
        }
    }
    std::printf("trio63 closed=%u\n",checked);
#endif
    Arm(old,src,ledger->Atlas,parents,before,before,x,y);
    Arm(fresh,src,ledger->Atlas,parents,bias,after,x,y);
#ifdef V3_SPREAD
    Shoulders();
    const U::Key wide{k,old.Events,0xdead0022,true,true,true};
    const StaticRights<Source> wideMasks{{src,wide,false}};
    const F::Rights shoulder{wide,old,wideMasks,parents};
    assert(!bias.Current(wide) && !shoulder.Current(fresh));
    Arm(wide,src,ledger->Atlas,parents,shoulder,wideMasks,x,y);
#ifdef V3_RISE
    Succession();
    const U::Key taller{k,old.Events,0xdead0023,true,true,true,true};
    const StaticRights<Source> tallMasks{{src,taller,false}};
    const F::Rights release{taller,old,tallMasks,parents};
    assert(!shoulder.Current(taller) && !release.Current(wide));
    Arm(taller,src,ledger->Atlas,parents,release,tallMasks,x,y);
#endif
#endif
    assert(src.Current(k));
    Geometry(src,*ledger,output,x,y);
    std::printf("paired55 seed=%u models=%u potential_only=1\n",k.Seed,models);
}
}
