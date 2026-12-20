#pragma once
#include "../../Source/UnwrittenLands/Landscape/MixedFrame.h"
#include <cstdio>

// Optional replacement for the one successful Certified::Bind call in
// V3 ModelSurvey. Uses its already frozen grants, no second generation,
// no extra terrain or mesh reads. Keep the roster alive until the last
// existing Emit / RegisteredAt call. Views below are imposed probes.
namespace Living::MixedTrial
{
namespace L=MixedFrame;
namespace F=L::F;
namespace A=L::A;
namespace S=SpruceFrame;

template<class Source>
const A::Certified* Inspect(L::Roster& owned,const F::Ticket& k,const Source& src,const A::Batch& input,
                            A::Palette expected=A::Palette::Pair)
{
    if (!owned.Capture(k,src,input,expected)) return nullptr;
    const auto batch=owned.Read();
    if (batch.Set!=expected || input.Set!=expected || batch.Rows.size()!=input.Rows.size() || (!input.Rows.empty() &&
        (batch.Rows.data()==input.Rows.data() || batch.Models.data()==input.Models.data()))) return nullptr;
    std::array<bool,F::MaxRows> seen{};
    unsigned cells=0,mixed=0,spruce=0,maple=0,birch=0,trio=0,withheld=0;
    constexpr auto quality=S::Quality::Full;
    using State=L::Readiness;
    for (int y=4*batch.Y;y<4*batch.Y+4;++y)
    for (int x=4*batch.X;x<4*batch.X+4;++x)
    {
        const std::array farEye{S::View{16.*x+256.,16.*y+8.,1.58,720.}};
        L::Choice distant;
        if (!distant.Select(owned,x,y,farEye,quality,nullptr)) return nullptr;
        if (distant.Orders().empty()) continue;
        ++cells;
        const auto& first=batch.Rows[distant.Orders()[0].Index].Tree;
        const S::View eye{first.X+3.,first.Y,first.Z+1.58,720.};
        const std::array pair{farEye.front(),eye};
        L::Choice arriving,retreat;
        if (!arriving.Select(owned,x,y,pair,quality,&distant) ||
            arriving.Orders().size()!=distant.Orders().size() || arriving.Orders()[0].Lod!=0 ||
            !retreat.Select(owned,x,y,farEye,quality,&arriving) ||
            !retreat.Same(distant) || arriving.Same(distant) ||
            L::ViewCharge(2,2,pair.size())!=State::UnpricedView ||
            L::ViewCharge(2,4,pair.size())!=State::Usable ||
            arriving.Review(pair,quality,&distant)!=State::Usable ||
            arriving.Review(farEye,quality,&distant)!=State::Usable ||
            retreat.Review(pair,quality,&arriving)!=State::TooCoarse) return nullptr;
        ++withheld;
        bool s=false,m=false,b=false;
        for (const auto& item:arriving.Orders())
        {
            if (item.Index>=batch.Rows.size() || seen[item.Index]) return nullptr;
            seen[item.Index]=true;
            const auto& r=batch.Rows[item.Index];
            if (std::floor(r.Tree.X/16.)!=x || std::floor(r.Tree.Y/16.)!=y ||
                !A::Required(r,expected) || !A::FullDisc(r,expected) || item.Lod>3 ||
                batch.Binding(item.Index)!=item.Binding || !L::Species(r.Tree.Form,item.Binding)) return nullptr;
            if (item.Binding==0 && r.Mount==F::Seat::Canopy101) {s=true;++spruce;}
            else if (item.Binding==1 && r.Mount==F::Seat::Bankwood) {m=true;++maple;}
            else if (item.Binding==2 && r.Mount==F::Seat::Bankwood && batch.BirchAt(item.Index) &&
                     expected==A::Palette::Trio) {b=true;++birch;}
            else return nullptr;
        }
        if (s && m) ++mixed;
        if (s && m && b) ++trio;
    }
    for (unsigned i=0;i<input.Rows.size();++i)
        if (seen[i]!=A::Required(input.Rows[i],expected) || batch.Models[i]!=input.Models[i] ||
            batch.Rows[i].Tree.Id!=input.Rows[i].Tree.Id) return nullptr;
    if (!src.Current(k)) return nullptr;
    std::printf("MIXED_CELLS tile=%d,%d rows=%zu cells=%u both=%u spruce=%u maple=%u stale=%u\n",
        batch.X,batch.Y,batch.Rows.size(),cells,mixed,spruce,maple,withheld);
    if (expected==A::Palette::Trio)
        std::printf("TRIO_CELLS tile=%d,%d birch=%u allThree=%u\n",batch.X,batch.Y,birch,trio);
    return owned.Reader();
}

// Call immediately on an existing Certified::Emit result. Exercise the
// same per-species stations in signed cell-local space and after the float
// position conversion. No registration, real body or shader claim here.
inline bool Emitted(const A::Batch& batch,std::size_t i,const A::Output& offer,const L::M::Mesh& mesh,
                    L::R::Frame* original=nullptr,L::R::Frame* uploaded=nullptr)
{
    if (!batch.Matches(batch.Key,i,mesh.Id,mesh.Key) || mesh.Lod>=4 ||
        !F::Inside(batch.X,batch.Y)) return false;
    const auto binding=batch.Binding(i);
    const auto& r=batch.Rows[i];
    const auto& t=r.Tree;
    if (!binding || !(t.X>=64.*batch.X && t.X<64.*(batch.X+1) &&
                      t.Y>=64.*batch.Y && t.Y<64.*(batch.Y+1))) return false;
    const int x=int(std::floor(t.X/16.)),y=int(std::floor(t.Y/16.));
    const S::Basis basis(r,mesh.Key,x,y);
    if (!L::Channel(*binding,offer,basis)) return false;
    const auto stamp=L::Remember(mesh,t.Form);
    if (!stamp.Length) return false;
    L::R::Frame frames[2]{};
    for (const bool packed:{false,true})
    {
        const auto measure=L::ReadSpecies(r,mesh.Key,*binding,mesh.Lod,stamp.Length,stamp,[&](unsigned j)
        {
            const auto& v=mesh.Vertices[j];
            auto p=basis.Point(v.X,v.Y,v.Z);
            if (packed) for (double& q:p) q=double(float(q));
            return L::Sample{{v.X,v.Y,v.Z},{1600.*x+p[0],1600.*y+p[1],p[2]}};
        });
        if (!measure) return false;
        frames[packed ? 1 : 0]=*measure;
    }
    if (original) *original=frames[0];
    if (uploaded) *uploaded=frames[1];
    return true;
}
}
