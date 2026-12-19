#include "RegionalFixture.h"
#include "Verdant/Biosphere/RegionalContact.h"
#include "Verdant/Arbor/StandMeshes.h"
#include <cstdio>
#include <memory>
#include <string_view>

int main()
{
    using A=R::Admission;
    auto world=V::Generate({1166,512.,84.});
    Trial t(world);
    auto plan=std::make_unique<R::Plan>();
    auto patch=std::make_unique<R::PatchSlots>();
    int trees=0,herbs=0,held=0,live=0,wet=0;
    R::Tree example{};
    for (int x=-2;x<2;++x)
    for (int y=-1;y<=0;++y)
    for (int k=0;k<16;++k)
    {
        const auto ticket=t.Input(x*4+k%4,y*4+k/4);
        plan->Reset();
        for (int n=0;n<20;++n) plan->Advance(ticket,world,t,patch.get());
        const auto* out=plan->Resolve(ticket,t);
        assert(out);
        const auto read=[&](double u,double v)->std::optional<R::Contact>{
            ++live;
            const auto field=world.At(u,v);
            if (!field) return {};
            return R::Contact{t.Ground(u,v),std::tan(field->SlopeRad),t.Clear(u,v,0.).value()};
        };
        for (const auto& p:out->Trees())
        {
            const auto* mesh=R::LibraryTree::MeshFor(p.Form);
            const auto* form=R::LibraryTree::Find(p.Form);
            assert(mesh && mesh->Revision && form && std::string_view(form->Variant)==mesh->Variant);
            const auto test=R::Check(p,read);
            if (test==A::Ground) ++held;
            else if (test==A::Wet) ++wet;
            else assert(test==A::Ready);
            if (!example.Id && test==A::Ready && p.Intent==R::Collision::ExistingProxy) example=p;
            ++trees;
        }
        for (const auto& p:out->Layer.Plants())
        {
            const auto test=R::Check(p,read);
            if (test==A::Wet) ++wet;
            else assert(test==A::Ready);
            ++herbs;
        }
    }
    assert(example.Id && herbs>0);
    int samples=0;
    const auto read=[&](double,double)->std::optional<R::Contact>{
        return R::Contact{example.Z,0.,++samples!=9};
    };
    assert(R::Check(example,read)==A::Wet && samples==9);
    assert(R::Check(example,[](double,double){return std::optional<R::Contact>{};})==A::Missing);
    auto bad=example;
    bad.Radius+=.01;
    assert(R::Check(bad,read)==A::Profile);
    bad=example;
    bad.X=14.;
    bad.Y=3.;
    bad.Clearance=1.;
    assert(!R::Approach(bad));
    bad=example;
    bad.Z+=.011;
    assert(R::Check(bad,read)==A::Ground);
    std::printf("tiles=128 trees=%d herbs=%d samples=%d ground_holds=%d wet_holds=%d\n",
        trees,herbs,live,held,wet);
    std::printf("example=%016llx cell=%d,%d form=%u xyz=%.5f,%.5f,%.5f yaw=%.4f scale=%.5f root=%.5f crown=%.5f\n",
        example.Id,example.I,example.J,example.Form,example.X,example.Y,example.Z,example.Yaw,example.Scale,example.Root,example.Crown);
}
