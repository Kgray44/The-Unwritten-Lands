#pragma once
#include "ForestSurvey.h"
#include "Verdant/Biosphere/ProvinceIndividuals.h"
#ifdef V3_HERO
#include "../../Landscape/HeroGaps.h"
#endif

// Optional on an already generated control atlas. The caller binds a
// new ecological ticket to the same fixed ground, water and occupancy.
// No generation of terrain or masks and no live component registration.
namespace ForestSurvey::Individuals
{
namespace A=T::Individuals;

struct Totals
{
    std::uint64_t Signature=14695981039346656037ull;
    unsigned Tiles{},RowsSeen{},Procedural{},Banks{},Hills{},Steep{},Other{};
#ifdef V3_HERO
    unsigned Hero{},Empty{};
#endif
};

template<class Source>
void Compare(const T::Ticket& k,const Source& src,const Atlas& frozen,int x,int y,Totals& out)
{
    const auto original=frozen(frozen.Key,x,y);
    assert(original && src.Current(k));
    {
        auto veto=std::make_unique<A::Plan>();
        assert(!veto->Begin(frozen.Key,frozen.Key,x,y));
        auto stale=k;
        ++stale.Water;
        veto=std::make_unique<A::Plan>();
        assert(!veto->Begin(stale,frozen.Key,x,y));
    }
    const auto build=[&](unsigned budget)
    {
        auto job=std::make_unique<A::Plan>();
        assert(job->Begin(k,frozen.Key,x,y));
        assert(job->Step(k,src,0) && !job->Work() && !job->Resolve(k));
        while (!job->Ready())
        {
            const auto before=job->Work();
            assert(job->Step(k,src,budget));
            assert(job->Work()>before && job->Work()-before<=budget);
        }
        assert(!job->Resolve(frozen.Key) && job->Work()==T::MaxSteps);
        return job;
    };
    const auto first=build(61),incremental=build(1);
    const auto a=first->Resolve(k),b=incremental->Resolve(k);
    assert(a && b && a->Rows.size()==original->size() && b->Rows.size()==original->size());
    assert(Hash(a->Rows)==Hash(*original) && Hash(b->Rows)==Hash(*original));
    assert(a->Models.size()==a->Rows.size() && b->Models.size()==b->Rows.size());
    ++out.Tiles;
    for (std::size_t i=0;i<a->Rows.size();++i)
    {
        ++out.RowsSeen;
        const auto& r=a->Rows[i];
        const auto& m=a->Models[i];
        assert(m==b->Models[i] && bool(m)==(r.Mount==T::Seat::Canopy101));
        Fold(out.Signature,r.Tree.Id);
        if (!m)
        {
            if (r.Mount==T::Seat::Escarpment) ++out.Steep;
            else ++out.Other;
            assert(!a->Matches(k,i,r.Tree.Id,0));
            continue;
        }
        assert(A::Verify(k,src,*a,i,r.Tree.Id,m->Key));
        assert(!a->Matches(k,i,r.Tree.Id,m->Key^1u));
        assert(!a->Matches(k,i,r.Tree.Id^1u,m->Key));
        assert(!a->Matches(frozen.Key,i,r.Tree.Id,m->Key));
        auto wrong=*m;
        wrong.Traits[5]^=1;
        assert(!A::Model::Valid(wrong));
        Fold(out.Signature,m->Key);
        ++out.Procedural;
        out.Banks+=unsigned(r.Bank);
        out.Hills+=unsigned(r.Grade>.22);
    }
    assert(out.RowsSeen==out.Procedural+out.Other+out.Steep);
#ifdef V3_HERO
    const auto hero=Living::HeroGaps::First(k,src,*a);
    assert(hero!=Living::HeroGaps::Outcome::Invalid);
    out.Hero+=unsigned(hero==Living::HeroGaps::Outcome::Measured);
    out.Empty+=unsigned(hero==Living::HeroGaps::Outcome::Empty);
#endif
    incremental->Cancel();
    assert(!incremental->Resolve(k));
}

template<class Source>
Totals Inspect(const T::Ticket& k,const Source& src,const Atlas& frozen)
{
    Totals out;
    // Fixed cross-origin seams and all four tiles meeting the Young
    // district's nearest grid corner. Do not choose from visible trees.
    const auto centre=src.Chart.Districts[unsigned(Verdant::Ecoregions::Family::Young)].Centre;
    const int u=std::clamp(int(std::round(centre.X/T::TileM)),-15,15);
    const int v=std::clamp(int(std::round(centre.Y/T::TileM)),-15,15);
    for (int y=-1;y<=0;++y)
    for (int x=-1;x<=0;++x)
    {
        Compare(k,src,frozen,x,y,out);
        if (u+x< -1 || u+x>0 || v+y< -1 || v+y>0) Compare(k,src,frozen,u+x,v+y,out);
    }
    std::printf("TreeModel seed=%u tiles=%u rows=%u models=%u hills=%u banks=%u steep_control=%u "
        "unchanged_other=%u bytes=%zu digest=%016llx\n",k.Seed,out.Tiles,out.RowsSeen,out.Procedural,
        out.Hills,out.Banks,out.Steep,out.Other,sizeof(A::Plan),out.Signature);
#ifdef V3_HERO
    assert(out.Tiles==out.Hero+out.Empty);
    std::printf("hero55 seed=%u owners=%u measured=%u empty=%u\n",k.Seed,out.Tiles,out.Hero,out.Empty);
#endif
    assert(out.Procedural>0);
    return out;
}
}
