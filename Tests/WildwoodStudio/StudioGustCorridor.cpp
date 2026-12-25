#include "WildwoodStudio/StudioGustCorridor.h"
#include <cassert>
#include <cmath>
#include <set>
#include <utility>
int main()
{
    namespace C=WildwoodStudio::GustCorridor;
    std::set<std::pair<double,double>> Starts;
    for(unsigned I=0;I<C::CandidateCount;++I){auto P=C::Start(I);assert(std::isfinite(P.X)&&std::isfinite(P.Y));Starts.emplace(P.X,P.Y);}
    assert(Starts.size()==C::CandidateCount&&!std::isfinite(C::Start(C::CandidateCount).X));
    const auto P=C::Start(0);assert(P.X==16.&&P.Y==8.);
    const auto S=C::Station(P,2);assert(std::abs(std::hypot(S.X-P.X,S.Y-P.Y)-16.)<1e-12);
    auto Full=C::Check(P,[](C::Point){return 20.;});assert(Full.Wet&&Full.Probes==C::FullSamples&&Full.MinDepthCm==20.);
    auto DryPatch=C::Check(P,[&](C::Point Q){return (std::abs(Q.X-S.X)<.01&&std::abs(Q.Y-S.Y)<.01)?0.:20.;});assert(!DryPatch.Wet);
    const auto Gap=C::Station(P,0);auto DryBetween=C::Check(P,[&](C::Point Q){
        const double Along=(Q.X-Gap.X)*C::UnitX+(Q.Y-Gap.Y)*C::UnitY;return std::abs(Along-4.)<.01?0.:20.;
    });assert(!DryBetween.Wet&&DryBetween.Probes>C::PatchSamples);
    auto Shallow=C::Check(P,[](C::Point){return 2.5;});assert(!Shallow.Wet&&Shallow.Probes==1);
    auto Nonfinite=C::Check(P,[](C::Point){return std::numeric_limits<double>::quiet_NaN();});assert(!Nonfinite.Wet);
}
