#pragma once
#include "HanamiSpringCarpetPlan.h"
#include <optional>
#include <set>

namespace Verdant::Zephyr::HanamiGround::SpringCarpet::DepositUndercoat
{
// Material-only layer authority: actual accepted rigid petal-group centres,
// not a second biological stock, generic pink pigment or camera brush.
inline constexpr int TilePixels=128;inline constexpr double PixelM=.125;
inline constexpr double KernelRadiusM=.34,PhysicalKernelRadiusM=.20,SparseCrownTrace=.08,MaximumTransfer=.78,AtlasPeriodM=.28;
static_assert(TilePixels*PixelM==SignedTileM);
struct Mask{
    int TileX=0,TileY=0;std::vector<std::uint8_t> Pixels;unsigned AcceptedGroups=0,Positive=0,Strong=0;double WeightedAreaM2=0.;unsigned CrownSources=0,CrownEligible=0,CrownPositive=0,CrownStrong=0;double CrownWeightedAreaM2=0.;bool PhysicalMantle=false;
};
template<class Sample,class Clear> std::optional<Mask> Build(int tx,int ty,const std::vector<GroupToken>& nativeAccepted,const Sample& sample,const Clear& clear,const Bloom::CoverField& cover,bool PhysicalMantle=false)
{
    if(nativeAccepted.size()>GroupCap)return {};
    Mask out;out.TileX=tx;out.TileY=ty;out.AcceptedGroups=unsigned(nativeAccepted.size());
    out.Pixels.resize(TilePixels*TilePixels,0);
    out.PhysicalMantle=PhysicalMantle;const double Radius=PhysicalMantle?PhysicalKernelRadiusM:KernelRadiusM;
    std::vector<double> density(TilePixels*TilePixels,0.);
    std::set<std::uint64_t> ids;const double x0=tx*SignedTileM,y0=ty*SignedTileM;
    auto ordered=nativeAccepted;std::sort(ordered.begin(),ordered.end(),[](const auto& a,const auto& b){return a.Id<b.Id;});
    for(const auto& g:ordered){
        if(!g.Id||!ids.insert(g.Id).second||g.Variant>=3||!std::isfinite(g.X+g.Y+g.Yaw)||
            g.X<x0||g.X>=x0+SignedTileM||g.Y<y0||g.Y>=y0+SignedTileM)return {};
        const int cx=int(std::floor((g.X-x0)/PixelM)),cy=int(std::floor((g.Y-y0)/PixelM));
        for(int y=std::max(0,cy-3);y<=std::min(TilePixels-1,cy+3);++y)for(int x=std::max(0,cx-3);x<=std::min(TilePixels-1,cx+3);++x){
            const double px=x0+(x+.5)*PixelM,py=y0+(y+.5)*PixelM;
            const double d=std::hypot(px-g.X,py-g.Y)/Radius;if(d>=1.)continue;
            // Bounded local accumulation from genuine seated geometry.
            // No dependence on frame, player position or independent noise.
            density[y*TilePixels+x]+=(1.-d*d)*(1.-d*d);
        }
    }
    for(int y=0;y<TilePixels;++y)for(int x=0;x<TilePixels;++x){
        const unsigned i=unsigned(y*TilePixels+x);if(density[i]<=.15)continue;
        const double px=x0+(x+.5)*PixelM,py=y0+(y+.5)*PixelM;const auto h=sample(px,py);
        if(!Bloom::Dry(h)||h.Moisture<.14||h.Exposure>.84||!h.Biome.Active||std::clamp(h.Biome.HanamiFloor,0.,1.)<.25||!clear(px,py)||cover.Hidden(px,py))continue;
        // Independently preserve wet/rock/structural boundaries at texel
        // corners. Renderer also masks actual wet surface, not just this map.
        bool permitted=true;
        for(double dy:{-.5,.5})for(double dx:{-.5,.5}){const auto corner=sample(px+dx*PixelM,py+dy*PixelM);
            if(!Bloom::Dry(corner)||!clear(px+dx*PixelM,py+dy*PixelM)||cover.Hidden(px+dx*PixelM,py+dy*PixelM))permitted=false;}
        if(!permitted)continue;
        const double w=MaximumTransfer*WildwoodStudio::Smooth(.20,3.8,density[i]);
        const auto q=std::uint8_t(std::floor(w*255.+.5));out.Pixels[i]=q;out.Positive+=q>0;out.Strong+=q>=128;out.WeightedAreaM2+=double(q)/255.*PixelM*PixelM;
    }
    return out;
}
struct Weight{double Original=1.,Deposit=0.;};
// Actual measured atlas alpha must be supplied, along with the existing
// material's dry physical role mask. A missing native sample yields identity.
inline Weight Mix(double map,double sourceAlpha,double nonRock,bool actualAtlasReady,bool physicalDry)
{
    if(!actualAtlasReady||!physicalDry||!std::isfinite(map+sourceAlpha+nonRock)||
        map<0.||map>1.||sourceAlpha<0.||sourceAlpha>1.||nonRock<0.||nonRock>1.)return {};
    const double transfer=std::min(map,MaximumTransfer)*sourceAlpha*nonRock;
    return {1.-transfer,transfer};
}
}
