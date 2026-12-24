#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <set>
namespace A=WildwoodStudio::ForestArt;
static A::Site sample(double x,double y)
{
    const double slope=.12+.31*std::abs(std::sin(x*.025)*std::cos(y*.02));
    const double wet=.35+.53*std::abs(std::sin(x*.018+y*.023));
    const double e=.24+.57*std::abs(std::sin(x*.03-y*.017));
    const double channel=std::abs(x-4.*std::sin(y*.03));
    return {true,12.+std::sin(x*.02)*3.+std::cos(y*.025)*2.,channel<1.?1.:0.,slope/std::sqrt(1.+slope*slope),0.,1./std::sqrt(1.+slope*slope),slope,wet,e,.25+.70*wet,.25+.70*wet,.22+.69*std::abs(std::cos(x*.025+y*.04)),channel,channel<1.,channel<2.};
}
int main()
{
    using A::Role;const A::CrownMetrics metrics{{8.,6.,4.},{5.,3.,2.}};assert(metrics.Valid());
    const A::Site clearing{true,12.,0.,0.,0.,1.,0.,.35,.95,.05,.15,.10,10.,false,false};
    const A::Site closed{true,12.,0.,0.,0.,1.,0.,.8,.15,.95,.80,.10,10.,false,false};
    assert(A::CanopyAdmission(closed)>10.*A::CanopyAdmission(clearing));auto edge=closed;edge.DrainageDistanceM=2.;assert(A::CanopyAdmission(edge)<.52*A::CanopyAdmission(closed));
    std::array<unsigned,3> variants{};for(unsigned i=0;i<10000;++i)++variants[A::CrownVariant(Role::Spruce,i,closed,1.,&metrics)];assert(variants[0]>variants[2]&&variants[1]>variants[2]&&variants[2]>0);
    std::map<std::uint64_t,A::Placement> all;std::array<unsigned,unsigned(Role::Count)> roles{};unsigned patches=0,children=0,peak=0;
    // Repeat in reverse tile order to prove canonical global ownership and
    // signed boundaries. Neither visits nor rendering state affect outcomes.
    std::map<std::pair<int,int>,std::vector<A::Placement>> plans;
    for(int y=-3;y<=3;++y)for(int x=-3;x<=3;++x)
    {
        const auto p=A::PlanTile(53008,x,y,sample,A::NoExtraClearance{},&metrics);
        assert(p.Items.size()<=A::TileBudget);peak=std::max(peak,unsigned(p.Items.size()));patches+=p.AcceptedAssemblies;
        plans[{x,y}]=p.Items;
        for(const auto& v:p.Items)
        {
            assert(A::Owns(v,x,y)&&v.Variant<A::Variants(v.Kind));assert(all.emplace(v.Id,v).second);++roles[unsigned(v.Kind)];
            assert(sample(v.X,v.Y).WaterDepthM<.05&&!sample(v.X,v.Y).Channel);
            assert(std::abs(v.Z+v.EmbedM-sample(v.X,v.Y).HeightM)<1.e-9);
            if(v.Group!=A::Assembly::Canopy)++children;
            if(A::Mature(v.Kind))assert(v.Scale>=.9&&v.Scale<=1.36&&v.Interaction==A::Contact::Trunk);
        }
    }
    for(int y=3;y>=-3;--y)for(int x=3;x>=-3;--x)assert(A::PlanTile(53008,x,y,sample,A::NoExtraClearance{},&metrics).Items==plans.at({x,y}));
    for(const auto& [id,p]:all)for(const auto& [other,q]:all)
    {
        if(id>=other||std::abs(p.X-q.X)>4.5||std::abs(p.Y-q.Y)>4.5)continue;
        if(p.AssemblyId==q.AssemblyId&&(p.Interaction==A::Contact::None||q.Interaction==A::Contact::None))continue;
        // Fitted long real geometry uses measured oriented rectangular
        // clearance, not a radius equal to half its entire length.
        if(A::FittedLong(p)||A::FittedLong(q))assert(!A::PhysicalConflict(p,q));
        else assert(std::hypot(p.X-q.X,p.Y-q.Y)+1.e-8>=A::Gap(p.Kind,q.Kind,p.Interaction,q.Interaction,p.HeelRadiusM,q.HeelRadiusM));
    }
    assert(roles[unsigned(Role::Spruce)]>0&&roles[unsigned(Role::Aspen)]>0&&roles[unsigned(Role::Fern)]>100&&roles[unsigned(Role::Grass)]>100&&roles[unsigned(Role::Moss)]>10&&roles[unsigned(Role::Root)]>10&&roles[unsigned(Role::Deadwood)]>0&&roles[unsigned(Role::Stone)]>0);
    assert(patches>100&&children>1000);assert(roles[unsigned(Role::Aspen)]+roles[unsigned(Role::Spruce)]>=205);
    const auto blocked=A::PlanTile(53008,1,1,sample,[](const A::Placement&){return false;});assert(blocked.Items.empty());
    const auto a=A::PlanTile(53008,1,1,sample),b=A::PlanTile(53009,1,1,sample);assert(a.Items!=b.Items);
    std::printf("PASS 49 signed tiles: %zu placements, %u accepted root assemblies, %u children, peak %u; spruce=%u aspen=%u fern=%u grass=%u moss=%u root=%u wood=%u rock=%u\n",all.size(),patches,children,peak,roles[0],roles[1],roles[4],roles[5],roles[7],roles[9],roles[10],roles[8]);
}
