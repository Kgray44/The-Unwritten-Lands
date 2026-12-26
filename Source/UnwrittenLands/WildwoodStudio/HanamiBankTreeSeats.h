#pragma once
#include <algorithm>
#include <cmath>
// Physical shore root admission for the existing mature tree lattice only.
// Habitat material proxies (moisture/rock/grade) are not geotechnical tests.
// No water displacement, root shaping, foliage collision or new asset.
namespace WildwoodStudio::HanamiBankTreeSeats {
enum class Species { Aspen,Spruce };
struct Proof {bool Valid=false;double RootRadiusM=0.,WetProbeM=0.,EnvelopeRadiusM=0.;bool operator==(const Proof&)const=default;};
template<class Site> bool DrySupport(const Site& H,Species S){
    const bool Aspen=S==Species::Aspen;
    const double N=H.NormalX*H.NormalX+H.NormalY*H.NormalY+H.NormalZ*H.NormalZ;
    return H.Valid&&!H.Wet&&!H.Channel&&std::isfinite(H.HeightM+H.WaterDepthM+H.Slope+H.Moisture+H.RockPotential+N)&&
        H.WaterDepthM>=0.&&H.WaterDepthM<=.001&&H.NormalZ>=.88&&N>=.98&&N<=1.02&&
        H.Slope>=0.&&H.Slope<=(Aspen?.38:.30)&&H.Moisture>=(Aspen?.32:.28)&&H.Moisture<=(Aspen?.86:.78)&&
        H.RockPotential>=0.&&H.RockPotential<=(Aspen?.54:.62);
}
// Independent riparian opportunity, not upland mature biomass. These are
// conservative art habitat weights over actual mapped physical substrate;
// neither wetwood nor the original upland allocation is consumed or rewritten.
// Actual dry support and wet-over-envelope proof remain mandatory.
template<class Site> double RiparianOpportunity(const Site& H,Species S){
    if(!DrySupport(H,S)||!std::isfinite(H.Exposure)||H.Exposure<0.||H.Exposure>1.)return 0.;
    const bool Aspen=S==Species::Aspen;
    const double Preferred=Aspen?.67:.50;
    const double Moist=1.-.65*std::clamp(std::abs(H.Moisture-Preferred)/(Aspen?.35:.28),0.,1.);
    const double Substrate=1.-.50*H.RockPotential;
    const double Grade=1.-.45*H.Slope/(Aspen?.38:.30);
    const double Light=Aspen?.65+.35*H.Exposure:1.-.30*H.Exposure;
    return std::clamp(Moist*Substrate*Grade*Light,0.,1.);
}
// Separate read-only probe of existing admitted native crown envelope.
// This does not certify the existing root footprint or optical branches.
template<class Sampler> double ExistingWetEnvelope(double X,double Y,double Heel,double Envelope,const Sampler& Sample){
    if(!std::isfinite(X+Y+Heel+Envelope)||Heel<=0.||Envelope<=Heel+.12)return 0.;
    constexpr double Pi=3.141592653589793;
    for(double R:{std::min(Envelope,Heel+1.0),Envelope})for(unsigned I=0;I<8;++I){
        const double A=I*Pi/4.;const auto Q=Sample(X+R*std::cos(A),Y+R*std::sin(A));
        if(Q.Valid&&Q.Wet&&std::isfinite(Q.WaterDepthM)&&Q.WaterDepthM>.001)return R;
    }
    return 0.;
}
template<class Site,class Sampler> Proof Admit(double X,double Y,const Site& H,Species S,double Heel,double Scale,double Width,double Depth,double Height,const Sampler& Sample){
    if(!DrySupport(H,S)||!std::isfinite(X+Y+Heel+Scale+Width+Depth+Height)||Heel<=0.||Scale<=0.||Width<=0.||Depth<=0.||Height<=0.)return {};
    // Existing native trunk capsule formula. The larger planning heel remains
    // reserved with an additional dry margin, not a blanket shore buffer.
    const double Capsule=std::clamp(Height*Scale*.014,.04,.48);
    const double Root=std::max(Heel,Capsule)+.10;
    const double Envelope=.5*std::min(Width,Depth)*Scale;
    if(Root>1.25||Envelope<=Root+.12)return {};
    constexpr double Pi=3.141592653589793;
    // Two nested rings on the actual physical terrain; reject wet/channel,
    // unstable substrate proxies, abrupt cutbank/step or unsupported heel.
    for(double R:{Root*.5,Root})for(unsigned I=0;I<8;++I){
        const double A=I*Pi/4.,DX=R*std::cos(A),DY=R*std::sin(A);
        const auto Q=Sample(X+DX,Y+DY);
        const double Expected=H.HeightM-(H.NormalX*DX+H.NormalY*DY)/H.NormalZ;
        if(!DrySupport(Q,S)||std::abs(Q.HeightM-Expected)>.10)return {};
    }
    // Actual wet contact outside the root support but within the measured
    // source envelope. This is only an envelope witness, not branch pixels.
    for(double R:{Root+.12,std::min(Envelope,Root+.60),std::min(Envelope,Root+1.30),std::min(Envelope,Root+2.0)}){
        if(R>Envelope)continue;
        for(unsigned I=0;I<8;++I){const double A=I*Pi/4.;const auto Q=Sample(X+R*std::cos(A),Y+R*std::sin(A));
            if(Q.Valid&&Q.Wet&&std::isfinite(Q.WaterDepthM)&&Q.WaterDepthM>.001)return {true,Root,R,Envelope};
        }
    }
    return {};
}
}
