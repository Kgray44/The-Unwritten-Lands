#pragma once
// Optional future near-ground accents. No route activates this helper.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace WildwoodStudio::GroundArtCandidate {
enum class Role:std::uint8_t { None,Branch,Tuft,Broadleaf };
struct Admission {
    bool PrivateExactTrial=false,NativeFreshGraph=false,All13PathsAndHashes=false;
    // The actual caller must perform native receipt/package readback before
    // setting these flags. Native motion/contact/visual qualification is a
    // later gate, never a default promotion from author-only evidence.
    constexpr bool Ready()const{return PrivateExactTrial&&NativeFreshGraph&&All13PathsAndHashes;}
};
struct Site {
    double Moisture=0.,Canopy=0.,Exposure=0.,Slope=0.,WaterDepthM=0.;
    bool DryRootSeat=false,ExistingOverlap=true,TraversalClear=false;
};
struct Accent{Role Kind=Role::None;std::uint8_t Variant=0;};
constexpr unsigned PerNearTileBudget=12;
constexpr unsigned VariantCount(Role r){return r==Role::Branch?3u:(r==Role::Tuft||r==Role::Broadleaf?5u:0u);}
inline std::uint32_t Mix(std::uint32_t x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;return x;}
inline double Unit(std::uint32_t x){return double(Mix(x)&0xffffffu)/16777215.;}
inline Accent Pick(const Admission&a,const Site&s,std::uint32_t stableSeed,std::uint32_t patchSeed,unsigned alreadyAdmitted){
    if(!a.Ready()||alreadyAdmitted>=PerNearTileBudget||!s.DryRootSeat||s.ExistingOverlap||!s.TraversalClear)return {};
    if(!std::isfinite(s.Moisture)||!std::isfinite(s.Canopy)||!std::isfinite(s.Exposure)||!std::isfinite(s.Slope)||!std::isfinite(s.WaterDepthM)||s.WaterDepthM>.025||s.Slope<0.||s.Slope>.65)return {};
    auto clamp=[](double x){return std::clamp(x,0.,1.);};
    double m=clamp(s.Moisture),c=clamp(s.Canopy),e=clamp(s.Exposure);
    // Coherent patch occupancy is shared with a caller's habitat-cell seed,
    // while the stable site seed yields independent source variants.
    double patch=Unit(patchSeed);
    double wood=.14*c*(1.-.7*m)*(1.-s.Slope/.65);
    double grass=.30*(.32+.68*e)*(1.-.55*c)*(.45+.55*m)*(patch>.32?1.:.15);
    double broad=.27*m*(.52+.48*c)*(1.-.65*e)*(patch>.55?1.:.12);
    auto k=Unit(stableSeed);
    Role r=k<wood?Role::Branch:k<wood+grass?Role::Tuft:k<wood+grass+broad?Role::Broadleaf:Role::None;
    unsigned n=VariantCount(r);return n?Accent{r,static_cast<std::uint8_t>(Mix(stableSeed^0x91b48f03u)%n)}:Accent{};
}
}
