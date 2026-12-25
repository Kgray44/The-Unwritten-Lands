#include "../../Source/UnwrittenLands/Radiance/TemporalSubmittedWind.h"
#include <cassert>
#include <limits>
int main()
{
    using Radiance::TemporalVelocity::OwnerTickForFamily;
    static_assert(OwnerTickForFamily(580,581));
    static_assert(!OwnerTickForFamily(580,580));
    static_assert(!OwnerTickForFamily(580,582));
    static_assert(!OwnerTickForFamily(581,580));
    static_assert(!OwnerTickForFamily(std::numeric_limits<std::uint64_t>::max(),0));
    Radiance::TemporalVelocity::FWindHistory H;
    auto A=H.Observe(80,1,true,3.,2.);assert(A.Current.Valid&&!A.Previous.Valid);
    auto B=H.Observe(81,1,true,3.,2.);assert(B.Previous.Valid&&B.Previous.Frame==80&&B.Previous.X==3.);
    auto C=H.Observe(81,1,true,7.,1.);assert(C.Previous.Valid&&C.Previous.Frame==80&&C.Current.X==7.);
    auto D=H.Observe(82,1,true,7.,1.);assert(D.Previous.Valid&&D.Previous.X==7.);
    auto E=H.Observe(84,1,true,4.,2.);assert(E.Current.Valid&&!E.Previous.Valid);
    auto F=H.Observe(85,2,true,4.,2.);assert(!F.Previous.Valid);
    auto G=H.Observe(86,2,true,std::numeric_limits<double>::quiet_NaN(),2.);assert(!G.Current.Valid&&!G.Previous.Valid);
    auto I=H.Observe(87,2,true,1.,0.);assert(I.Current.Valid&&!I.Previous.Valid);
    auto J=H.Observe(88,2,false,4.,3.);assert(!J.Current.Valid&&!J.Previous.Valid);
    auto K=H.Observe(89,2,true,2.,1.);assert(!K.Previous.Valid);
    auto L=H.Observe(90,0,true,2.,1.);assert(!L.Current.Valid&&!L.Previous.Valid);
}
