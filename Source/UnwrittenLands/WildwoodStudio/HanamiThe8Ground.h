#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace WildwoodStudio::HanamiThe8Ground
{
// Actual UE5.9 native source bounds, metres, from the complete private donor
// audit. Sizes are bounds, NOT measured visible leaf or grass projected area.
struct NativeDimensions {double Width,Depth,Height;};
inline constexpr std::array<NativeDimensions,5> Plants{{
    {.62096458,.75147378,.51237579}, // grass A
    {.60894099,.68645054,.50109914}, // grass B
    {.77058450,.7270920,.51203194},  // grass C
    {.06710035,.06175320,.02639262}, // clover
    {.12086145,.11051924,.04341860}  // small grass
}};
inline constexpr std::array<NativeDimensions,3> Carpets{{
    {.33699066,.30532207,.00872450},
    {.34957660,.35841187,.00798662},
    {.30325381,.31469350,.01156063}
}};
struct SourceAdmission
{
    // Exact native approval owner supplies manifest/source identities only
    // after actual PBR, geometry, physical root and differential wind proof.
    // Source-only planner deliberately has no runtime flag or default approval.
    std::uint64_t ReceiptIdentity=0;
    std::array<std::uint64_t,5> RootedPlantIdentity{};
    std::array<std::uint64_t,3> CarpetIdentity{};
    std::array<unsigned,3> IndependentlyCountedPetals{};
    bool NamedHanamiSpring=false;
    bool ActualMaterialAndMotion=false,ActualCarpetGeometryAndCount=false;
    bool Rooted(unsigned v)const{return NamedHanamiSpring&&ReceiptIdentity&&ActualMaterialAndMotion&&v<Plants.size()&&RootedPlantIdentity[v];}
    bool Carpet(unsigned v)const{return NamedHanamiSpring&&ReceiptIdentity&&ActualCarpetGeometryAndCount&&v<Carpets.size()&&CarpetIdentity[v]&&IndependentlyCountedPetals[v]>0;}
};
struct ExistingVisual
{
    std::uint64_t Id=0;double X=0.,Y=0.,Z=0.,Yaw=0.,Scale=1.;
    NativeDimensions Dimension{};
    bool RootedGrass=false,Untouched=true;
};
struct Habitat
{
    bool Valid=false,Wet=false,Channel=false,ActualSeat=false;
    double WaterM=0.,Slope=0.,Light=-1.,Moisture=0.,Rock=0.,HanamiStrength=0.,Patch=0.;
};
struct PlantChoice
{
    std::uint64_t Id=0,SourceIdentity=0;
    unsigned Variant=0;double Scale=0.;
    ExistingVisual Original{};
    bool operator==(const PlantChoice& other)const
    {return Id==other.Id&&SourceIdentity==other.SourceIdentity&&Variant==other.Variant&&Scale==other.Scale;}
};
inline bool Fit(const NativeDimensions& Native,const NativeDimensions& Old,double scale,double oldScale)
{
    // No physical envelope expansion or arbitrary growth; never consume a
    // neighbouring accepted plant's rooted footprint to fit a larger model.
    if(!std::isfinite(scale+oldScale+Old.Width+Old.Depth+Old.Height)||scale<.82||scale>1.08||oldScale<=0.)return false;
    const double newWidth=std::max(Native.Width,Native.Depth)*scale,oldWidth=std::max(Old.Width,Old.Depth)*oldScale;
    const double newDepth=std::min(Native.Width,Native.Depth)*scale,oldDepth=std::min(Old.Width,Old.Depth)*oldScale;
    return oldWidth>0.&&oldDepth>0.&&Old.Height>0.&&newWidth<=oldWidth&&newDepth<=oldDepth&&Native.Height*scale<=Old.Height*oldScale;
}
inline std::uint64_t Hash(std::uint64_t v){v^=v>>30;v*=0xbf58476d1ce4e5b9ull;v^=v>>27;v*=0x94d049bb133111ebull;return v^(v>>31);}
inline double Unit(std::uint64_t v){return double(Hash(v)>>11)*(1./9007199254740992.);}
inline PlantChoice Choose(const ExistingVisual& p,const Habitat& h,const SourceAdmission& a)
{
    if(!p.Id||!p.RootedGrass||!p.Untouched||!h.Valid||!h.ActualSeat||h.Wet||h.Channel||h.WaterM>.001||
       !std::isfinite(h.Slope+h.Light+h.Moisture+h.Rock+h.HanamiStrength+h.Patch)||h.Slope>.35||
       h.Light<.18||h.Light>1.||h.Rock>.55||h.HanamiStrength<.25||h.Moisture<.18||h.Moisture>.91)return {};
    // True grass increases with canopy openness, with coherent varying
    // patch strength. Clover/small grass are independent low edge roles,
    // never substitute a flower, fern, shrub, tree, moss or debris.
    const bool tall=h.Light>=.56&&h.Patch>.30;
    const double probability=tall?(.28+.42*h.Light)*h.HanamiStrength:(.15+.30*h.Patch)*h.HanamiStrength;
    if(Unit(p.Id^0x8a821ull)>probability)return {};
    const unsigned first=tall?0u:3u,count=tall?3u:2u;
    const auto seed=Hash(p.Id^0x8a822ull);
    for(unsigned i=0;i<count;++i)
    {
        const unsigned v=first+unsigned((seed+i)%count);
        if(!a.Rooted(v))continue;
        const double proposed=.91+.12*Unit(p.Id^v^0x8a823ull);
        if(!Fit(Plants[v],p.Dimension,proposed,p.Scale))continue;
        return {p.Id,a.RootedPlantIdentity[v],v,proposed,p};
    }
    return {};
}
inline constexpr unsigned PlantReplacementBudget=64;
template<class Query> std::vector<PlantChoice> Plan(std::vector<ExistingVisual> existing,const SourceAdmission& admission,Query query)
{
    std::vector<PlantChoice> out;
    if(!admission.NamedHanamiSpring||!admission.ReceiptIdentity||!admission.ActualMaterialAndMotion)return out;
    std::sort(existing.begin(),existing.end(),[](const auto& a,const auto& b){
        const auto ha=Hash(a.Id^0x8a824ull),hb=Hash(b.Id^0x8a824ull);
        return ha<hb||(ha==hb&&a.Id<b.Id);
    });
    for(const auto& p:existing)
    {
        if(out.size()>=PlantReplacementBudget)break;
        const auto q=Choose(p,query(p),admission);if(!q.Id)continue;
        if(std::any_of(out.begin(),out.end(),[&](const auto& z){return z.Id==q.Id;}))continue;
        out.push_back(q);
    }
    return out;
}
struct CarpetRepresentation
{
    std::uint64_t ExistingCohort=0,StablePatch=0,SourceIdentity=0;
    unsigned Variant=0,ExactPetalCount=0;
};
// Current existing petal owner must explicitly consume these same accepted
// individual deposit identities; count is NOT inferred from bbox or triangles.
// This is a visual substitution, never a new release, stock or physics owner.
inline CarpetRepresentation RepresentCarpet(std::uint64_t cohort,std::uint64_t patch,unsigned v,
    const SourceAdmission& a,unsigned SameAcceptedUndisturbedDryPetals,bool ActualAllContactAndFootprint,
    bool DisplacingNoPlayerContactPetals,bool ActualSameCohort)
{
    if(!cohort||!patch||!a.Carpet(v)||!ActualAllContactAndFootprint||!DisplacingNoPlayerContactPetals||
       !ActualSameCohort||SameAcceptedUndisturbedDryPetals<a.IndependentlyCountedPetals[v])return {};
    return {cohort,patch,a.CarpetIdentity[v],v,a.IndependentlyCountedPetals[v]};
}
}
