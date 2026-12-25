#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include <cassert>
#include <cstdio>
#include <map>
namespace A=WildwoodStudio::ForestArt;
static A::Site site(double x,double y){
    const double c=.33+.20*std::sin(x*.027)*std::cos(y*.031);
    const bool wet=std::abs(x+40.)<3.;
    return {true,12.,wet?1.:0.,0.,0.,1.,0.,.55,.50,c,.45,.18,std::abs(x+40.),wet,wet};
}
int main(){
    using A::Role;A::CrownMetrics Base{{5.,4.,3.},{5.,4.,3.}};
    Base.SpatialLayers=true;Base.GeologicalLayers=true;Base.CC0Production=true;
    for(unsigned k=0;k<unsigned(Role::Count);++k)for(unsigned v=0;v<A::Variants(Role(k));++v)
        Base.Scans[k][v]={1.,1.,1.};
    for(auto r:{Role::Spruce,Role::Aspen})for(unsigned v=0;v<3;++v)Base.Scans[unsigned(r)][v]={5.,4.,17.};
    A::CrownMetrics Trial=Base;Trial.OakCohort=true;
    Trial.Scans[unsigned(Role::OakCohort)][0]={4.567056,4.251981,17.686819};
    // Fixture-only dimensions, not a native wood-profile receipt.
    Trial.OakProxyRadiusM=.15;Trial.OakProxyHalfHeightM=1.;
    std::map<std::uint64_t,A::Placement> Oaks;unsigned accepted=0;
    for(int y=-4;y<=4;++y)for(int x=-4;x<=4;++x){
        const auto b=A::PlanTile(92461,x,y,site,A::NoExtraClearance{},&Base,false,true,true);
        const auto p=A::PlanTile(92461,x,y,site,A::NoExtraClearance{},&Trial,false,true,true);
        auto old=p.Items;std::erase_if(old,[](const auto& q){return q.Kind==Role::OakCohort;});
        assert(old==b.Items&&p.OakSampled==9&&p.OakAccepted<=1);
        assert(p.Items==A::PlanTile(92461,x,y,site,A::NoExtraClearance{},&Trial,false,true,true).Items);
        for(const auto& q:p.Items)if(q.Kind==Role::OakCohort){
            assert(A::Owns(q,x,y)&&q.Variant==0&&q.Scale==1.&&q.Interaction==A::Contact::Trunk);
            assert(site(q.X,q.Y).WaterDepthM==0.&&q.OakProxyRadiusM==.15&&q.OakProxyHalfHeightM==1.);
            for(const auto& o:old)assert(!A::PhysicalConflict(q,o));
            assert(Oaks.emplace(q.Id,q).second);++accepted;
        }
    }
    assert(accepted>0);
    for(const auto& [id,p]:Oaks)for(const auto& [other,q]:Oaks)if(id!=other)assert(std::hypot(p.X-q.X,p.Y-q.Y)>=10.);
    auto invalid=Trial;invalid.OakProxyRadiusM=0.;assert(A::PlanTile(92461,0,0,site,A::NoExtraClearance{},&invalid,false,true,true).OakAccepted==0);
    std::printf("PASS source-only Oak gap cohort %u stable added trees across signed tiles; canonical old far plan unchanged\n",accepted);
}
