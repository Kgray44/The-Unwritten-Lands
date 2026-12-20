#pragma once
#include "NurseLog.h"
#include "Debris.h"
#include "../Terra/RootPlate.h"

namespace Verdant::Relics::NurseLog
{
namespace Plate=Terra::Woodland::Plate;
static_assert(Plate::Event==Treefall);
inline constexpr unsigned Spall=A48::Spall.Code;
struct Deposit
{
    unsigned Code;
    double X,Y,Yaw,Scale;
};
// Closed single-event study. Fallen sticks near the crown, separate
// scale bark, spray and accumulated needles along the sheltered edge.
// Stable slots start after the original generic Debris ordinal space.
inline constexpr std::array<Deposit,10> DriftLine={{
    {408,5.28,.71,.33,.95}, {406,4.73,.625,-.27,.89},
    {405,5.72,.56,1.41,.85}, {456,4.21,.66,-.53,.88},
    {456,2.64,.495,.75,.87}, {405,2.94,.485,.11,.86},
    {405,3.3,.53,-1.22,.92}, {456,3.64,.64,-.64,.87},
    {408,6.76,-.16,-.52,.97}, {406,5.49,-.54,1.98,.85}
}};
struct Scene
{
    Community Site;
    Plate::Replacement SoilMesh;
    std::optional<Shelter> Cavity; // absent on the blocked 451, never an animal assignment
    std::array<Fragment,DriftLine.size()> Drift;
    bool operator==(const Scene&) const=default;
};

inline constexpr const Arbor::Litter::Profile* Piece(unsigned code)
{
    return code==Spall ? &A48::Spall : Arbor::Litter::Find(code);
}

// Called on immutable SurveySite output. Surface is the owner's original
// surface ticket. Stage a replacement for Terra only, never apply here.
// Permission covers every closed low/high interval, extra edits, final
// A31/young bands, V3 final grants (including hidden holds), other litter,
// water, trails and actors. Only the 451 itself may overlap its own scar
// and entrance. Litter obtains no such exemption.
enum class Use { SoilContact,Entrance,Debris };
enum class Purpose { FullApproach, Deadwood };
inline constexpr std::uint64_t ApproachTree=876186239064ull;
template<class Permit>
std::optional<Scene> Assemble(const World& w,const Canopy& trees,const FirstGrowth::Candidates& sites,
                              const Community& site,std::uint64_t surface,const Permit& permit,Purpose purpose=Purpose::FullApproach)
{
    if (!surface || site.SourceToken!=sites.Token || site.Token<=site.SourceToken ||
        sites.Frame.Expected!=Wood || !Bodies::Exact(sites)) return {};
    const auto it=std::find_if(sites.Logs.begin(),sites.Logs.end(),[](const Event& e){return e.Id==Treefall;});
    if (it==sites.Logs.end() || !Current(w,trees,sites.Token,*it) || !it->RootPit ||
        it->Code!=Uprooted || it->Bed.Pose!=site.Pose || it->Past!=site.Past || it->Keel!=site.Strip ||
        site.Scar.Centre!=it->RootPit->Centre || site.Scar.RadiusM!=Radius) return {};
    const Plate::Key key{Treefall,trees.Snapshot(),site.Token,surface,w.Producer,w.Digest,Plate::Revision};
    for (std::size_t i=0;i<Patches.size();++i)
    {
        const auto expected=Enclose(site.Pose,Patches[i]);
        if (site.BarkHolds[i]!=expected || !Within(sites,expected)) return {};
    }
    const auto soil=Plate::Stage(w,key,it->Bed,[&](Plate::Key stamp,const Seat& seat,double x,double y,double r){
        const auto& p=site.Scar.Centre;
        return stamp==key && seat==it->Bed && p.X==x && p.Y==y && r==Radius &&
            permit(key,Use::SoilContact,Volume{p,r,p.Z-.018,p.Z+.018})==true;
    });
    if (!soil || soil->Residual>Art::MaxResidual || soil->Grade>Art::MaxGrade) return {};
    const auto& dimple=site.Scar.Centre;
    const auto cut=soil->At(key,dimple.X,dimple.Y);
    if (!cut || std::abs(dimple.Z-cut->Height-Depth)>1.e-7) return {};
    const auto& f=site.Pose;
    const auto& cavity=it->Refuge;
    const double yaw=std::atan2(f.Forward.Y,f.Forward.X);
    const double dx=std::cos(yaw),dy=std::sin(yaw);
    const auto lip=cavity.Lip;
    if (!Terra::Woodland::Mouth(w,lip.X,lip.Y,lip.Z,-dx,-dy,true)) return {};
    // Verify full approach, passage and back half of the turn. Keep
    // the actual blocking backstop beyond the pocket. No 454 proof.
    const Patch access{lip.X,lip.Y,dx,dy,1.60,.82,.23};
    const auto bed=Support(w,access,.23,.018);
    // Use the entire original approach for BOTH tests. Three outer
    // discs hit a signed mature maple root beyond the reserved mouth.
    // No approach or wildlife right is returned for this installation.
    const auto index=ParentIndex(trees,ApproachTree);
    if (!index) return {};
    const auto root=trees.Parent(*index);
    if (!root || root->Id!=ApproachTree || root->Form!=203) return {};
    const auto* profile=Arbor::Stand::Find(root->Form);
    if (!profile || profile->Intent!=Arbor::Stand::Collision::ExistingProxy) return {};
    const double radiusM=std::max(1.15,profile->RootM)*root->Scale;
    unsigned station=0,closed=0;
    if (!bed || !ClearBand(access,[&](double x,double y,double r){
        const auto s=w.At(x,y);
        if (!s || station>=10) return false;
        const double z=s->ElevationM;
        const std::optional<bool> open=permit(key,Use::Entrance,Volume{{x,y,z},r,z-.23*r-.018,z+.44+.23*r+.018});
        if (!open) return false;
        const bool blocked=std::hypot(x-root->X,y-root->Y)<=radiusM+r;
        if (blocked)
        {
            if (purpose!=Purpose::Deadwood || *open) return false;
            closed|=1u<<station;
        }
        else if (!*open) return false;
        ++station;
        return true;
    }) || station!=10 || closed!=(purpose==Purpose::Deadwood ? 7u : 0u)) return {};
    Scene result{site,*soil,std::nullopt,{}};
    if (purpose==Purpose::FullApproach) result.Cavity=cavity;
    for (unsigned j=0;j<DriftLine.size();++j)
    {
        const auto& d=DriftLine[j];
        const auto& art=*Piece(d.Code);
        const double support=d.Scale*art.RadiusM;
        const double radius=support+d.Scale*std::max(art.DepthM,art.HeightM)*art.MaxGrade+.025;
        const auto p=f.At(d.X,d.Y);
        const auto s=w.At(p.X,p.Y);
        if (!s || !Woods::Usable(*s) || d.Scale<art.MinScale || d.Scale>art.MaxScale) return {};
        const double angle=yaw+d.Yaw;
        const Woods::Bud bud{Treefall,it->Neighbour,d.Code,0,p.X,p.Y,angle,d.Scale,radius,support,
                             art.MaxGrade,art.ReliefM*d.Scale};
        const auto fit=Woods::DryContact(w,bud,s->ElevationM,true);
        if (!fit) return {};
        const Point centre{p.X,p.Y,fit->Z};
        const double tilt=radius*art.MaxGrade;
        const Volume v{centre,radius,fit->Z-tilt-d.Scale*art.DepthM,fit->Z+tilt+d.Scale*art.HeightM};
        for (const auto& hold:sites.Parts)
            if (std::hypot(hold.X-p.X,hold.Y-p.Y)<=hold.RadiusM+radius) return {};
        for (unsigned k=0;k<j;++k)
        {
            const auto& a=result.Drift[k];
            if (std::hypot(a.Pose.Origin.X-p.X,a.Pose.Origin.Y-p.Y)<=a.RadiusM+radius) return {};
        }
        if (permit(key,Use::Debris,v)!=true) return {};
        result.Drift[j]={Treefall,Slots+j,d.Code,Tangent(centre,std::cos(angle),std::sin(angle),*fit),d.Scale,radius};
    }
    return result;
}
}
