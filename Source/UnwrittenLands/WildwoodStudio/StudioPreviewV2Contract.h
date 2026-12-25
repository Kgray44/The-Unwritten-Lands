#pragma once
#include <cstdint>
#include <span>
#include <string_view>

// Portable policy only. No asset loader, command-line experiment bridge or
// assertion of actual native proof. The future launcher/native owner validates
// receipt bytes before constructing these identities. Public builds remain off.
namespace WildwoodStudio::ReviewedPreview {
enum class Feature:std::uint32_t {
    GroundAccents=1u<<0, AccentMotion=1u<<1, MossColonies=1u<<2,
    CanopyGroundResponse=1u<<3, LitterDrifts=1u<<4, SteepSlope=1u<<5,
    WaterOptics=1u<<6, GrassBounds=1u<<7, HighlightContrast=1u<<8
};
using Mask=std::uint32_t;
constexpr Mask Bit(Feature FeatureId){return static_cast<Mask>(FeatureId);}
inline constexpr Mask Known=(1u<<9)-1u;
inline constexpr Mask PublicDefault=0; // no approved feature or public V2 route
inline constexpr std::string_view OwnerProfile="StudioPlayerProfileV2";
inline constexpr std::string_view FixturePrefix="WayfinderTest-Studio-V2-";
constexpr bool Hex(std::string_view Value,std::size_t Length){
    if(Value.size()!=Length)return false;
    bool Nonzero=false;
    for(char C:Value){if(!((C>='0'&&C<='9')||(C>='a'&&C<='f')))return false;Nonzero=Nonzero||C!='0';}
    return Nonzero;
}
struct Identity {
    std::string_view Source, DLL, Copy, Assets;
    constexpr bool Valid()const{return Hex(Source,40)&&Hex(DLL,64)&&Hex(Copy,64)&&Hex(Assets,64);}
    constexpr bool operator==(const Identity&)const=default;
};
struct Candidate {Identity Exact;Mask Features=PublicDefault;};
constexpr bool ValidFeatures(Mask Features){
    return Features!=0&&(Features&~Known)==0&&
        (!(Features&Bit(Feature::AccentMotion))||(Features&Bit(Feature::GroundAccents)));
}
enum class Scope {Other,OwnerV2,DisposableV2};
struct Request {
    Scope Profile=Scope::Other;bool NamedV2=false,NamedV1=false,TrialFlags=false;
    bool Standalone=false,SeparateSaveDir=false,Unattended=false,Review=false;
};
constexpr bool RequestValid(const Request& R){
    return R.NamedV2&&!R.NamedV1&&!R.TrialFlags&&R.Standalone&&R.SeparateSaveDir;
}
// The private qualification binary may exercise a candidate mask through the
// same real owner path, not by separately enabling the underlying experiments.
constexpr bool AdmitFixture(const Candidate& C,const Request& R){
    return C.Exact.Valid()&&ValidFeatures(C.Features)&&RequestValid(R)&&
        R.Profile==Scope::DisposableV2&&R.Unattended&&R.Review;
}
struct FeatureReceipt {Feature Id;Identity Exact;std::string_view Digest;bool ActualNativePass=false;};
struct Qualification {
    Identity Exact;Mask Features=0;
    std::string_view MenuRoute,FullGeography,VisualApproval;
    bool MenuReturnReentry=false,NoJourneyWrites=false,RendererReadback=false,OwnerVisualAccepted=false;
    unsigned PhysicalRegions=0;
    std::span<const FeatureReceipt> FeatureProofs;
};
// Owner review is of one exact combined DLL and its actual normal route, full
// geographic run and chosen feature witnesses. No theoretical or previous
// binary evidence alone can grant a feature. The mask cannot be widened at launch.
constexpr Mask AdmitOwner(const Candidate& C,const Request& R,const Qualification& Q){
    if(!C.Exact.Valid()||!ValidFeatures(C.Features)||!RequestValid(R)||R.Profile!=Scope::OwnerV2||R.Unattended||R.Review||
       C.Exact!=Q.Exact||C.Features!=Q.Features||!Hex(Q.MenuRoute,64)||!Hex(Q.FullGeography,64)||!Hex(Q.VisualApproval,64)||
       !Q.MenuReturnReentry||!Q.NoJourneyWrites||!Q.RendererReadback||!Q.OwnerVisualAccepted||Q.PhysicalRegions!=8)return PublicDefault;
    Mask Seen=0;
    for(const auto& P:Q.FeatureProofs){
        const Mask B=Bit(P.Id);
        if(!B||(B&(B-1u))||(B&~Known)||(B&C.Features)==0||(Seen&B)||P.Exact!=C.Exact||!Hex(P.Digest,64)||!P.ActualNativePass)return PublicDefault;
        Seen|=B;
    }
    return Seen==C.Features?Seen:PublicDefault;
}
}
