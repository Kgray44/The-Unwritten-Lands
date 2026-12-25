#pragma once
#include <algorithm>
#include <cmath>
namespace WildwoodStudio::Ecology
{
// Conservative horizontal authored mesh ellipse, not optical blade opacity.
inline double GrassEnvelope(double Width,double Depth,double Scale){return .7853981633974483*Width*Depth*Scale*Scale;}
inline unsigned GrassSwardCap(unsigned Tier){return Tier==1?64u:Tier==2?256u:Tier==3?512u:0u;}
inline unsigned GrassSwardTarget(unsigned Tier,double SuitableArea,double MeanEnvelope)
{
    if(!GrassSwardCap(Tier)||!std::isfinite(SuitableArea+MeanEnvelope)||SuitableArea<=0.||MeanEnvelope<=.02)return 0;
    const double Fraction=Tier==1?.14:.42;
    return unsigned(std::min(double(GrassSwardCap(Tier)),std::floor(SuitableArea*Fraction/MeanEnvelope)));
}
template<class S> bool GrassSwardHabitat(const S& H,double Light,double RegionalPatch)
{
    return H.Valid&&!H.Wet&&!H.Channel&&H.WaterDepthM<=.001&&H.NormalZ>=.92&&H.Slope<=.40&&H.Moisture>=.22&&H.RockPotential<.56&&H.DrainageDistanceM>=1.4&&Light>=.62&&RegionalPatch>=.40;
}
}