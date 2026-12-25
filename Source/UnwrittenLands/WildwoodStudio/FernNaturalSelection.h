#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace WildwoodStudio::Ecology::FernNatural
{
// Existing native fern_02 morphology only. This deliberately does not
// invent a second species or apply fern rules to grasses/shrubs.
struct Dimensions { double X=0.,Y=0.,Z=0.; bool Valid()const{return std::isfinite(X+Y+Z)&&X>0&&Y>0&&Z>0;} };
struct Habitat { double Moisture=0.,Shade=0.,Exposure=0.,DrainageM=0.,Patch=0.; };
enum class Age:unsigned { Juvenile,Mature,Hero };
struct Choice { unsigned Variant=0;double Scale=1.;Age Class=Age::Mature;bool Changed=false; };
inline std::uint64_t Mix(std::uint64_t X)
{
    X=(X^(X>>30))*UINT64_C(0xbf58476d1ce4e5b9);
    X=(X^(X>>27))*UINT64_C(0x94d049bb133111eb);return X^(X>>31);
}
inline double Unit(std::uint64_t X){return double(Mix(X)>>11)*(1./9007199254740992.);}
inline double Smooth(double A,double B,double X){const double T=std::clamp((X-A)/(B-A),0.,1.);return T*T*(3.-2.*T);}
inline double EnvelopeLimit(const Dimensions& Prior,double PriorScale,const Dimensions& Candidate)
{return std::min({PriorScale*Prior.X/Candidate.X,PriorScale*Prior.Y/Candidate.Y,PriorScale*Prior.Z/Candidate.Z});}
inline Choice Select(std::uint64_t Key,unsigned Prior,double OldScale,const std::array<Dimensions,4>& Sources,const Habitat& H)
{
    Choice Out{Prior,OldScale,Age::Mature,false};
    if(Prior>=Sources.size()||!Sources[Prior].Valid()||!std::isfinite(OldScale+H.Moisture+H.Shade+H.Exposure+H.DrainageM+H.Patch)||OldScale<=0.)return Out;
    // Preserve larger forms in protected woodland pockets; wet river margin
    // alone does not imply giant rosettes. Coherent field, not a global allele.
    const double Sheltered=Smooth(.35,.80,H.Shade)*(1.-Smooth(.28,.70,H.Exposure))*Smooth(.32,.70,H.Moisture)*Smooth(2.5,6.,H.DrainageM);
    const double Bank=1.-Smooth(1.5,5.,H.DrainageM);
    const double Juvenile=.32+.24*Bank+.10*(1.-H.Patch);
    const double Hero=.04+.15*Sheltered*Smooth(.35,.80,H.Patch);
    const double Roll=Unit(Key^UINT64_C(0xa925b61));
    Out.Class=Roll<Hero?Age::Hero:Roll<Hero+Juvenile?Age::Juvenile:Age::Mature;
    const double R=Unit(Key^UINT64_C(0xc43121e));
    const double DesiredScale=Out.Class==Age::Hero?1.00+.12*R:Out.Class==Age::Mature?.91+.13*R:.78+.17*R;
    const double Target=Out.Class==Age::Hero?.92+.18*R:Out.Class==Age::Mature?.67+.23*R:.48+.13*R;
    std::array<double,4> Weight{},Scale{};double Total=0.;
    for(unsigned V=0;V<Sources.size();++V)
    {
        const auto& D=Sources[V];if(!D.Valid())continue;
        Scale[V]=std::min(DesiredScale,EnvelopeLimit(Sources[Prior],OldScale,D));
        if(Scale[V]<.76)continue; // Do not force an implausibly shrunk source.
        const double Extent=std::max(D.X,D.Y)*Scale[V];
        const double Error=(Extent-Target)/.18;
        const double Native=(Scale[V]-.98)/.20;
        Weight[V]=(.08+1./(1.+Error*Error*3.))/(1.+Native*Native);
        // Larger native B/C are still admitted, but not every juvenile gets
        // a large rosette artificially squeezed to the same target size.
        if(Out.Class==Age::Juvenile&&(V==1||V==2))Weight[V]*=.20;
        Total+=Weight[V];
    }
    if(Total<=0.)return Out;
    double Pick=Total*Unit(Key^UINT64_C(0x7b8d114));
    unsigned Last=Prior;for(unsigned V=0;V<Sources.size();++V)if(Weight[V]>0.){
        Last=V;Pick-=Weight[V];if(Pick<=0.)break;
    }
    Out.Variant=Last;Out.Scale=Scale[Last];Out.Changed=Out.Variant!=Prior||std::abs(Out.Scale-OldScale)>1.e-9;
    return Out;
}
}
