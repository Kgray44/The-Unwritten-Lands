// Exercise actual Arbor geometry on Biosphere's immutable T3 preview. No
// placement changes, extra world state, editor or game dependency.
#include "RegionalFixture.h"
#include "Verdant/Arbor/StandMeshes.h"
#include <cstdio>
#include <iostream>
#include <iomanip>
#include <memory>
#include <set>

int main(int argc,char** argv)
{
    auto world=V::Generate({1166,512.,84.});
    if (!world.Valid() || world.Digest!=0xed5ba057u) return 1;
    Trial trial(world);
    std::cout<<std::setprecision(17);
    if (argc==2 && std::string_view(argv[1])=="--ground")
    {
        double x,y;
        while (std::cin>>x>>y)
        {
            const double z=trial.Ground(x,y);
            if (!std::isfinite(z)) return 2;
            std::cout<<z<<'\n';
        }
        return std::cin.eof() ? 0 : 3;
    }
    if (argc!=1) return 4;
    auto plan=std::make_unique<R::Plan>();
    std::set<B::Key> seen;
    int bodies=0;
    for (int y=-5;y<10;++y)
    for (int x=-10;x<10;++x)
    {
        const auto input=trial.Input(x,y);
        plan->Reset();
        auto status=B::Status::Pending;
        for (int turn=0;turn<22 && status==B::Status::Pending;++turn)
            status=plan->Advance(input,world,trial);
        const auto* tile=plan->Resolve(input,trial);
        if (!tile || status!=B::Status::Ready) return 5;
        for (const auto& p:tile->Trees())
        {
            const auto* asset=Verdant::Arbor::Stand::MeshFor(p.Form);
            if (!asset || p.Id!=R::TrunkId(p.I,p.J) || !seen.insert(p.Id).second ||
                p.Intent==R::Collision::RequiresAuthority || !trial.Support(p).value_or(false)) return 6;
            bodies+=int(p.Intent==R::Collision::ExistingProxy);
            std::cout<<p.Form<<' '<<p.I<<' '<<p.J<<' '<<p.X<<' '<<p.Y<<' '
                     <<p.Z<<' '<<p.Yaw<<' '<<p.Scale<<' '<<p.Root<<' '<<p.Crown<<'\n';
        }
    }
    return seen.size()==204 && bodies==178 ? 0 : 7;
}
