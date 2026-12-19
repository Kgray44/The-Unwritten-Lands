#include "ReelMounts.h"
#include <cstdio>

int main()
{
    using namespace Ingenuity::Reel;
    const auto StockBuild=Stock(31,42,{101,102,103,104},12000.);
    const auto R=Inspect(Field(),StockBuild,TrialN,TrialM);
    if (R.State!=Result::Stall) return 1;
    Build Geared;
    const auto Fitted=Preview(Field(),StockBuild,{Slot::Pair,Make(105,18),Make(106,72)},Geared);
    if (Fitted.State!=Result::Ready) return 2;
    for (auto Place:{Socket::Drive,Socket::Brake,Socket::Clutch,Socket::InputBearing,Socket::OutputBearing,
                     Socket::Fairlead,Socket::Head})
    {
        const bool Bearing=Place==Socket::InputBearing || Place==Socket::OutputBearing;
        const auto Expected=Place==Socket::Head ? .86 : Place==Socket::Fairlead ? .1 : .3;
        for (unsigned I=0;I<=2;++I)
        {
            auto M=Fixed(R,Place,I);
            if (I>(Bearing ? 1u : 0u))
            {
                if (M.Device || Matches(R,M)) return 3;
                continue;
            }
            if (!Matches(R,M) || !Matches(Fitted,M) || M!=Fixed(Geared,Place,I) ||
                M.Index!=I || M.Place!=Place || std::abs(M.RadiusCm-Expected)>1.e-10) return 4;
            ++M.Device;
            if (Matches(R,M)) return 5;
            M=Fixed(R,Place,I);
            M.RadiusCm*=2.;
            if (Matches(R,M)) return 6;
        }
    }
    auto Stale=R;
    ++Stale.CatalogVersion;
    if (Fixed(Stale,Socket::Head).Device || Fixed(R,Socket(999)).Device) return 7;
    Stale=R;
    ++Stale.Revision;
    if (Fixed(Stale,Socket::Brake).Device || Fixed(Report{},Socket::Drive).Device) return 8;
    std::puts("PASS nine fixed mounts across gear refit, invalid indices, bore, ownership, version, revision");
}
