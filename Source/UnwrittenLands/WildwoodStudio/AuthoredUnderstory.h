#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// Admission is separate from ecological suitability. No native model is bound
// until an independently checked full assembly, root profile, and optical
// response exist. Positions/IDs remain owned by the canonical terrain planner.
namespace WildwoodStudio::Art::AuthoredUnderstory {
enum class Candidate : unsigned char { Original, RowanSapling, BrackenFrondColony };
enum class ExistingNiche : unsigned char { Regeneration, FernColony, Other };
struct Site {
    double moisture=0., exposure=0., canopy=0., slope=0., rock=0., drainageDistanceM=0.;
    double succession=0., broadleaf=0., clearanceM=0.;
    bool valid=false, wet=false;
};
struct Source {
    bool allDependencies=false, assembled=false, rooted=false, motion=false;
    double heightM=0., spreadM=0., rootRadiusM=0.;
    constexpr bool Approved() const { return allDependencies&&assembled&&rooted&&motion; }
};
inline bool Unit(double V){return std::isfinite(V)&&V>=0.&&V<=1.;}
inline double Ramp(double V,double A,double B){
    const double T=std::clamp((V-A)/(B-A),0.,1.);
    return T*T*(3.-2.*T);
}
inline double HashUnit(std::uint64_t X){
    X^=X>>30; X*=0xbf58476d1ce4e5b9ULL; X^=X>>27; X*=0x94d049bb133111ebULL; X^=X>>31;
    return double(X>>11)*0x1.0p-53;
}
inline bool GoodSite(const Site& S){
    return S.valid&&!S.wet&&Unit(S.moisture)&&Unit(S.exposure)&&Unit(S.canopy)&&Unit(S.rock)&&
        Unit(S.succession)&&Unit(S.broadleaf)&&std::isfinite(S.slope)&&S.slope>=0.&&
        std::isfinite(S.clearanceM)&&S.clearanceM>=0.&&std::isfinite(S.drainageDistanceM)&&S.drainageDistanceM>=0.;
}
inline bool Geometry(const Source& S,double MinHeight,double MaxHeight){
    return S.Approved()&&std::isfinite(S.heightM)&&S.heightM>=MinHeight&&S.heightM<=MaxHeight&&
        std::isfinite(S.spreadM)&&S.spreadM>.05&&S.spreadM<=10.&&
        std::isfinite(S.rootRadiusM)&&S.rootRadiusM>0.&&S.rootRadiusM<S.spreadM*.5;
}
inline double RowanWeight(const Site& S){
    if(!GoodSite(S)||S.slope>.38||S.drainageDistanceM<2.||S.moisture<.18||S.moisture>.86)return 0.;
    // Regenerating broadleaf edge or light gap, not every old tree crown.
    return Ramp(S.broadleaf,.25,.7)*Ramp(S.succession,.2,.65)*
        Ramp(S.moisture,.18,.48)*(1.-Ramp(S.moisture,.72,.86))*
        Ramp(S.exposure,.14,.42)*(1.-Ramp(S.canopy,.78,.98))*(1.-Ramp(S.rock,.30,.75));
}
inline double BrackenWeight(const Site& S){
    if(!GoodSite(S)||S.slope>.55||S.drainageDistanceM<.45||S.moisture<.20||S.moisture>.92)return 0.;
    // A fern colony uses moisture and partial shelter independently of grass.
    return Ramp(S.moisture,.20,.52)*(1.-Ramp(S.moisture,.78,.92))*
        Ramp(S.canopy,.12,.54)*(1.-Ramp(S.canopy,.88,1.))*
        (1.-Ramp(S.exposure,.58,.91))*(1.-Ramp(S.rock,.42,.83));
}
inline Candidate Select(ExistingNiche N,const Site& S,const Source& Rowan,const Source& Bracken,std::uint64_t StableId){
    if(N==ExistingNiche::Regeneration&&Geometry(Rowan,1.2,5.)&&S.clearanceM>=Rowan.rootRadiusM+.15&&
        HashUnit(StableId^0x524f57414eULL)<.72*RowanWeight(S))return Candidate::RowanSapling;
    // This is a frond colony proposal only, never a single frond called a bush.
    // The final assembly's real occupied envelope and each grounded frond seat
    // must be independently verified before the Source can be approved.
    if(N==ExistingNiche::FernColony&&Geometry(Bracken,.25,2.)&&S.clearanceM>=Bracken.rootRadiusM+.08&&
        HashUnit(StableId^0x425241434b454eULL)<.80*BrackenWeight(S))return Candidate::BrackenFrondColony;
    return Candidate::Original;
}
}
