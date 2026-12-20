#pragma once
#include "ForestSurvey.h"
#include "Verdant/Biosphere/ProvinceModelMesh.h"
#ifdef V3_CELLS
#include "../../Landscape/MixedCells.h"
#endif
#ifdef V3_HERO
#include "../../Landscape/HeroGaps.h"
#endif

namespace ForestSurvey::Mixed
{
namespace A=T::MixedModels;
namespace L=T::GrowthLight;

// A real immutable province and mature control. No replacement
// elevation source and no qualification from synthetic occupancy.
inline void Rays()
{
    const L::Node open{12.,1.},wall{12.,0.},high{20.,1.};
    const auto even=L::Direction(12.,open,open,open,open);
    assert(even.X==0. && even.Y==0.);
    const auto aperture=L::Direction(12.,wall,open,wall,open);
    assert(aperture.X>.70 && aperture.X<.71 && aperture.X==aperture.Y);
    const auto rise=L::Direction(12.,open,high,open,open);
    assert(rise.X<-.85 && rise.X>-.87 && rise.Y==0.);
}

template<class Source>
void Border(const Source& src,int x,int y)
{
    L::Context west(x-1,y),east(x,y);
    for (double d:{-9.376,-.0001,0.,.0001,9.376})
    for (double v:{-.2,8.,31.,56.,65.5})
    {
        const double a=x*T::TileM+d,b=y*T::TileM+v;
        const auto sample=src.Land.Sample(a,b);
        assert(sample);
        const auto l=west.At(src,a,b,sample->ElevationM);
        const auto r=east.At(src,a,b,sample->ElevationM);
        assert(l && r && l->X==r->X && l->Y==r->Y && std::hypot(l->X,l->Y)<=1.+1.e-12);
    }
    assert(west.Samples()<=L::Limit && east.Samples()<=L::Limit);
}

struct Totals
{
    unsigned Tiles{},RowsSeen{},Spruce{},Vault{},Reach{},Other{},LightQueries{},Strong{};
    unsigned Emitted[3]{};
    std::uint64_t Identity=14695981039346656037ull;
};
template<class Source>
void Compare(const T::Ticket& k,const Source& src,const Atlas& frozen,int x,int y,Totals& out)
{
    const auto before=frozen(frozen.Key,x,y);
    assert(before);
    auto invalid=std::make_unique<A::Plan>();
    assert(!invalid->Begin(k,k,x,y));
    auto stale=k;
    ++stale.Occupancy;
    invalid=std::make_unique<A::Plan>();
    assert(!invalid->Begin(stale,frozen.Key,x,y));
    invalid.reset();
    const auto compute=[&](unsigned amount)
    {
        auto task=std::make_unique<A::Plan>();
        assert(task->Begin(k,frozen.Key,x,y));
        assert(!task->Resolve(k) && task->Step(k,src,0) && !task->Work() && !task->LightSamples());
        while (!task->Ready())
        {
            const unsigned old=task->Work();
            assert(task->Step(k,src,amount));
            assert(task->Work()>old && task->Work()-old<=amount);
        }
        assert(task->LightSamples()<=L::Limit && !task->Resolve(stale));
        return task;
    };
    auto a=compute(1),b=compute(53);
    auto first=a->Resolve(k);
    const auto other=b->Resolve(k);
    assert(first && other && A::Verify(k,src,*first) && !A::Verify(stale,src,*first));
    assert(first->Rows.size()==before->size() && other->Rows.size()==before->size());
    assert(Hash(*before)==Hash(first->Rows) && Hash(*before)==Hash(other->Rows));
    assert(a->LightSamples()==b->LightSamples());
    out.LightQueries+=a->LightSamples();
    ++out.Tiles;
#ifdef V3_CELLS
    // Exercise the one accepted roster after the temporary generator
    // has gone away. The second budget's data stays read-only for comparison.
    auto owner=std::make_unique<Living::MixedFrame::Roster>();
    const auto* bound=Living::MixedTrial::Inspect(*owner,k,src,*first);
    assert(bound && owner->Reader()==bound);
    first=owner->Read();
    assert(first->Key==k && first->X==x && first->Y==y &&
           first->Rows.size()==other->Rows.size() && Hash(first->Rows)==Hash(*before));
    a->Cancel();assert(!a->Resolve(k));
    a.reset();
    assert(!owner->Capture(k,src,*other) && owner->Reader()==bound && src.Current(k));
#else
    const auto bound=A::Certified::Bind(k,src,*first);
#endif
    assert(bound && !A::Certified::Bind(stale,src,*first));
    A::Spruce::Mesh mesh;
    for (std::size_t i=0;i<first->Rows.size();++i)
    {
        const auto& p=first->Rows[i];
        const auto& model=first->Models[i];
        assert(model==other->Models[i]);
        ++out.RowsSeen;
        const auto stamp=A::Serial(model);
        Fold(out.Identity,p.Tree.Id);Fold(out.Identity,stamp);
        if (!A::Required(p))
        {
            assert(!stamp && !first->Matches(k,i,p.Tree.Id,stamp));
            ++out.Other;
            continue;
        }
        assert(stamp && first->Matches(k,i,p.Tree.Id,stamp) && A::FullDisc(p));
        assert(!first->Matches(k,i,p.Tree.Id^1,stamp) && !first->Matches(k,i,p.Tree.Id,stamp^1));
        const unsigned type=p.Tree.Form==101 ? 0u : p.Tree.Form==202 ? 1u : 2u;
        if (!out.Emitted[type])
        {
#ifdef V3_HERO
            Living::HeroGaps::Series hero;
#endif
            for (unsigned level=0;level<4;++level)
            {
                const auto tissue=bound->Emit(k,src,i,level,mesh);
                assert(tissue && mesh.Key==stamp && mesh.Id==p.Tree.Id && mesh.Lod==level);
                assert((tissue->Material==A::Tissue::SugarMaple)==(type>0));
                assert(tissue->Phase==double((stamp>>32)&1023ull)/1024.);
                for (const auto index:mesh.Indices) assert(index<mesh.Vertices.size());
#ifdef V3_HERO
                assert(hero.Read(p,stamp,mesh));
#endif
                ++out.Emitted[type];
            }
#ifdef V3_HERO
            assert(hero.Complete());
            hero.Complete()->Print(k,p,stamp);
#endif
            assert(!bound->Emit(stale,src,i,1,mesh) && !mesh.Key && mesh.Vertices.empty());
            assert(!bound->Emit(k,src,i,4,mesh) && mesh.Indices.empty());
            // Synthetic basis for rejection arithmetic. This can never
            // stand in for a registered component or a real body.
            const auto& t=p.Tree;
            const auto frame=T::Registered::Basis(t);
            T::Registered::Measurement sample{t.Id,t.Form,p.Mount,p.Slot,frame,
                T::Registered::Capsule{{t.X+.04*frame.X.X-.02*frame.Y.X,
                t.Y+.04*frame.X.Y-.02*frame.Y.Y,t.Z+1.99*t.Scale},{0.,0.,1.},
                .16*t.Scale,4.67*t.Scale}};
            assert(bound->RegisteredAt(k,src,i,stamp,sample));
            sample.Body->Centre.X+=.003;
            assert(!bound->RegisteredAt(k,src,i,stamp,sample));
        }
        const auto strong=[](const auto& m)
        {return std::hypot(double(m.Traits[8]),double(m.Traits[9]))>=2500.;};
        if (p.Mount==T::Seat::Canopy101)
        {
            assert(first->SpruceAt(i));
            ++out.Spruce;
            out.Strong+=unsigned(strong(*first->SpruceAt(i)));
        }
        else
        {
            const auto* m=std::get_if<A::Maple::Plan>(&model);
            assert(m && m->Form==p.Tree.Form && m->Id==p.Tree.Id && !first->SpruceAt(i));
            out.Vault+=unsigned(m->Form==202);out.Reach+=unsigned(m->Form==203);
            out.Strong+=unsigned(strong(*m));
            auto wrong=*m;
            wrong.Traits[8]^=1;
            assert(!A::Compatible(p,A::Record{wrong}));
            auto compressed=p;
            compressed.RootM=p.Tree.Scale;
            assert(!A::Compatible(compressed,model));
        }
    }
#ifndef V3_CELLS
    a->Cancel();assert(!a->Resolve(k));
#endif
}

template<class Source>
Totals Inspect(const T::Ticket& k,const Source& src,const Atlas& frozen)
{
    Rays();Border(src,0,0);Border(src,-1,-1);
    Totals out{};
    for (auto type:{Verdant::Ecoregions::Family::Young,Verdant::Ecoregions::Family::Hardwood})
    {
        const auto point=src.Chart.Districts[unsigned(type)].Centre;
        const int x=std::clamp(int(std::round(point.X/T::TileM)),-14,14);
        const int y=std::clamp(int(std::round(point.Y/T::TileM)),-14,14);
        Border(src,x,y-1);
        for (int j=y-1;j<=y;++j)
        for (int i=x-1;i<=x;++i) Compare(k,src,frozen,i,j,out);
    }
    std::printf("A55+A56 seed=%u owners=%u stems=%u spruce=%u vault=%u reach=%u other=%u "
        "light=%u strong=%u bytes=%zu digest=%016llx\n",k.Seed,out.Tiles,out.RowsSeen,
        out.Spruce,out.Vault,out.Reach,out.Other,out.LightQueries,out.Strong,sizeof(A::Plan),out.Identity);
    assert(out.RowsSeen==out.Spruce+out.Vault+out.Reach+out.Other);
    // No compensating placement. A zero sample for either form needs
    // coverage elsewhere before that species can be qualified.
    return out;
}
}
