#include "../../Source/UnwrittenLands/Landscape/MixedFrame.h"
#include <cassert>

namespace L=Living::MixedFrame;
namespace A=L::A;
namespace F=L::F;
namespace R=L::R;
namespace M=L::M;

// Portable controls only. No claims of accepted roots, engine packing,
// contact, occlusion or motion. The live adapter must use RegisteredAt.
int main()
{
    constexpr F::Ticket k{204,2,3,4,5,6};
    M::Mesh mesh;
    for (unsigned code:{101u,202u,203u})
    for (double yaw:{0.,179.9,359.9})
    for (double scale:{.90,1.06})
    {
        F::Row row{};
        row.Tree={F::Id(k.Seed,-1,0),code,-.001,1.,409.27,scale,yaw};
        const auto& t=row.Tree;
        const auto* maple=A::Maple::Find(code);
        const M::Input input{t.Id,code,scale,yaw,.62,.78,.28,.7,.48,.72,0.,0.,0.,0.,.28,0.};
        row.RootM=1.15*scale;
        row.HeightM=(maple ? maple->HeightM : M::Plan::HeightM)*scale;
        row.CrownM=(maple ? maple->CrownM : M::Plan::CrownM)*scale;
        row.Mount=maple ? F::Seat::Bankwood : F::Seat::Canopy101;
        row.Solid=true;
        A::Record record;
        if (maple) record=A::Maple::Resolve(input).value();
        else record=M::Resolve(input).value();
        assert(A::Compatible(row,record));
        for (unsigned lod=0;lod<4;++lod)
        {
            const auto key=A::Serial(record);
            const L::S::Basis basis(row,key,-1,0);
            const unsigned binding=maple ? 1u : 0u;
            A::Output offer{maple ? A::Tissue::SugarMaple : A::Tissue::Spruce,basis.Phase};
            assert(L::Channel(binding,offer,basis));
            assert(!L::Channel(binding^1u,offer,basis) && !L::Channel(2,offer,basis));
            offer.Phase+=1./1024.;
            assert(!L::Channel(binding,offer,basis));
            const bool ok=maple ? A::Maple::Build(std::get<A::Maple::Plan>(record),lod,mesh) :
                                  M::Build(std::get<M::Plan>(record),lod,mesh);
            assert(ok && mesh.Key==key && mesh.Id==t.Id && mesh.Lod==lod);
            const unsigned size=unsigned(mesh.Vertices.size());
            double shifted=0.;
            const auto get=[&](unsigned i)
            {
                const auto& v=mesh.Vertices.at(i);
                auto p=basis.Point(v.X,v.Y,v.Z);
                return L::Sample{{v.X,v.Y,v.Z},{double(float(p[0]))-1600.+shifted,
                    double(float(p[1])),double(float(p[2]))}};
            };
            const auto frame=L::Observe(lod,size,get);
            assert(frame && R::Fits(t,*frame,row.CrownM,row.HeightM));
            shifted=.3;
            const auto moved=L::Observe(lod,size,get);
            assert(moved && !R::Fits(t,*moved,row.CrownM,row.HeightM));
            assert(!L::Observe(lod,1,get) && !L::Observe(4,size,get));
            assert(!L::Observe(lod,size,[&](unsigned i){auto s=get(i);s.Local.X+=.01;return s;}));
        }
    }
}
