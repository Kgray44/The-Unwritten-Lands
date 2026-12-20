// Source-only portable fixture for the opt-in receiver. Uses actual Arbor
// builders on synthetic signed inputs, not field generation or UE readback.
#include "../../Source/UnwrittenLands/Landscape/MixedFrame.h"
#include "../../Source/UnwrittenLands/Performance/Streaming/TreeBatch.h"
#include "MixedCells.h"
#include <cstdio>
#include <cstdlib>

namespace L=Living::MixedFrame;
namespace A=L::A;
namespace M=L::M;
namespace F=L::F;
namespace B=Unwritten::Streaming::TreeBatch;
static void Check(bool value) {if (!value) std::abort();}

int main()
{
    constexpr F::Ticket k{204,2,3,4,5,7};
    constexpr unsigned forms[]={101,202,203,302};
    constexpr unsigned slots[]={0,1,1,2};
    constexpr A::Tissue tissues[]={A::Tissue::Spruce,A::Tissue::SugarMaple,A::Tissue::Birch};
    M::Mesh mesh;
    unsigned measured=0;
    for (double yaw:{0.,179.9,359.9})
    for (double scale:{.90,1.06})
    {
        std::array<F::Row,4> rows{};
        std::array<A::Record,4> models{};
        const A::Batch batch{k,-1,0,rows,models,A::Palette::Trio};
        auto pair=batch;
        pair.Set=A::Palette::Pair;
        for (unsigned i=0;i<4;++i)
        {
            auto& row=rows[i];
            const unsigned form=forms[i],slot=slots[i];
            row.Tree={F::Id(k.Seed,int(i)-4,0),form,-15.+4.*i,1.,409.27,scale,yaw};
            const auto& t=row.Tree;
            row.Growth.Exposure=.62;
            row.Growth.Maturity=.78;
            row.Grade=.28;
            const auto shape=L::Species(form,slot);
            Check(bool(shape) && !L::Species(form,(slot+1)%3));
            row.RootM=1.15*scale;
            row.CrownM=shape->CrownM*scale;
            row.HeightM=shape->HeightM*scale;
            row.Mount=slot ? F::Seat::Bankwood : F::Seat::Canopy101;
            row.Solid=true;
            const M::Input input{t.Id,form,scale,yaw,.62,.78,.28,.7,.48,.72,0.,0.,0.,0.,.28,0.};
            if (!slot) models[i]=M::Resolve(input).value();
            else if (slot==1) models[i]=A::Maple::Resolve(input).value();
            else models[i]=A::Birch::Resolve(input).value();
            Check(batch.Binding(i)==slot && A::FullDisc(row,batch.Set));
            Check(slot==2 ? !pair.Binding(i) && !pair.BirchAt(i) : pair.Binding(i)==slot);
        }
        for (unsigned lod=0;lod<4;++lod)
        {
            B::FLayout layout{};
            layout.PlanBytes=sizeof(A::Record);
            std::array<B::FStem,4> stems{};
            for (unsigned i=0;i<4;++i)
            {
                const auto& t=rows[i].Tree;
                stems[i]={t.Id,A::Serial(models[i]),t.X,t.Y,lod,slots[i]};
            }
            B::FPage guard,page;
            Check(!guard.Build(-1,0,stems,B::FLimits{},layout));
            layout.AllowBirch=true;
            Check(page.Build(-1,0,stems,B::FLimits{},layout) && page.BatchCount==3);
            for (unsigned b=0;b<page.BatchCount;++b)
            {
                const auto& section=page.Batches[b];
                Check(section.Binding==b);
                for (unsigned n=0;n<section.Count;++n)
                {
                    const unsigned i=page.Order[section.First+n];
                    const auto& row=rows[i];
                    const auto key=A::Serial(models[i]);
                    const L::S::Basis basis(row,key,-1,0);
                    const A::Output offer{tissues[b],basis.Phase};
                    Check(L::Channel(b,offer,basis) && !L::Channel((b+1)%3,offer,basis));
                    const bool built=b==0 ? M::Build(std::get<M::Plan>(models[i]),lod,mesh) :
                        b==1 ? A::Maple::Build(std::get<A::Maple::Plan>(models[i]),lod,mesh) :
                               A::Birch::Build(std::get<A::Birch::Plan>(models[i]),lod,mesh);
                    Check(built && page.AcceptMesh(b,n,mesh,b));
                    Check(Living::MixedTrial::Emitted(batch,i,offer,mesh));
                    auto stale=offer;
                    stale.Phase+=1./1024.;
                    Check(!Living::MixedTrial::Emitted(batch,i,stale,mesh));
                    stale=offer;
                    stale.Material=tissues[(b+1)%3];
                    Check(!Living::MixedTrial::Emitted(batch,i,stale,mesh));
                    Check(!Living::MixedTrial::Emitted(batch,(i+1)%4,offer,mesh));
                    auto marker=L::Remember(mesh,row.Tree.Form);
                    const unsigned count=unsigned(mesh.Vertices.size());
                    const auto check=[&](unsigned slot,unsigned broken)
                    {
                        return L::ReadSpecies(row,key,slot,lod,count,marker,[&](unsigned j)
                        {
                            const auto& v=mesh.Vertices.at(j);
                            const auto p=basis.Point(v.X,v.Y,v.Z);
                            return L::Sample{{v.X,v.Y,v.Z},{double(float(p[0]))-1600.,
                                double(float(p[1])),double(float(p[2]))+(broken==j ? .31 : 0.)}};
                        }).has_value();
                    };
                    Check(check(b,count) && !check((b+1)%3,count));
                    Check(!check(b,count-1) && !check(b,count/2));
                    for (unsigned ring=4;ring<=7;++ring)
                        Check(!check(b,ring*(L::GripSides[lod]+1)));
                    marker.Serial^=1;
                    Check(!check(b,count));
                    ++measured;
                }
            }
            Check(page.Ready());
        }
    }
    Check(measured==96);
    std::puts("PASS 96 synthesized poses with three material sections");
}
