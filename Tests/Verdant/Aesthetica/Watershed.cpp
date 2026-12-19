// Standalone C++20 contract. No terrain dependencies or synthetic water.
#include "../../../Source/UnwrittenLands/Verdant/Aesthetica/Watershed.h"
#include <cassert>
#include <limits>
#include <type_traits>

#ifdef NDEBUG
#error This test requires assertions
#endif

int main()
{
    using namespace Verdant::Aesthetica;
    static_assert(std::is_trivially_copyable_v<FWatershed> && sizeof(FWatershed)==4*sizeof(float));
    struct Site { double Hardness,Bedrock,Moisture,TalusM,SedimentM; };
    for (double H:{0.,.45,.64,.72,1.})
    {
        auto A=Watershed(Site{H,.37,.65,0.,0.});
        assert(A.Hardness==static_cast<float>(H) && A.Bedrock==.37f && A.Moisture==.65f && A.Deposit==.5f);
        assert(Watershed(Site{H,.5,.5,.12,.12}).Deposit==.75f);
        assert(Watershed(Site{H,.5,.5,0.,.12}).Deposit==.25f);
        double last=.5;
        for (int i=0;i<=1000;++i)
        {
            const double depth=i*.002;
            auto T=Watershed(Site{H,1.,0.,depth,depth});
            auto S=Watershed(Site{H,0.,1.,0.,depth});
            assert(T.Deposit>=last && T.Deposit<1.f && S.Deposit>0.f);
            assert(std::abs(T.Deposit+S.Deposit-1.f)<1.e-6f);
            assert(Watershed(Site{H,1.,1.,depth,2.*depth}).Deposit==.5f);
            last=T.Deposit;
        }
    }
    const auto bad=Watershed(Site{.63,1.,.8,std::numeric_limits<double>::quiet_NaN(),0.});
    assert(!bad.Hardness && !bad.Moisture && !bad.Bedrock && !bad.Deposit);
    const auto clamped=Watershed(Site{1.4,-.45,-.2,-.5,-.1});
    assert(clamped.Hardness==1.f && clamped.Bedrock==0.f && clamped.Moisture==0.f && clamped.Deposit==.5f);
}
