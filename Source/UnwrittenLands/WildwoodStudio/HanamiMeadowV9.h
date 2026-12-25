#pragma once
#include "HanamiSpringHabitatV8.h"
#include <cmath>
#include <algorithm>
namespace WildwoodStudio::HanamiMeadowV9
{
// Coverage-directed, signed 2m micro-patches in existing dry open habitat.
// Real alpha coverage of the current ~30cm native grass source is not yet
// established. Envelope sum is a planning proxy, NOT measured visible area.
inline constexpr double PatchM=2.,CandidatePitchM=.22,RootRadiusM=.09,FootprintGoal=.85;
inline constexpr unsigned PatchCap=6,RootCap=512,PerPatchCap=96;
inline constexpr double MinEligiblePatchM2=2.,ParentReachM=3.;
template<class Site> bool Eligible(const Site& H,double Light,double RegionalPatch){
    return HanamiSpringHabitat::Meadow(H,Light)&&H.RockPotential<.56&&RegionalPatch>=.40;
}
inline unsigned Requested(double area,double meanEnvelope){
    if(!std::isfinite(area+meanEnvelope)||area<MinEligiblePatchM2||meanEnvelope<=.02)return 0;
    return unsigned(std::min(double(PerPatchCap),std::ceil(area*FootprintGoal/meanEnvelope)));
}
}
