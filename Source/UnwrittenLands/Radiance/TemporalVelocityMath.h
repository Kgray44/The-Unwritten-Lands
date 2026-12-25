#pragma once
#include <cmath>
#include <cstdint>
namespace Radiance::TemporalVelocity
{
// UE5.9 SM5+ Common.ush uses gamma encoded screen-position displacement.
// The raw all-zero clear value is not a physical zero-motion observation.
struct Decoded {bool Stored=false;double X=0.,Y=0.;};
inline Decoded Decode(std::uint16_t R,std::uint16_t G)
{
    if(R==0&&G==0)return {};
    constexpr double Inv=1./(.499*.5),Centre=32767./65535.;
    const double x=(double(R)/65535.-Centre)*Inv,y=(double(G)/65535.-Centre)*Inv;
    return {true,.5*x*std::abs(x),.5*y*std::abs(y)};
}
struct PixelMotion {double X=0.,Y=0.;};
inline PixelMotion Pixels(Decoded V,int W,int H)
{
    // UE Calculate3DVelocity's signed NDC current minus previous.
    return {.5*W*V.X,-.5*H*V.Y};
}
}
