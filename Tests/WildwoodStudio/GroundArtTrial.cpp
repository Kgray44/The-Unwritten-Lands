#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "ScannedBounds20261224.h"
#include "CC0FreshBounds20261224.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <set>
namespace A=WildwoodStudio::ForestArt;
using A::Role;
int main(){
    auto base=NativeGroundReadbackFixture();PopulateCC0ActualBounds(base);base.SpatialLayers=true;base.GeologicalLayers=true;
    auto enabled=base;enabled.GroundArtTrial=true;
    // Actual independent native-FBX source dimensions (metres), not a claimed
    // native fresh readback. Production table awaits exact real fresh receipt.
    const A::ScanDimensions branch[]={{.3230637,1.2991529,.3409853},{.1511638,1.0385038,.1418874},{.13056898,.7771259,.1432598}};
    const A::ScanDimensions grass[]={{.1191219,.1197624,.1569304},{.179127,.1992684,.179564},{.2616771,.2495103,.2316615},{.3173761,.3619257,.2603765},{.3555693,.4332466,.4032361}};
    const A::ScanDimensions broad[]={{.2757268,.2282358,.1858516},{.251713,.306658,.1445283},{.257147,.18634,.1755874},{.1867366,.2229275,.1494979},{.1882798,.2163059,.1236582}};
    for(unsigned i=0;i<3;++i)enabled.Scans[unsigned(Role::GroundBranch)][i]=branch[i];
    for(unsigned i=0;i<5;++i){enabled.Scans[unsigned(Role::GroundTuft)][i]=grass[i];enabled.Scans[unsigned(Role::GroundCelandine)][i]=broad[i];}
    std::map<std::uint64_t,A::Placement> all;unsigned branchCount=0,tuftCount=0,broadCount=0;
    for(int habitat=0;habitat<3;++habitat){
        const auto sample=[&](double x,double y){const double gx=.04,gy=.02,n=std::sqrt(1.+gx*gx+gy*gy);
            const bool wet=std::abs(x)<1.;
            return A::Site{true,10.+gx*x+gy*y,wet?.1:0.,-gx/n,-gy/n,1./n,std::hypot(gx,gy),
                habitat==0?.34:.88,habitat==0?.87:.24,habitat==0?.15:.80,habitat==0?.08:.20,.12,std::abs(x)+3.,wet,wet};};
        for(int y=-3;y<=3;++y)for(int x=-4;x<=4;++x){
            const auto original=A::PlanTile(53008+std::uint64_t(habitat),x,y,sample,A::NoExtraClearance{},&base);
            const auto trial=A::PlanTile(53008+std::uint64_t(habitat),x,y,sample,A::NoExtraClearance{},&enabled);
            auto unchanged=trial.Items;std::erase_if(unchanged,[](const auto& p){return A::GroundAccent(p.Kind);});
            assert(unchanged==original.Items&&trial.Items.size()<=A::TileBudget&&trial.GroundAccents<=12);
            const auto farBase=A::PlanTile(53008+std::uint64_t(habitat),x,y,sample,A::NoExtraClearance{},&base,false,true,true);
            const auto farTrial=A::PlanTile(53008+std::uint64_t(habitat),x,y,sample,A::NoExtraClearance{},&enabled,false,true,true);
            assert(farBase.Items==farTrial.Items);
            for(const auto& p:trial.Items)if(A::GroundAccent(p.Kind)){
                assert(all.emplace(p.Id,p).second&&A::Owns(p,x,y)&&!sample(p.X,p.Y).Wet&&!A::FarLayer(p));
                assert(p.Scale>=.92&&p.Scale<=1.08);
                branchCount+=unsigned(p.Kind==Role::GroundBranch);tuftCount+=unsigned(p.Kind==Role::GroundTuft);broadCount+=unsigned(p.Kind==Role::GroundCelandine);
                if(p.Kind==Role::GroundBranch){assert(p.Interaction==A::Contact::None&&p.Variant!=0&&p.EmbedM<=.065);}
                else assert(p.Interaction==A::Contact::Rooted&&A::Rooted(p.Kind));
            }
            assert(A::PlanTile(53008+std::uint64_t(habitat),x,y,sample,A::NoExtraClearance{},&enabled).Items==trial.Items);
        }
    }
    assert(tuftCount>0&&broadCount>0&&branchCount>0);
    std::printf("Ground accents append-only: %u branch, %u tuft, %u broadleaf; exact existing/far plans preserved\n",branchCount,tuftCount,broadCount);
}
