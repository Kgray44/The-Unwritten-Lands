#pragma once
#include "HanamiTerrainSubstrate.h"
#include <array>
#include <optional>
#include <vector>

namespace WildwoodStudio::HanamiSharedGroundAppearance
{
using Site=HanamiTerrainSubstrate::Site;
using Roles=HanamiTerrainSubstrate::Roles;
// Candidate uses one immutable source classification lattice for BOTH
// terrain role UV and vegetation opportunity. Match current signed 4m map.
inline constexpr int Side=129;
inline constexpr double OriginM=-256.,StepM=4.,ExtentM=256.;
inline constexpr double Grass001TileM=1.4;
struct UV {double X=0.,Y=0.;};
inline UV SourceGrassUV(double x,double y){return {x/Grass001TileM,y/Grass001TileM};}
inline bool PhysicalSurfaceVeto(const Site& s)
{
    return !s.Dry||!std::isfinite(s.NormalZ+s.Rock)||s.NormalZ<.62||s.Rock>.90;
}
class Grid
{
    std::vector<Roles> Nodes;
public:
    template<class Sample> bool Build(const Sample& sample)
    {
        if(!Nodes.empty())return false;
        std::vector<Roles> next;next.reserve(Side*Side);
        for(int y=0;y<Side;++y)for(int x=0;x<Side;++x){
            const auto s=sample(OriginM+x*StepM,OriginM+y*StepM);
            const auto r=HanamiTerrainSubstrate::Evaluate(s);if(!r.Valid)return false;
            next.push_back(PhysicalSurfaceVeto(s)?Roles{true,0.,0.}:r);
        }
        Nodes=std::move(next);return true;
    }
    bool Ready()const{return Nodes.size()==std::size_t(Side*Side);}
    std::optional<Roles> Read(double x,double y,const Site& actual)const
    {
        if(!Ready()||!std::isfinite(x+y)||x<OriginM||x>ExtentM||y<OriginM||y>ExtentM)return {};
        if(!HanamiTerrainSubstrate::Evaluate(actual).Valid)return {};
        // Never allow bilinear dry neighbours to bleed onto actual channel,
        // pond/rock/cliff. Same veto for geometry roots and terrain UV role.
        if(PhysicalSurfaceVeto(actual))return Roles{true,0.,0.};
        const double gx=(x-OriginM)/StepM,gy=(y-OriginM)/StepM;
        const int ix=std::min(Side-2,int(std::floor(gx))),iy=std::min(Side-2,int(std::floor(gy)));
        const auto at=[&](int a,int b)->const Roles&{return Nodes[b*Side+a];};
        const auto blend=[&](double Roles::* m){return std::lerp(std::lerp(at(ix,iy).*m,at(ix+1,iy).*m,gx-ix),std::lerp(at(ix,iy+1).*m,at(ix+1,iy+1).*m,gx-ix),gy-iy);};
        return Roles{true,blend(&Roles::Meadow),blend(&Roles::Woodland)};
    }
};
// Exactly the currently authored far-substrate role transfer equations.
// No extra index texture or alternative independent grass ecological noise.
struct Transfer {double Meadow=0.,Woodland=0.;};
inline std::optional<Transfer> ActualTransfer(const Roles& r,double patch,double active)
{
    if(!r.Valid||!std::isfinite(r.Meadow+r.Woodland+patch+active)||
        r.Meadow<0.||r.Meadow>1.||r.Woodland<0.||r.Woodland>1.||patch<0.||patch>1.||active<0.||active>1.)return {};
    const double a=.94*active*r.Meadow*(.82+.18*HanamiTerrainSubstrate::Smooth(.25,.60,patch));
    return Transfer{a,.91*active*r.Woodland*(1.-a)};
}
// Existing shrub/grass/flower ecology and actual root eligibility remain
// authority. This multiplier bounds ONLY optional meadow supplemental stock.
inline double SupplementalGrassOpportunity(double existing,const Transfer& t,bool ecologicalRootEligible)
{
    if(!ecologicalRootEligible||!std::isfinite(existing+t.Meadow)||existing<0.||existing>1.||t.Meadow<0.||t.Meadow>1.)return 0.;
    return existing*t.Meadow;
}
struct RGB {double R=0.,G=0.,B=0.;bool operator==(const RGB&)const=default;};
inline bool ValidColor(const RGB& c){return std::isfinite(c.R+c.G+c.B)&&c.R>=0.&&c.R<=1.&&c.G>=0.&&c.G<=1.&&c.B>=0.&&c.B<=1.;}
// Shader contract ONLY: use actual unlit blended ground BaseColor at the
// actual root world position, not a guessed green or post-illumination color.
// Authored upper leaf albedo/normal/roughness/SSS/WPO/mask remain unchanged.
// Caller must prove same material texels/world UV and actual root-mask
// semantics; if that evidence is absent this is bitwise identity.
inline RGB RootAlbedo(RGB authentic,const std::optional<RGB>& actualGround,const Transfer& t,double normalizedRootMask,bool verified)
{
    if(!verified||!actualGround||!ValidColor(authentic)||!ValidColor(*actualGround)||
        !std::isfinite(t.Meadow+normalizedRootMask)||t.Meadow<0.||t.Meadow>1.||normalizedRootMask<=0.||normalizedRootMask>1.)return authentic;
    const double w=.20*t.Meadow*normalizedRootMask;
    return {std::lerp(authentic.R,actualGround->R,w),std::lerp(authentic.G,actualGround->G,w),std::lerp(authentic.B,actualGround->B,w)};
}
}
