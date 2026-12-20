#pragma once
#include "Verdant/Biosphere/ProvinceLower.h"
#ifdef V3_OPTICS
#include "ProvinceEyes.h"
#endif

namespace ForestSurvey
{
namespace L=T::Lower;
template<class Upper>
struct HerbPotential
{
    const Upper& Rights;
    L::Key Stamp;
    bool Current(const L::Key& k) const {return k==Stamp && Rights.Current(k.Upper);}
    std::optional<double> Nurse(const L::Key& k,double,double) const
    {
        if (!Current(k)) return {};
        return 0.; // Explicit empty event snapshot, no inferred logs.
    }
    auto Bands(const U::Key& k,const T::Row& p,const Verdant::Arbor::CrownBands::Profile& profile) const
    {
        return Rights.Bands(k,p,profile);
    }
    std::optional<bool> Clear(const L::Key& k,const U::Shoot& q) const
    {
        if (!Current(k)) return {};
        return Rights.Clear(k.Upper,q);
    }
};

// This is a test-only empty event ledger. The real owner supplies both
// immutable event reads, filled stones and the actual dry/water response.
template<class Source,class Shrubs,class Upper>
void Herbs(const U::Key& stamp,const Source& src,const Atlas& atlas,const Shrubs& shrubs,
           const Upper& upper,int x0,int y0,[[maybe_unused]] unsigned arm=0)
{
    const L::Key key{stamp,0xdead0031u+arm,0x53u};
    const HerbPotential<Upper> rights{upper,key};
    std::array<std::vector<L::Plant>,16> blocks;
    const auto read=[&](const L::Key& k,int x,int y)->std::optional<std::span<const L::Plant>>
    {
        const int i=x-x0+2,j=y-y0+2;
        if (k!=key || i<0 || j<0 || i>=4 || j>=4) return {};
        return std::span<const L::Plant>(blocks[j*4+i]);
    };
    L::Counts cost{};
    const auto run=[&](int x,int y,unsigned budget,bool count)
    {
        auto plan=std::make_unique<L::Plan>();
        assert(plan->Begin(key,x,y));
        assert(!plan->Resolve(key) && plan->Step(key,src,atlas,shrubs,rights,0));
        for (unsigned n=0;!plan->Ready();++n)
            assert(n<L::Plan::Steps && plan->Step(key,src,atlas,shrubs,rights,budget));
        const auto result=plan->Resolve(key);
        assert(result && plan->TileX()==x && plan->TileY()==y && !plan->Stats().Nursed);
        if (count)
        {
            const auto& t=plan->Stats();
            cost.Centres+=t.Centres;cost.Sheltered+=t.Sheltered;cost.AttemptsMade+=t.AttemptsMade;
            cost.Prior+=t.Prior;cost.Unsupported+=t.Unsupported;cost.Thin+=t.Thin;
            cost.Lost+=t.Lost;cost.Accepted+=t.Accepted;
        }
        auto missing=key;
        ++missing.Colonies;
        assert(!plan->Resolve(missing));
        std::vector<L::Plant> out(result->begin(),result->end());
        plan->Cancel();
        assert(!plan->Resolve(key));
        return out;
    };
    unsigned total=0,samples=0,ferns=0,shrubsAndYoung=0;
    std::uint64_t hash=14695981039346656037ull;
    for (int j=3;j>=0;--j)
    for (int i=3;i>=0;--i)
    {
        auto& b=blocks[j*4+i];
        b=run(x0+i-2,y0+j-2,17,true);
        total+=unsigned(b.size());
        for (const auto& r:b)
        {
            const auto& t=r.Stem.Tree;
            Fold(hash,t.Id);Fold(hash,t.Form);
            for (double n:{t.X,t.Y,t.Z,t.Scale,t.Yaw,r.Tall,r.East,r.North}) Fold(hash,std::bit_cast<std::uint64_t>(n));
            ferns+=unsigned(t.Form==503 || t.Form==504);
            shrubsAndYoung+=unsigned(t.Form<500 || t.Form>=521);
        }
    }
    for (int y=y0-1;y<=y0;++y)
    for (int x=x0-1;x<=x0;++x)
    {
        assert(L::Complete(key,x,y,read));
        const auto rows=read(key,x,y);
        const auto slow=run(x,y,1,false);
        assert(rows && rows->size()==slow.size());
        for (std::size_t i=0;i<slow.size();++i)
        {
            const auto& a=(*rows)[i];
            const auto& b=slow[i];
            const auto& t=a.Stem.Tree;
            assert(t.Id==b.Stem.Tree.Id && t.Form==b.Stem.Tree.Form &&
                t.X==b.Stem.Tree.X && t.Y==b.Stem.Tree.Y && t.Z==b.Stem.Tree.Z &&
                t.Yaw==b.Stem.Tree.Yaw && t.Scale==b.Stem.Tree.Scale && a.Tall==b.Tall &&
                a.East==b.East && a.North==b.North && a.Stem.Count==b.Stem.Count);
            assert(!U::Occupied(stamp,t.X,t.Y,a.Stem.HoldM(),shrubs).value());
            L::Measurement m{t.Id,t.Form,a.StemClass,L::FrameOf(a),false};
            assert(L::Validate(key,src,atlas,shrubs,rights,a,m));
            m.Visual.Pivot.X+=.002;
            assert(!L::Validate(key,src,atlas,shrubs,rights,a,m));
            ++samples;
        }
    }
#ifdef V3_OPTICS
    Optics::Emit(key,src,atlas,shrubs,read,x0,y0,arm ? arm : stamp.Fringe ? 2u : unsigned(upper.Vertical));
#endif
    assert(total==cost.Accepted);
    if (arm) std::printf("herbwork arm=%u centres=%u sheltered=%u tried=%u prior=%u unsupported=%u "
        "thin=%u competitors=%u owned=%u\n",arm,cost.Centres,cost.Sheltered,cost.AttemptsMade,
        cost.Prior,cost.Unsupported,cost.Thin,cost.Lost,cost.Accepted);
    auto bad=key;
    bad.Tag=0x56;
    assert(!bad.Valid());
    ++bad.Colonies;bad.Tag=key.Tag;
    assert(!L::Complete(bad,x0,y0,read));
    assert(!L::Complete(key,x0+2,y0,read));
    std::printf("herb potential seed=%u vertical=%d fringe=%d digest=%016llx total=%u ferns=%u woody=%u central=%u\n",
        stamp.Forest.Seed,int(upper.Vertical),int(stamp.Fringe),hash,total,ferns,shrubsAndYoung,samples);
}
}
