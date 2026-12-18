#pragma once
#include "Erosion.h"


namespace Terra
{
// A field evaluation costs a few samples of the existing seeded coast.
// Units are metres in the island frame. The roll of the bedding follows
// the same dip as the Windward exposure. Lithology, benches, ice-carved
// profiles and drainage influence are artistic, not a history simulation.
constexpr Coast::U32 RegionalVersion=0x54520101u;
inline Form Region(const Coast::Field& f,int x,int y,const Boundary& b)
{
    using Coast::Ramp;
    using Coast::Mix;
    const double scale=512./f.Radius;
    const double u=x*scale,v=y*scale;
    const auto coast=Coast::LandformV3::ExposureAt(f,u,v);
    const double z=b.FloorM;
    const double joint=f.Noise(x,y,8.,7210);
    const double dip=z-.118*y+.09*x+.8*joint;
    const double competence=.5+.5*f.Noise(x+.26*y,dip*6.,37.,7211);
    const double hard=std::clamp(.18+.55*competence+.22*coast.Rock+.08*joint,0.,1.);
    const auto rock=hard>.72?Rock::Quartzite:hard>.45?Rock::Slate:Rock::Sandstone;

    // Follow the long folded spine in CoastLandform. A broader mantle
    // under a narrow resistant cap keeps separate crests and foothills.
    const double a=u+39.*f.Noise(u,v,148.,1),d=v+34.*f.Noise(u,v,120.,2);
    const double fold=std::abs(f.Noise(a,d,134.,5));
    const double upland=Ramp(17.,54.,z);
    const double crest=(1.-Ramp(.015,.21,fold))*(.68+.32*competence);
    const double shoulder=1.-Ramp(.12,.48,fold);
    const double ridge=(11.5*crest+4.8*shoulder)*Ramp(22.,80.,f.Relief);
    // A broad glacial trough along a gently turning transverse weakness.
    // Flatten its floor, steepen its sides, leave hanging rock benches.
    const double valley=std::abs(f.Noise(a+.22*d,d,177.,7212));
    const double ice=1.-Ramp(.038,.245,valley);
    const double bench=Ramp(.14,.21,valley)*(1.-Ramp(.22,.31,valley));
    const double trough=ice*std::clamp((z-25.)*.31,0.,13.);
    const double plateau=Ramp(.4,.8,hard)*Ramp(51.,81.,z);
    const double high=Mix(ridge*(1.-ice),5.2+.18*(78.-z),.55*plateau*(1.-ice))
        -trough+2.1*bench*hard;

    // Valley walls and old terraces outside the real channel envelope.
    // Never determine the position, stage or depth of the channel here.
    double side=0.;
    if (b.ChannelM)
    {
        const double r=*b.ChannelM;
        const double wall=Ramp(18.,34.,r)*(1.-Ramp(39.,74.,r));
        const double lip=Ramp(24.,27.,r)*(1.-Ramp(31.,36.,r));
        side=(wall*(2.8+4.6*hard)+1.45*lip)*Ramp(4.,22.,z);
    }
    const double sea=b.CoastM ? 1.-Ramp(12.,59.,*b.CoastM) : 0.;
    const double cliff=sea*coast.Cliff*Ramp(2.,13.,z);
    const double coastRise=cliff*(4.4+2.8*hard)-sea*coast.Shelf*1.6*Ramp(5.,11.,z);
    const double layer=dip*.37;
    const double face=std::max({cliff,bench*upland,crest*upland,side*.1});
    const double ledge=Ramp(.16,.39,layer-std::floor(layer))-.5;
    const double rift=1.-Ramp(.014,.165,std::abs(f.Noise(x+.4*y,y,10.,7213)));
    const double split=face*(ledge*1.2*hard-1.65*rift+.65*joint);
    return {high*upland+side+coastRise+split,hard,rock};
}

template<class Read>
Tile RegionalTile(const Key& id,const Read& read,BakeCost& cost)
{
    if (id.FormRevision!=RegionalVersion) { cost={}; return {}; }
    return Bake(id,read,Region,cost);
}

// Mirror the identity Core exposes in Verdant::FRegion (069458f6).
// In v7 the ready lattice digest already hashes the recipe samples.
// Do not rerun RecipeDigest from a placement query.
template<class CoreRegion>
Source Snapshot(const CoreRegion& r)
{
    const auto& w=r.World;
    if (r.AuthoredRevision<=0) return {};
    return {{w.A,w.B,w.C,w.D},{Coast::U32(r.Seed),r.RadiusM,r.ReliefM},r.RecipeVersion,
            r.TerrainDigest,Coast::U32(r.AuthoredRevision),r.TerrainDigest};
}

// A read-only bridge for Verdant::FSite. Only a zero-change field bake
// can enrich the original world. Never infer slope, water, foot contact
// or placement from the preview mesh. Restrict this exact lookup to
// lattice sites, with the same region and observed floor. No writes to Core.
template<class Site>
std::optional<Sample> OriginalSite(const Tile& tile,const Site& site)
{
    const auto& k=tile.Id;
    const auto& r=site.RegionKey;
    const auto& w=r.World;
    if (!tile.Valid() || !k.Base.Valid() || k.FormRevision!=RegionalVersion ||
        k.Settings.Relief!=0. || k.Settings.Hydraulic!=0. || k.Settings.Thermal!=0. ||
        k.Base.World!=std::array<Coast::U32,4>{w.A,w.B,w.C,w.D} ||
        r.RecipeVersion!=k.Base.Recipe || r.TerrainDigest!=k.Base.Digest ||
        r.TerrainDigest!=k.Base.RecipeHash || Coast::U32(r.Seed)!=k.Base.Island.Seed ||
        r.RadiusM!=k.Base.Island.Radius || r.ReliefM!=k.Base.Island.Relief ||
        site.Water.Body!=decltype(site.Water.Body)::Dry || r.AuthoredRevision<=0 ||
        Coast::U32(r.AuthoredRevision)!=k.Base.Overlay || site.Water.World!=w) return {};
    const double x=site.LocalM.X-Extent*k.X,y=site.LocalM.Y-Extent*k.Y;
    if (!(x>=0. && x<=Extent && y>=0. && y<=Extent &&
          std::abs(x-std::round(x))<1.e-6 && std::abs(y-std::round(y))<1.e-6)) return {};
    const auto& s=tile.At(int(std::round(x)),int(std::round(y)));
    if (!(std::abs(s.BaseM-site.LocalM.Z)<1.e-5)) return {};
    return s;
}

// Offer a value copy for Biosphere or habitat ranking. Only fill gaps.
// On unmodified terrain sediment is unknown, never a made-up zero.
template<class Site>
std::optional<Site> EnrichDrySite(const Tile& tile,const Site& site)
{
    const auto sample=OriginalSite(tile,site);
    if (!sample) return {};
    auto result=site;
    using Origin=decltype(site.Exposure.Source);
    if (result.Drainage.Source==Origin::Missing)
        result.Drainage={double(sample->AreaM2),Origin::Derived,RegionalVersion};
    if (result.SoilMoisture.Source==Origin::Missing)
        result.SoilMoisture={sample->Moisture,Origin::ArtisticProxy,RegionalVersion};
    if (result.Exposure.Source==Origin::Missing)
        result.Exposure={sample->Exposure,Origin::ArtisticProxy,RegionalVersion};
    return result;
}
}
