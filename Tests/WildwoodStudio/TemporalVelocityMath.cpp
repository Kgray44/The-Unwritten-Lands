#include "../../Source/UnwrittenLands/Radiance/TemporalVelocityMath.h"
#include <cassert>
#include <cmath>
#include <initializer_list>
namespace V=Radiance::TemporalVelocity;
int main(){
    assert(!V::Decode(0,0).Stored);
    const auto Still=V::Decode(32767,32767);assert(Still.Stored&&Still.X==0.&&Still.Y==0.);
    const auto Encode=[](double x){const double a=std::copysign(std::sqrt(2.*std::abs(x)),x);return std::uint16_t(std::round(32767.+65535.*.499*.5*a));};
    for(double X:{-.5,-.02,-.001,0.,.001,.02,.5})for(double Y:{-.5,-.02,0.,.02,.5}){
        const auto D=V::Decode(Encode(X),Encode(Y));assert(D.Stored&&std::abs(D.X-X)<.0002&&std::abs(D.Y-Y)<.0002);
        const auto P=V::Pixels(D,1280,720);assert(std::abs(P.X-X*640.)<.128&&std::abs(P.Y+Y*360.)<.072);
    }
}

