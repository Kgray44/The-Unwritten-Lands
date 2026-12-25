#pragma once
#include "StudioBiomeRecipe.h"
#include <iomanip>
namespace Unwritten::Hanami
{
using WildwoodStudio::TerrainSample;
using WildwoodStudio::TerrainRecipe;
namespace Map=WildwoodStudio::BiomeRecipe;
inline constexpr std::uint32_t YoshinoLineage=Map::SignatureLineage::YoshinoCherry;
inline constexpr std::uint32_t WalkRevision=1u;
struct Point{double X=0.,Y=0.,Z=0.;};
struct Walk
{
    Point Approach{},Grove{},Bank{},WetReach{},Meadow{};
    bool Found=false,MeadowFound=false;
    // Planning only. A real route must still prove actual dry terrain, seats,
    // physical foliage clearance and traversal in both directions.
    bool NativeTraversal=false,LakeQualified=false,IslandQualified=false;
};
inline bool Dry(const TerrainSample& s)
{
    return s.Valid&&!s.Wet&&!s.Channel&&!s.Pond&&std::isfinite(s.HeightM+s.Slope+s.WaterDepthM+s.NormalZ)&&
        s.WaterDepthM>=0.&&s.WaterDepthM<=.001&&s.Slope>=0.&&s.Slope<=.30&&s.NormalZ>=.94;
}
inline bool GroveHabitat(const TerrainSample& s)
{
    return Dry(s)&&std::isfinite(s.Moisture+s.Exposure+s.CanopyPotential+s.RockPotential+s.DrainageDistanceM)&&
        s.Moisture>=.34&&s.Moisture<=.90&&s.Exposure>=.24&&s.Exposure<=.78&&s.CanopyPotential>=.18&&s.CanopyPotential<=.82&&
        s.RockPotential<=.65&&s.DrainageDistanceM>=2.&&s.DrainageDistanceM<=26.;
}
inline bool RealWater(const TerrainSample& s){return s.Valid&&s.Wet&&(s.Channel||s.Pond)&&std::isfinite(s.WaterDepthM)&&s.WaterDepthM>.08;}
inline double Distance(const Point& a,const Point& b){return std::hypot(a.X-b.X,a.Y-b.Y);}
template<class Sample> bool DryLine(const Point& a,const Point& b,Sample&& sample)
{
    const double d=Distance(a,b);if(!std::isfinite(d)||d<2.||d>32.)return false;
    const int steps=int(std::ceil(d));for(int i=0;i<=steps;++i){const double t=double(i)/double(steps);if(!Dry(sample(a.X+(b.X-a.X)*t,a.Y+(b.Y-a.Y)*t)))return false;}
    return true;
}
// Bounded, geometry-driven, no fixed coordinates or fake river. Sample callback
// belongs to existing terrain owner; candidate search never writes terrain.
// Native adaptive mesh and physical walk validation are a separate checkpoint.
template<class Sample> Walk Discover(const TerrainRecipe& terrain,Sample&& sample)
{
    if(!terrain.Valid()||terrain.HalfExtentM>512.)return {};
    Walk best;double score=-1.;const int bound=int(std::floor((terrain.HalfExtentM-40.)/8.));
    for(int y=-bound;y<=bound;++y)for(int x=-bound;x<=bound;++x){
        const double X=x*8.,Y=y*8.;const auto q=sample(X,Y);if(!GroveHabitat(q))continue;Point grove{X,Y,q.HeightM};
        for(int d=0;d<8;++d){const double angle=d*3.141592653589793/4.;const double vx=std::cos(angle),vy=std::sin(angle);Point wet{};bool water=false;
            for(double distance:{6.,10.,14.,18.,22.,26.}){const double wx=X+vx*distance,wy=Y+vy*distance;const auto w=sample(wx,wy);if(RealWater(w)){wet={wx,wy,w.WaterSurfaceM};water=true;break;}}
            if(!water)continue;Point bank{};bool dryBank=false;
            for(double off:{2.,3.,4.,5.}){const double bx=wet.X-vx*off,by=wet.Y-vy*off;const auto b=sample(bx,by);if(Dry(b)&&b.HeightM>wet.Z+.05&&b.HeightM<wet.Z+2.&&Distance(grove,{bx,by,b.HeightM})>=2.){bank={bx,by,b.HeightM};dryBank=true;break;}}
            if(!dryBank||!DryLine(grove,bank,sample))continue;
            Point approach{};bool dark=false;for(double distance:{12.,16.,20.,24.}){const double ax=X-vx*distance,ay=Y-vy*distance;const auto a=sample(ax,ay);const Point p{ax,ay,a.HeightM};
                if(Dry(a)&&a.CanopyPotential>=.54&&a.Exposure<=.55&&DryLine(p,grove,sample)){approach=p;dark=true;break;}}
            if(!dark)continue;const double rank=1.-std::abs(q.Moisture-.60)-std::abs(q.Exposure-.45)-q.Slope*.8+(.1*q.CanopyPotential);
            if(rank<=score)continue;score=rank;best={approach,grove,bank,wet,{},true,false,false,false,false};
            for(int side:{-1,1})for(double distance:{12.,16.,20.,24.}){const double mx=X+side*vy*distance,my=Y-side*vx*distance;const auto m=sample(mx,my);const Point p{mx,my,m.HeightM};
                if(Dry(m)&&m.CanopyPotential<=.30&&m.Exposure>=.60&&m.HeightM>bank.Z+.4&&DryLine(grove,p,sample)){best.Meadow=p;best.MeadowFound=true;break;}}
        }
    }
    return best;
}
// Native palette is deliberately absent from this authoring recipe. Yoshino's
// lineage is a signature of hardwood, not a new arbitrary wood type or Aspen
// fallback. Existing Frozen owner leaves this unbound until actual asset proof.
inline std::optional<Map::Recipe> AuthorRecipe(const TerrainRecipe& terrain,const Walk& walk)
{
    if(!walk.Found||!terrain.Valid())return {};
    Map::Recipe out;out.Name="rosewater-first-walk-study";out.Size=walk.MeadowFound?4:3;
    auto& back=out.Regions[0];back.Name="dark-mixed-background";back.Background=true;back.Definition.RegionId=0x48410111u;back.Definition.Normal=back.Definition.Targets.Wildwood;
    auto local=[&](std::size_t i,const char* name,std::uint32_t id,Point p,double inner,double outer,double jitter){auto& r=out.Regions[i];r.Name=name;r.Definition.RegionId=id;r.Definition.Normal=back.Definition.Normal;r.X=p.X;r.Y=p.Y;r.InnerM=inner;r.OuterM=outer;r.JitterM=jitter;};
    local(1,"flowering-benches",0x48410112u,walk.Grove,18.,42.,6.);
    auto& g=out.Regions[1].Definition;g.Accent={YoshinoLineage,.86,4.,23.,.25};
    using F=Map::Family;g.Targets.Rows[unsigned(F::Hardwood)]={13,73,11,3,69,78,74,61,28,44,85,44,65};
    g.Targets.Rows[unsigned(F::Mixed)]={30,55,12,3,57,75,68,63,32,48,82,46,58};
    g.Targets.Rows[unsigned(F::Young)]={20,51,27,2,21,82,63,82,47,65,64,30,48};
    // The actual dry lake bench is frequently classified as riparian/marsh by
    // its moist habitat. Author its local canopy there too, rather than only
    // the almost absent generic hardwood/mixed families. Retain alder/willow
    // opportunity and all independent wet/channel, slope and root-seat gates.
    g.Targets.Rows[unsigned(F::Riparian)]={12,67,11,10,69,94,83,77,30,45,85,44,96};
    g.Targets.Rows[unsigned(F::Marsh)]={5,52,8,35,58,82,70,82,51,65,75,43,97};
    g.Targets.Rows[unsigned(F::Mossy)]={16,65,9,10,78,90,83,72,19,31,89,53,100};
    g.Targets.Rows[unsigned(F::OldGrowth)]={24,61,10,5,88,86,84,51,15,28,94,67,89};
    local(2,"stream-shelter",0x48410113u,walk.Bank,4.,18.,3.);
    auto& b=out.Regions[2].Definition;b.Accent={YoshinoLineage,.62,4.,23.,.30};
    b.Targets.Rows[unsigned(F::Riparian)]={13,59,10,18,63,87,76,87,44,56,85,63,92};
    b.Targets.Rows[unsigned(F::Mossy)]={20,62,8,10,73,82,77,69,18,31,89,54,100};
    b.Targets.Rows[unsigned(F::Marsh)]={5,42,8,45,49,65,57,91,58,72,73,46,98};
    if(walk.MeadowFound){local(3,"sunlit-meadow",0x48410114u,walk.Meadow,5.,22.,4.);auto& m=out.Regions[3].Definition;m.Targets.Rows[unsigned(F::Meadow)]={12,20,61,7,20,3,3,17,100,88,14,5,14};m.Targets.Rows[unsigned(F::Clearing)]={22,34,39,5,32,14,19,66,90,73,36,18,33};}
    return out.Fingerprint(terrain)?std::optional<Map::Recipe>(out):std::nullopt;
}
// Existing v1 biome data grammar, round-trip through the real owner parser.
// No private files, paths or licence are specified by the text.
inline void WriteRecipe(std::ostream& o,const Map::Recipe& recipe)
{
    o.imbue(std::locale::classic());o<<std::setprecision(17)<<"biome-map 1 "<<recipe.Name<<'\n';
    for(std::size_t i=0;i<recipe.Size;++i){const auto& r=recipe.Regions[i];const auto& d=r.Definition;const auto& c=d.Normal;
        o<<"region "<<d.RegionId<<' '<<r.Name<<' '<<(r.Background?"background":"local")<<' '<<r.X<<' '<<r.Y<<' '<<r.InnerM<<' '<<r.OuterM<<' '<<r.JitterM<<' '<<c.OffsetC<<' '<<c.Rainfall<<' '<<c.WindX<<' '<<c.WindY<<' '<<c.Storminess<<' '<<c.TreelineM<<'\n';
        for(std::size_t f=0;f<Map::FamilyNames.size();++f){const auto& p=d.Targets.Rows[f];o<<"family "<<r.Name<<' '<<Map::FamilyNames[f];for(auto v:{p.Conifer,p.Hardwood,p.Pioneer,p.Wetwood,p.Age,p.Density,p.Closure,p.Shrub,p.Grass,p.TuftHeight,p.Litter,p.Deadwood,p.Moss})o<<' '<<unsigned(v);o<<'\n';}
        if(d.Accent.LineageId)o<<"accent "<<r.Name<<' '<<d.Accent.LineageId<<' '<<d.Accent.ShareOfHardwood<<' '<<d.Accent.MinTemperatureC<<' '<<d.Accent.MaxTemperatureC<<' '<<d.Accent.MinSoil<<'\n';
    }
}
}
