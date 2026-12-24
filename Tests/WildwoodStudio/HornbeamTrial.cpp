#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "ScannedBounds20261224.h"
#include <cassert>
#include <cstdio>
#include <map>
namespace A=WildwoodStudio::ForestArt;
int main()
{
    auto base=NativeGroundReadbackFixture();base.SpatialLayers=true;
    auto trial=base;
    // Actual original native inventory dimensions; not a motion approval.
    trial.Scans[unsigned(A::Role::Hornbeam)][0]={14.801641846,12.115783691,15.205216064};
    trial.Scans[unsigned(A::Role::Hornbeam)][1]={13.586214294,16.376265869,15.898356934};
    trial.Scans[unsigned(A::Role::Hornbeam)][2]={12.547397156,12.925178223,16.655458984};
    for(unsigned i=0;i<3;++i){const auto& d=*trial.Scan(A::Role::Hornbeam,i);trial.HornbeamWidthM[i]=std::sqrt(d.WidthM*d.DepthM);}
    static_assert(A::Mature(A::Role::Hornbeam)&&A::Broadleaf(A::Role::Hornbeam)&&A::StaticMature(A::Role::Hornbeam)&&!A::CC0(A::Role::Hornbeam));
    const auto sample=[](double x,double y){
        const double moisture=.65+.18*std::sin(.03*x+.01*y),exposure=.32+.20*std::sin(.02*y);
        return A::Site{true,12.,0.,0.,0.,1.,0.,moisture,exposure,.85,.63,.14,20.,false,false};
    };
    assert(trial.HornbeamMask==0&&A::HornbeamVariant(trial,sample(0.,0.),1)==3u);
    constexpr std::uint64_t seed=0x57494c44574f4f44ull;
    std::map<std::uint64_t,A::Placement> horns;unsigned spruce=0,aspen=0;
    for(int y=-3;y<=2;++y)for(int x=-3;x<=2;++x){
        trial.HornbeamMask=0;
        const auto ordinary=A::PlanTile(seed,x,y,sample,A::NoExtraClearance{},&base,false,true,true);
        assert(ordinary.Items==A::PlanTile(seed,x,y,sample,A::NoExtraClearance{},&trial,false,true,true).Items);
        trial.HornbeamMask=7;
        const auto privatePlan=A::PlanTile(seed,x,y,sample,A::NoExtraClearance{},&trial,false,true,true);
        const auto full=A::PlanTile(seed,x,y,sample,A::NoExtraClearance{},&trial);
        auto expected=full.Items;std::erase_if(expected,[](const auto& p){return !A::FarLayer(p);});assert(privatePlan.Items==expected);
        for(const auto& p:privatePlan.Items)if(A::Mature(p.Kind)){
            const auto old=std::find_if(ordinary.Items.begin(),ordinary.Items.end(),[&](const auto& q){return q.Id==p.Id;});
            assert(old!=ordinary.Items.end()&&p.X==old->X&&p.Y==old->Y&&p.Z==old->Z);
            if(p.Kind==A::Role::Hornbeam){assert(old->Kind==A::Role::Aspen&&p.Scale>=.92&&p.Scale<=1.08&&p.TargetLengthM==0.&&p.Interaction==A::Contact::Trunk);assert(horns.emplace(p.Id,p).second);}
            else {assert(p==*old);spruce+=unsigned(p.Kind==A::Role::Spruce);aspen+=unsigned(p.Kind==A::Role::Aspen);}
        }
    }
    assert(!horns.empty()&&spruce>0&&aspen>0);
    for(const auto& [i,a]:horns)for(const auto& [j,b]:horns)if(i<j)assert(std::hypot(a.X-b.X,a.Y-b.Y)>=10.);
    trial.HornbeamMask=2;
    for(unsigned i=0;i<1000;++i)assert(A::HornbeamVariant(trial,sample(0.,0.),i)==1);
    std::printf("private fixture stable native-scale Hornbeam=%zu spruce=%u remaining aspen=%u, default off identical, subset exact\n",horns.size(),spruce,aspen);
}
