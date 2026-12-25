#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include <optional>
#include <utility>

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
    // Actual native root-centred conservative half footprint. Never infer
    // an off-centre root envelope from a bounding-box dimension.
    double RootHalfX=0.,RootHalfY=0.;
};
struct Habitat
{
    bool Valid=false,Wet=false,Channel=false,ActualSeat=false;
    double WaterM=0.,Slope=0.,Light=-1.,Moisture=0.,Rock=0.,HanamiStrength=0.,Patch=0.;
};
struct MicroChild
{
    std::uint64_t Id=0,Parent=0,SourceIdentity=0;unsigned Variant=0;
    double X=0.,Y=0.,Z=0.,Yaw=0.,Scale=1.;
    bool operator==(const MicroChild&)const=default;
};
struct PlantChoice
{
    std::uint64_t Id=0,SourceIdentity=0;
    unsigned Variant=0;double Scale=0.;
    ExistingVisual Original{};
    std::vector<MicroChild> Children; // one logical visual parent, many native-scale render roots
    bool operator==(const PlantChoice& other)const
    {return Id==other.Id&&SourceIdentity==other.SourceIdentity&&Variant==other.Variant&&Scale==other.Scale&&Children==other.Children;}
};
inline bool Fit(const NativeDimensions& Native,const NativeDimensions& Old,double scale,double oldScale)
{
    // No physical envelope expansion or arbitrary growth; never consume a
    // neighbouring accepted plant's rooted footprint to fit a larger model.
    if(!std::isfinite(scale+oldScale+Old.Width+Old.Depth+Old.Height)||scale<.82||scale>1.08||oldScale<=0.)return false;
    const double newWidth=std::max(Native.Width,Native.Depth)*scale,oldWidth=std::max(Old.Width,Old.Depth)*oldScale;
    const double newDepth=std::min(Native.Width,Native.Depth)*scale,oldDepth=std::min(Old.Width,Old.Depth)*oldScale;
    return oldWidth>0.&&oldDepth>0.&&Old.Height>0.&&newWidth<=oldWidth&&newDepth<=oldDepth&&Native.Height*scale<=Old.Height*oldScale&&
        newWidth>=.65*oldWidth&&newDepth>=.65*oldDepth&&Native.Height*scale>=.60*Old.Height*oldScale;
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
    if(!tall)return {}; // never replace an old grass with a single tiny clover
    const unsigned first=0u,count=3u;
    const auto seed=Hash(p.Id^0x8a822ull);
    for(unsigned i=0;i<count;++i)
    {
        const unsigned v=first+unsigned((seed+i)%count);
        if(!a.Rooted(v))continue;
        const double proposed=.91+.12*Unit(p.Id^v^0x8a823ull);
        if(!Fit(Plants[v],p.Dimension,proposed,p.Scale))continue;
        return {p.Id,a.RootedPlantIdentity[v],v,proposed,p,{}};
    }
    return {};
}
inline constexpr unsigned PlantReplacementBudget=64,MicroParentBudget=12,MicroChildrenPerParent=12,MicroChildrenPerTile=96;
// For each actual child position, caller returns an actual native signed
// terrain seat in metres ONLY after root/footprint/obstruction/halo validation.
// Nullopt is fail-closed. A portable test can supply synthetic query responses;
// no active world admission comes from this pure helper.
template<class Seat> PlantChoice ChooseMicro(const ExistingVisual& p,const Habitat& h,const SourceAdmission& a,Seat SeatChild)
{
    if(!p.Id||!p.RootedGrass||!p.Untouched||!h.Valid||!h.ActualSeat||h.Wet||h.Channel||h.WaterM>.001||
       !std::isfinite(h.Slope+h.Light+h.Moisture+h.Rock+h.HanamiStrength+h.Patch+p.RootHalfX+p.RootHalfY+p.Scale+p.Dimension.Width+p.Dimension.Depth+p.Dimension.Height+p.X+p.Y+p.Z+p.Yaw)||
       h.Slope>.28||h.Light<.18||h.Light>=.56||h.Rock>.48||h.HanamiStrength<.25||h.Moisture<.22||h.Moisture>.88||
       p.Scale<=0.||p.Dimension.Height*p.Scale>.18||p.RootHalfX<.08||p.RootHalfY<.08||
       p.RootHalfX>.20||p.RootHalfY>.20||p.RootHalfX>p.Dimension.Width*p.Scale*.5+1.e-6||p.RootHalfY>p.Dimension.Depth*p.Scale*.5+1.e-6||(!a.Rooted(3)&&!a.Rooted(4)))return {};
    if(Unit(p.Id^0x8a825ull)>(.22+.36*h.Patch)*h.HanamiStrength)return {};
    const double XHalf=p.RootHalfX,YHalf=p.RootHalfY;
    // Different leaf forms coexist as small native-scale subplants. Children
    // cannot spill beyond the already accepted conservative parent envelope.
    const double Co=std::cos(p.Yaw),Si=std::sin(p.Yaw);
    struct Local{double X,Y,R;};
    PlantChoice out{p.Id,a.ReceiptIdentity,3u,1.,p,{}};
    double BestArea=0.;
    // Try bounded native-scale packing layouts without tracing every losing
    // candidate. Alternate phase avoids a mandatory centre that blocks all
    // neighbouring small leaves. Layout remains inside exact old envelope.
    for(unsigned Layout=0;Layout<6;++Layout)
    {
        const unsigned Mode=Layout/2u; // clover, small broadleaf, or mixed
        if((Mode==0&&!a.Rooted(3))||(Mode==1&&!a.Rooted(4))||(Mode==2&&(!a.Rooted(3)||!a.Rooted(4))))continue;
        const unsigned RadiusVariant=Mode==0?3:4;
        const double Pitch=.8*std::hypot(Plants[RadiusVariant].Width,Plants[RadiusVariant].Depth)*1.03;
        std::vector<Local> LocalRoots;std::vector<MicroChild> Proposal;
        double Area=0.;
        for(std::int32_t YCell=-4;YCell<=4;++YCell)for(std::int32_t XCell=-4;XCell<=4;++XCell)
        {
            if(Proposal.size()>=MicroChildrenPerParent)continue;
            const auto Token=Hash(p.Id^Hash(0x8a826ull+Layout*128u+unsigned(YCell+4)*9u+unsigned(XCell+4)));
            const unsigned V=Mode==0?3u:Mode==1?4u:3u+unsigned(Token&1u);
            if(!a.Rooted(V))continue;
            const double Scale=.95+.08*Unit(Token^0xca421ull);
            const double Radius=.5*std::hypot(Plants[V].Width,Plants[V].Depth)*Scale;
            const double Phase=Layout%2u?.5:0.;
            const double X=(double(XCell)+Phase)*Pitch,Y=(double(YCell)+Phase)*Pitch;
            if(std::abs(X)+Radius>XHalf||std::abs(Y)+Radius>YHalf)continue;
            if(std::any_of(LocalRoots.begin(),LocalRoots.end(),[&](const Local& K){return std::hypot(X-K.X,Y-K.Y)<.80*(Radius+K.R);}))continue;
            const double Angle=2.*3.14159265358979323846*Unit(Token^0x8a827ull);
            MicroChild Child{Hash(Token^0x8a828ull),p.Id,a.RootedPlantIdentity[V],V,
                p.X+Co*X-Si*Y,p.Y+Si*X+Co*Y,p.Z,Angle,Scale};
            if(!Child.Id||Child.Id==p.Id||std::any_of(Proposal.begin(),Proposal.end(),[&](const auto& Q){return Q.Id==Child.Id;}))continue;
            LocalRoots.push_back({X,Y,Radius});Area+=Plants[V].Width*Plants[V].Depth*Scale*Scale;Proposal.push_back(Child);
        }
        if(Proposal.size()>=3&&Area>BestArea){BestArea=Area;out.Children=std::move(Proposal);}
    }
    // Actual foliage projected coverage must be measured separately. A
    // useful bounding-envelope proxy is the minimum requirement here.
    if(out.Children.size()<3||BestArea<.36*(4.*XHalf*YHalf))return {};
    // Do not partially displace the old plant if any independent child's
    // canonical physical seat fails. Source caller verifies actual transformed
    // geometry, terrain/halo/obstacles at these exact root positions.
    for(auto& Child:out.Children)
    {
        const auto Seat=SeatChild(p,Child);if(!Seat||!std::isfinite(*Seat)||std::abs(*Seat-p.Z)>.15)return {};
        Child.Z=*Seat;
    }
    return out;
}
template<class Query,class Seat> std::vector<PlantChoice> Plan(std::vector<ExistingVisual> existing,const SourceAdmission& admission,Query query,Seat seatChild)
{
    std::vector<PlantChoice> out;
    if(!admission.NamedHanamiSpring||!admission.ReceiptIdentity||!admission.ActualMaterialAndMotion)return out;
    std::sort(existing.begin(),existing.end(),[](const auto& a,const auto& b){
        const auto ha=Hash(a.Id^0x8a824ull),hb=Hash(b.Id^0x8a824ull);
        return ha<hb||(ha==hb&&a.Id<b.Id);
    });
    unsigned MicroParents=0,MicroChildren=0;
    for(const auto& p:existing)
    {
        if(out.size()>=PlantReplacementBudget)break;
        if(std::any_of(out.begin(),out.end(),[&](const auto& z){return z.Id==p.Id;}))continue;
        const auto H=query(p);auto q=Choose(p,H,admission);
        if(!q.Id&&MicroParents<MicroParentBudget&&MicroChildren<MicroChildrenPerTile)
        {
            q=ChooseMicro(p,H,admission,seatChild);
            if(q.Id){if(MicroChildren+q.Children.size()>MicroChildrenPerTile||std::any_of(out.begin(),out.end(),[&](const auto& z){return std::any_of(z.Children.begin(),z.Children.end(),[&](const auto& c){return std::any_of(q.Children.begin(),q.Children.end(),[&](const auto& n){return n.Id==c.Id;});});}))q={};else{++MicroParents;MicroChildren+=unsigned(q.Children.size());}}
        }
        if(!q.Id)continue;
        if(std::any_of(out.begin(),out.end(),[&](const auto& z){return z.Id==q.Id;}))continue;
        out.push_back(std::move(q));
    }
    return out;
}
template<class Query> std::vector<PlantChoice> Plan(std::vector<ExistingVisual> existing,const SourceAdmission& admission,Query query)
{
    // No native child seating callback means no micro-cover replacement.
    return Plan(std::move(existing),admission,query,[](const ExistingVisual&,const MicroChild&)->std::optional<double>{return {};});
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
