#pragma once
#include "HanamiThe8Ground.h"
#include <string_view>
#include <string>
namespace WildwoodStudio::HanamiThe8Ground
{
// Public types only. Actual private seal loader must verify the receipt and
// source file digests BEFORE constructing a VerifiedEvidence. No shipped
// asset or approval values are present here. Each variant has its own gates.
inline constexpr std::array<unsigned,3> CarpetComponentCandidates{37,31,29};
struct VariantEvidence
{
    unsigned Variant=8;
    std::uint64_t SourceIdentity=0;
    std::string SourceAssetSHA256,UnevenSeatReceiptSHA256,OpticalReceiptSHA256,MotionOrContactReceiptSHA256;
    bool ExactFile=false,CanonicalUnevenSeat=false,IndependentOptical=false,ActualMotionOrContact=false;
    // Count from independent biological component and natural-scale geometry
    // validation; geometric disconnected-component counts alone are not proof.
    unsigned BiologicalPetalCount=0;
};
inline bool Digest64(std::string_view s)
{
    return s.size()==64&&std::all_of(s.begin(),s.end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');});
}
inline bool CompleteEvidence(const VariantEvidence& p)
{
    return p.Variant<8&&p.SourceIdentity&&Digest64(p.SourceAssetSHA256)&&Digest64(p.UnevenSeatReceiptSHA256)&&Digest64(p.OpticalReceiptSHA256)&&Digest64(p.MotionOrContactReceiptSHA256)&&
        p.ExactFile&&p.CanonicalUnevenSeat&&p.IndependentOptical&&p.ActualMotionOrContact&&
        (p.Variant<5?p.BiologicalPetalCount==0:p.BiologicalPetalCount==CarpetComponentCandidates[p.Variant-5]);
}
struct VerifiedEvidence
{
    std::uint64_t ReceiptIdentity=0;
    std::string ManifestSHA256;
    bool NamedHanamiV7=false,ExactProfileVerified=false;
    std::vector<VariantEvidence> Variants;
};
inline SourceAdmission BindVerified(const VerifiedEvidence& verified)
{
    SourceAdmission out;
    if(!verified.NamedHanamiV7||!verified.ExactProfileVerified||!verified.ReceiptIdentity||!Digest64(verified.ManifestSHA256)||verified.Variants.size()>8)return out;
    std::array<bool,8> seen{};std::vector<std::uint64_t> ids;
    for(const auto& v:verified.Variants){
        if(!CompleteEvidence(v)||seen[v.Variant]||std::find(ids.begin(),ids.end(),v.SourceIdentity)!=ids.end())return {};
        seen[v.Variant]=true;ids.push_back(v.SourceIdentity);
        if(v.Variant<5){out.RootedPlantIdentity[v.Variant]=v.SourceIdentity;out.ActualMaterialAndMotion=true;}
        else{out.CarpetIdentity[v.Variant-5]=v.SourceIdentity;out.IndependentlyCountedPetals[v.Variant-5]=v.BiologicalPetalCount;out.ActualCarpetGeometryAndCount=true;}
    }
    out.ReceiptIdentity=verified.ReceiptIdentity;out.NamedHanamiSpring=true;
    return out;
}
// Existing accepted individual tokens stay owned by Zephyr. A carpet proposal
// can only represent that same finite stock and exact mapped shapes. It must
// never represent a disturbed petal or a token already represented elsewhere.
struct AcceptedPetal
{
    std::uint64_t Id=0,Cohort=0;
    double X=0.,Y=0.,Z=0.; // actual world metres
    bool CurrentNativeSeat=false,Undisturbed=false,PlayerContact=false;
};
struct CarpetPoint
{
    double X=0.,Y=0.,Z=0.;
    bool ActualTerrainSupport=false,ActualClearance=false;
};
struct CarpetClaim
{
    CarpetRepresentation Representation{};
    std::vector<std::uint64_t> ExistingTokens;
};
inline constexpr double CarpetCoincidenceMaxM=.004; // reject non-matching actual individual positions; no restock
inline CarpetClaim ClaimExactCarpet(std::uint64_t cohort,std::uint64_t patch,unsigned variant,const SourceAdmission& a,
    const std::vector<AcceptedPetal>& stock,const std::vector<CarpetPoint>& points,const std::vector<std::uint64_t>& alreadyRepresented)
{
    if(!a.Carpet(variant)||points.size()!=a.IndependentlyCountedPetals[variant]||stock.size()>2048||alreadyRepresented.size()>2048)return {};
    if(!cohort||!patch)return {};
    std::vector<std::uint64_t> unique;for(const auto& token:stock){if(!token.Id)return {};unique.push_back(token.Id);}
    std::sort(unique.begin(),unique.end());if(std::adjacent_find(unique.begin(),unique.end())!=unique.end())return {};
    std::vector<std::uint64_t> ids;
    for(const auto& point:points){
        if(!point.ActualTerrainSupport||!point.ActualClearance||!std::isfinite(point.X+point.Y+point.Z))return {};
        double best=CarpetCoincidenceMaxM*CarpetCoincidenceMaxM;std::uint64_t pick=0;
        for(const auto& token:stock){
            if(!token.Id||token.Cohort!=cohort||!token.CurrentNativeSeat||!token.Undisturbed||token.PlayerContact||!std::isfinite(token.X+token.Y+token.Z)||
               std::find(alreadyRepresented.begin(),alreadyRepresented.end(),token.Id)!=alreadyRepresented.end()||std::find(ids.begin(),ids.end(),token.Id)!=ids.end())continue;
            const double dx=token.X-point.X,dy=token.Y-point.Y,dz=token.Z-point.Z,d=dx*dx+dy*dy+dz*dz;
            if(d<best||(d==best&&(!pick||token.Id<pick))){best=d;pick=token.Id;}
        }
        if(!pick)return {};
        ids.push_back(pick);
    }
    // No repeat inputs, no duplicate consumption, no new stock; caller must
    // atomically hide exactly these identities and restore on retire/contact,
    // or keep all original individual renderers. An unconsumed proposal
    // never changes the native GroundLife/contact owner.
    std::sort(ids.begin(),ids.end());
    auto representation=RepresentCarpet(cohort,patch,variant,a,unsigned(ids.size()),true,true,true);
    if(!representation.SourceIdentity)return {};
    return {representation,std::move(ids)};
}
}
