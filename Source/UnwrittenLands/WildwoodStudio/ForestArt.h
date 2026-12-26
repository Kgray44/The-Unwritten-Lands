#pragma once
#include "YoshinoBCPhysical.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include <limits>
#include <utility>
#include "../Verdant/LanternRules.h"
#include "ForestEcology.h"
#include "GroundCanopyResponse.h"
#include "GrassSward.h"
#include "FernNaturalSelection.h"
#include "GroundArtCandidate.h"
#include "HanamiSpringFloor.h"
#include "HanamiBeachRosePopulation.h"
#include "HanamiSpringHabitatV8.h"
#include "HanamiGroundGuildRecovery.h"
#include "HanamiLushGuild.h"
#include "HanamiMeadowV9.h"
#include "HanamiMeadowIrregular.h"
#include "HanamiMeadowEcotone.h"
#include "HanamiMeadowCResearch.h"
#include "HanamiBroadField.h"
#include "HanamiBankTreeSeats.h"
namespace WildwoodStudio::ForestArt
{
// Authored assembly grammar, separate from the original Wildwood generation.
// The query is in metres and returns the actual new physical terrain fields.
using Verdant::Lantern::Rules::Mix;
using Verdant::Lantern::Rules::Unit;
inline constexpr double TileM=16., PatchStepM=4.5, CanopyStepM=6.2, Pi=3.141592653589793;
inline constexpr unsigned TileBudget=320, CanopyBudget=12;
inline constexpr unsigned IndyAdultYoshinoVariant=4; // reserve B-D ordinals for the distinct independently qualified Yoshino family
enum class Role:unsigned char { Spruce,Aspen,SpruceYoung,AspenYoung,Fern,Grass,Flower,Moss,Stone,Root,Deadwood,Stump,Cliff,AlderYoung,ShrubMiddle,ShrubFringe,Nettle,LivingMoss,ScanDeadfall,ScanRoot,GroundBranch,GroundTuft,GroundCelandine,OakCohort,Yoshino,BeachRose,Count };
enum class Assembly:unsigned char { Canopy,FernBed,Deadfall,Regrowth,RockRidge,EdgeMeadow,GroundMass,TrunkGrove,GapSuccession,LargeDeadfall,RiverShelf,RockCompanion,CC0Visual,Midstory,Bedrock,Scree,GroundAccent,GrassSward,ShadeUnderstory,ShadeCoverage,GrassField };
enum class Contact:unsigned char { None,Rooted,Trunk,Obstacle };
enum class GeologyBand:unsigned char { None,Outcrop,SteepOutcrop,Shoulder,Companion,Scree };
enum class MossNiche:unsigned char { None,Bank,RootEdge,DeadfallEdge,RockEdge };
// Populated ONLY by a frozen named-biome experiment. Existing terrain sampler
// leaves these disabled; legacy population rules then remain byte-equivalent.
struct BiomeTargets
{
    bool Active=false;
    double Conifer=0.,Hardwood=0.,Pioneer=0.,Wetwood=0.,Density=0.,Closure=0.,Age=0.;
    double Shrub=0.,Grass=0.,Fern=0.,Moss=0.,Litter=0.,Deadwood=0.,SignatureUnbound=0.,YoshinoShare=0.,Flower=-1.,SignatureCore=0.,SignatureGroveIntent=0.,SignatureDistrictInterior=0.,HanamiFloor=0.,WoodlandMapStrength=0.; // negative = legacy map grammar; non-negative = explicit floral habitat
};
struct Site
{
    bool Valid=false;double HeightM=0.,WaterDepthM=0.,NormalX=0.,NormalY=0.,NormalZ=1.,Slope=0.;
    double Moisture=0.,Exposure=0.,CanopyPotential=0.,FernPotential=0.,RockPotential=0.,DrainageDistanceM=0.;
    bool Channel=false,Wet=false;
    BiomeTargets Biome{};
};
// Existing mapped woodland core criteria; the signature core, natural
// meadow and cherry-grove intent remain protected from a tall hardwood.
inline bool OakMappedMargin(const BiomeTargets& B){
    // A response-strength core is sufficient, but a genuine transition
    // may also support hardwood when its actual mapped canopy closure and
    // stand density meet the existing woodland geographic-area contract.
    const bool Wooded=B.WoodlandMapStrength>=.55||(B.WoodlandMapStrength>0.&&B.Closure>=.53&&B.Density>=.34);
    return B.Active&&Wooded&&B.SignatureDistrictInterior<=.42&&B.SignatureGroveIntent<=.35&&B.SignatureCore<=.18&&B.Hardwood>=.15&&B.Age>=.45;
}
template<class T> Site FromTerrain(const T& q)
{
    return {q.Valid,q.HeightM,q.WaterDepthM,q.NormalX,q.NormalY,q.NormalZ,q.Slope,q.Moisture,q.Exposure,q.CanopyPotential,q.FernPotential,q.RockPotential,q.DrainageDistanceM,q.Channel,q.Wet};
}
struct Placement
{
    std::uint64_t Id=0,AssemblyId=0; Assembly Group=Assembly::Canopy;Role Kind=Role::Fern;unsigned Variant=0;
    double X=0.,Y=0.,Z=0.,NX=0.,NY=0.,NZ=1.,Yaw=0.,Scale=1.,TargetLengthM=0.,HeelRadiusM=.12,EmbedM=0.;
    Contact Interaction=Contact::None;
    std::uint64_t ParentId=0; // actual admitted root/trunk, zero for stand-alone legacy or ecology parent
    double HabitatPriority=0.; // deterministic local ecological quality, only mass detail
    double HalfLengthM=0.,HalfWidthM=0.,FootprintYaw=0.; // fitted actual long geological obstacle
    GeologyBand Geology=GeologyBand::None;
    Role OriginalVisualRole=Role::Count;unsigned OriginalVisualVariant=0;double OriginalVisualScale=0.;
    bool SlopePocket=false; // optional physically supported rooted vegetation
    MossNiche MossColony=MossNiche::None; // append-only true native micro-geometry
    double GrassSwardLight=-1.; // separate optional coverage layer, not ground mass opportunity
    double GroundCanopyLight=-1.; // optional actual planned crown response witness
    double OakProxyRadiusM=0.,OakProxyHalfHeightM=0.; // only exact native reviewed wood profile
    double YoshinoProxyRadiusM=0.,YoshinoProxyHalfHeightM=0.;
    bool The8CResearch=false; // same V9 child root identity, exact one source visual research
    double BeachRoseSeatRadiusM=0.;
    double YoshinoBCOffsetX=0.,YoshinoBCOffsetY=0.;
    bool HabitatLushRoot=false; // opt-in extra ecological coverage, native source only
    unsigned HabitatRecoveryTriangles=0; // positive only explicit append-only real source guild trial
    bool HorizonRoot=false; // optional supplemental canonical canopy owner, never a second near root
    HanamiBankTreeSeats::Proof BankSeat{}; // exact dry-bank footprint + wet envelope witness
    double ExistingBankWetM=0.,ExistingBankEnvelopeM=0.; // observation only, not a placement rule
    bool operator==(const Placement&)const=default;
};
// Measured native horizontal source extents (geometric mean of X/Y, metres).
// It is not a guessed foliage-area measurement; natural crown intergrowth is
// expected. No metrics means the portable plan selects unweighted variants.
struct ScanDimensions
{
    double WidthM=0.,DepthM=0.,HeightM=0.;
    bool Valid()const{return std::isfinite(WidthM+DepthM+HeightM)&&WidthM>0.&&DepthM>0.&&HeightM>0.;}
};
struct CrownMetrics
{
    std::array<double,3> SpruceWidthM{},AspenWidthM{};
    bool CC0Production=false; // only after the exact private source palette is admitted
    bool SpatialLayers=false; // independent Studio native art owner only
    bool GeologicalLayers=false; // same isolated native asset/terrain owner
    bool HanamiCoherentGeology=false; // disposable same-valley formation trial only
    bool SlopePockets=false; // private opt-in until matched actual render
    bool GroundArtTrial=false; // private author and fresh receipt only
    bool HanamiDryBranches=false; // independent near-only source trial, no grass substitution
    bool GroundArtVariations=false; // separate private opt-in; default artwork unchanged
    std::array<std::array<ScanDimensions,17>,unsigned(Role::Count)> Scans{};
    bool MossColonies=false; // isolated source-approved native display trial
    unsigned GrassSwardTier=0; // private capped near-only root children, zero ordinary
    bool FernNaturalScale=false; // isolated visual trial, never ordinary settings
    bool CanopyGroundResponse=false; // private A/B, never ordinary field/forest identity
    bool ShadeCoverage=false; // independent bounded near presentation plan only
    bool ShadeUnderstory=false; // isolated native visual trial, never default
    bool HanamiSpringHabitatV8=false; // private V7 mapped ground composition only
    bool BeachRoseTrial=false;std::array<HanamiBeachRose::Form,HanamiBeachRose::Forms> BeachRoseForms{};
    bool HanamiUnderstoryGuilds=false; // isolated role-specific understory; never ordinary
    bool HanamiThe8CResearch=false; // isolated exact static+directional source, no calibrated SI
    bool HanamiMeadowEcotone=false; // private successor of irregular meadow only
    bool HorizonCaptureHalo=false; // reads already-planned mature/midstory halo only for selected canopy chunks
    bool HanamiLushGuild=false,HanamiSpringCarpetArt=false,HanamiLowForestApron=false;
    std::array<std::array<unsigned,6>,2> LowForestApronLod0{};
    bool HanamiPhysicalMicroClasts=false;std::array<std::array<unsigned,6>,3> FloorClastLod0{};
    bool HanamiWoodlandExpansion=false;
    bool HanamiRiparianNomination=false; // exact compact fixture optional arm only
    bool HanamiGroundGuildRecovery=false;std::array<std::array<unsigned,17>,unsigned(Role::Count)> HabitatRecoveryLod0{};
    bool HanamiBroadField=false;double HanamiBroadFieldX=0.,HanamiBroadFieldY=0.; // bounded 3x3 native meadow pilot
    bool HanamiMeadowIrregular=false; // separate irregular V9 only, never ordinary
    bool HanamiMeadowV9=false; // separate coverage-directed near-only patch revision
    bool OakCohort=false; double OakProxyRadiusM=0.,OakProxyHalfHeightM=0.;
    bool Yoshino=false;double YoshinoProxyRadiusM=0.,YoshinoProxyHalfHeightM=0.,YoshinoProxyEmbedM=0.;
    bool YoshinoBC=false; // explicit opt-in younger cohort, source actual B/C only
    bool YoshinoCGapStock=false; // independent juvenile stock; never replace canonical Aspen
    bool IndyAdult=false;double IndyAdultRadiusM=0.,IndyAdultHalfM=0.,IndyAdultEmbedM=0.,IndyAdultSeatM=0.;
    bool YoshinoRootedMicrocells=false;bool YoshinoConnectedGroves=false;bool YoshinoInteriorCohorts=false;bool YoshinoLandmark=false;double YoshinoLandmarkX=0.,YoshinoLandmarkY=0.;
    const ScanDimensions* Scan(Role kind,unsigned variant)const
    {
        const unsigned k=unsigned(kind);
        if(k>=Scans.size()||variant>=Scans[k].size()||!Scans[k][variant].Valid())return nullptr;
        return &Scans[k][variant];
    }
    bool Valid()const
    {
        for(double w:SpruceWidthM)if(!std::isfinite(w)||w<=0.)return false;
        for(double w:AspenWidthM)if(!std::isfinite(w)||w<=0.)return false;
        return true;
    }
};
inline double CanopyAdmission(const Site& s)
{
    const double river=std::clamp((s.DrainageDistanceM-1.9)/4.5,0.,1.);
    const double t=std::clamp((s.CanopyPotential-.10)/.58,0.,1.);
    const double closed=t*t*(3.-2.*t);
    return (.025+.95*closed)*(.42+.58*river);
}
inline unsigned CrownVariant(Role role,std::uint64_t key,const Site& site,double scale,const CrownMetrics* metrics)
{
    if(!metrics||!metrics->Valid()||(role!=Role::Spruce&&role!=Role::Aspen))return unsigned(key%3u);
    const auto& widths=role==Role::Spruce?metrics->SpruceWidthM:metrics->AspenWidthM;
    const double target=4.4+2.7*site.CanopyPotential;
    std::array<double,3> weight{};double sum=0.;
    for(unsigned i=0;i<3u;++i){const double d=(widths[i]*scale-target)/std::max(1.,target);weight[i]=.24+1./(.35+4.*d*d);sum+=weight[i];}
    double choice=Unit(key^0x875bull)*sum;for(unsigned i=0;i<3u;++i){choice-=weight[i];if(choice<=0.)return i;}return 2u;
}
struct TilePlan
{
    int X=0,Y=0;std::vector<Placement> Items;unsigned RootCells=0,AcceptedAssemblies=0,RejectedHabitat=0,RejectedClearance=0,RejectedSuperseded=0,Truncated=0,GroundMassRequested=0,GroundMassBudgetRejected=0,CC0Requested=0,CC0BudgetRejected=0,ScreeRequested=0,ScreeBudgetRejected=0;
    unsigned SlopePocketRequested=0,SlopePocketAccepted=0;
    unsigned GroundAccents=0,GroundAccentRejected=0,GroundVariantReplaced=0;
    unsigned GeologySampled=0,GeologyHabitat=0,GeologyRollRejected=0,GeologyFitRejected=0,GeologyClearanceRejected=0;
    unsigned GrassSwardTier=0,GrassSwardTarget=0,GrassSwardRequested=0,GrassSwardAccepted=0,GrassSwardParents=0;double GrassSwardAreaM2=0.,GrassSwardEnvelopeM2=0.;
    unsigned HanamiV9Patches=0,HanamiV9ReachedEnvelopeGoal=0,HanamiV9CResearch=0;
    unsigned HanamiV9BaselineRoots=0,HanamiV9AdditivePatches=0,HanamiV9AdditiveRoots=0;double HanamiV9AdditiveAreaM2=0.;
    unsigned HanamiFieldPatches=0,HanamiFieldRoots=0,HanamiFieldNearTriangles=0,HanamiFieldTallTriangles=0;double HanamiFieldEligibleM2=0.,HanamiFieldSourceProjectionM2=0.;
    unsigned HorizonRoots=0,HorizonTriangles=0;bool HorizonCanonicalCaptured=false;std::vector<Placement> HorizonCanonicalNear,HorizonCrownHalo,HorizonMidstoryHalo;
    bool HabitatLush=false;unsigned HabitatLushRoots=0,HabitatLushTriangles=0,HabitatLushEligibleCells=0,HabitatLushBeforeCells=0,HabitatLushAfterCells=0;
    unsigned HabitatRecoveryRoots=0,HabitatRecoveryTriangles=0,HabitatRecoveryEligible=0;std::array<unsigned,3> HabitatRecoveryGuilds{};
    unsigned BeachRoseCount=0;std::array<unsigned,HanamiBeachRose::Forms> BeachRoseVariants{};
    unsigned MossColonyRequested=0,MossColonyAccepted=0,MossColonyRejected=0;
    std::vector<std::uint64_t> LowForestApronIds;unsigned LowForestApronTriangles=0,LowForestApronEligible=0;
    std::vector<Placement> FloorClastCrowns;std::vector<std::uint64_t> FloorClastIds;unsigned FloorClastGroups=0,FloorClastTriangles=0,FloorClastEligible=0;
    unsigned ShadeUnderstoryRequested=0,ShadeUnderstoryAccepted=0;std::array<unsigned,4> ShadeUnderstoryRoles{};double ShadeUnderstoryEnvelopeM2=0.;
    std::vector<Placement> ShadePresentation;
    std::array<bool,4096> ShadeCoverageBeforeMask{};
    std::vector<std::vector<unsigned>> ShadeCoverageFootprints;
    unsigned ShadeEligibleCells=0,ShadeTargetCells=0,ShadeBeforeCells=0,ShadeAfterCells=0;
    std::array<unsigned,4> ShadePresentationRoles{};
    unsigned OakSampled=0,OakHabitat=0,OakClearanceRejected=0,OakAccepted=0;
    unsigned OakPhysicalEligible=0,OakGapTooClose=0,OakGapTooFar=0;
    unsigned HanamiV8FernAdjusted=0,ArtFernConsidered=0,ArtFernRejected=0;bool ArtFernPolicy=false;
    unsigned FernNaturalSeen=0,FernNaturalAdjusted=0;std::array<unsigned,3> FernNaturalClasses{};double FernOldMaxWidth=0.,FernNewMaxWidth=0.;
    std::array<unsigned,3> CanopyGroundOpportunity{},CanopyGroundUnplanted{};
};
struct NoExtraClearance {bool operator()(const Placement&)const{return true;}};
constexpr std::uint64_t Key(int x,int y,std::uint64_t seed,std::uint64_t salt)
{return Mix((std::uint64_t(std::uint32_t(x))<<32)^std::uint32_t(y)^Mix(seed^salt));}
constexpr double Smooth(double x){return x*x*(3.-2.*x);}
inline double Region(double x,double y,double step,std::uint64_t seed,std::uint64_t salt)
{
    const int i=int(std::floor(x/step)),j=int(std::floor(y/step));const double u=Smooth(x/step-i),v=Smooth(y/step-j);
    return std::lerp(std::lerp(Unit(Key(i,j,seed,salt)),Unit(Key(i+1,j,seed,salt)),u),std::lerp(Unit(Key(i,j+1,seed,salt)),Unit(Key(i+1,j+1,seed,salt)),u),v);
}
inline bool Safe(const Site& s,double slope,double channelGap)
{
    const double n=s.NormalX*s.NormalX+s.NormalY*s.NormalY+s.NormalZ*s.NormalZ;
    return s.Valid&&std::isfinite(s.HeightM+s.WaterDepthM+s.Slope+s.DrainageDistanceM+s.Moisture+s.Exposure+s.CanopyPotential+s.FernPotential+s.RockPotential+n)&&
        s.WaterDepthM>=0.&&s.WaterDepthM<.05&&!s.Channel&&s.DrainageDistanceM>=channelGap&&s.Slope>=0.&&s.Slope<=slope&&n>.98&&n<1.02&&s.NormalZ>.5&&
        s.Moisture>=0.&&s.Moisture<=1.&&s.Exposure>=0.&&s.Exposure<=1.&&s.CanopyPotential>=0.&&s.CanopyPotential<=1.&&s.FernPotential>=0.&&s.FernPotential<=1.&&s.RockPotential>=0.&&s.RockPotential<=1.;
}
// The only approved elongated cliff source is a single scanned slab. Treat
// it as an occasional exposed bed, never repeated on every grassy slope.
// Signed macro-cell nominations preserve streaming determinism. Actual seat
// and clearance checks in MakeRock still apply.
template<class Sampler> bool CoherentCliffPatch(const Sampler& sample,const Site& h,double x,double y,std::uint64_t seed)
{
    if(!Safe(h,.98,2.)||h.Wet||h.WaterDepthM>.001||h.Slope<=.65||h.RockPotential<.65||h.Exposure<.35)return false;
    constexpr double Cell=24.,Radius=3.25;
    const int I=int(std::floor(x/Cell)),J=int(std::floor(y/Cell));
    const auto K=Key(I,J,seed,0x67e0f1ull);
    const double AX=(I+.5)*Cell+9.2*(Unit(K^1ull)-.5),AY=(J+.5)*Cell+9.2*(Unit(K^2ull)-.5);
    if(std::hypot(x-AX,y-AY)>Radius)return false;
    const double NX=std::hypot(h.NormalX,h.NormalY);
    if(NX<.20)return false;
    for(const auto& D:std::array<std::pair<double,double>,4>{{{1.8,0.},{-1.8,0.},{0.,2.4},{0.,-2.4}}}){
        const auto Q=sample(x+(D.first*h.NormalX-D.second*h.NormalY)/NX,y+(D.first*h.NormalY+D.second*h.NormalX)/NX);
        if(!Safe(Q,.98,2.)||Q.Wet||Q.WaterDepthM>.001||Q.RockPotential<.55||Q.Exposure<.25||Q.Slope<.42)return false;
    }
    return true;
}
constexpr bool Mature(Role k){return k==Role::Spruce||k==Role::Aspen||k==Role::OakCohort||k==Role::Yoshino;}
inline bool FarLayer(const Placement& p){return p.HorizonRoot||Mature(p.Kind)||p.Group==Assembly::Midstory||p.Group==Assembly::Bedrock;}
constexpr bool StaticYoung(Role k){return k==Role::AlderYoung;}
constexpr bool Young(Role k){return k==Role::SpruceYoung||k==Role::AspenYoung||StaticYoung(k);}
constexpr bool CC0(Role k){return k>=Role::ShrubMiddle&&k<=Role::ScanRoot;}
constexpr bool CC0Living(Role k){return k>=Role::ShrubMiddle&&k<=Role::LivingMoss;}
constexpr bool DeadfallRole(Role k){return k==Role::Deadwood||k==Role::ScanDeadfall||k==Role::ScanRoot;}
constexpr bool GroundAccent(Role k){return k>=Role::GroundBranch&&k<=Role::GroundCelandine;}
constexpr bool GroundAccentLiving(Role k){return k==Role::GroundTuft||k==Role::GroundCelandine;}
constexpr bool Rooted(Role k){return GroundAccentLiving(k)|| k==Role::Fern||k==Role::Grass||k==Role::Flower||CC0Living(k);}
constexpr bool Ecological(Assembly a){return a==Assembly::Bedrock||a==Assembly::Scree||a==Assembly::Midstory||a==Assembly::TrunkGrove||a==Assembly::GapSuccession||a==Assembly::LargeDeadfall||a==Assembly::RiverShelf||a==Assembly::RockCompanion;}
constexpr unsigned Variants(Role k){switch(k){case Role::Spruce:case Role::Aspen:return 3;case Role::SpruceYoung:case Role::AspenYoung:case Role::OakCohort:return 1;case Role::Yoshino:return 5;case Role::BeachRose:return HanamiBeachRose::Forms;case Role::AlderYoung:return 3;case Role::ShrubMiddle:case Role::ShrubFringe:return 4;case Role::GroundBranch:return 3;case Role::GroundTuft:case Role::GroundCelandine:return 5;case Role::Nettle:return 6;case Role::LivingMoss:return 12;case Role::ScanDeadfall:case Role::ScanRoot:return 1;case Role::Fern:return 4;case Role::Grass:return 17;case Role::Flower:return 5;case Role::Moss:return 6;case Role::Root:return 2;case Role::Stone:case Role::Deadwood:case Role::Stump:case Role::Cliff:return 1;default:return 0;}}
constexpr unsigned Variant(Role k,std::uint64_t seed,bool interior)
{
    if(k==Role::Fern){constexpr unsigned large[]={1,2},small[]={0,3};return interior?large[seed%2]:small[seed%2];}
    if(k==Role::Grass){constexpr unsigned tall[]={0,1,2,8,9,10};constexpr unsigned fringe[]={3,4,5,6,7,11,12,13,14,15,16};return interior?tall[seed%6]:fringe[seed%11];}
    return unsigned(seed%std::max(1u,Variants(k)));
}
// Source eligibility is actual measured dimensions; portable callers without
// them leave old plans unchanged. Alder only occupies new, humid dry-bank and
// gap successionâ€”not mature canopy or old canonical Wildwood.
inline bool AlderHabitat(const Site& h,double regional,const CrownMetrics* metrics,unsigned variant)
{
    return metrics&&metrics->Scan(Role::AlderYoung,variant)&&!h.Wet&&!h.Channel&&h.WaterDepthM<=.001&&
        h.DrainageDistanceM>=1.7&&h.DrainageDistanceM<=12.&&h.Moisture>=.48&&h.RockPotential<.58&&
        regional<(.21+.48*h.Moisture);
}
inline double AlderNativeScale(std::uint64_t key){return .93+.14*Unit(key^0x448bu);}
struct Child {Role Kind;double X,Y,Scale,Target,Heel,Embed;Contact How;bool Interior;};
// Hand-composed relative relationships, not a randomized independent asset list.
// A deadfall has a long log axis, moss near its damp edge, roots, and smaller
// companion ferns. The fern bed has larger interior fans, smaller leading
// leaves, and a broken fringe. Roaming through a patch reveals actual layers.
inline constexpr Child FernBed[]={
    {Role::Fern,-.55,-.30,1.13,0,.19,.01,Contact::Rooted,true},{Role::Fern,.21,-.63,1.05,0,.19,.01,Contact::Rooted,true},
    {Role::Fern,.62,.08,1.10,0,.19,.01,Contact::Rooted,true},{Role::Fern,-.02,.45,1.18,0,.19,.01,Contact::Rooted,true},
    {Role::Fern,-1.04,.48,.85,0,.16,.01,Contact::Rooted,false},{Role::Fern,.98,.53,.96,0,.16,.01,Contact::Rooted,false},
    {Role::Fern,.78,-.91,.93,0,.16,.01,Contact::Rooted,false},{Role::Grass,-.76,-1.00,.95,0,.13,.01,Contact::Rooted,true},
    {Role::Grass,1.34,-.25,.84,0,.11,.01,Contact::Rooted,false},{Role::Grass,-1.21,-.17,.83,0,.11,.01,Contact::Rooted,false},
    {Role::Moss,.12,1.02,1.,.46,.22,.04,Contact::None,true},{Role::Stone,-.37,-1.39,1.,.24,.14,.04,Contact::None,false}};
inline constexpr Child Deadfall[]={
    {Role::Deadwood,0,0,1.,2.8,1.28,.13,Contact::Obstacle,true},{Role::Stump,-1.65,.32,1.,.58,.28,.09,Contact::Obstacle,true},
    {Role::Root,-1.52,-.45,1.,1.22,.43,.08,Contact::None,true},{Role::Moss,-.55,-.50,1.,.58,.27,.06,Contact::None,true},
    {Role::Moss,.62,.49,1.,.47,.23,.06,Contact::None,true},{Role::Moss,1.20,-.42,1.,.35,.18,.05,Contact::None,true},
    {Role::Fern,-.73,.92,1.10,0,.18,.01,Contact::Rooted,true},{Role::Fern,.41,.95,1.14,0,.19,.01,Contact::Rooted,true},
    {Role::Fern,.56,-.87,1.08,0,.19,.01,Contact::Rooted,true},{Role::Fern,-1.21,-.93,.86,0,.16,.01,Contact::Rooted,false},
    {Role::Fern,1.55,.87,.87,0,.16,.01,Contact::Rooted,false},{Role::Grass,1.78,-.65,.89,0,.13,.01,Contact::Rooted,true},
    {Role::Grass,-1.82,.91,.78,0,.11,.01,Contact::Rooted,false},{Role::Stone,1.48,-1.14,1.,.27,.14,.05,Contact::None,false}};
inline constexpr Child Regrowth[]={
    {Role::AspenYoung,-.72,-.46,.94,0,.35,.02,Contact::Trunk,true},{Role::SpruceYoung,.59,.38,.90,0,.35,.02,Contact::Trunk,true},
    {Role::AspenYoung,.92,-.85,.77,0,.25,.02,Contact::Trunk,false},{Role::Fern,-.25,.08,1.06,0,.19,.01,Contact::Rooted,true},
    {Role::Fern,-.83,.57,.93,0,.17,.01,Contact::Rooted,false},{Role::Fern,.66,-.24,.94,0,.16,.01,Contact::Rooted,false},
    {Role::Grass,-1.30,-.77,.93,0,.12,.01,Contact::Rooted,true},{Role::Grass,.73,1.02,.90,0,.12,.01,Contact::Rooted,true},
    {Role::Grass,1.24,.29,.83,0,.12,.01,Contact::Rooted,false},{Role::Grass,-.55,1.12,.87,0,.12,.01,Contact::Rooted,false},
    {Role::Moss,-.06,-1.20,1.,.35,.20,.03,Contact::None,false},{Role::Root,.25,.55,1.,.68,.27,.04,Contact::None,false}};
inline constexpr Child RockRidge[]={
    {Role::Stone,-.23,.11,1.,1.45,.60,.23,Contact::Obstacle,true},{Role::Stone,.72,.31,1.,.98,.43,.17,Contact::Obstacle,true},
    {Role::Stone,-.77,-.55,1.,.74,.36,.15,Contact::Obstacle,true},{Role::Moss,-.30,.84,1.,.56,.26,.08,Contact::None,true},
    {Role::Moss,.84,-.49,1.,.49,.23,.07,Contact::None,true},{Role::Root,-1.18,.16,1.,.85,.33,.07,Contact::None,true},
    {Role::Fern,.12,-.86,1.06,0,.18,.01,Contact::Rooted,true},{Role::Fern,-1.22,-.83,.90,0,.16,.01,Contact::Rooted,false},
    {Role::Grass,.65,.96,.94,0,.13,.01,Contact::Rooted,true},{Role::Grass,1.32,-.13,.88,0,.13,.01,Contact::Rooted,false},
    {Role::Stone,-1.15,1.,1.,.26,.13,.04,Contact::None,false},{Role::Stone,1.28,.94,1.,.24,.13,.04,Contact::None,false}};
inline constexpr Child EdgeMeadow[]={
    {Role::Grass,-.51,-.26,1.10,0,.14,.01,Contact::Rooted,true},{Role::Grass,.18,-.51,1.10,0,.14,.01,Contact::Rooted,true},
    {Role::Grass,.50,.11,1.06,0,.14,.01,Contact::Rooted,true},{Role::Grass,-.25,.49,1.04,0,.14,.01,Contact::Rooted,true},
    {Role::Grass,-.98,.12,.88,0,.12,.01,Contact::Rooted,false},{Role::Grass,.88,.53,.90,0,.12,.01,Contact::Rooted,false},
    {Role::Grass,.75,-.91,.76,0,.11,.01,Contact::Rooted,false},{Role::Flower,-.74,-.69,1.,0,.10,.01,Contact::Rooted,false},
    {Role::Flower,.10,.91,.92,0,.10,.01,Contact::Rooted,false},{Role::Fern,-1.18,.79,.82,0,.16,.01,Contact::Rooted,false}};
struct Choice {Assembly Group;double Weight;};
inline Choice Choose(const Site& s,double patch,double roll)
{
    const double shade=std::clamp(s.CanopyPotential*(1.-.40*s.Exposure),0.,1.);
    const std::array<Choice,5> weights={{{Assembly::FernBed,.18+.95*s.FernPotential*shade}, {Assembly::Deadfall,.08+.38*shade*s.Moisture},
        {Assembly::Regrowth,.08+.44*s.CanopyPotential*(.25+.75*s.Exposure)}, {Assembly::RockRidge,.05+.66*s.RockPotential}, {Assembly::EdgeMeadow,.07+.85*s.Exposure*(1.-.60*shade)}}};
    double total=0.;for(auto w:weights)total+=w.Weight;
    const double admit=std::clamp((.24+.63*patch)*(.49+.61*std::max({s.FernPotential,s.CanopyPotential,s.Exposure,s.RockPotential})),0.,.92);
    double pick=total*roll;for(auto w:weights){pick-=w.Weight;if(pick<=0.)return {w.Group,admit};}return {Assembly::EdgeMeadow,admit};
}
inline double Gap(Role a,Role b,Contact ca,Contact cb,double ra,double rb)
{
    if(Mature(a)||Mature(b))return (Mature(a)&&Mature(b))?std::max(4.4,ra+rb):.46+(Mature(a)?rb:ra);
    if(ca==Contact::Obstacle&&cb==Contact::Obstacle)return .85*(ra+rb);
    if(ca==Contact::Obstacle||cb==Contact::Obstacle)return .65*(ra+rb);
    return .68*(ra+rb);
}
inline bool FittedLong(const Placement& p){return p.Interaction==Contact::Obstacle&&p.HalfLengthM>0.&&p.HalfWidthM>0.;}
inline bool PhysicalConflict(const Placement& a,const Placement& b)
{
    const bool aLong=FittedLong(a),bLong=FittedLong(b);
    // Replace over-conservative disc clearance only for the actual fitted
    // axis vs a shorter object/trunk; use its measured width and length plus
    // conservative heel clearance. Long-vs-long keeps prior circle exclusion.
    if(aLong!=bLong){const auto& longArt=aLong?a:b;const auto& other=aLong?b:a;
        const double dx=other.X-longArt.X,dy=other.Y-longArt.Y;
        const double reach=std::hypot(longArt.HalfLengthM,longArt.HalfWidthM)+other.HeelRadiusM+.15;
        if(std::abs(dx)>=reach||std::abs(dy)>=reach)return false;
        const double co=std::cos(longArt.FootprintYaw),si=std::sin(longArt.FootprintYaw);
        const double along=std::max(0.,std::abs(dx*co+dy*si)-longArt.HalfLengthM),across=std::max(0.,std::abs(-dx*si+dy*co)-longArt.HalfWidthM);
        const double clearance=other.HeelRadiusM+(Mature(other.Kind)?.15:.10);
        return along*along+across*across<clearance*clearance;
    }
    if(aLong&&bLong&&(a.Group==Assembly::Bedrock||b.Group==Assembly::Bedrock))
    {
        // Separating-axis test on conservative fitted world XY rectangles.
        // Additional small clearance avoids overlapping physical scan owners.
        const double dx=b.X-a.X,dy=b.Y-a.Y;
        const double reach=std::hypot(a.HalfLengthM,a.HalfWidthM)+std::hypot(b.HalfLengthM,b.HalfWidthM)+.10;
        if(std::abs(dx)>reach||std::abs(dy)>reach)return false;
        for(double axis:{a.FootprintYaw,a.FootprintYaw+Pi*.5,b.FootprintYaw,b.FootprintYaw+Pi*.5}){
            const double ra=a.HalfLengthM*std::abs(std::cos(axis-a.FootprintYaw))+a.HalfWidthM*std::abs(std::sin(axis-a.FootprintYaw));
            const double rb=b.HalfLengthM*std::abs(std::cos(axis-b.FootprintYaw))+b.HalfWidthM*std::abs(std::sin(axis-b.FootprintYaw));
            if(std::abs(dx*std::cos(axis)+dy*std::sin(axis))>=ra+rb+.10)return false;
        }
        return true;
    }
    const double gap=Gap(a.Kind,b.Kind,a.Interaction,b.Interaction,a.HeelRadiusM,b.HeelRadiusM);
    const double dx=a.X-b.X,dy=a.Y-b.Y;
    return std::abs(dx)<gap&&std::abs(dy)<gap&&dx*dx+dy*dy<gap*gap;
}
inline bool Owns(const Placement& a,int tx,int ty)
{return int(std::floor(a.X/TileM))==tx&&int(std::floor(a.Y/TileM))==ty;}
inline constexpr unsigned GroundVariantBudget=24;
inline bool SelectGroundVisual(Placement& p,const Site& h,const CrownMetrics& m,std::uint64_t seed)
{
    if(!m.GroundArtTrial||!m.GroundArtVariations||(p.Kind!=Role::Grass&&p.Kind!=Role::Flower)||
       p.Interaction!=Contact::Rooted||h.Wet||h.Channel||h.WaterDepthM>.001||!Safe(h,.46,2.))return false;
    const bool grass=p.Kind==Role::Grass;
    // Distinct physical habitat: meadow light grass, moist bright leafy
    // flowers. Preserve existing species/gameplay class via original role.
    if(grass?h.Exposure<.14:(h.Moisture<.32||h.Exposure>.90))return false;
    const double patch=Region(p.X,p.Y,5.4,seed,0xadce701ull);
    const double probability=grass?.12+.25*patch:.16+.26*patch;
    if(Unit(p.Id^seed^0xadce702ull)>probability)return false;
    const auto* old=m.Scan(p.Kind,p.Variant);if(!old)return false;
    const double oldScale=p.TargetLengthM>0.?std::min(2.,p.TargetLengthM/std::max({old->WidthM,old->DepthM,old->HeightM})):p.Scale;
    const double wx=old->WidthM*oldScale,wy=old->DepthM*oldScale,hz=old->HeightM*oldScale;
    const Role role=grass?Role::GroundTuft:Role::GroundCelandine;
    double best=std::numeric_limits<double>::infinity(),factor=0.;unsigned variant=0;
    for(unsigned v=0;v<Variants(role);++v){
        const auto* d=m.Scan(role,v);if(!d)continue;
        // Match the old physical visual envelope at existing orientation;
        // never enlarge horizontal footprint or plant top beyond 4%,
        // nor shrink any axis below 58%. Uniform near-native scale only.
        const double maxScale=std::min({1.18,wx/d->WidthM,wy/d->DepthM,1.04*hz/d->HeightM});
        const double minScale=std::max({.82,.58*wx/d->WidthM,.58*wy/d->DepthM,.58*hz/d->HeightM});
        if(maxScale<minScale)continue;
        const double f=std::clamp(std::cbrt(wx*wy*hz/(d->WidthM*d->DepthM*d->HeightM)),minScale,maxScale);
        const double score=std::abs(std::log(f*d->WidthM/wx))+std::abs(std::log(f*d->DepthM/wy))+
            std::abs(std::log(f*d->HeightM/hz))+.13*Unit(p.Id^Mix(v)^0xadce703ull);
        if(score<best){best=score;factor=f;variant=v;}
    }
    if(!std::isfinite(best))return false;
    p.OriginalVisualRole=p.Kind;p.OriginalVisualVariant=p.Variant;p.OriginalVisualScale=oldScale;
    p.Kind=role;p.Variant=variant;p.Scale=factor;p.TargetLengthM=0.;
    return true;
}
inline constexpr unsigned MossColonyTileBudget=24,MossColonyMembers=12;
inline MossNiche MossShelter(Role k)
{
    if(Mature(k)||Young(k)||k==Role::Root||k==Role::ScanRoot||k==Role::Stump)return MossNiche::RootEdge;
    if(k==Role::Deadwood||k==Role::ScanDeadfall)return MossNiche::DeadfallEdge;
    if(k==Role::Moss||k==Role::Stone||k==Role::Cliff)return MossNiche::RockEdge;
    return MossNiche::None;
}
inline bool MossMicroHabitat(const Site& h)
{
    // Dry soil immediately above a real damp bank or sheltered parent;
    // no inundated/channel surfaces, sunbaked slopes or invented roots.
    return Safe(h,.36,.35)&&!h.Wet&&h.WaterDepthM<=.001&&h.Moisture>=.59&&
        h.Exposure<=.68&&h.CanopyPotential>=.23&&h.RockPotential<=.72;
}
template<class Sampler> bool MossMicroSupport(const Placement& p,const ScanDimensions& d,const Site& h,const Sampler& sample)
{
    // Measured source bounding heel footprint, tilted to actual surface.
    // Native instance seating separately traces actual world collision.
    const double co=std::cos(p.Yaw),si=std::sin(p.Yaw),dot=co*h.NormalX+si*h.NormalY;
    const double ax=co-dot*h.NormalX,ay=si-dot*h.NormalY,az=-dot*h.NormalZ;
    const double len=std::sqrt(ax*ax+ay*ay+az*az);if(len<1.e-8)return false;
    const double ux=ax/len,uy=ay/len,uz=az/len;
    const double vx=h.NormalY*uz-h.NormalZ*uy,vy=h.NormalZ*ux-h.NormalX*uz,vz=h.NormalX*uy-h.NormalY*ux;
    for(double a:{-1.,1.})for(double b:{-1.,1.}){
        const double xx=a*.5*d.WidthM*p.Scale,yy=b*.5*d.DepthM*p.Scale;
        const auto q=sample(p.X+ux*xx+vx*yy,p.Y+uy*xx+vy*yy);
        if(!MossMicroHabitat(q)||std::abs(q.HeightM-(h.HeightM+uz*xx+vz*yy))>.007)return false;
    }
    return true;
}
template<class Sampler,class Clear> void AppendMossColonies(TilePlan& plan,std::uint64_t seed,const Sampler& sample,const Clear& clear,
    const CrownMetrics& metrics,const std::vector<Placement>& crowns)
{
    if(!metrics.CC0Production||!metrics.MossColonies)return;
    struct Center {double X,Y,Priority;std::uint64_t Id,Parent;MossNiche Niche;};
    const double minX=plan.X*TileM,maxX=minX+TileM,minY=plan.Y*TileM,maxY=minY+TileM;
    constexpr double Step=1.4,Margin=1.0;
    std::vector<Center> centers;
    for(int j=int(std::floor(minY/Step));j<=int(std::floor(maxY/Step));++j)
    for(int i=int(std::floor(minX/Step));i<=int(std::floor(maxX/Step));++i)
    {
        const auto k=Key(i,j,seed,0xb4c0101ull);
        const double x=(i+.5)*Step+.48*(Unit(k^1ull)-.5),y=(j+.5)*Step+.48*(Unit(k^2ull)-.5);
        if(x<minX+Margin||x>maxX-Margin||y<minY+Margin||y>maxY-Margin)continue;
        const auto h=sample(x,y);if(!MossMicroHabitat(h))continue;
        const double patch=Region(x,y,3.6,seed,0xb4c0102ull);
        if(patch<.47||Unit(k^3ull)>.18+.48*patch)continue;
        MossNiche niche=MossNiche::None;std::uint64_t parent=0;
        double closest=1.1;
        // Only already accepted physical local art or actual mature halo
        // can provide a sheltered parent; no fake wood or rock support.
        const auto CheckMossShelter=[&](const Placement& p){
            const auto kind=MossShelter(p.Kind);if(kind==MossNiche::None)return;
            const double dst=std::hypot(x-p.X,y-p.Y);
            if(dst>p.HeelRadiusM+1.5)return;
            Placement probe;probe.Kind=Role::LivingMoss;probe.Interaction=Contact::Rooted;probe.X=x;probe.Y=y;probe.HeelRadiusM=.09;
            if(PhysicalConflict(probe,p))return;
            const double edge=FittedLong(p)?std::max(0.,dst-std::max(p.HalfLengthM,p.HalfWidthM)):std::max(0.,dst-p.HeelRadiusM);
            if(edge<closest){closest=edge;niche=kind;parent=p.Id;}
        };
        for(const auto& p:plan.Items)CheckMossShelter(p);
        for(const auto& p:crowns)CheckMossShelter(p);
        if(niche==MossNiche::None){
            // Moist bank shelves without nearby wood can host small
            // discontinuous colonies, never the water or open dry ground.
            if(h.DrainageDistanceM>5.5||h.Moisture<.72||h.Exposure>.56)continue;
            niche=MossNiche::Bank;
        }
        centers.push_back({x,y,h.Moisture+.25*patch+.18*(1.-h.Exposure)+.10*(parent!=0),k,parent,niche});
    }
    std::sort(centers.begin(),centers.end(),[](const Center& a,const Center& b){return a.Priority!=b.Priority?a.Priority>b.Priority:a.Id<b.Id;});
    // Actual moss scan plants are 1-4 cm, not a large carpet mesh.
    // A few clustered members make their scale read naturally near feet.
    // Reserve old art before new moss; no replacement or capacity increase.
    unsigned colonies=0;
    for(const auto& c:centers)
    {
        if(colonies>=3||plan.MossColonyAccepted>=MossColonyTileBudget||plan.Items.size()>=TileBudget)break;
        unsigned members=0;
        for(unsigned n=0;n<MossColonyMembers;++n)
        {
            const auto key=Mix(c.Id^Mix(0xb4c0103ull+n));
            const double angle=2.*Pi*Unit(key^1ull),radius=.075*std::sqrt(Unit(key^2ull));
            const double x=c.X+radius*std::cos(angle),y=c.Y+radius*std::sin(angle);
            const auto h=sample(x,y);if(!MossMicroHabitat(h))continue;
            const unsigned variant=unsigned(key%Variants(Role::LivingMoss));const auto* d=metrics.Scan(Role::LivingMoss,variant);if(!d)continue;
            const double scale=.89+.23*Unit(key^3ull),heel=.5*std::hypot(d->WidthM,d->DepthM)*scale;
            if(heel>.022||d->HeightM*scale>.045)continue; // never inflate a single sprig
            Placement p{Mix(key^0xb4c0104ull),Mix(c.Id^0xb4c0105ull),Assembly::CC0Visual,Role::LivingMoss,variant,x,y,h.HeightM-.001,
                h.NormalX,h.NormalY,h.NormalZ,2.*Pi*Unit(key^4ull),scale,0.,heel,.001,Contact::Rooted,c.Parent};
            p.MossColony=c.Niche;
            ++plan.MossColonyRequested;
            bool blocked=!clear(p)||!MossMicroSupport(p,*d,h,sample)||!Owns(p,plan.X,plan.Y);
            for(const auto& prior:plan.Items){
                if(PhysicalConflict(p,prior)){blocked=true;break;}
                if(prior.Kind==Role::LivingMoss&&std::hypot(p.X-prior.X,p.Y-prior.Y)<p.HeelRadiusM+prior.HeelRadiusM){blocked=true;break;}
            }
            for(const auto& prior:crowns)if(PhysicalConflict(p,prior)){blocked=true;break;}
            if(blocked||plan.MossColonyAccepted>=MossColonyTileBudget||plan.Items.size()>=TileBudget){++plan.MossColonyRejected;continue;}
            plan.Items.push_back(p);++plan.MossColonyAccepted;++members;
        }
        if(members)++colonies;
    }
    // Preserve generic CC0 accounting, separately log exact extra niche IDs.
    plan.CC0Requested+=plan.MossColonyRequested;
    plan.CC0BudgetRejected+=plan.MossColonyRejected;
}
inline unsigned GroundLightBand(double light){return light<.28?0u:light<.65?1u:2u;}
inline double GroundLightAt(double x,double y,const Site& habitat,const CrownMetrics& metrics,
    const std::vector<Placement>& mature,const std::vector<Placement>& midstory)
{
    Ecology::GroundCrownLight light;
    const auto Accumulate=[&](const Placement& p){
        const auto* dims=metrics.Scan(p.Kind,p.Variant);if(!dims)return;
        const double opacity=p.Kind==Role::Spruce?.87:(p.Kind==Role::Aspen||p.Kind==Role::OakCohort||p.Kind==Role::Yoshino)?.70:Young(p.Kind)?.48:.20;
        light.Add(x-p.X,y-p.Y,dims->WidthM*p.Scale,dims->DepthM*p.Scale,p.Yaw,opacity);
    };
    for(const auto& p:mature)Accumulate(p);
    for(const auto& p:midstory)Accumulate(p);
    return light.Estimate(habitat.CanopyPotential);
}
inline constexpr double GroundMassStepM=1.05;
inline double MassHabitat(const Site& s,double patch,double local,bool layered=false)
{
    // Regionally continuous colonies, broken by natural exposure/rock or dry
    // areas. A low broad field controls bed size; fine detail controls edges.
    const double shade=s.CanopyPotential*(1.-.45*s.Exposure);
    const double fertility=std::clamp(.24+.50*s.Moisture+.22*s.FernPotential+.20*shade-.20*s.RockPotential,0.,1.);
    const double edge=std::clamp((patch-.19+.24*(fertility-.5))/.45,0.,1.);
    if(layered){
        const double forest=Smooth(std::clamp((s.CanopyPotential-.18)/.54,0.,1.));
        const double sheltered=forest*(1.-.68*s.RockPotential);
        // Retain genuine open soil, but connect moist forest colonies across tile edges.
        return std::clamp((.20+.70*Smooth(edge)+.16*sheltered)*(.55+.45*fertility)*(.86+.14*local),0.,.97);
    }
    return std::clamp((.10+.88*Smooth(edge))*(.48+.52*fertility)*(.78+.22*local),0.,.95);
}
inline Placement MassPlant(std::uint64_t key,std::uint64_t parent,double x,double y,const Site& h,double local,const CrownMetrics* metrics,Role Selected=Role::Count,double Light=-1.)
{
    const double shade=h.CanopyPotential*(1.-.45*h.Exposure);
    const bool layered=metrics&&metrics->SpatialLayers;
    const double fern=layered?std::clamp(.08+.31*h.FernPotential+.13*h.Moisture+.14*shade-.20*h.Exposure+.28*(local-.5),.10,.62):std::clamp(.18+.49*h.FernPotential+.33*h.Moisture+.20*shade-.22*h.Exposure,.08,.84);
    const double choose=Unit(key^0x5a21ull);
    // The existing Moss palette is actually large moss-covered geology,
    // never a living moss plant. Reserve those scans for authored parent
    // assemblies with explicit stone extents; no moss-rock mass scatter.
    const Role role=Selected!=Role::Count?Selected:(choose<fern?Role::Fern:(choose>.90&&h.Exposure>.55?Role::Flower:Role::Grass));
    const bool interior=Light>=0.&&role==Role::Grass?(.45*local+.55*Light>.53&&Unit(key^0x8b63ull)>.19):(local>.48&&Unit(key^0x8b63ull)>.24);
    unsigned variant=Variant(role,key,interior);
    // Authored scans remain uniformly scaled; tiny variants stay tiny and
    // larger native fronds can overlap optically while heel spacing remains safe.
    const double size=Unit(key^0x7b1ull);
    const double target=role==Role::Fern?(layered?(interior?1.16+.39*size:.58+.33*size):(interior?1.0+.42*size:.54+.29*size)):role==Role::Grass?(interior?.60+.35*size:.32+.23*size):.26+.16*size;
    // Within the appropriate authored large/small family, favour variants
    // closest to the physical target at native size. Unlike a silhouette
    // substitution, all eligible parents remain in the weighted choice.
    if(metrics&&(role==Role::Fern||role==Role::Grass))
    {
        std::array<double,17> weights{};double sum=0.;
        for(unsigned v=0;v<Variants(role);++v)
        {
            const bool large=role==Role::Fern?(v==1||v==2):(v<3||(v>=8&&v<=10));
            const auto* dims=metrics->Scan(role,v);if(large!=interior||!dims)continue;
            // Native source readback: six tiny grass variants are only a few
            // centimetres wide. Keep them for authored micro-fringes rather
            // than spending the mass-layer budget on almost empty instances.
            if(role==Role::Grass&&std::max(dims->WidthM,dims->DepthM)<.10)continue;
            const double ratio=std::log(std::max({dims->WidthM,dims->DepthM,dims->HeightM})/target);
            weights[v]=.18+1./(.24+ratio*ratio*3.);
            // Sunlit colonies favour actual measured broader grass tufts,
            // not just the tallest narrow sprig. Dark fringe retains real
            // shorter variants and the same native uniform scale bounds.
            if(Light>=0.&&role==Role::Grass){
                const double broad=std::clamp(std::sqrt(dims->WidthM*dims->DepthM)/.30,0.,1.);
                weights[v]*=.50+.50*(1.-Light)+Light*broad;
            }
            sum+=weights[v];
        }
        if(sum>0.){double choice=Unit(key^0x886b1ull)*sum;for(unsigned v=0;v<Variants(role);++v){choice-=weights[v];if(weights[v]>0.&&choice<=0.){variant=v;break;}}}
    }
    const auto* d=metrics?metrics->Scan(role,variant):nullptr;
    const double maxDim=d?std::max({d->WidthM,d->DepthM,d->HeightM}):target;
    const double naturalScale=std::clamp(target/maxDim,.76,1.65);
    const double footprint=d?.5*std::hypot(d->WidthM,d->DepthM)*naturalScale:.5*target;
    const double heel=role==Role::Fern?.12:.09;
    // Keep roots at physically queried heights; extra low vegetation has no
    // blocking collider. Conservative heel plus edge gap protects wet channels.
    return {Mix(key^0x629eull),parent,Assembly::GroundMass,role,variant,x,y,h.HeightM-.01,h.NormalX,h.NormalY,h.NormalZ,
        2.*Pi*Unit(key^0x1cd3ull),naturalScale,0.,std::max(heel,.25*footprint),.01,Rooted(role)?Contact::Rooted:Contact::None};
}
// A moderate rocky forest slope can carry patchy rooted tufts around actual
// small soil benches. Sheer outcrop, uniformly steep faces, channels and
// barren rock remain genuine open habitat. No terrain/physics changes.
template<class Sampler> bool StableSlopePocket(const Site& h,double x,double y,const Sampler& sample)
{
    if(!Safe(h,.76,1.8)||h.Slope<=.57||h.Wet||h.WaterDepthM>.001||h.RockPotential>.78||h.Moisture<.14)return false;
    unsigned Benches=0;
    constexpr double R=.36;
    for(unsigned n=0;n<8;++n){
        const double a=2.*Pi*double(n)/8.,dx=R*std::cos(a),dy=R*std::sin(a);
        const Site q=sample(x+dx,y+dy);
        if(!Safe(q,.84,1.65)||q.Wet||q.WaterDepthM>.001||q.RockPotential>.84)return false;
        const double plane=h.HeightM-(h.NormalX*dx+h.NormalY*dy)/h.NormalZ;
        if(std::abs(q.HeightM-plane)>.12)return false;
        if(q.Slope<=.64&&q.RockPotential<=.75)++Benches;
    }
    return Benches>=3;
}
inline bool SlopePocketPlant(Placement& out,std::uint64_t key,std::uint64_t parent,double x,double y,const Site& h,double patch,const CrownMetrics& metrics)
{
    if(!std::isfinite(patch)||patch<0.||patch>1.)return false;
    // Low hardy grasses on exposed soil; ferns only where actual moisture
    // and shelter justify them, not on sun-baked rock. Use measured native
    // source bounds and restrained uniform scale; no fabricated species.
    const bool fern=h.Moisture>=.40&&h.Exposure<.72&&h.FernPotential>.20&&Unit(key^0x1c45ull)<.55;
    const Role role=fern?Role::Fern:Role::Grass;
    const double target=.30+.30*Unit(key^0x1c46ull);
    unsigned selected=0;double best=1.e9;const ScanDimensions* chosen=nullptr;
    for(unsigned v=0;v<Variants(role);++v){
        const auto* d=metrics.Scan(role,v);if(!d)continue;
        const double width=std::max(d->WidthM,d->DepthM),span=std::max(width,d->HeightM);
        if(width<.16||span>1.25)continue;
        const double score=std::abs(std::log(span/target))+.1*Unit(key^Mix(v+0x1c47ull));
        if(score<best){best=score;chosen=d;selected=v;}
    }
    if(!chosen)return false;
    const double scale=std::clamp(target/std::max({chosen->WidthM,chosen->DepthM,chosen->HeightM}),.86,1.14);
    const double heel=std::max(.05,.16*std::hypot(chosen->WidthM,chosen->DepthM)*scale);
    out={Mix(key^0x1c48ull),parent,Assembly::GroundMass,role,selected,x,y,h.HeightM-.01,h.NormalX,h.NormalY,h.NormalZ,
        2.*Pi*Unit(key^0x1c49ull),scale,0.,heel,.01,Contact::Rooted};
    out.SlopePocket=true;out.HabitatPriority=.2+.35*h.Moisture+.2*patch;
    return true;
}
struct GroundCoverage
{
    unsigned Dry=0,Rooted=0,Any=0,Overlap=0,Unknown=0;
    double RootedFraction()const{return Dry?double(Rooted)/Dry:0.;}
    double AnyFraction()const{return Dry?double(Any)/Dry:0.;}
};
// Project the actual uniformly-scaled source mesh bounding ellipse. This is
// a geometric occupation envelope, not blade opacity or photographic cover.
// Region halo items should be included for edge-complete measurement.
template<class Sampler> GroundCoverage MeasureGroundCoverage(double minX,double minY,double extent,const std::vector<Placement>& items,const CrownMetrics& metrics,const Sampler& sample,double resolution=.5)
{
    GroundCoverage out;
    struct Footprint{double X,Y,RX,RY,Ux,Uy,Vx,Vy,InvDet;bool Rooted;};std::vector<Footprint> marks;
    for(const auto& p:items)
    {
        if(Mature(p.Kind)||Young(p.Kind))continue;
        const auto* d=metrics.Scan(p.Kind,p.Variant);if(!d){++out.Unknown;continue;}
        const double scale=p.TargetLengthM>0.?std::min(2.,p.TargetLengthM/std::max({d->WidthM,d->DepthM,d->HeightM})):p.Scale;
        const double rx=.5*d->WidthM*scale,ry=.5*d->DepthM*scale;
        if(p.X+std::max(rx,ry)<minX||p.X-std::max(rx,ry)>minX+extent||p.Y+std::max(rx,ry)<minY||p.Y-std::max(rx,ry)>minY+extent)continue;
        // Exact horizontal projection of the tangent ellipse given the same
        // Z-normal/X-heading convention as native MakeFromZX; elevation
        // and foliage opacity are deliberately not part of this metric.
        const double co=std::cos(p.Yaw),si=std::sin(p.Yaw),dot=co*p.NX+si*p.NY;
        const double ax=co-dot*p.NX,ay=si-dot*p.NY,az=-dot*p.NZ;
        const double length=std::sqrt(ax*ax+ay*ay+az*az);if(length<=1.e-8){++out.Unknown;continue;}
        const double ux=ax/length,uy=ay/length,uz=az/length;
        const double vx=p.NY*uz-p.NZ*uy,vy=p.NZ*ux-p.NX*uz;
        const double det=ux*vy-uy*vx;if(det<=1.e-8){++out.Unknown;continue;}
        marks.push_back({p.X,p.Y,rx,ry,ux,uy,vx,vy,1./det,Rooted(p.Kind)});
    }
    for(double y=minY+.5*resolution;y<minY+extent;y+=resolution)for(double x=minX+.5*resolution;x<minX+extent;x+=resolution)
    {
        const Site s=sample(x,y);if(!s.Valid||s.Wet||s.Channel||s.WaterDepthM>.001)continue;++out.Dry;
        bool root=false;unsigned hits=0;
        for(const auto& m:marks){const double dx=x-m.X,dy=y-m.Y;if(std::abs(dx)>std::max(m.RX,m.RY)||std::abs(dy)>std::max(m.RX,m.RY))continue;
            const double u=(dx*m.Vy-dy*m.Vx)*m.InvDet/m.RX,v=(dy*m.Ux-dx*m.Uy)*m.InvDet/m.RY;
            if(u*u+v*v<=1.){++hits;root|=m.Rooted;}}
        out.Rooted+=unsigned(root);out.Any+=unsigned(hits>0);out.Overlap+=unsigned(hits>1);
    }
    return out;
}
// Deterministic budget admission for optional nonblocking mass, after all
// canonical and ecological parent/companion placements reserve their slots.
// Demand-proportional 4x4-m strata preserve patch density ratios and avoid
// depriving a whole side of a signed tile to arbitrary global ID ordering.
inline std::vector<Placement> AdmitGroundMass(std::uint64_t seed,int tx,int ty,std::vector<Placement> requested,std::size_t capacity)
{
    if(capacity>=requested.size())return requested;
    if(!capacity)return {};
    struct Bucket {std::vector<Placement> Items;std::size_t Quota=0,Remainder=0;std::uint64_t Tie=0;};
    std::array<Bucket,16> buckets;
    const std::size_t total=requested.size();
    for(auto& p:requested){
        const unsigned x=unsigned(std::clamp(int(std::floor((p.X-tx*TileM)/4.)),0,3));
        const unsigned y=unsigned(std::clamp(int(std::floor((p.Y-ty*TileM)/4.)),0,3));
        buckets[y*4+x].Items.push_back(std::move(p));
    }
    std::array<unsigned,16> order{};std::size_t assigned=0;
    for(unsigned i=0;i<buckets.size();++i){auto& b=buckets[i];order[i]=i;
        const std::size_t demand=capacity*b.Items.size();b.Quota=demand/total;b.Remainder=demand%total;
        b.Tie=Key(tx*4+int(i%4),ty*4+int(i/4),seed,0x86cdaull);assigned+=b.Quota;
    }
    std::sort(order.begin(),order.end(),[&](unsigned a,unsigned b){return buckets[a].Remainder!=buckets[b].Remainder?buckets[a].Remainder>buckets[b].Remainder:buckets[a].Tie<buckets[b].Tie;});
    for(unsigned i:order)if(assigned<capacity&&buckets[i].Quota<buckets[i].Items.size()){++buckets[i].Quota;++assigned;}
    std::vector<Placement> accepted;accepted.reserve(capacity);
    for(auto& b:buckets){
        std::sort(b.Items.begin(),b.Items.end(),[](const Placement&a,const Placement&c){return a.HabitatPriority!=c.HabitatPriority?a.HabitatPriority>c.HabitatPriority:a.Id<c.Id;});
        for(std::size_t j=0;j<b.Quota;++j)accepted.push_back(std::move(b.Items[j]));
    }
    return accepted;
}
// Draw rocks only from the exact measured scan set. The geological role
// controls scale/burial, never substitutes a plant for a boulder.
inline bool GeologicalRock(Role k){return k==Role::Cliff||k==Role::Stone||k==Role::Moss;}
template<class Sampler>
bool MakeRock(Placement& p,const Sampler& sample,const Site& h,const CrownMetrics& metrics,Role role,unsigned variant,std::uint64_t id,std::uint64_t group,double x,double y,double yaw,double target,Assembly assembly,double minBurial,double maxBurial,double gap,Contact contact,double maxGrade=.65,double minCenterNormal=.78,double minSupportNormal=.76)
{
    const auto* d=metrics.Scan(role,variant);
    if(!d||!GeologicalRock(role)||!Safe(h,maxGrade,gap)||h.Wet||h.WaterDepthM>.001)return false;
    const double scale=std::min(2.,target/std::max({d->WidthM,d->DepthM,d->HeightM}));
    const auto fit=Ecology::FitEmbeddedRock(sample,h,x,y,yaw,*d,scale,minBurial,maxBurial,gap,minCenterNormal,minSupportNormal);
    if(!fit.Valid)return false;
    // Only very low, deeply embedded chips are collision-free. Larger rocks
    // must retain the native obstacle/collider owner.
    if(contact==Contact::None&&fit.ExposedM>.12)return false;
    p={id,group,assembly,role,variant,x,y,h.HeightM-fit.EmbedM,h.NormalX,h.NormalY,h.NormalZ,yaw,1.,target,
        std::hypot(fit.HalfLengthM,fit.HalfWidthM),fit.EmbedM,contact};
    p.HalfLengthM=fit.HalfLengthM;p.HalfWidthM=fit.HalfWidthM;p.FootprintYaw=fit.Axis;
    return true;
}
// Append an independent dense, close-up grass stratum only on open habitat.
// Existing rooted ferns, massive trees, physical IDs and ordinary tile cap are never changed.
template<class Sampler,class Clear> void AppendGrassSward(TilePlan& Plan,std::uint64_t Seed,const Sampler& sample,const Clear& clear,const CrownMetrics& Metrics,const std::vector<Placement>& Crowns,const std::vector<Placement>& Midstory)
{
    const unsigned Tier=Metrics.GrassSwardTier;const unsigned Cap=Ecology::GrassSwardCap(Tier);
    const bool V8=Metrics.HanamiSpringHabitatV8;
    if(!Cap||(!Metrics.CanopyGroundResponse&&!V8)||!Metrics.CC0Production||Metrics.GroundArtTrial)return;
    Plan.GrassSwardTier=Tier;
    const double MinX=Plan.X*TileM,MinY=Plan.Y*TileM,MaxX=MinX+TileM,MaxY=MinY+TileM;
    const auto Patch=[&](double X,double Y){const double WX=2.*(Region(X,Y,13.,Seed,0xcad821ull)-.5),WY=2.*(Region(X,Y,13.,Seed,0xcad822ull)-.5);return .76*Region(X+WX,Y+WY,6.,Seed,0xcad823ull)+.24*Region(X,Y,2.4,Seed,0xcad824ull);};
    const auto LightAt=[&](double X,double Y,const Site& H){return GroundLightAt(X,Y,H,Metrics,Crowns,Midstory);};
    const auto Habitat=[&](const Site& H,double L,double R){return Ecology::GrassSwardHabitat(H,L,R)&&(!V8||HanamiSpringHabitat::Meadow(H,L));};
    std::vector<Placement> Parents;for(const auto& P:Plan.Items)if(P.Kind==Role::Grass&&P.Group==Assembly::GroundMass&&P.GroundCanopyLight>=.60)Parents.push_back(P);
    if(Parents.empty())return;
    const auto NearParent=[&](double X,double Y)->const Placement*{const Placement* Best=nullptr;double Dist=1.45;for(const auto& P:Parents){const double D=std::hypot(P.X-X,P.Y-Y);if(D<Dist||(D==Dist&&Best&&P.Id<Best->Id)){Best=&P;Dist=D;}}return Best;};
    // Independently measure patch area from sampled physical terrain, not a count or the tile's full 256 m2.
    constexpr double AreaStep=.5;
    for(double Y=MinY+.25;Y<MaxY;Y+=AreaStep)for(double X=MinX+.25;X<MaxX;X+=AreaStep){const Site H=sample(X,Y);if(NearParent(X,Y)&&Habitat(H,LightAt(X,Y,H),Patch(X,Y)))Plan.GrassSwardAreaM2+=AreaStep*AreaStep;}
    double Mean=0.;unsigned ValidSources=0;for(unsigned V=0;V<3;++V){const auto* D=Metrics.Scan(Role::Grass,V);if(!D)continue;Mean+=Ecology::GrassEnvelope(D->WidthM,D->DepthM,V8?1.:1.40);++ValidSources;}
    if(!ValidSources)return;Mean/=ValidSources;
    Plan.GrassSwardTarget=Ecology::GrassSwardTarget(Tier,Plan.GrassSwardAreaM2,Mean);
    if(!Plan.GrassSwardTarget)return;
    // Signed world-grid candidates jittered in coherent patches, with existing grass-root parent.
    // Broad measured variants are never enlarged beyond the existing 1.65 uniform-scale limit.
    struct FCandidate{Placement Item;double Rank,Envelope;};std::vector<FCandidate> Candidates;
    constexpr double Step=.36;
    for(int J=int(std::floor(MinY/Step));J<=int(std::floor(MaxY/Step));++J)for(int I=int(std::floor(MinX/Step));I<=int(std::floor(MaxX/Step));++I){
        const auto K=Key(I,J,Seed,0xcad825ull);const double X=(I+.5)*Step+.16*(Unit(K^1ull)-.5),Y=(J+.5)*Step+.16*(Unit(K^2ull)-.5);
        if(X<MinX+.20||X>=MaxX-.20||Y<MinY+.20||Y>=MaxY-.20)continue;
        const auto* Parent=NearParent(X,Y);if(!Parent)continue;const Site H=sample(X,Y);const double L=LightAt(X,Y,H),R=Patch(X,Y);
        if(!Habitat(H,L,R)||!Safe(H,.40,1.4))continue;
        unsigned V=unsigned(K%3);const auto* D=Metrics.Scan(Role::Grass,V);if(!D)continue;
        const double Scale=V8?HanamiSpringHabitat::GrassScale(Unit(K^3ull)):1.16+.44*Unit(K^3ull),Radius=.09;
        Placement P{Mix(K^0xcad826ull),Parent->Id,Assembly::GrassSward,Role::Grass,V,X,Y,H.HeightM-.01,H.NormalX,H.NormalY,H.NormalZ,2.*Pi*Unit(K^4ull),Scale,0.,Radius,.01,Contact::Rooted};
        P.ParentId=Parent->Id;P.GrassSwardLight=L;
        bool Fits=clear(P);for(unsigned A=0;A<8&&Fits;++A){const double Theta=2.*Pi*A/8.,DX=Radius*std::cos(Theta),DY=Radius*std::sin(Theta);const auto Q=sample(X+DX,Y+DY);const double Plane=H.HeightM-(H.NormalX*DX+H.NormalY*DY)/H.NormalZ;if(!Habitat(Q,L,R)||std::abs(Q.HeightM-Plane)>.035)Fits=false;}
        for(const auto& Old:Crowns)if(PhysicalConflict(P,Old)){Fits=false;break;}
        for(const auto& Old:Midstory)if(PhysicalConflict(P,Old)){Fits=false;break;}
        for(const auto& Old:Plan.Items){if(PhysicalConflict(P,Old)){Fits=false;break;}if(Old.Kind==Role::Fern){const auto* FD=Metrics.Scan(Old.Kind,Old.Variant);if(FD&&std::hypot(X-Old.X,Y-Old.Y)<.40*std::max(FD->WidthM,FD->DepthM)*Old.Scale){Fits=false;break;}}}
        if(Fits)Candidates.push_back({P,.58*R+.26*L+.16*Unit(K^5ull),Ecology::GrassEnvelope(D->WidthM,D->DepthM,Scale)});
    }
    Plan.GrassSwardRequested=unsigned(Candidates.size());
    std::sort(Candidates.begin(),Candidates.end(),[](const FCandidate& A,const FCandidate& B){return A.Rank!=B.Rank?A.Rank>B.Rank:A.Item.Id<B.Item.Id;});
    std::vector<std::pair<std::uint64_t,unsigned>> ClusterCount;
    for(const auto& C:Candidates){if(Plan.GrassSwardAccepted>=Plan.GrassSwardTarget)break;auto Existing=std::find_if(ClusterCount.begin(),ClusterCount.end(),[&](const auto& P){return P.first==C.Item.ParentId;});
        if(Existing!=ClusterCount.end()&&Existing->second>=(V8?HanamiSpringHabitat::PerGrassParent:12u))continue;
        bool Blocked=false;for(const auto& Old:Plan.Items){if(Old.Id==C.Item.Id||PhysicalConflict(C.Item,Old)){Blocked=true;break;}}if(Blocked)continue;
        Plan.Items.push_back(C.Item);++Plan.GrassSwardAccepted;Plan.GrassSwardEnvelopeM2+=C.Envelope;
        if(Existing==ClusterCount.end())ClusterCount.emplace_back(C.Item.ParentId,1);else ++Existing->second;
    }
    Plan.GrassSwardParents=unsigned(ClusterCount.size());
}
// Separate V9 proposal; V8 sward path is not appended. Source dimensions
// and scales are unchanged; local patches are sampled and filled rather
// than distributing isolated children over every eligible tile.
template<class Sampler,class Clear> void AppendHanamiMeadowV9Phase(TilePlan& Plan,std::uint64_t Seed,const Sampler& sample,const Clear& clear,const CrownMetrics& Metrics,const std::vector<Placement>& Crowns,const std::vector<Placement>& Midstory,bool HabitatField)
{
    namespace M=HanamiMeadowV9;namespace Ecotone=HanamiMeadowEcotone;
    if(!Metrics.HanamiMeadowV9||!Metrics.HanamiSpringHabitatV8||!Metrics.CC0Production||Metrics.GroundArtTrial||Metrics.GrassSwardTier!=3)return;
    Plan.GrassSwardTier=3;
    if(HabitatField&&Plan.GrassSwardAccepted>=M::RootCap)return;
    const double MinX=Plan.X*TileM,MinY=Plan.Y*TileM;
    const auto Patch=[&](double X,double Y){const double WX=2.*(Region(X,Y,13.,Seed,0xcad821ull)-.5),WY=2.*(Region(X,Y,13.,Seed,0xcad822ull)-.5);return .76*Region(X+WX,Y+WY,6.,Seed,0xcad823ull)+.24*Region(X,Y,2.4,Seed,0xcad824ull);};
    const auto Light=[&](double X,double Y,const Site& H){return GroundLightAt(X,Y,H,Metrics,Crowns,Midstory);};
    const auto Eligible=[&](double X,double Y,const Site& H){return HabitatField?Ecotone::OpenOpportunity(H,Light(X,Y,H),Patch(X,Y))>=Ecotone::OpenMinimumOpportunity:M::Eligible(H,Light(X,Y,H),Patch(X,Y));};
    std::vector<Placement> Parents;for(const auto& P:Plan.Items)if(P.Kind==Role::Grass&&P.Group==Assembly::GroundMass&&P.GroundCanopyLight>=.60)Parents.push_back(P);
    if(Parents.empty())return;
    const auto Parent=[&](double X,double Y)->const Placement*{const Placement* Best=nullptr;double Dist=HabitatField?Ecotone::ParentReachM:M::ParentReachM;for(const auto& P:Parents){const double D=std::hypot(P.X-X,P.Y-Y);if(D<Dist||(D==Dist&&Best&&P.Id<Best->Id)){Best=&P;Dist=D;}}return Best;};
    double Mean=0.;unsigned Sources=0;for(unsigned V=0;V<3;++V)if(const auto* D=Metrics.Scan(Role::Grass,V)){Mean+=Ecology::GrassEnvelope(D->WidthM,D->DepthM,1.);++Sources;}if(!Sources)return;Mean/=Sources;
    struct FPatch{int I,J;double X,Y,Rank;std::uint64_t Id;};std::vector<FPatch> Patches;
    const int N=int(TileM/M::PatchM);
    for(int J=0;J<N;++J)for(int I=0;I<N;++I){
        const double X=MinX+I*M::PatchM,Y=MinY+J*M::PatchM,CX=X+1.,CY=Y+1.;
        const Site H=sample(CX,CY);const auto Id=Key(Plan.X*N+I,Plan.Y*N+J,Seed,0x48414e395041ull);
        // Baseline micro-patches own their full footprint. Additive pass uses
        // only previously unoccupied signed cells; no relocation or refill.
        if(HabitatField&&std::any_of(Plan.Items.begin(),Plan.Items.end(),[&](const Placement& P){return P.Group==Assembly::GrassSward&&P.X>=X&&P.X<X+M::PatchM&&P.Y>=Y&&P.Y<Y+M::PatchM;}))continue;
        if(HabitatField){double Sum=0.,Best=0.;unsigned Count=0;
            for(double DY=.25;DY<2.;DY+=.5)for(double DX=.25;DX<2.;DX+=.5){const double PX=X+DX,PY=Y+DY;const Site Q=sample(PX,PY);const double W=Ecotone::OpenOpportunity(Q,Light(PX,PY,Q),Patch(PX,PY));if(W<Ecotone::OpenMinimumOpportunity||!Parent(PX,PY))continue;Sum+=W;Best=std::max(Best,W);++Count;}
            if(Count>=8)Patches.push_back({I,J,X,Y,Ecotone::CellRank(Sum,Best,Count,Unit(Id)),Id});
        }else if(Parent(CX,CY)&&Eligible(CX,CY,H))Patches.push_back({I,J,X,Y,.72*Patch(CX,CY)+.20*Light(CX,CY,H)+.08*Unit(Id),Id});
    }
    std::sort(Patches.begin(),Patches.end(),[](const auto& A,const auto& B){return A.Rank!=B.Rank?A.Rank>B.Rank:A.Id<B.Id;});
    std::vector<std::uint64_t> UsedParents;
    if(HabitatField)for(const auto& P:Plan.Items)if(P.Group==Assembly::GrassSward&&std::find(UsedParents.begin(),UsedParents.end(),P.ParentId)==UsedParents.end())UsedParents.push_back(P.ParentId);
    for(const auto& Cell:Patches){
        if((!HabitatField&&Plan.HanamiV9Patches>=M::PatchCap)||Plan.GrassSwardAccepted>=M::RootCap||(HabitatField&&(Plan.HanamiV9AdditivePatches>=Ecotone::AdditivePatchCap||Plan.HanamiV9AdditiveRoots>=Ecotone::AdditiveRootCap)))break;
        double Area=0.;constexpr double AreaStep=.25;
        for(double DY=.125;DY<M::PatchM;DY+=AreaStep)for(double DX=.125;DX<M::PatchM;DX+=AreaStep){const double X=Cell.X+DX,Y=Cell.Y+DY;const Site H=sample(X,Y);if(Parent(X,Y)&&Eligible(X,Y,H))Area+=AreaStep*AreaStep;}
        const unsigned Target=M::Requested(Area,Mean);if(!Target)continue;
        struct FCandidate{Placement Item;double Rank,Envelope;};std::vector<FCandidate> Candidates;
        // Patch-local staggered lattice: signed patch identity is independent
        // of resident ordering, and roots keep original 9cm clearance.
        const bool Irregular=Metrics.HanamiMeadowIrregular;
        namespace Noise=HanamiMeadowIrregular;
        const unsigned ProposalCap=Irregular?Noise::CandidateCap:81u;
        for(unsigned N0=0;N0<ProposalCap;++N0){
            const unsigned I=N0%9u,J=N0/9u;
            const auto K=Mix(Cell.Id^Mix(N0^(Irregular?0x48414e39524e44ull:0x48414e39524full)));
            const auto Q0=Irregular?Noise::Candidate(N0,Unit(Cell.Id^0x4a23ull),Unit(Cell.Id^0x4a24ull),Unit(K^1ull),Unit(K^2ull)):Noise::Point{.12+I*M::CandidatePitchM+.025*(Unit(K^1ull)-.5),.12+J*M::CandidatePitchM+.025*(Unit(K^2ull)-.5)};
            const double X=Irregular?Cell.X+Q0.X:Cell.X+.12+I*M::CandidatePitchM+.025*(Unit(K^1ull)-.5),Y=Irregular?Cell.Y+Q0.Y:Cell.Y+.12+J*M::CandidatePitchM+.025*(Unit(K^2ull)-.5);
            if(X<Cell.X+.10||X>Cell.X+M::PatchM-.10||Y<Cell.Y+.10||Y>Cell.Y+M::PatchM-.10)continue;
            const auto* P0=Parent(X,Y);if(!P0)continue;
            const Site H=sample(X,Y);const double L=Light(X,Y,H);if(!Eligible(X,Y,H)||!Safe(H,.40,1.4))continue;
            const unsigned V=unsigned(K%3);const auto* D=Metrics.Scan(Role::Grass,V);if(!D)continue;
            const double Scale=HanamiSpringHabitat::GrassScale(Unit(K^3ull)),Radius=M::RootRadiusM;
            Placement P{Mix(K^0x48414e395345ull),P0->Id,Assembly::GrassSward,Role::Grass,V,X,Y,H.HeightM-.01,H.NormalX,H.NormalY,H.NormalZ,2.*Pi*Unit(K^4ull),Scale,0.,Radius,.01,Contact::Rooted};
            P.ParentId=P0->Id;P.GrassSwardLight=L;
            bool Fits=clear(P);for(unsigned A=0;A<8&&Fits;++A){const double Theta=2.*Pi*A/8.,DX=Radius*std::cos(Theta),DY=Radius*std::sin(Theta);const auto Q=sample(X+DX,Y+DY);const double Plane=H.HeightM-(H.NormalX*DX+H.NormalY*DY)/H.NormalZ;if(!(HabitatField?Ecotone::OpenOpportunity(Q,Light(X+DX,Y+DY,Q),Patch(X+DX,Y+DY))>=Ecotone::OpenMinimumOpportunity:M::Eligible(Q,L,Patch(X+DX,Y+DY)))||std::abs(Q.HeightM-Plane)>.035)Fits=false;}
            for(const auto& Old:Crowns)if(PhysicalConflict(P,Old)){Fits=false;break;}
            for(const auto& Old:Midstory)if(PhysicalConflict(P,Old)){Fits=false;break;}
            for(const auto& Old:Plan.Items){if(Old.Id==P.Id||PhysicalConflict(P,Old)||(HabitatField&&Old.Group==Assembly::GrassSward&&!Noise::Separated(P.X,P.Y,Old.X,Old.Y))){Fits=false;break;}if(Old.Kind==Role::Fern){const auto* FD=Metrics.Scan(Old.Kind,Old.Variant);if(FD&&std::hypot(X-Old.X,Y-Old.Y)<.40*std::max(FD->WidthM,FD->DepthM)*Old.Scale){Fits=false;break;}}}
            if(Fits)Candidates.push_back({P,HabitatField?.90*Ecotone::OpenOpportunity(H,L,Patch(X,Y))+.10*Unit(K^5ull):.65*Patch(X,Y)+.25*L+.10*Unit(K^5ull),Ecology::GrassEnvelope(D->WidthM,D->DepthM,Scale)});
        }
        Plan.GrassSwardRequested+=unsigned(Candidates.size());
        std::sort(Candidates.begin(),Candidates.end(),[](const auto& A,const auto& B){return A.Rank!=B.Rank?A.Rank>B.Rank:A.Item.Id<B.Item.Id;});
        std::vector<FCandidate> Accepted;double Sum=0.;
        for(const auto& C:Candidates){
            if(Accepted.size()>=M::PerPatchCap||Plan.GrassSwardAccepted+Accepted.size()>=M::RootCap||(HabitatField&&Plan.HanamiV9AdditiveRoots+Accepted.size()>=Ecotone::AdditiveRootCap)||Sum>=Area*M::FootprintGoal)break;
            bool Blocked=false;for(const auto& Prior:Accepted)if(Prior.Item.Id==C.Item.Id||PhysicalConflict(C.Item,Prior.Item)||(Irregular&&!Noise::Separated(C.Item.X,C.Item.Y,Prior.Item.X,Prior.Item.Y))){Blocked=true;break;}if(Blocked)continue;
            Accepted.push_back(C);Sum+=C.Envelope;
        }
        // One optional original C tall accent is substituted into a new V9
        // child slot only. Its wider measured footprint replaces the other
        // prospective children in that envelope; no already committed root is
        // removed, no additional stable ID or stock is created.
        if(!HabitatField&&Metrics.HanamiThe8CResearch&&Accepted.size()>=12){
            namespace C=HanamiMeadowCResearch;
            for(std::size_t I=0;I<Accepted.size();++I){
                const auto Old=Accepted[I];auto P=Old.Item;const Site H=sample(P.X,P.Y);
                if(P.GrassSwardLight<.72||P.X<Cell.X+.62||P.X>Cell.X+M::PatchM-.62||P.Y<Cell.Y+.62||P.Y>Cell.Y+M::PatchM-.62||!C::Fits(H,P.X,P.Y,P.Yaw,sample))continue;
                P.Scale=1.;P.EmbedM=C::EmbedM;P.Z=H.HeightM-C::EmbedM;P.HeelRadiusM=C::ReserveM;P.The8CResearch=true;
                const auto Near=[&](const Placement& Other){return std::hypot(P.X-Other.X,P.Y-Other.Y)<C::ReserveM+Other.HeelRadiusM||PhysicalConflict(P,Other);};
                if(!clear(P)||std::any_of(Plan.Items.begin(),Plan.Items.end(),Near)||std::any_of(Crowns.begin(),Crowns.end(),Near)||std::any_of(Midstory.begin(),Midstory.end(),Near))continue;
                std::vector<FCandidate> Reduced;double NewSum=0.;
                for(std::size_t J=0;J<Accepted.size();++J)if(J!=I&&!Near(Accepted[J].Item)){Reduced.push_back(Accepted[J]);NewSum+=Accepted[J].Envelope;}
                const double Env=Ecology::GrassEnvelope(C::WidthM,C::DepthM,1.);
                if(Reduced.size()+1<12||NewSum+Env<Area*.30)continue;
                Reduced.push_back({P,Old.Rank,Env});Accepted=std::move(Reduced);Sum=NewSum+Env;break;
            }
        }
        // No isolated dots: accept a coherent physical patch only when at
        // least 12 roots and a meaningful lower envelope proxy are achieved.
        if(Accepted.size()<12||Sum<Area*.30)continue;
        ++Plan.HanamiV9Patches;Plan.GrassSwardAreaM2+=Area;
        if(HabitatField){++Plan.HanamiV9AdditivePatches;Plan.HanamiV9AdditiveRoots+=unsigned(Accepted.size());Plan.HanamiV9AdditiveAreaM2+=Area;}
        if(Sum>=Area*M::FootprintGoal)++Plan.HanamiV9ReachedEnvelopeGoal;
        Plan.GrassSwardTarget+=Target;
        for(const auto& C:Accepted){Plan.Items.push_back(C.Item);if(C.Item.The8CResearch)++Plan.HanamiV9CResearch;++Plan.GrassSwardAccepted;Plan.GrassSwardEnvelopeM2+=C.Envelope;if(std::find(UsedParents.begin(),UsedParents.end(),C.Item.ParentId)==UsedParents.end())UsedParents.push_back(C.Item.ParentId);}
    }
    Plan.GrassSwardTarget=std::min(M::RootCap,Plan.GrassSwardTarget);Plan.GrassSwardParents=unsigned(UsedParents.size());
}
// First run exactly the existing V9 planner; the candidate is only an
// appended suffix under the same global root cap and a separate patch cap. No existing item
// (including baseline grass, shrub, fern, flower, moss or litter) is touched.
template<class Sampler,class Clear> void AppendHanamiMeadowV9(TilePlan& Plan,std::uint64_t Seed,const Sampler& sample,const Clear& clear,const CrownMetrics& Metrics,const std::vector<Placement>& Crowns,const std::vector<Placement>& Midstory)
{
    AppendHanamiMeadowV9Phase(Plan,Seed,sample,clear,Metrics,Crowns,Midstory,false);
    Plan.HanamiV9BaselineRoots=Plan.GrassSwardAccepted;
}
// Separate higher-density field pilot. Runs after all canonical art, uses
// exact source triangle/projection cost and global deterministic lattice.
// 3x3 signed tiles near authored meadow only; never changes the prior roots.
template<class Sampler,class Clear> void AppendHanamiBroadField(TilePlan& Plan,std::uint64_t Seed,const Sampler& sample,const Clear& clear,const CrownMetrics& Metrics,const std::vector<Placement>& Crowns,const std::vector<Placement>& Midstory)
{
    namespace B=HanamiBroadField;namespace E=HanamiMeadowEcotone;
    if(!Metrics.HanamiBroadField||!Metrics.HanamiMeadowEcotone||!Metrics.HanamiMeadowIrregular||!Metrics.HanamiMeadowV9||!Metrics.CC0Production||!B::PilotTile(Plan.X,Plan.Y,Metrics.HanamiBroadFieldX,Metrics.HanamiBroadFieldY))return;
    const double MinX=Plan.X*TileM,MinY=Plan.Y*TileM;
    const auto Habitat=[&](double X,double Y,const Site& H){const double L=GroundLightAt(X,Y,H,Metrics,Crowns,Midstory);return E::OpenOpportunity(H,L,Region(X,Y,7.,Seed,0xbfa001ull));};
    std::vector<Placement> Parents;for(const auto& P:Plan.Items)if(P.Kind==Role::Grass&&P.Group==Assembly::GroundMass&&P.GroundCanopyLight>=.60)Parents.push_back(P);
    if(Parents.empty())return;
    const auto Parent=[&](double X,double Y)->const Placement*{const Placement* Best=nullptr;double R=E::ParentReachM;for(const auto& P:Parents){const double D=std::hypot(P.X-X,P.Y-Y);if(D<R||(D==R&&Best&&P.Id<Best->Id)){Best=&P;R=D;}}return Best;};
    struct Cell{int X,Y;double Rank,Area;std::uint64_t Id;};std::vector<Cell> Cells;
    constexpr int N=4;for(int J=0;J<N;++J)for(int I=0;I<N;++I){
        double Rank=0.,Area=0.;for(double DY=.25;DY<B::PatchM;DY+=.5)for(double DX=.25;DX<B::PatchM;DX+=.5){
            const double X=MinX+I*B::PatchM+DX,Y=MinY+J*B::PatchM+DY;const auto H=sample(X,Y);const double Q=Habitat(X,Y,H);
            if(Q>=E::OpenMinimumOpportunity&&Parent(X,Y)){Rank+=Q;Area+=.25;}
        }
        if(Area>=8.)Cells.push_back({I,J,Rank/64.,Area,Key(Plan.X*N+I,Plan.Y*N+J,Seed,0xbfa002ull)});
    }
    std::sort(Cells.begin(),Cells.end(),[](const Cell& A,const Cell& C){return A.Rank!=C.Rank?A.Rank>C.Rank:A.Id<C.Id;});
    // Canonical obstacle/fern/grass list never changes; field candidates use
    // global 20cm lattice (±.008m jitter gives ≥.184m adjacent root separation).
    // Thus new-new root conflicts require no quadratic scan; existing geometry
    // still passes the original exact physical conflict and eight-point seat.
    const auto Old=Plan.Items;
    std::vector<Cell> Selected;
    while(!Cells.empty()&&Plan.HanamiFieldPatches<B::PatchCap&&Plan.HanamiFieldRoots<B::RootCap){
        // Prefer adjacent 4m beds after the best core, without filling
        // intervening unqualified cells or spreading isolated dots.
        auto Pick=Cells.begin();if(!Selected.empty()){
            const auto Adjacent=[&](const Cell& C){return std::any_of(Selected.begin(),Selected.end(),[&](const Cell& S){return std::abs(S.X-C.X)+std::abs(S.Y-C.Y)==1;});};
            Pick=std::find_if(Cells.begin(),Cells.end(),Adjacent);if(Pick==Cells.end())break;
        }
        if(Pick==Cells.end())break;const Cell C=*Pick;Cells.erase(Pick);
        std::vector<Placement> Pending;unsigned Near=0,Tall=0;double Projection=0.;
        struct Slot{int I,J;double Rank;};std::vector<Slot> Slots;Slots.reserve(400);
        for(int J=0;J<20;++J)for(int I=0;I<20;++I){
            const double X=MinX+C.X*B::PatchM+.10+I*B::PitchM,Y=MinY+C.Y*B::PatchM+.10+J*B::PitchM;
            const double Edge=std::min({.10+I*B::PitchM,B::PatchM-(.10+I*B::PitchM),.10+J*B::PitchM,B::PatchM-(.10+J*B::PitchM)});
            const double Growth=Region(X,Y,3.7,Seed,0xbfa004ull);
            // A coherent field boundary, not rectangular plugs. Thin the
            // outer 55cm using the same continuous world growth field.
            if(Edge<.55&&Growth<.65*(1.-Edge/.55))continue;
            Slots.push_back({I,J,.75*Growth+.25*Region(X,Y,1.4,Seed,0xbfa005ull)});
        }
        std::sort(Slots.begin(),Slots.end(),[](const Slot& A,const Slot& Z){return A.Rank!=Z.Rank?A.Rank>Z.Rank:A.J!=Z.J?A.J<Z.J:A.I<Z.I;});
        for(const auto& SlotRow:Slots){
            const int I=SlotRow.I,J=SlotRow.J;if(Plan.HanamiFieldRoots+Pending.size()>=B::RootCap)continue;
            const auto K=Mix(C.Id^Mix(unsigned(J*20+I)));const auto& Src=B::Choose(Unit(K^1ull),Unit(K^2ull));
            if(!B::Budget(Plan.HanamiFieldNearTriangles+Near,Plan.HanamiFieldTallTriangles+Tall,Src))continue;
            const auto* D=Metrics.Scan(Role::Grass,Src.Variant);if(!D||std::abs(D->WidthM-Src.WidthM)>.01||std::abs(D->DepthM-Src.DepthM)>.01||std::abs(D->HeightM-Src.HeightM)>.01)continue;
            const double X=MinX+C.X*B::PatchM+.10+I*B::PitchM+.016*(Unit(K^3ull)-.5),Y=MinY+C.Y*B::PatchM+.10+J*B::PitchM+.016*(Unit(K^4ull)-.5);
            // Keep a full .20m signed tile boundary margin even if an ordinary
            // grass root in a neighboring tile lies right at its own edge.
            if(X<MinX+.20||X>MinX+TileM-.20||Y<MinY+.20||Y>MinY+TileM-.20)continue;
            const auto H=sample(X,Y);const auto* P0=Parent(X,Y);if(!P0||!Safe(H,.40,1.4)||Habitat(X,Y,H)<E::OpenMinimumOpportunity)continue;
            Placement P{Mix(K^0xbfa003ull),C.Id,Assembly::GrassField,Role::Grass,Src.Variant,X,Y,H.HeightM-.01,H.NormalX,H.NormalY,H.NormalZ,2.*Pi*Unit(K^5ull),1.,0.,B::HeelM,.01,Contact::Rooted};
            P.ParentId=P0->Id;P.GrassSwardLight=GroundLightAt(X,Y,H,Metrics,Crowns,Midstory);
            bool Fits=clear(P);for(unsigned A=0;A<8&&Fits;++A){const double Theta=2.*Pi*A/8.,OX=B::HeelM*std::cos(Theta),OY=B::HeelM*std::sin(Theta);const auto Q=sample(X+OX,Y+OY);const double Plane=H.HeightM-(H.NormalX*OX+H.NormalY*OY)/H.NormalZ;Fits=Habitat(X+OX,Y+OY,Q)>=E::OpenMinimumOpportunity&&std::abs(Q.HeightM-Plane)<=.035;}
            for(const auto& Q:Crowns)if(PhysicalConflict(P,Q)){Fits=false;break;}
            for(const auto& Q:Midstory)if(PhysicalConflict(P,Q)){Fits=false;break;}
            for(const auto& Q:Old){
                if(P.Id==Q.Id||PhysicalConflict(P,Q)||(Q.Kind==Role::Grass&&std::hypot(P.X-Q.X,P.Y-Q.Y)<B::MinSeparationM)){Fits=false;break;}
                if(Q.Kind==Role::Fern){const auto* FD=Metrics.Scan(Q.Kind,Q.Variant);if(FD&&std::hypot(P.X-Q.X,P.Y-Q.Y)<.40*std::max(FD->WidthM,FD->DepthM)*Q.Scale){Fits=false;break;}}
            }
            if(!Fits)continue;Pending.push_back(P);(Src.Tall?Tall:Near)+=Src.Triangles;Projection+=Src.ProjectionM2;
        }
        if(Pending.size()<B::PerPatchMinimum||Projection<C.Area*B::MinProjectionRatio)continue;
        Selected.push_back(C);++Plan.HanamiFieldPatches;Plan.HanamiFieldRoots+=unsigned(Pending.size());Plan.HanamiFieldNearTriangles+=Near;Plan.HanamiFieldTallTriangles+=Tall;Plan.HanamiFieldEligibleM2+=C.Area;Plan.HanamiFieldSourceProjectionM2+=Projection;
        Plan.Items.insert(Plan.Items.end(),Pending.begin(),Pending.end());
    }
}

// Fill genuinely available ordinary capacity only AFTER every canonical
// plant, sward, meadow, shrub, rock and parent owner finished. Do not reroll
// or replace an existing root. Candidate is globally signed, native scale,
// source triangle-accounted, and has its own independently measured guilds.
template<class Sampler,class Clear> void AppendHabitatGuildRecovery(TilePlan& Plan,std::uint64_t Seed,const Sampler& sample,const Clear& clear,const CrownMetrics& Metrics,const std::vector<Placement>& Crowns,const std::vector<Placement>& Midstory){
    namespace G=HanamiGroundGuildRecovery;
    if(!Metrics.HanamiGroundGuildRecovery||!Metrics.CC0Production||!Metrics.HanamiSpringHabitatV8||!Metrics.Valid()||Plan.Items.size()<Plan.GrassSwardAccepted+Plan.HanamiFieldRoots)return;
    const auto Ordinary=Plan.Items.size()-Plan.GrassSwardAccepted-Plan.HanamiFieldRoots;if(Ordinary>=TileBudget)return;
    const unsigned Limit=std::min<unsigned>(G::RootCap,unsigned(TileBudget-Ordinary));
    struct Choice{Placement Root;unsigned Guild;double Score;};std::vector<Choice> Choices;
    const double X0=Plan.X*TileM,Y0=Plan.Y*TileM;
    for(int J=int(std::floor(Y0/G::GridM));J<=int(std::ceil((Y0+TileM)/G::GridM));++J)for(int I=int(std::floor(X0/G::GridM));I<=int(std::ceil((X0+TileM)/G::GridM));++I){
        const auto K=Key(I,J,Seed,UINT64_C(0x75d34f09a6e5));const double X=(I+.5)*G::GridM+.45*(Unit(K^1ull)-.5),Y=(J+.5)*G::GridM+.45*(Unit(K^2ull)-.5);
        if(X<X0+G::SeamM||Y<Y0+G::SeamM||X>X0+TileM-G::SeamM||Y>Y0+TileM-G::SeamM)continue;
        const auto H=sample(X,Y);if(!Safe(H,.48,1.4)||H.Wet||H.WaterDepthM>.001)continue;
        const double Light=GroundLightAt(X,Y,H,Metrics,Crowns,Midstory),Patch=Region(X,Y,7.6,Seed,0x75d341ull),Local=Region(X,Y,2.7,Seed,0x75d342ull);
        const auto Guild=G::Respond(H,Light,Patch,Local);const double Mass=Guild.Grass+Guild.Fern+Guild.Shrub;if(Mass<=0.)continue;++Plan.HabitatRecoveryEligible;
        // Role probability incorporates actual named map capacity exactly once;
        // the final explicit raw clearance below is not a second BiomeAdmits roll.
        const double Roll=Unit(K^3ull);if(Roll>=std::min(.92,Mass))continue;const double Pick=Unit(K^4ull)*Mass;
        const unsigned Family=Pick<Guild.Grass?0u:Pick<Guild.Grass+Guild.Fern?1u:2u;
        const Role Kind=Family==0?Role::Grass:Family==1?Role::Fern:Role::ShrubMiddle;
        // Known low-cost mid/tall real grass and small native fern shapes.
        // No tiny dot variants, no arbitrary scaling. Shrub is a separate
        // intermediate-height living role, never a disguised grass clump.
        unsigned V=0;if(Family==0){constexpr unsigned ChoicesV[]={3,3,8,9,10,0,1};V=ChoicesV[K%7u];}else if(Family==1)V=(K&1u)?0u:3u;else V=unsigned(K%4u);
        const auto* Size=Metrics.Scan(Kind,V);const unsigned Cost=Metrics.HabitatRecoveryLod0[unsigned(Kind)][V];
        if(!Size||!Cost||Cost>G::TriangleCap||Size->HeightM>(Family==2?1.40:Family==1?.45:.35))continue;
        const double Radius=Family==2?.33*std::max(Size->WidthM,Size->DepthM):Family==1?.24*std::max(Size->WidthM,Size->DepthM):.09;
        if(Radius>G::SeamM||X-X0<Radius+G::MinRootGapM||X0+TileM-X<Radius+G::MinRootGapM||Y-Y0<Radius+G::MinRootGapM||Y0+TileM-Y<Radius+G::MinRootGapM)continue;
        Placement P{Mix(K^0x75d343ull),Key(int(std::floor(X/4.)),int(std::floor(Y/4.)),Seed,0x75d344ull),Assembly::GroundMass,Kind,V,X,Y,H.HeightM-.01,H.NormalX,H.NormalY,H.NormalZ,2.*Pi*Unit(K^5ull),1.,0.,Radius,.01,Contact::Rooted};
        P.GroundCanopyLight=Light;P.HabitatRecoveryTriangles=Cost;P.HabitatPriority=Mass;
        bool Fits=clear(P);for(unsigned N=0;N<8&&Fits;++N){const double A=2.*Pi*N/8.,DX=Radius*std::cos(A),DY=Radius*std::sin(A);const auto Q=sample(X+DX,Y+DY);const double Z=H.HeightM-(H.NormalX*DX+H.NormalY*DY)/H.NormalZ;Fits=Safe(Q,.48,1.4)&&!Q.Wet&&Q.WaterDepthM<=.001&&std::abs(Q.HeightM-Z)<=.035;}
        const auto ClearPlant=[&](const Placement& Q){if(P.Id==Q.Id||PhysicalConflict(P,Q))return false;if(Rooted(Q.Kind)&&std::hypot(P.X-Q.X,P.Y-Q.Y)<std::max(G::MinRootGapM,.72*(P.HeelRadiusM+Q.HeelRadiusM)))return false;return true;};
        if(Fits)for(const auto& Q:Crowns)if(!ClearPlant(Q)){Fits=false;break;}
        if(Fits)for(const auto& Q:Midstory)if(!ClearPlant(Q)){Fits=false;break;}
        if(Fits)for(const auto& Q:Plan.Items)if(!ClearPlant(Q)){Fits=false;break;}
        if(Fits)Choices.push_back({P,Family,Mass+.12*Unit(K^6ull)});
    }
    std::sort(Choices.begin(),Choices.end(),[](const Choice& A,const Choice& B){return A.Score!=B.Score?A.Score>B.Score:A.Root.Id<B.Root.Id;});
    constexpr unsigned Caps[]={G::GrassCap,G::FernCap,G::ShrubCap};const auto Start=Plan.Items.size();
    for(const auto& C:Choices){if(Plan.HabitatRecoveryRoots>=Limit)break;const auto& P=C.Root;if(Plan.HabitatRecoveryGuilds[C.Guild]>=Caps[C.Guild]||P.HabitatRecoveryTriangles>G::TriangleCap-Plan.HabitatRecoveryTriangles)continue;
        bool Blocked=false;for(std::size_t I=Start;I<Plan.Items.size();++I){const auto& Q=Plan.Items[I];if(P.Id==Q.Id||PhysicalConflict(P,Q)||std::hypot(P.X-Q.X,P.Y-Q.Y)<std::max(G::MinRootGapM,.72*(P.HeelRadiusM+Q.HeelRadiusM))){Blocked=true;break;}}
        if(!Blocked){Plan.Items.push_back(P);++Plan.HabitatRecoveryRoots;++Plan.HabitatRecoveryGuilds[C.Guild];Plan.HabitatRecoveryTriangles+=P.HabitatRecoveryTriangles;}
    }
}
// Optional private area-driven supplement. Existing guild recovery remains byte-identical.
template<class Sampler,class Clear> void AppendLushGuild(TilePlan& Plan,std::uint64_t Seed,const Sampler& sample,const Clear& clear,const CrownMetrics& Metrics,const std::vector<Placement>& Crowns,const std::vector<Placement>& Midstory){
    namespace L=HanamiLushGuild;
    if(!Metrics.HanamiLushGuild||!Metrics.HanamiGroundGuildRecovery||!Metrics.CC0Production||!Metrics.HanamiSpringHabitatV8||Plan.Items.size()<Plan.GrassSwardAccepted+Plan.HanamiFieldRoots)return;
    Plan.HabitatLush=true;const auto Ordinary=Plan.Items.size()-Plan.GrassSwardAccepted-Plan.HanamiFieldRoots;if(Ordinary>=TileBudget)return;
    const unsigned Limit=std::min<unsigned>(L::ExtraRoots,unsigned(TileBudget-Ordinary));const double X0=Plan.X*TileM,Y0=Plan.Y*TileM;L::Mask Mask;
    const auto Habitat=[&](double X,double Y,const Site& H){return L::Respond(H,GroundLightAt(X,Y,H,Metrics,Crowns,Midstory),Region(X,Y,7.6,Seed,0x1a5634ull));};
    // Coarse physical eligibility, quarter-metre projected occupancy. No optical-pixel claim.
    for(unsigned J=0;J<16;++J)for(unsigned I=0;I<16;++I){const double X=X0+I+.5,Y=Y0+J+.5;const auto H=sample(X,Y);const auto W=Habitat(X,Y,H);if(!Safe(H,.48,0.)||W.Grass+W.Fern+W.Shrub<.10)continue;for(unsigned DY=0;DY<4;++DY)for(unsigned DX=0;DX<4;++DX)Mask.AddEligible((J*4+DY)*L::GridN+I*4+DX);}
    const auto Footprint=[&](const Placement& P,const ScanDimensions& D){const double Scale=P.TargetLengthM>0.?std::min(2.,P.TargetLengthM/std::max({D.WidthM,D.DepthM,D.HeightM})):P.Scale;return std::array<double,2>{.35*D.WidthM*Scale,.35*D.DepthM*Scale};};
    for(const auto& P:Plan.Items)if(Rooted(P.Kind)){const auto* D=Metrics.Scan(P.Kind,P.Variant);if(D){const auto F=Footprint(P,*D);Mask.Mark(P.X-X0,P.Y-Y0,F[0],F[1],P.Yaw);}}
    Plan.HabitatLushEligibleCells=Mask.Count;Plan.HabitatLushBeforeCells=Plan.HabitatLushAfterCells=Mask.Cover;if(Mask.Cover>=Mask.Goal())return;
    struct Choice{Placement Item;unsigned Guild;double XRadius,YRadius,Score;};std::vector<Choice> Choices;Choices.reserve(512);
    // 0.72m signed lattice, independent deterministic ecological cell jitter.
    for(int J=int(std::floor(Y0/.72));J<=int(std::ceil((Y0+TileM)/.72));++J)for(int I=int(std::floor(X0/.72));I<=int(std::ceil((X0+TileM)/.72));++I){
        const auto K=Key(I,J,Seed,0x1a563412ull);const double X=(I+.5)*.72+.39*(Unit(K^1ull)-.5),Y=(J+.5)*.72+.39*(Unit(K^2ull)-.5);
        if(X<X0+.65||Y<Y0+.65||X>X0+TileM-.65||Y>Y0+TileM-.65)continue;
        const auto H=sample(X,Y);if(!Safe(H,.48,0.)||H.Wet||H.WaterDepthM>.001)continue;const auto W=Habitat(X,Y,H);const double Total=W.Grass+W.Fern+W.Shrub;
        if(Total<.12||Unit(K^3ull)>std::min(.92,.28+Total))continue;const double Pick=Unit(K^4ull)*Total;const unsigned Guild=Pick<W.Grass?0u:Pick<W.Grass+W.Fern?1u:2u;
        const Role Kind=Guild==0?Role::Grass:Guild==1?Role::Fern:Role::ShrubMiddle;unsigned V=0;
        if(Guild==0){constexpr unsigned Forms[]={0,0,1,2,3,8,9,10};V=Forms[K%8u];}else if(Guild==1)V=unsigned(K%4u);else V=unsigned(K%4u);
        const auto* D=Metrics.Scan(Kind,V);const unsigned Cost=Metrics.HabitatRecoveryLod0[unsigned(Kind)][V];if(!D||!Cost||Cost>L::ExtraTriangles)continue;
        const double Radius=std::max(.08,.18*std::hypot(D->WidthM,D->DepthM));if(Radius>.65)continue;Placement P{Mix(K^0x1a56344ull),Key(I/4,J/4,Seed,0x1a56345ull),Assembly::GroundMass,Kind,V,X,Y,H.HeightM-.01,H.NormalX,H.NormalY,H.NormalZ,2.*Pi*Unit(K^5ull),1.,0.,Radius,.01,Contact::Rooted};P.GroundCanopyLight=GroundLightAt(X,Y,H,Metrics,Crowns,Midstory);P.HabitatRecoveryTriangles=Cost;P.HabitatLushRoot=true;P.HabitatPriority=Total;
        const auto F=Footprint(P,*D);const unsigned Gain=Mask.Gain(X-X0,Y-Y0,F[0],F[1],P.Yaw);if(!Gain)continue;
        Choices.push_back({P,Guild,F[0],F[1],double(Gain)*(1.+Total)+Unit(K^6ull)*.01});
    }
    std::sort(Choices.begin(),Choices.end(),[](const Choice& A,const Choice& B){return A.Score!=B.Score?A.Score>B.Score:A.Item.Id<B.Item.Id;});
    std::array<unsigned,3> Added{};constexpr unsigned Caps[]={72,48,12};
    for(const auto& C:Choices){if(Plan.HabitatLushRoots>=Limit||Mask.Cover>=Mask.Goal())break;const auto& P=C.Item;if(Added[C.Guild]>=Caps[C.Guild]||P.HabitatRecoveryTriangles>L::ExtraTriangles-Plan.HabitatLushTriangles||!Mask.Gain(P.X-X0,P.Y-Y0,C.XRadius,C.YRadius,P.Yaw))continue;
        bool Fits=clear(P);const auto H=sample(P.X,P.Y);for(unsigned N=0;N<8&&Fits;++N){const double A=2.*Pi*N/8.,DX=P.HeelRadiusM*std::cos(A),DY=P.HeelRadiusM*std::sin(A);const auto Q=sample(P.X+DX,P.Y+DY);const double Z=H.HeightM-(H.NormalX*DX+H.NormalY*DY)/H.NormalZ;Fits=Safe(Q,.48,0.)&&!Q.Wet&&Q.WaterDepthM<=.001&&std::abs(Q.HeightM-Z)<=.035;}
        const auto ClearPlant=[&](const Placement& Q){return P.Id!=Q.Id&&!PhysicalConflict(P,Q)&&(!Rooted(Q.Kind)||std::hypot(P.X-Q.X,P.Y-Q.Y)>=std::max(.25,.72*(P.HeelRadiusM+Q.HeelRadiusM)));};
        if(Fits)for(const auto& Q:Crowns)if(!ClearPlant(Q)){Fits=false;break;}if(Fits)for(const auto& Q:Midstory)if(!ClearPlant(Q)){Fits=false;break;}if(Fits)for(const auto& Q:Plan.Items)if(!ClearPlant(Q)){Fits=false;break;}
        if(!Fits)continue;Mask.Mark(P.X-X0,P.Y-Y0,C.XRadius,C.YRadius,P.Yaw);Plan.Items.push_back(P);++Added[C.Guild];++Plan.HabitatLushRoots;Plan.HabitatLushTriangles+=P.HabitatRecoveryTriangles;++Plan.HabitatRecoveryRoots;++Plan.HabitatRecoveryGuilds[C.Guild];Plan.HabitatRecoveryTriangles+=P.HabitatRecoveryTriangles;
    }Plan.HabitatLushAfterCells=Mask.Cover;
}
// Named biome admission preserves the planner's existing physical contact,
// stable tile ownership and parent reservation. Unsupported mature hardwood/
// wetwood cannot be silently converted to available spruce/aspen resources.
inline bool BiomeAdmits(const Site& S,const Placement& P)
{
    if(!S.Biome.Active)return false;
    if(!S.Valid||S.Wet||S.Channel||S.WaterDepthM>.001)return false;
    const auto& B=S.Biome;double W=1.;
    switch(P.Kind){
    case Role::Spruce: return B.Conifer>0.;
    case Role::Aspen: return B.Pioneer>0.;
    case Role::OakCohort: return B.Hardwood>0.&&B.Age>=.45;
    case Role::Yoshino:return B.YoshinoShare>0.;
    case Role::SpruceYoung: W=B.Conifer*(.24+.76*(1.-B.Age));break;
    case Role::AspenYoung: W=B.Pioneer*(.24+.76*(1.-B.Age));break;
    case Role::AlderYoung: W=B.Wetwood*(.24+.76*(1.-B.Age));break;
    case Role::ShrubMiddle: case Role::ShrubFringe: case Role::Nettle: case Role::BeachRose: W=B.Shrub;break;
    case Role::Fern: W=B.Fern;break;
    case Role::Grass: case Role::GroundTuft: W=B.Grass;break;
    case Role::Flower: case Role::GroundCelandine: W=B.Flower>=0.?B.Flower:B.Grass;break;
    case Role::Moss: case Role::LivingMoss: W=P.Interaction==Contact::Obstacle?1.:B.Moss;break;
    case Role::Deadwood: case Role::Stump: case Role::ScanDeadfall: case Role::ScanRoot: W=B.Deadwood;break;
    case Role::GroundBranch: W=B.Litter;break;
    default: break; // geometry and real attached roots remain physical authority
    }
    return W>0.&&Unit(P.Id^0x9e238a6c4c1d3e37ull)<std::clamp(W,0.,1.);
}
// Shade-tolerant native ground community. The grass owner retains the inverse
// canopy response unchanged; this fills actual low-canopy-envelope openings
// under existing crowns with distinct fern, shrub and nettle niches.
inline constexpr unsigned ShadeUnderstoryCap=32;
inline unsigned ShadeRoleIndex(Role role){return role==Role::Fern?0u:role==Role::ShrubMiddle?1u:role==Role::ShrubFringe?2u:3u;}
// Explicit nonzero compile-time denominators preserve the exact role mapping;
// invalid role fails closed instead of relying on Variants' zero fallback.
inline unsigned ShadeNativeVariant(Role role,std::uint64_t key){
    static_assert(Variants(Role::Fern)==4&&Variants(Role::ShrubMiddle)==4&&Variants(Role::ShrubFringe)==4&&Variants(Role::Nettle)==6);
    switch(role){case Role::Fern:case Role::ShrubMiddle:case Role::ShrubFringe:return unsigned(key%4u);
        case Role::Nettle:return unsigned(key%6u);default:return 17u;}
}

inline std::array<double,4> ShadeUnderstoryWeights(const Site& h,double light,double patch){
    if(!Safe(h,.42,1.7)||h.Wet||h.WaterDepthM>.001||!std::isfinite(light+patch)||light<0.||light>1.||patch<0.||patch>1.)return {};
    const auto ease=[](double a,double b,double x){return Smooth(std::clamp((x-a)/(b-a),0.,1.));};
    const double moist=ease(.25,.68,h.Moisture),soil=(1.-ease(.26,.72,h.RockPotential))*(1.-ease(.28,.42,h.Slope));
    const double shade=(1.-ease(.48,.74,light))*ease(.20,.53,h.CanopyPotential);
    const double edge=ease(.12,.28,light)*(1.-ease(.61,.78,light));
    const double bed=ease(.30,.68,patch);const double common=moist*soil*(1.-.50*h.Exposure)*bed;
    // Ferns favour moist sheltered shade. Shrubs tolerate intermediate
    // openings; nettle needs moisture/fertility and more light than ferns.
    return {common*shade*(.38+.62*h.FernPotential),common*edge*.23,
        common*(.48*shade+.52*edge)*.22,common*edge*ease(.50,.80,h.Moisture)*.16};
}
inline double ShadeSourceEnvelopeScale(const Placement& p,const ScanDimensions& d){
    return p.TargetLengthM>0.?std::min(2.,p.TargetLengthM/std::max({d.WidthM,d.DepthM,d.HeightM})):p.Scale;
}
inline bool ShadeEnvelopeOccupied(double x,double y,const Placement& old,const CrownMetrics& metrics){
    if(old.Kind!=Role::Fern&&old.Kind!=Role::ShrubMiddle&&old.Kind!=Role::ShrubFringe&&old.Kind!=Role::Nettle)return false;
    const auto* d=metrics.Scan(old.Kind,old.Variant);if(!d)return false;
    const double scale=ShadeSourceEnvelopeScale(old,*d),co=std::cos(old.Yaw),si=std::sin(old.Yaw),dx=x-old.X,dy=y-old.Y;
    // Conservative geometric canopy-projection *proxy*, not actual leaf area.
    const double a=(co*dx+si*dy)/(.40*d->WidthM*scale),b=(-si*dx+co*dy)/(.40*d->DepthM*scale);
    return a*a+b*b<1.;
}
// Actual native low shrub and herb pockets around real canonical mature
// parents, using spare existing near stock only. No grass substitution.
inline constexpr unsigned LowForestApronCap=88,LowForestApronTriangleCap=120000;
template<class Sampler,class Clear> void AppendHanamiLowForestAprons(TilePlan& Plan,std::uint64_t Seed,const Sampler& Sample,const Clear& ClearSeat,
    const CrownMetrics& M,const std::vector<Placement>& Crowns,const std::vector<Placement>& Midstory){
    if(!M.HanamiLowForestApron||!M.CC0Production||Plan.Items.size()>=TileBudget)return;
    struct Choice{Placement Item;unsigned Cost;double Weight;};std::vector<Choice> Choices;
    const double X0=Plan.X*TileM,Y0=Plan.Y*TileM;constexpr double Pitch=.44;
    for(int J=int(std::floor(Y0/Pitch));J<=int(std::ceil((Y0+TileM)/Pitch));++J)for(int I=int(std::floor(X0/Pitch));I<=int(std::ceil((X0+TileM)/Pitch));++I){
        const auto K=Key(I,J,Seed,0x48414e414d494c41ull);
        const double X=(I+.5)*Pitch+.26*(Unit(K^1ull)-.5),Y=(J+.5)*Pitch+.26*(Unit(K^2ull)-.5);
        if(X<X0+.45||X>X0+TileM-.45||Y<Y0+.45||Y>Y0+TileM-.45)continue;
        const auto H=Sample(X,Y);if(!Safe(H,.42,1.9)||H.Wet||H.Channel||H.WaterDepthM>.001||!H.Biome.Active||H.Moisture<.34||H.Moisture>.88||H.RockPotential>.48)continue;
        const double Light=GroundLightAt(X,Y,H,M,Crowns,Midstory),Patch=Region(X,Y,4.5,Seed,0x48414c415052ull);
        if(Light<.10||Light>.62||Patch<.36||(H.Biome.HanamiFloor>.85&&Patch<.63))continue;
        const Placement* Parent=nullptr;double Closest=1.e10;
        for(const auto& C:Crowns){if(!Mature(C.Kind))continue;const auto* D=M.Scan(C.Kind,C.Variant);if(!D)continue;
            const double Dist=std::hypot(X-C.X,Y-C.Y),Outer=.5*std::max(D->WidthM,D->DepthM)*C.Scale;
            if(Dist<1.1||Dist>Outer||Dist>=Closest)continue;Closest=Dist;Parent=&C;}
        if(!Parent)continue;++Plan.LowForestApronEligible;
        const unsigned Guild=Unit(K^3ull)<.62?0u:1u;const Role Kind=Guild?Role::Nettle:Role::ShrubFringe;
        const unsigned V=unsigned(K%Variants(Kind));const auto* D=M.Scan(Kind,V);const unsigned Cost=M.LowForestApronLod0[Guild][V];
        if(!D||!Cost||Cost>LowForestApronTriangleCap||D->HeightM>.32||std::max(D->WidthM,D->DepthM)>.30)continue;
        const double Heel=std::max(.035,.25*std::hypot(D->WidthM,D->DepthM));
        Placement P{Mix(K^0x48414c4101ull),Parent->AssemblyId,Assembly::CC0Visual,Kind,V,X,Y,H.HeightM-.004,H.NormalX,H.NormalY,H.NormalZ,2.*Pi*Unit(K^4ull),1.,0.,Heel,.004,Contact::Rooted,Parent->Id};
        P.GroundCanopyLight=Light;P.HabitatPriority=Patch+H.Moisture*.2;
        bool Valid=ClearSeat(P);for(double A:{-1.,0.,1.})for(double B:{-1.,0.,1.}){const auto Q=Sample(X+A*Heel,Y+B*Heel);const double Z=H.HeightM-(H.NormalX*A+H.NormalY*B)*Heel/H.NormalZ;Valid&=Safe(Q,.42,1.9)&&!Q.Wet&&!Q.Channel&&Q.WaterDepthM<=.001&&std::abs(Q.HeightM-Z)<=.025;}
        if(Valid)Choices.push_back({P,Cost,P.HabitatPriority+.002*Unit(K^5ull)});
    }
    std::sort(Choices.begin(),Choices.end(),[](const Choice& A,const Choice& B){return A.Weight!=B.Weight?A.Weight>B.Weight:A.Item.Id<B.Item.Id;});
    for(const auto& C:Choices){if(Plan.LowForestApronIds.size()>=LowForestApronCap||Plan.Items.size()>=TileBudget)break;
        if(C.Cost>LowForestApronTriangleCap-Plan.LowForestApronTriangles)continue;const auto& P=C.Item;
        const auto Blocked=[&](const Placement& Q){return P.Id==Q.Id||PhysicalConflict(P,Q)||(Rooted(Q.Kind)&&std::hypot(P.X-Q.X,P.Y-Q.Y)<std::max(.22,P.HeelRadiusM+Q.HeelRadiusM));};
        if(std::any_of(Plan.Items.begin(),Plan.Items.end(),Blocked)||std::any_of(Crowns.begin(),Crowns.end(),Blocked)||std::any_of(Midstory.begin(),Midstory.end(),Blocked))continue;
        Plan.Items.push_back(P);Plan.LowForestApronIds.push_back(P.Id);Plan.LowForestApronTriangles+=C.Cost;++Plan.CC0Requested;
    }
}
template<class Sampler,class Clear> void AppendShadeUnderstory(TilePlan& plan,std::uint64_t seed,const Sampler& sample,const Clear& clear,
    const CrownMetrics& metrics,const std::vector<Placement>& crowns,const std::vector<Placement>& midstory){
    const bool V8=metrics.HanamiSpringHabitatV8;
    const bool Guilds=V8&&metrics.HanamiUnderstoryGuilds;
    if((!metrics.ShadeUnderstory&&!V8)||!metrics.CC0Production)return;
    struct Candidate{Placement Item;double Priority,Area;};std::vector<Candidate> proposed;
    const double x0=double(plan.X)*TileM,y0=double(plan.Y)*TileM;
    // A signed 2m colony grid feeds irregular offsets, coherent across tiles.
    // Keep natural bare microsites and explicit measured-root clearance.
    for(int j=8*plan.Y;j<8*(plan.Y+1);++j)for(int i=8*plan.X;i<8*(plan.X+1);++i){
        const auto parent=Key(i,j,seed,0x56ad210ull);
        const double cx=(double(i)+.5)*2.+.46*(Unit(parent^1ull)-.5),cy=(double(j)+.5)*2.+.46*(Unit(parent^2ull)-.5);
        const double patch=Region(cx,cy,4.8,seed,0x56ad211ull);
        for(unsigned n=0;n<5;++n){
            const auto k=Mix(parent^Mix(0x56ad212ull+n));const double angle=2.*Pi*Unit(k^3ull),distance=.32+.56*Unit(k^4ull);
            const double x=cx+distance*std::cos(angle),y=cy+distance*std::sin(angle);
            if(x<x0+.6||x>x0+TileM-.6||y<y0+.6||y>y0+TileM-.6)continue;
            const auto h=sample(x,y);const double light=GroundLightAt(x,y,h,metrics,crowns,midstory);const auto weight=ShadeUnderstoryWeights(h,light,patch);
            if(V8&&!Guilds&&!HanamiSpringHabitat::Shade(h,light))continue;
            const double total=weight[0]+weight[1]+weight[2]+weight[3];double roll=Unit(k^5ull);
            if(roll>=total)continue;
            unsigned ri=0;for(;ri<3&&roll>=weight[ri];++ri)roll-=weight[ri];
            constexpr Role roles[]={Role::Fern,Role::ShrubMiddle,Role::ShrubFringe,Role::Nettle};const Role role=roles[ri];
            if(Guilds&&!HanamiSpringHabitat::ShadeGuild(h,light,ri))continue;
            const unsigned v=ShadeNativeVariant(role,Mix(k^7ull));const auto* d=metrics.Scan(role,v);if(!d)continue;
            const double scale=V8?HanamiSpringHabitat::ShadeScale(Unit(k^11ull)):.86+.18*Unit(k^11ull),ellipse=.25*Pi*d->WidthM*d->DepthM*scale*scale;
            if(V8&&!HanamiSpringHabitat::ShadeHeightAllowed(Guilds,ri,d->HeightM,scale))continue; // same scale; medium guild has separate measured route exclusion
            const double heel=std::max(.04,.20*std::hypot(d->WidthM,d->DepthM)*scale);
            const double radius=.5*std::hypot(d->WidthM,d->DepthM)*scale;
            if(x-radius<x0||x+radius>x0+TileM||y-radius<y0||y+radius>y0+TileM)continue;
            Placement q{Mix(k^0x56ad213ull),parent,Assembly::ShadeUnderstory,role,v,x,y,h.HeightM-.004,h.NormalX,h.NormalY,h.NormalZ,angle,scale,0.,heel,.004,Contact::Rooted};
            q.GroundCanopyLight=light;
            ++plan.ShadeUnderstoryRequested;
            if(!q.Id||!clear(q))continue;
            bool safe=true;for(double a:{-1.,0.,1.})for(double b:{-1.,0.,1.}){
                const auto p=sample(x+a*heel,y+b*heel);const double expected=h.HeightM-(h.NormalX*a*heel+h.NormalY*b*heel)/h.NormalZ;
                if(!Safe(p,.48,1.55)||p.Wet||p.WaterDepthM>.001||(V8&&!HanamiSpringHabitat::Eligible(p))||std::abs(p.HeightM-expected)>.025)safe=false;
            }
            if(safe)proposed.push_back({q,weight[ri]+.15*patch+.10*(1.-light)+.06*std::min(1.,ellipse),ellipse});
        }
    }
    std::sort(proposed.begin(),proposed.end(),[](const Candidate&a,const Candidate&b){return a.Priority!=b.Priority?a.Priority>b.Priority:a.Item.Id<b.Item.Id;});
    constexpr unsigned limits[]={24,4,6,6};
    for(const auto& c:proposed){
        if(plan.ShadeUnderstoryAccepted>=(V8?HanamiSpringHabitat::ShadeCap:ShadeUnderstoryCap)||plan.Items.size()>=TileBudget)break;
        const auto& q=c.Item;const unsigned index=ShadeRoleIndex(q.Kind);if(plan.ShadeUnderstoryRoles[index]>=limits[index])continue;
        bool blocked=false;unsigned colony=0;
        const auto reserve=[&](const Placement& old){
            if(old.Id==q.Id||PhysicalConflict(q,old))blocked=true;
            if(old.Group==Assembly::ShadeUnderstory&&old.AssemblyId==q.AssemblyId)++colony;
            if(ShadeEnvelopeOccupied(q.X,q.Y,old,metrics))blocked=true;
        };
        for(const auto& old:plan.Items)reserve(old);for(const auto& old:crowns)reserve(old);for(const auto& old:midstory)reserve(old);
        if(blocked||colony>=3)continue;
        plan.Items.push_back(q);++plan.ShadeUnderstoryAccepted;++plan.ShadeUnderstoryRoles[index];plan.ShadeUnderstoryEnvelopeM2+=c.Area;
    }
}
// Independent near-only presentation owner. 64x64 cells at 25 cm count
// the UNION of conservative measured canopy ellipses on eligible habitat.
// This is an envelope estimate, not opaque blades/fronds or rendered area.
inline constexpr unsigned ShadeCoverageCap=96,ShadeRasterN=64,ShadeResidentTileCap=9;
inline constexpr double ShadeRasterM=.25,ShadeCellAreaM2=.0625;
template<class Sampler,class Clear> void PlanShadeCoverage(TilePlan& plan,std::uint64_t seed,const Sampler& sample,const Clear& clear,
        const CrownMetrics& metrics,const std::vector<Placement>& crowns,const std::vector<Placement>& midstory){
    if(!metrics.ShadeCoverage||!metrics.CC0Production)return;
    const double X0=double(plan.X)*TileM,Y0=double(plan.Y)*TileM;
    std::array<bool,ShadeRasterN*ShadeRasterN> eligible{},covered{};
    std::array<double,ShadeRasterN*ShadeRasterN> quality{};
    double goal=0.;
    for(unsigned j=0;j<ShadeRasterN;++j)for(unsigned i=0;i<ShadeRasterN;++i){
        const double x=X0+(double(i)+.5)*ShadeRasterM,y=Y0+(double(j)+.5)*ShadeRasterM;
        const Site h=sample(x,y);const double light=GroundLightAt(x,y,h,metrics,crowns,midstory),patch=Region(x,y,4.8,seed,0x56ad211ull);
        const auto w=ShadeUnderstoryWeights(h,light,patch);const double q=w[0]+w[1]+w[2]+w[3];
        const unsigned key=j*ShadeRasterN+i;if(q<.10||light>.69)continue;
        eligible[key]=true;quality[key]=q;++plan.ShadeEligibleCells;
        goal+=.20+.15*std::clamp((q-.10)/.40,0.,1.);
    }
    plan.ShadeTargetCells=unsigned(std::ceil(goal));
    if(!plan.ShadeEligibleCells)return;
    const auto Raster=[&](const Placement& p,const auto& fn){
        const auto* d=metrics.Scan(p.Kind,p.Variant);if(!d)return;
        if(p.Kind!=Role::Fern&&p.Kind!=Role::ShrubMiddle&&p.Kind!=Role::ShrubFringe&&p.Kind!=Role::Nettle)return;
        const double scale=ShadeSourceEnvelopeScale(p,*d),radius=.40*std::hypot(d->WidthM,d->DepthM)*scale;
        const int minI=std::max(0,int(std::floor((p.X-radius-X0)/ShadeRasterM))),maxI=std::min(int(ShadeRasterN)-1,int(std::floor((p.X+radius-X0)/ShadeRasterM)));
        const int minJ=std::max(0,int(std::floor((p.Y-radius-Y0)/ShadeRasterM))),maxJ=std::min(int(ShadeRasterN)-1,int(std::floor((p.Y+radius-Y0)/ShadeRasterM)));
        for(int j=minJ;j<=maxJ;++j)for(int i=minI;i<=maxI;++i){
            const unsigned key=unsigned(j)*ShadeRasterN+unsigned(i);if(!eligible[key])continue;
            if(ShadeEnvelopeOccupied(X0+(double(i)+.5)*ShadeRasterM,Y0+(double(j)+.5)*ShadeRasterM,p,metrics))fn(key);
        }
    };
    for(const auto& p:plan.Items)Raster(p,[&](unsigned key){covered[key]=true;});
    for(const bool v:covered)if(v)++plan.ShadeBeforeCells;
    plan.ShadeAfterCells=plan.ShadeBeforeCells;plan.ShadeCoverageBeforeMask=covered;
    if(plan.ShadeAfterCells>=plan.ShadeTargetCells)return;
    struct Candidate {Placement Item;double Priority;};std::vector<Candidate> candidates;
    // 0.5m signed candidates; placement within qualified areas, not every cell.
    for(int j=plan.Y*32;j<(plan.Y+1)*32;++j)for(int i=plan.X*32;i<(plan.X+1)*32;++i){
        const auto key=Key(i,j,seed,0x56ad220ull);
        const double x=(double(i)+.5)*.5+.24*(Unit(key^1ull)-.5),y=(double(j)+.5)*.5+.24*(Unit(key^2ull)-.5);
        if(x<X0||x>=X0+TileM||y<Y0||y>=Y0+TileM)continue;
        const unsigned cell=unsigned((y-Y0)/ShadeRasterM)*ShadeRasterN+unsigned((x-X0)/ShadeRasterM);
        if(!eligible[cell]||covered[cell])continue;
        const Site h=sample(x,y);const double light=GroundLightAt(x,y,h,metrics,crowns,midstory),patch=Region(x,y,4.8,seed,0x56ad211ull);
        const auto w=ShadeUnderstoryWeights(h,light,patch);const double total=w[0]+w[1]+w[2]+w[3];if(total<=0.)continue;
        double pick=Unit(key^3ull)*total;unsigned ri=0;for(;ri<3&&pick>=w[ri];++ri)pick-=w[ri];
        constexpr Role roles[]={Role::Fern,Role::ShrubMiddle,Role::ShrubFringe,Role::Nettle};const auto role=roles[ri];
        const unsigned v=ShadeNativeVariant(role,Mix(key^4ull));const auto* d=metrics.Scan(role,v);if(!d)continue;
        const double scale=.86+.18*Unit(key^5ull),radius=.5*std::hypot(d->WidthM,d->DepthM)*scale,heel=std::max(.04,.20*std::hypot(d->WidthM,d->DepthM)*scale);
        if(x-radius<X0||x+radius>X0+TileM||y-radius<Y0||y+radius>Y0+TileM)continue;
        Placement p{Mix(key^0x56ad221ull),Key(int(std::floor(x/2.)),int(std::floor(y/2.)),seed,0x56ad222ull),Assembly::ShadeCoverage,role,v,x,y,h.HeightM-.004,h.NormalX,h.NormalY,h.NormalZ,2.*Pi*Unit(key^6ull),scale,0.,heel,.004,Contact::Rooted};
        p.GroundCanopyLight=light;if(!p.Id||!clear(p))continue;
        bool blocked=false;for(const auto& q:plan.Items)if(q.Id==p.Id||PhysicalConflict(p,q)){blocked=true;break;}
        for(const auto& q:crowns)if(PhysicalConflict(p,q)){blocked=true;break;}
        for(const auto& q:midstory)if(PhysicalConflict(p,q)){blocked=true;break;}
        for(double a:{-1.,0.,1.})for(double b:{-1.,0.,1.}){
            const auto q=sample(x+a*heel,y+b*heel);const double expected=h.HeightM-(h.NormalX*a*heel+h.NormalY*b*heel)/h.NormalZ;
            if(!Safe(q,.48,1.55)||q.Wet||q.WaterDepthM>.001||std::abs(q.HeightM-expected)>.025)blocked=true;
        }
        if(blocked)continue;
        unsigned gain=0;Raster(p,[&](unsigned c){if(!covered[c])++gain;});
        // Sub-cell fringe/nettle forms are still genuine visible close accents;
        // do not falsely inflate their area to the 25 cm raster resolution.
        if(!gain&&ri<2)continue;
        candidates.push_back({p,double(gain)+.18*quality[cell]+.10*Unit(key^7ull)});
    }
    std::sort(candidates.begin(),candidates.end(),[](const Candidate&a,const Candidate&b){return a.Priority!=b.Priority?a.Priority>b.Priority:a.Item.Id<b.Item.Id;});
    constexpr unsigned limits[]={72,8,12,12};
    // The visible broad layer has the area goal; small companion flora has its
    // own role budget, so optimization does not erase genuine understory strata.
    for(unsigned pass=0;pass<2;++pass)for(const auto& c:candidates){
        if(plan.ShadePresentation.size()>=ShadeCoverageCap)break;
        if(pass==0&&(plan.ShadeAfterCells>=plan.ShadeTargetCells||plan.ShadePresentation.size()>=72u))break;
        const auto& p=c.Item;const unsigned ri=ShadeRoleIndex(p.Kind);if((pass==0)!=(ri<2)||plan.ShadePresentationRoles[ri]>=limits[ri])continue;
        bool blocked=false;unsigned cluster=0;
        for(const auto& other:plan.ShadePresentation){if(other.Id==p.Id||PhysicalConflict(p,other))blocked=true;if(other.AssemblyId==p.AssemblyId)++cluster;}
        if(blocked||cluster>=6)continue;
        unsigned gain=0;Raster(p,[&](unsigned n){if(!covered[n])++gain;});
        if(!gain&&pass==0)continue;
        // Never count overlap twice and do not exaggerate role size to reach target.
        std::vector<unsigned> footprint;Raster(p,[&](unsigned n){footprint.push_back(n);if(!covered[n]){covered[n]=true;++plan.ShadeAfterCells;}});
        plan.ShadeCoverageFootprints.push_back(std::move(footprint));plan.ShadePresentation.push_back(p);++plan.ShadePresentationRoles[ri];
    }
}
// For one mature crown the mapped terrain/biome intent is immutable across all
// reserved signature roots. Test the geometric possibility first; lazily read
// that exact coordinate at most once, not once per (often distant) root.
// PhysicalConflict and original strict distance/intent comparisons are unchanged.
template<class Sampler> bool ReservedSignatureConflict(const Placement& P,const std::vector<Placement>& Signature,double Spacing,bool ConnectedGroves,const Sampler& sample)
{
    bool IntentKnown=false,HighIntent=false;
    for(const auto& Q:Signature){
        if(PhysicalConflict(P,Q))return true;
        if(P.Kind!=Role::Yoshino&&!ConnectedGroves)continue;
        const double Distance=std::hypot(P.X-Q.X,P.Y-Q.Y);
        if(P.Kind==Role::Yoshino&&Distance<Spacing)return true;
        if(!ConnectedGroves||!(Distance<5.3))continue;
        if(!IntentKnown){HighIntent=sample(P.X,P.Y).Biome.SignatureGroveIntent>.65;IntentKnown=true;}
        if(HighIntent)return true;
    }
    return false;
}
// Apply only after the canonical shrub, grass and other rooted ecology plan
// is settled. The selected blooming source replaces exactly one existing
// near shrub visual and its already-reserved heel; no second scatter pass.
template<class Sampler,class Clear> void ApplyBeachRose(TilePlan& Plan,std::uint64_t Seed,const Sampler& sample,const Clear& clear,const CrownMetrics& Metrics,const std::vector<Placement>& Crowns,const std::vector<Placement>& Midstory)
{
    namespace Rose=HanamiBeachRose;
    if(!Metrics.BeachRoseTrial||!Metrics.HanamiSpringHabitatV8||!Metrics.Yoshino||!Metrics.CC0Production)return;
    struct Candidate{std::size_t Index;Placement Item;double Rank;};std::vector<Candidate> Candidates;
    for(std::size_t I=0;I<Plan.Items.size();++I){
        const auto& Old=Plan.Items[I];if(Old.Kind!=Role::ShrubMiddle||Old.Interaction!=Contact::Rooted||Old.TargetLengthM!=0.||Old.OriginalVisualRole!=Role::Count||FarLayer(Old)||!Old.Id)continue;
        const auto* Source=Metrics.Scan(Old.Kind,Old.Variant);if(!Source)continue;
        const auto H=sample(Old.X,Old.Y);const double Light=GroundLightAt(Old.X,Old.Y,H,Metrics,Crowns,Midstory),Patch=Region(Old.X,Old.Y,6.2,Seed,0x42524f5345ull);
        if(!Rose::Habitat(H,Light,Patch))continue;
        const double Rank=Rose::Opportunity(Light,Patch);if(Unit(Old.Id^0x42524f534501ull)>.28+.60*Rank)continue;
        // Stable variant permutation; unapproved variants never become an
        // unrelated mesh. Only a genuinely fitted approved form can replace.
        const unsigned Start=unsigned(Mix(Old.Id^0x42524f534502ull)%Rose::Forms);
        for(unsigned Offset=0;Offset<Rose::Forms;++Offset){
            const unsigned V=(Start+Offset)%Rose::Forms;const auto& F=Metrics.BeachRoseForms[V];
            if(!Rose::Fits(F,Source->WidthM,Source->DepthM,Source->HeightM,Old.Scale,Old.HeelRadiusM))continue;
            bool Dry=true;for(unsigned Q=0;Q<8;++Q){const double A=Q*Pi/4.;const auto B=sample(Old.X+F.SeatRadius*std::cos(A),Old.Y+F.SeatRadius*std::sin(A));
                if(!Safe(B,.30,2.2)||B.Wet||B.Channel||B.WaterDepthM>.001||B.NormalZ<.95||std::abs(B.HeightM-H.HeightM)>.025){Dry=false;break;}}
            if(!Dry)continue;
            auto P=Old;P.Kind=Role::BeachRose;P.Variant=V;P.Scale=1.;P.Z=H.HeightM-F.Embed;P.EmbedM=F.Embed;P.BeachRoseSeatRadiusM=F.SeatRadius;
            P.OriginalVisualRole=Old.Kind;P.OriginalVisualVariant=Old.Variant;P.OriginalVisualScale=Old.Scale;
            if(!clear(P))continue;Candidates.push_back({I,P,Rank});break;
        }
    }
    std::sort(Candidates.begin(),Candidates.end(),[](const Candidate& A,const Candidate& B){return A.Rank!=B.Rank?A.Rank>B.Rank:A.Item.Id<B.Item.Id;});
    for(const auto& C:Candidates){if(Plan.BeachRoseCount>=Rose::PerNearTileCap)break;Plan.Items[C.Index]=C.Item;++Plan.BeachRoseCount;++Plan.BeachRoseVariants[C.Item.Variant];}
}
inline bool SpringCarpetFernCore(const Site& H){
    const auto& B=H.Biome;return B.Active&&B.HanamiFloor>=.30&&(B.SignatureCore>=.40||B.SignatureDistrictInterior>=.50||B.YoshinoShare>=.35);
}
inline bool SpringCarpetFernSeep(const Site& H){return H.Moisture>=.76&&H.Exposure<=.42&&H.CanopyPotential>=.40&&H.DrainageDistanceM<=3.5;}
inline bool SpringCarpetFernAllowed(const Site& H,double X,double Y,std::uint64_t Id,std::uint64_t Seed){
    if(!SpringCarpetFernCore(H))return true;
    const bool Sparse=H.Moisture>=.53&&H.Exposure<=.56&&Region(X,Y,3.5,Seed,0x48414645524eull)>.52&&Unit(Id^0x48414645524eull)<.08;
    return SpringCarpetFernSeep(H)||Sparse;
}
template<class Sampler,class Clear=NoExtraClearance> TilePlan PlanTile(std::uint64_t seed,int tx,int ty,const Sampler& sample,const Clear& clear={},const CrownMetrics* metrics=nullptr,bool denseGround=true,bool ecology=true,bool farOnly=false,bool mapped=false,bool physicalRouteOnly=false)
{
    TilePlan plan;plan.X=tx;plan.Y=ty;
    // No extra terrain reads in ordinary V1. Only the named recipe caller
    // enables this branch; caller clearance remains independent.
    plan.ArtFernPolicy=mapped&&denseGround&&ecology&&metrics&&metrics->HanamiSpringCarpetArt&&!farOnly;
    // Signature cherry floor is not a fern plantation. Same native fern forms
    // remain at moist protected seeps; sparse dry leaf patches leave room for
    // visible petals and low flora. Apply BEFORE every native role budget.
    const auto ArtClear=[&](const Placement& P){
        if(plan.ArtFernPolicy&&P.Kind==Role::Fern&&P.Interaction==Contact::Rooted){
            const auto H=sample(P.X,P.Y);
            if(SpringCarpetFernCore(H)){++plan.ArtFernConsidered;if(!SpringCarpetFernAllowed(H,P.X,P.Y,P.Id,seed)){++plan.ArtFernRejected;return false;}}
        }
        return clear(P);
    };
    const auto Accept=[&](const Placement& P){return ArtClear(P)&&(!mapped||BiomeAdmits(sample(P.X,P.Y),P));};
    // BC uses the same stable root, no added stems or hidden density change.
    const auto BCSeat=[&](const Placement& Old,const Site& H,unsigned V,Placement& P){
        if(!metrics||!metrics->YoshinoBC||!metrics->Scan(Role::Yoshino,V)||!YoshinoBC::Variant(V)||
           !H.Biome.Active||!YoshinoBC::LineageHabitat(V,H.Biome.YoshinoShare,H.Biome.Age,H.Biome.SignatureDistrictInterior,H.Biome.SignatureCore)||!Safe(H,.10,3.)||H.Wet||H.Channel||H.WaterDepthM>.001||
           H.NormalZ<.995||H.Moisture<.28||H.Moisture>.90||H.RockPotential>.52)return false;
        const auto F=V==YoshinoBC::B?YoshinoBC::MeasuredB:YoshinoBC::MeasuredC;
        if(!YoshinoBC::Exact(V,F))return false;
        for(unsigned Q=0;Q<8;++Q){const double A=Q*Pi/4.;const auto S=sample(Old.X+F.SeatM*std::cos(A),Old.Y+F.SeatM*std::sin(A));
            if(!Safe(S,.10,3.)||S.Wet||S.Channel||S.WaterDepthM>.001||S.NormalZ<.995||std::abs(S.HeightM-H.HeightM)>.025)return false;}
        P=Old;P.OriginalVisualRole=Old.Kind;P.OriginalVisualVariant=Old.Variant;P.OriginalVisualScale=Old.Scale;P.Kind=Role::Yoshino;P.Variant=V;P.Scale=1.;
        P.YoshinoProxyRadiusM=F.RadiusM;P.YoshinoProxyHalfHeightM=F.HalfM;P.EmbedM=F.EmbedM;P.Z=H.HeightM-F.EmbedM;
        P.YoshinoBCOffsetX=F.OffsetX;P.YoshinoBCOffsetY=F.OffsetY;P.HeelRadiusM=std::max(P.HeelRadiusM,F.SeatM);
        return Accept(P);
    };
    // Only replace an existing mature cherry candidate, not an additional tree.
    // The original stable identity, yaw, native scale, assembly and heel reserve
    // survive. Actual source fit and separate habitat are hard gates.
    const auto AdmitCherryVisual=[&](Placement& P,const Site& H){
        if(P.Kind==Role::Yoshino&&metrics&&metrics->YoshinoBC){
            // Actual B is 7m young canopy, not an invented sapling. Only an
            // established peripheral root or genuinely younger-class V7 interior root.
          // Existing fixed lottery preserves mature A majority; landmark remains A.
            const auto& B=H.Biome;Placement Q;
            if(B.Active&&B.Age>=.20&&B.Age<=.72&&((B.SignatureDistrictInterior<.50&&B.SignatureCore<.40)||YoshinoBC::InteriorCohort(YoshinoBC::B,B.YoshinoShare,B.Age,B.SignatureDistrictInterior,B.SignatureCore))&&
               H.Exposure>=.18&&H.Exposure<=.78&&Unit(P.Id^UINT64_C(0x594f5348494e4f42))<.32&&BCSeat(P,H,YoshinoBC::B,Q)){P=Q;return true;}
        }
        if(P.Kind!=Role::Yoshino||!metrics||!metrics->IndyAdult)return Accept(P);
        const double R=metrics->IndyAdultRadiusM,Half=metrics->IndyAdultHalfM,E=metrics->IndyAdultEmbedM,Seat=metrics->IndyAdultSeatM;
        if(!(metrics->Scan(Role::Yoshino,IndyAdultYoshinoVariant)&&R>=.04&&R<=.48&&Half>=R&&Half<=.45&&E>=.04&&E<=.20&&Seat>=.35&&Seat<=1.50))return false;
        const auto& B=H.Biome;
        if(B.Active&&B.Age>=.55&&B.YoshinoShare>.28&&H.Moisture>=.30&&H.Moisture<=.90&&H.Exposure>=.20&&H.Exposure<=.82&&
           H.RockPotential<.65&&Safe(H,.26,3.)&&!H.Wet&&H.WaterDepthM<=.001&&Unit(P.Id^0x494e44594144554cull)<.42){
            bool Seated=true;for(unsigned Q=0;Q<8;++Q){const double A=Q*Pi/4.;const auto N=sample(P.X+Seat*std::cos(A),P.Y+Seat*std::sin(A));
                if(!Safe(N,.26,3.)||N.Wet||N.WaterDepthM>.001||std::abs(N.HeightM-H.HeightM)>.11)Seated=false;}
            if(Seated){auto C=P;C.Variant=IndyAdultYoshinoVariant;C.YoshinoProxyRadiusM=R;C.YoshinoProxyHalfHeightM=Half;C.EmbedM=E;C.Z=H.HeightM-E;
                if(Accept(C)){P=C;return true;}}
        }
        return Accept(P);
    };


    std::vector<Placement> crowns,candidates;
    const double minX=tx*TileM,maxX=minX+TileM,minY=ty*TileM,maxY=minY+TileM;
    const auto apply=[&](Placement& p,const Site& h){p.Z=h.HeightM-p.EmbedM;p.NX=h.NormalX;p.NY=h.NormalY;p.NZ=h.NormalZ;};
    // Companion admission queries actual neighboring crowns and anchors.
    // Widen only the near ecology halo so signed tile edges see same root
    // competitors and canopy context; the inexpensive old far plan is intact.
    const bool layered=metrics&&metrics->SpatialLayers;
    const bool geological=layered&&metrics->GeologicalLayers;
    const bool coherent=geological&&metrics->HanamiCoherentGeology;
    const double canopyStep=layered?5.30:CanopyStepM;
    const double canopyHalo=geological?40.:layered?26.:((denseGround&&ecology)?19.:6.);
    const double patchHalo=denseGround&&ecology?10.:5.5;
    const auto CherrySeat=[&](double X,double Y,const Site& H){
        if(!metrics||!metrics->Yoshino||!metrics->Scan(Role::Yoshino,0)||!Safe(H,.26,3.)||H.Wet||H.WaterDepthM>.001)return false;
        const double Radius=metrics->YoshinoProxyRadiusM,Half=metrics->YoshinoProxyHalfHeightM,Embed=metrics->YoshinoProxyEmbedM;
        if(!(Radius>=.04&&Radius<=.48&&Half>=Radius&&Half<=.45&&Embed>=.04&&Embed<=.20&&std::isfinite(Embed)))return false;
        for(unsigned Q=0;Q<8;++Q){const double A=Q*Pi/4.,R=std::max(.35,Radius);const auto N=sample(X+R*std::cos(A),Y+R*std::sin(A));if(!Safe(N,.26,3.)||N.Wet||N.WaterDepthM>.001||std::abs(N.HeightM-H.HeightM)>.11)return false;}return true;
    };
    // Large-scale coherent species drift, not the original tree positions.
    // Mature source heights stay native with only occasional taller specimens.
    for(int j=int(std::floor((minY-canopyHalo-1.)/canopyStep))-1;j<=int(std::floor((maxY+canopyHalo+1.)/canopyStep))+1;++j)
      for(int i=int(std::floor((minX-canopyHalo-1.)/canopyStep))-1;i<=int(std::floor((maxX+canopyHalo+1.)/canopyStep))+1;++i)
      {
        const auto k=Key(i,j,seed,0xF023ull);
        const double gx=(i+.5)*canopyStep+(layered&&j%2!=0?.5*canopyStep:0.),gy=(j+.5)*canopyStep;
        const double x=gx+1.8*(Unit(k^0x1ull)-.5)+(layered?2.6*(Region(gx,gy,19.,seed,0x7a3aull)-.5):0.);
        const double y=gy+1.8*(Unit(k^0x2ull)-.5)+(layered?2.6*(Region(gx,gy,19.,seed,0x7a3bull)-.5):0.);
        if(x<minX-canopyHalo||x>maxX+canopyHalo||y<minY-canopyHalo||y>maxY+canopyHalo)continue;
        const Site s=sample(x,y);
        double admission=CanopyAdmission(s);
        if(layered){
            const double grove=Region(x,y,27.,seed,0x733a1ull);
            const double clearing=Ecology::Curve((s.CanopyPotential-.12)/.47);
            admission=std::clamp(admission*(.84+.36*grove)+.13*clearing*(1.-s.Exposure)*(1.-s.RockPotential),0.,.98);
        }
        const double core=metrics&&metrics->Yoshino&&!metrics->YoshinoRootedMicrocells?s.Biome.SignatureCore:0.;
        const bool CoreRoot=core>0.&&CherrySeat(x,y,s);
        const double cherryBase=metrics&&metrics->Yoshino?s.Biome.YoshinoShare:0.;
        // A strong suitable signature core is a real priority for existing
        // hardwood canopy slots, not the same random chance multiplied twice.
        // Other species retain their authored ecotone outside the core.
        const double cherry=CoreRoot?std::max(cherryBase,s.Biome.Hardwood*core):cherryBase;
        const double conifer=s.Biome.Conifer*(1.-.94*core),pioneer=s.Biome.Pioneer*(1.-.82*core);
        const double admittedSpecies=conifer+pioneer+cherry;
        if(s.Biome.Active)admission=std::clamp(s.Biome.Density*admittedSpecies*(.55+.45*s.Biome.Closure),0.,.98);
        const bool OrdinarySeat=Safe(s,.60,1.9);
        // Only the mapped coherent woodland candidate may reconsider a
        // drainage-gap rejection. All other old exclusions remain strict.
        const bool BankTrial=mapped&&coherent&&metrics->HanamiWoodlandExpansion&&
            !OrdinarySeat&&Safe(s,.38,0.)&&!s.Wet&&s.WaterDepthM<=.001;
        if((!OrdinarySeat&&!BankTrial)||(layered&&(s.Wet||s.WaterDepthM>.001))||Unit(k^0x3ull)>admission)continue;
        const double river=1.-std::clamp((s.DrainageDistanceM-2.)/10.,0.,1.);
        const double broad=std::clamp(.16+.44*s.Moisture+.30*Region(x,y,32.,seed,0xe28bull)-.20*s.Exposure+.18*river,.18,.84);
        if(s.Biome.Active&&!(admittedSpecies>0.))continue;
        const double mappedBroad=s.Biome.Active?pioneer/admittedSpecies:broad;
        const double Choice=Unit(k^0x4ull);
        const Role role=cherry>0.&&Choice>=mappedBroad&&Choice<mappedBroad+cherry/admittedSpecies?Role::Yoshino:Choice<mappedBroad?Role::Aspen:Role::Spruce;
        const double factor=s.Biome.WoodlandMapStrength>.45?1.:(Unit(k^0x5ull)>.95?1.12+.24*Unit(k^0x6ull):.90+.18*Unit(k^0x7ull));
        Placement p{Mix(k),k,Assembly::Canopy,role,role==Role::Yoshino?0u:(s.Biome.WoodlandMapStrength>.45?2u:CrownVariant(role,k,s,factor,metrics)),x,y,0.,0.,0.,1.,2.*Pi*Unit(k^0x8ull),role==Role::Yoshino?1.:factor,0.,.60,.035,Contact::Trunk};
        if(BankTrial){
            // No wetwood-to-other-species substitution. Only an already
            // selected, admitted native Aspen or Spruce can use this seat.
            if(role!=Role::Aspen&&role!=Role::Spruce)continue;
            const auto* D=metrics->Scan(role,p.Variant);if(!D)continue;
            p.BankSeat=HanamiBankTreeSeats::Admit(x,y,s,role==Role::Aspen?HanamiBankTreeSeats::Species::Aspen:HanamiBankTreeSeats::Species::Spruce,
                p.HeelRadiusM,p.Scale,D->WidthM,D->DepthM,D->HeightM,sample);
            if(!p.BankSeat.Valid)continue;
        }
        if(role==Role::Yoshino){
            // V5 physically suitable signature cells are allocated separately
            // below, so the same local species mass is not placed twice.
            if(metrics->YoshinoRootedMicrocells&&(metrics->YoshinoConnectedGroves?s.Biome.SignatureGroveIntent>.35:s.Biome.SignatureCore>.18))continue;
            if(!metrics->Scan(role,0)||!Safe(s,.26,3.))continue;
            p.YoshinoProxyRadiusM=metrics->YoshinoProxyRadiusM;p.YoshinoProxyHalfHeightM=metrics->YoshinoProxyHalfHeightM;p.EmbedM=metrics->YoshinoProxyEmbedM;
            if(!(p.YoshinoProxyRadiusM>=.04&&p.YoshinoProxyRadiusM<=.48&&p.YoshinoProxyHalfHeightM>=p.YoshinoProxyRadiusM&&p.YoshinoProxyHalfHeightM<=.45&&p.EmbedM>=.04&&p.EmbedM<=.20&&std::isfinite(p.EmbedM)))continue;
            bool Seat=true;for(unsigned Q=0;Q<8;++Q){const double A=Q*Pi/4.,R=std::max(.35,p.YoshinoProxyRadiusM);const auto H=sample(x+R*std::cos(A),y+R*std::sin(A));if(!Safe(H,.26,3.)||H.Wet||H.WaterDepthM>.001||std::abs(H.HeightM-s.HeightM)>.11)Seat=false;}if(!Seat)continue;
        }
        apply(p,s);if(AdmitCherryVisual(p,s))crowns.push_back(p);
      }
    // V5 rooted signature microcells: a 7m reservation cell searches its
    // four 3.5m-spaced subcell centres plus its midpoint for one physically
    // supported existing source. The lottery is ONCE per cell, with target
    // density scaled by cell area relative to the existing mature lattice.
    // Four deterministic colours make same-colour cells non-conflicting;
    // accepted earlier colours only can veto a seat, so the fixed one-cell
    // dependency depth is at most three hops. The 40m canonical geological
    // halo exceeds 3*7m plus any root seat/competitor reach.
    if(metrics&&metrics->Yoshino&&metrics->YoshinoRootedMicrocells&&geological&&mapped){
        constexpr double Cell=7.,Sub=3.5,Spacing=7.5;
        static_assert(2.*Cell-Sub>Spacing&&2.*Cell-Sub>4.4);
        const int LowX=int(std::floor((minX-canopyHalo)/Cell))-1,HighX=int(std::ceil((maxX+canopyHalo)/Cell))+1;
        const int LowY=int(std::floor((minY-canopyHalo)/Cell))-1,HighY=int(std::ceil((maxY+canopyHalo)/Cell))+1;
        std::vector<Placement> Signature;
        for(unsigned Colour=0;Colour<4;++Colour)
          for(int J=LowY;J<=HighY;++J)for(int I=LowX;I<=HighX;++I){
            if((unsigned(I)&1u)+2u*(unsigned(J)&1u)!=Colour)continue;
            const auto K=Key(I,J,seed,UINT64_C(0xc3a4d5b291ee95f1));const double X0=(I+.5)*Cell,Y0=(J+.5)*Cell;
            struct SeatCandidate{Placement P;double Probability=0.,Rank=0.;};
            std::vector<SeatCandidate> Options;
            constexpr std::array<std::array<double,2>,5> Offsets{{{0.,0.},{-Sub*.5,-Sub*.5},{Sub*.5,-Sub*.5},{-Sub*.5,Sub*.5},{Sub*.5,Sub*.5}}};
            for(unsigned Ordinal=0;Ordinal<Offsets.size();++Ordinal){
                const double X=X0+Offsets[Ordinal][0],Y=Y0+Offsets[Ordinal][1];const auto H=sample(X,Y);const auto& B=H.Biome;
                if(!B.Active||B.YoshinoShare<=0.||!CherrySeat(X,Y,H))continue;
                if(metrics->YoshinoConnectedGroves?B.SignatureGroveIntent<=.35:B.SignatureCore<=.18)continue;
                // Habitat probability combines actual admitted signature and
                // the locally prioritized existing hardwood allocation. No
                // role remaps outside this supported core.
                const double Mass=std::min(B.Hardwood,std::max(B.YoshinoShare,B.Hardwood*B.SignatureCore));
                const double Grove=Region(X,Y,26.,seed,UINT64_C(0xa73f58f3156f8e29));
                double Probability=std::clamp(B.Density*Mass*(.55+.45*B.Closure)*(Cell*Cell/(canopyStep*canopyStep))*(.82+.36*Grove),0.,.98);
                // Reserve a connected, physically supported flowering cohort,
                // not independent isolated lottery outcomes or resident actors.
                if(metrics->YoshinoConnectedGroves){
                    unsigned Neighbors=0;
                    for(unsigned N=0;N<8;++N){
                        const double Ang=N*Pi/4.,DX=Cell*std::cos(Ang),DY=Cell*std::sin(Ang);
                        bool Linked=true;
                        for(unsigned T=1;T<=3;++T){const double U=double(T)/3.;const auto Q=sample(X+U*DX,Y+U*DY);if(!Safe(Q,.60,1.9)||Q.Wet||Q.WaterDepthM>.001){Linked=false;break;}}
                        if(!Linked)continue;
                        const auto Q=sample(X+DX,Y+DY);
                        if(Q.Biome.SignatureGroveIntent>.35&&Q.Biome.YoshinoShare>0.&&CherrySeat(X+DX,Y+DY,Q))++Neighbors;
                    }
                    if(Neighbors>=2){
                        const double Intent=std::clamp((B.SignatureGroveIntent-.35)/.35,0.,1.);
                        Probability=std::max(Probability,(.50+.48*Intent)*std::min(1.,double(Neighbors)/3.));
                        // V7 only within an authored district interior: two
                        // independent, connected strict rooted neighbors are
                        // enough to reserve the stronger viable cohort slot.
                        // Exterior ecotones retain the exact V6 lottery.
                        if(metrics->YoshinoInteriorCohorts&&B.SignatureDistrictInterior>.67)
                            Probability=std::max(Probability,.94+.06*Intent);
                    }
                }
                Placement P{Mix(K),K,Assembly::Canopy,Role::Yoshino,0u,X,Y,0.,0.,0.,1.,2.*Pi*Unit(K),1.,0.,.60,metrics->YoshinoProxyEmbedM,Contact::Trunk};
                P.YoshinoProxyRadiusM=metrics->YoshinoProxyRadiusM;P.YoshinoProxyHalfHeightM=metrics->YoshinoProxyHalfHeightM;apply(P,H);
                if(!AdmitCherryVisual(P,H))continue;
                bool Blocked=false;for(const auto& Q:Signature)if(std::abs(Q.X-X)<=Spacing&&std::abs(Q.Y-Y)<=Spacing&&(std::hypot(Q.X-X,Q.Y-Y)<Spacing||PhysicalConflict(Q,P))){Blocked=true;break;}
                if(Blocked)continue;
                const double Rank=Probability+.025*(1.-H.Slope/.26)+.005*Unit(K^Mix(Ordinal));
                Options.push_back({P,Probability,Rank});
            }
            if(Options.empty())continue;
            const auto Chosen=std::max_element(Options.begin(),Options.end(),[](const SeatCandidate& A,const SeatCandidate& B){return A.Rank<B.Rank;});
            if(Unit(K^UINT64_C(0x68cdfb4e2c303bb1))<=Chosen->Probability)Signature.push_back(Chosen->P);
          }
        // Only actual reserved roots remove physically conflicting standard
        // mature crowns. Failed candidate searches never delete conifer/aspen.
        std::erase_if(crowns,[&](const Placement& P){return ReservedSignatureConflict(P,Signature,Spacing,metrics->YoshinoConnectedGroves,sample);});
        for(const auto& P:Signature)if(P.X>=minX-canopyHalo&&P.X<=maxX+canopyHalo&&P.Y>=minY-canopyHalo&&P.Y<=maxY+canopyHalo)crowns.push_back(P);
    }
    // Explicit named landmark reservation uses one deterministic real
    // supported root candidate from the same crown planner and clearance,
    // not a separate actor/scatter pass. All signed tiles see same contender.
    if(metrics&&metrics->YoshinoLandmark&&metrics->Yoshino){
        const double AX=metrics->YoshinoLandmarkX,AY=metrics->YoshinoLandmarkY;
        if(AX>=minX-canopyHalo-8.&&AX<=maxX+canopyHalo+8.&&AY>=minY-canopyHalo-8.&&AY<=maxY+canopyHalo+8.){
            bool Found=false;Placement Landmark;
            const std::uint64_t K=Mix(seed^UINT64_C(0x35e827a8b6c0db21));
            for(double Ring:{0.,.5,1.,1.5,2.,2.5,3.,3.5,4.,4.5,5.}){
                if(Found)break;
                for(unsigned J=0;J<(Ring>0.?16u:1u);++J){
                    const double Angle=J*Pi/8.,X=AX+Ring*std::cos(Angle),Y=AY+Ring*std::sin(Angle);const auto H=sample(X,Y);
                    if(H.Biome.YoshinoShare<=0.||!CherrySeat(X,Y,H))continue;
                    Placement P{Mix(K),K,Assembly::Canopy,Role::Yoshino,0u,X,Y,0.,0.,0.,1.,2.*Pi*Unit(K),1.,0.,.60,metrics->YoshinoProxyEmbedM,Contact::Trunk};
                    P.YoshinoProxyRadiusM=metrics->YoshinoProxyRadiusM;P.YoshinoProxyHalfHeightM=metrics->YoshinoProxyHalfHeightM;apply(P,H);
                    if(!Accept(P))continue;Landmark=P;Found=true;break;
                }
            }
            if(Found){
                std::erase_if(crowns,[&](const Placement& P){return PhysicalConflict(P,Landmark)||(P.Kind==Role::Yoshino&&std::hypot(P.X-Landmark.X,P.Y-Landmark.Y)<7.5);});
                crowns.push_back(Landmark);
            }
        }
    }
    // Staggered, smoothly warped anchors break obvious straight rows. A
    // deterministic immutable-key reservation restores exact heel clearance;
    // use the unthinned complete halo for the suppression so seams agree.
    if(layered){
        const auto all=crowns;
        std::erase_if(crowns,[&](const Placement&p){for(const auto& other:all)if(other.Id<p.Id&&(PhysicalConflict(p,other)||(p.Kind==Role::Yoshino&&other.Kind==Role::Yoshino&&std::hypot(p.X-other.X,p.Y-other.Y)<7.5)))return true;return false;});
    }
    // New woodland map only: reserve native-scale large A/B silhouettes in
    // genuinely roomy older stands. Compare the immutable neighbor maximum
    // source envelopes; simultaneous upgrades cannot manufacture spacing.
    if(layered&&metrics->HanamiWoodlandExpansion&&metrics->Valid())for(auto& C:crowns){
      if((C.Kind!=Role::Spruce&&C.Kind!=Role::Aspen)||C.Scale!=1.||C.BankSeat.Valid)continue;
      const auto H=sample(C.X,C.Y);if(H.Biome.WoodlandMapStrength<.55||H.Biome.Age<.62)continue;
      const unsigned Preferred=Unit(C.Id^UINT64_C(0x574f4f4443524f57))<.62?0u:1u;const auto* Large=metrics->Scan(C.Kind,Preferred);if(!Large)continue;
      const double Width=std::max(Large->WidthM,Large->DepthM);bool Room=true;
      for(const auto& Other:crowns){if(Other.Id==C.Id)continue;const double DX=C.X-Other.X,DY=C.Y-Other.Y;if(std::abs(DX)>18.||std::abs(DY)>18.)continue;double Neighbor=0.;
        if(Other.Kind==Role::Spruce||Other.Kind==Role::Aspen){for(unsigned V=0;V<3;++V)if(const auto* D=metrics->Scan(Other.Kind,V))Neighbor=std::max(Neighbor,std::max(D->WidthM,D->DepthM)*Other.Scale);}
        else if(const auto* D=metrics->Scan(Other.Kind,Other.Variant))Neighbor=std::max(D->WidthM,D->DepthM)*Other.Scale;
        if(Neighbor<=0.||std::hypot(DX,DY)<.45*(Width+Neighbor)){Room=false;break;}
      }if(Room)C.Variant=Preferred;
    }
    for(const auto& c:crowns)if(Owns(c,tx,ty)&&plan.Items.size()<(layered?20u:CanopyBudget)){
        auto P=c;
        // Observe only final local accepted crowns; never repeat halo copies.
        if(mapped&&coherent&&metrics->HanamiWoodlandExpansion&&!P.BankSeat.Valid){
            if(const auto* D=metrics->Scan(P.Kind,P.Variant)){
                const double Envelope=.5*std::min(D->WidthM,D->DepthM)*P.Scale;
                P.ExistingBankWetM=HanamiBankTreeSeats::ExistingWetEnvelope(P.X,P.Y,P.HeelRadiusM,Envelope,sample);
                if(P.ExistingBankWetM>0.)P.ExistingBankEnvelopeM=Envelope;
            }
        }
        plan.Items.push_back(P);
    }
    // Stable midstory scaffold belongs to BOTH the distant silhouette and
    // near physical scene, exactly once. No per-camera duplicate generation.
    // Coherent colony gradients retain genuine glades, with edge regrowth.
    std::vector<Placement> midstory;
    if(layered)
    {
        constexpr double Step=4.20;const double halo=geological?24.:8.;
        for(int j=int(std::floor((minY-halo-1.)/Step));j<=int(std::floor((maxY+halo+1.)/Step));++j)
          for(int i=int(std::floor((minX-halo-1.)/Step));i<=int(std::floor((maxX+halo+1.)/Step));++i)
          {
            const auto k=Key(i,j,seed,0x993e1ull);
            const double x=(i+.5)*Step+1.05*(Unit(k^1ull)-.5),y=(j+.5)*Step+1.05*(Unit(k^2ull)-.5);
            if(x<minX-halo||x>maxX+halo||y<minY-halo||y>maxY+halo)continue;
            const Site h=sample(x,y);
            if(!Safe(h,.57,1.8)||h.Wet||h.WaterDepthM>.001)continue;
            Ecology::CanopyContext c;
            for(const auto& t:crowns){const double dx=x-t.X,dy=y-t.Y;if(std::abs(dx)>10.||std::abs(dy)>10.)continue;const double d=std::hypot(dx,dy);if(d>10.)continue;
                // Seed the canonical midstory roster from the original A crown.
                // BC visual-source substitution must not change root lottery.
                const auto* Native=metrics->Scan(t.Kind,t.Kind==Role::Yoshino&&t.Variant==YoshinoBC::B&&t.OriginalVisualRole==Role::Yoshino?0u:t.Variant);
                const double w=t.Kind==Role::Yoshino&&Native?std::sqrt(Native->WidthM*Native->DepthM)*t.Scale:metrics->Valid()?(t.Kind==Role::Aspen?metrics->AspenWidthM[t.Variant]:metrics->SpruceWidthM[t.Variant])*t.Scale:5.*t.Scale;
                c.Add(d,w,t.Kind==Role::Aspen||t.Kind==Role::Yoshino);}
            const double colony=Region(x,y,15.,seed,0x993e2ull),edge=Ecology::Curve((h.CanopyPotential-.10)/.42);
            const double light=.42+.58*c.Light();
            const double weight=edge*(.28+.72*Ecology::Curve((colony-.15)/.62))*(.38+.62*h.Moisture)*light*(1.-.62*h.RockPotential);
            if(Unit(k^3ull)>.95*weight)continue;
            const double broad=std::clamp(.28+.48*c.BroadleafShare()+.15*h.Moisture-.12*h.Exposure,.18,.88);
            Role role=Unit(k^4ull)<broad?Role::AspenYoung:Role::SpruceYoung;unsigned v=0;
            const bool shrub=metrics->CC0Production&&Unit(k^5ull)<.64;
            if(shrub){const unsigned q=unsigned(k%Variants(Role::ShrubMiddle));if(metrics->Scan(Role::ShrubMiddle,q)){role=Role::ShrubMiddle;v=q;}}
            else if(role==Role::AspenYoung&&AlderHabitat(h,colony,metrics,unsigned(k%2u))&&Unit(k^6ull)<.60){role=Role::AlderYoung;v=unsigned(k%2u);}
            const auto* d=metrics->Scan(role,v);if(!d)continue;
            const bool bush=role==Role::ShrubMiddle;
            const double scale=bush?.93+.14*Unit(k^7ull):StaticYoung(role)?AlderNativeScale(k):std::clamp((1.9+1.8*Unit(k^8ull))/d->HeightM,.82,1.20);
            Placement p{Mix(k),k,Assembly::Midstory,role,v,x,y,0.,0.,0.,1.,2.*Pi*Unit(k^9ull),scale,0.,bush?.33*std::max(d->WidthM,d->DepthM)*scale:.30,bush?.015:.025,bush?Contact::Rooted:Contact::Trunk};
            p.HabitatPriority=weight;apply(p,h);if(!Accept(p))continue;
            // C is real 3.8m juvenile canopy. Reuse only a canonical woody
            // midstory anchor; never convert shrub/fern/litter/grass or add a root.
            if(metrics->YoshinoBC&&!metrics->YoshinoCGapStock&&role==Role::AspenYoung&&h.Biome.Active&&h.Biome.Age<=.72&&
               c.Light()>=.23&&Unit(k^UINT64_C(0x594f5348494e4f43))<.46){
                Placement Q;if(BCSeat(p,h,YoshinoBC::C,Q)){
                    bool Fits=true;for(const auto& T:crowns)if(PhysicalConflict(Q,T)||std::hypot(Q.X-T.X,Q.Y-T.Y)<2.4){Fits=false;break;}
                    if(Fits)p=Q;
                }
            }
            bool blocked=false;for(const auto& t:crowns)if(PhysicalConflict(p,t)){blocked=true;break;}
            // Stable lattice separation exceeds true heel dimensions.
            if(!blocked)midstory.push_back(p);
          }
        for(const auto& m:midstory)if(Owns(m,tx,ty))plan.Items.push_back(m);
    }
    std::vector<Placement> bedrock;
    if(geological)
    {
        // Ridge bands nominate a connected geological population, not random
        // exposed-face decorations. Mature stems and established underwood
        // keep their clearance, and only truly dry physical support qualifies.
        std::vector<Placement> parents;
        const auto nominate=[&](double step,bool shoulder){
        for(int j=int(std::floor((minY-22.)/step));j<=int(std::floor((maxY+22.)/step));++j)
          for(int i=int(std::floor((minX-22.)/step));i<=int(std::floor((maxX+22.)/step));++i)
          {
            const auto k=Key(i,j,seed,shoulder?0x67e11ull:0x67e01ull);
            const double cx=(i+.5)*step+2.45*(Unit(k^1ull)-.5),cy=(j+.5)*step+2.45*(Unit(k^2ull)-.5);
            if(cx<minX-20.||cx>maxX+20.||cy<minY-20.||cy>maxY+20.)continue;
            // Terrain-first search of nine sites inside each signed parent
            // cell. A narrow real rock shelf must not disappear merely
            // because the random center landed in an adjacent wet glade.
            struct SeatCandidate {Site H;double X,Y,Weight,Order;bool Steep,Local;unsigned Index;};
            std::vector<SeatCandidate> sites;unsigned index=0;
            for(double sy:{0.,-.24,.24})for(double sx:{0.,-.24,.24})
            {
                ++index;
                const double x=cx+sx*step,y=cy+sy*step;
                const bool local=x>=minX&&x<maxX&&y>=minY&&y<maxY;
                if(local)++plan.GeologySampled;
                const Site h=sample(x,y);
                // The steep class is an actual exposed cliff, never a
                // shoulder stone. Native terrain seat requires normalZ>.55;
                // the steep analytic fit retains >=.70 center, >=.68 support
                // and the full measured thickness/dry support envelope.
                const bool steep=!shoulder&&h.Slope>.65&&h.Slope<=.98&&h.RockPotential>=.60&&h.Exposure>=.25;
                const bool habitat=shoulder?
                    h.RockPotential>=.24&&h.RockPotential<.46&&h.Slope>=.18&&h.Slope<=.49&&h.Exposure>=.30:
                    h.RockPotential>=.46;
                if(!Safe(h,steep?.98:.65,2.)||h.Wet||h.WaterDepthM>.001||!habitat)continue;
                if(local)++plan.GeologyHabitat;
                const double slope=Ecology::Curve((h.Slope-.10)/.31),rock=Ecology::Curve((h.RockPotential-.40)/.40);
                const double band=Region(x,y,22.,seed,0x67e02ull);
                const double weight=shoulder?
                    (.32+.68*Ecology::Curve((h.RockPotential-.24)/.22))*(.35+.65*slope)*(.40+.60*Ecology::Curve((band-.15)/.60))*(.62+.38*h.Exposure):
                    rock*(.23+.77*slope)*(.34+.66*Ecology::Curve((band-.15)/.60))*(.62+.38*h.Exposure);
                sites.push_back({h,x,y,weight,weight*(.90+.20*Unit(k^Mix(index))),steep,local,index});
            }
            std::sort(sites.begin(),sites.end(),[](const auto&a,const auto&b){return a.Order!=b.Order?a.Order>b.Order:a.Index<b.Index;});
            for(const auto& hit:sites)
            {
                const auto& h=hit.H;
                const double x=hit.X,y=hit.Y;
                if(Unit(k^3ull)>.92*hit.Weight){if(hit.Local)++plan.GeologyRollRejected;continue;}
                const double axis=h.Slope>.10?std::atan2(h.NormalY,h.NormalX)+Pi*.5:2.*Pi*Unit(k^4ull);
                const bool cliff=coherent?(!shoulder&&CoherentCliffPatch(sample,h,x,y,seed)):(hit.Steep||(!shoulder&&h.Slope>.27&&h.RockPotential>.66&&Unit(k^5ull)<.50));
                const bool moss=!cliff&&Unit(k^6ull)<(.22+.66*h.Moisture);
                const Role role=cliff?Role::Cliff:moss?Role::Moss:Role::Stone;
                const unsigned v=Variant(role,k,true);const auto* d=metrics->Scan(role,v);if(!d)continue;
                const double target=shoulder?.90+.70*Unit(k^7ull):coherent?(cliff?3.7+1.7*Unit(k^7ull):1.15+1.35*Unit(k^7ull)):hit.Steep?3.7+1.7*Unit(k^7ull):cliff?5.6+2.2*Unit(k^7ull):1.65+1.10*Unit(k^7ull);
                const double yaw=axis+(d->DepthM>d->WidthM?-Pi*.5:0.)+.34*(Unit(k^8ull)-.5);
                Placement p;
                if(!MakeRock(p,sample,h,*metrics,role,v,Mix(k),k,x,y,yaw,target,Assembly::Bedrock,shoulder?.32:.22,shoulder?.76:.70,2.,Contact::Obstacle,hit.Steep?.98:.65,hit.Steep?.70:.78,hit.Steep?.68:.76)){
                    if(hit.Local)++plan.GeologyFitRejected;continue;}
                p.Geology=shoulder?GeologyBand::Shoulder:hit.Steep?GeologyBand::SteepOutcrop:GeologyBand::Outcrop;
                bool blocked=!Accept(p);
                for(const auto& c:crowns)if(PhysicalConflict(p,c)){blocked=true;break;}
                for(const auto& m:midstory)if(PhysicalConflict(p,m)){blocked=true;break;}
                if(!blocked){parents.push_back(p);break;}else if(hit.Local)++plan.GeologyClearanceRejected;
            }
          }
        };
        nominate(7.2,false);nominate(5.3,true);
        // Immutable pairwise reservation prevents seam-specific placement.
        for(const auto& p:parents){bool blocked=false;for(const auto& q:parents)if(q.Id<p.Id&&PhysicalConflict(p,q)){blocked=true;break;}if(!blocked)bedrock.push_back(p);}
        const auto accepted=bedrock;
        std::vector<Placement> satellites;
        for(const auto& p:accepted)
        {
            const double co=std::cos(p.FootprintYaw),si=std::sin(p.FootprintYaw);
            // Single weathered boulder continuing the same bedding axis,
            // never an overlapping pile. Smaller chips are generated below.
            for(unsigned branch=0;branch<2;++branch)
            {
                const auto k=Mix(p.Id^Mix(0x67e03ull+branch));
                if(Unit(k^1ull)>.68)continue;
                const double along=(branch?1.:-1.)*(p.HalfLengthM+.90+.48*Unit(k^2ull));
                const double side=(Unit(k^3ull)-.5)*(.5+p.HalfWidthM);
                const double x=p.X+along*co-side*si,y=p.Y+along*si+side*co;
                if(x<minX-6.||x>maxX+6.||y<minY-6.||y>maxY+6.)continue;
                const auto h=sample(x,y);if(!h.Valid||h.RockPotential<.40)continue;
                const Role role=Unit(k^4ull)<.25+.64*h.Moisture?Role::Moss:Role::Stone;
                const unsigned v=Variant(role,k,true);const auto* d=metrics->Scan(role,v);if(!d)continue;
                const double yaw=p.FootprintYaw+(d->DepthM>d->WidthM?-Pi*.5:0.)+.38*(Unit(k^5ull)-.5);
                Placement a;
                if(!MakeRock(a,sample,h,*metrics,role,v,Mix(k),p.AssemblyId,x,y,yaw,.95+.55*Unit(k^6ull),Assembly::Bedrock,.28,.75,1.8,Contact::Obstacle))continue;
                a.ParentId=p.Id;a.Geology=GeologyBand::Companion;bool blocked=!Accept(a);
                for(const auto& c:crowns)if(PhysicalConflict(a,c)){blocked=true;break;}
                for(const auto& m:midstory)if(PhysicalConflict(a,m)){blocked=true;break;}
                for(const auto& b:bedrock)if(PhysicalConflict(a,b)){blocked=true;break;}
                if(!blocked)satellites.push_back(a);
            }
        }
        for(const auto& p:satellites){bool blocked=false;for(const auto& q:satellites)if(q.Id<p.Id&&PhysicalConflict(p,q)){blocked=true;break;}if(!blocked)bedrock.push_back(p);}
        for(const auto& b:bedrock)if(Owns(b,tx,ty))plan.Items.push_back(b);
    }
    // Extra mature hardwood cohort, never a replacement. Both near/far plans
    // use the same complete geological / canopy / midstory halos and immutable
    // regional cell, while original canonical stem and bedrock IDs stay intact.
    if(geological&&metrics->OakCohort){
        const auto* Native=metrics->Scan(Role::OakCohort,0);
        const double Radius=metrics->OakProxyRadiusM,Half=metrics->OakProxyHalfHeightM;
        if(Native&&Radius>=.04&&Radius<=.48&&Half>=Radius&&Half<=2.&&std::isfinite(Radius+Half)){
            const auto Cohort=[&](int ox,int oy)->Placement{
                const auto k=Key(ox,oy,seed,0x4f414b01ull);const double CX=(ox+.5)*TileM,CY=(oy+.5)*TileM;
                const bool own=ox==tx&&oy==ty;
                // One independent regional candidate per signed cell; mapped
                // terrain samples 25 opportunities within the SAME +/-3m
                // footprint, retaining >=10m cross-cell spacing. Legacy nine
                // sample positions and their iteration order stay unchanged.
                struct Choice {Placement P;double Score=-1.;};Choice Best;
                unsigned order=0;
                const int OakSteps=mapped?5:3;const double OakStep=mapped?1.5:3.;
                for(int OakY=0;OakY<OakSteps;++OakY)for(int OakX=0;OakX<OakSteps;++OakX){
                    const double dy=-3.+OakY*OakStep,dx=-3.+OakX*OakStep;
                    ++order;if(own)++plan.OakSampled;const double X=CX+dx,Y=CY+dy;const Site H=sample(X,Y);
                    if(!Safe(H,.23,3.2)||H.Wet||H.WaterDepthM>.001||H.Moisture<.28||H.Moisture>.82||H.Exposure<.16||H.Exposure>.88||H.CanopyPotential<.22||H.RockPotential>.55)continue;
                    if(mapped&&!OakMappedMargin(H.Biome))continue;
                    if(own)++plan.OakPhysicalEligible;
                    // Avoid open meadows and preserve the recognisable existing
                    // tree stand: a genuine gap has neighbouring mature growth.
                    double Near=1000.;for(const auto& C:crowns)Near=std::min(Near,std::hypot(X-C.X,Y-C.Y));
                    if(Near<4.4){if(own)++plan.OakGapTooClose;continue;}
                    if(Near>11.){if(own)++plan.OakGapTooFar;continue;}
                    if(own)++plan.OakHabitat;
                    Placement P{Mix(k^0x72f1ull),k,Assembly::Canopy,Role::OakCohort,0,X,Y,0.,0.,0.,1.,2.*Pi*Unit(k^0x1355ull),1.,0.,std::max(.60,Radius),.018,Contact::Trunk};
                    P.OakProxyRadiusM=Radius;P.OakProxyHalfHeightM=Half;apply(P,H);
                    bool blocked=!Accept(P);for(const auto& C:crowns)if(PhysicalConflict(P,C)){blocked=true;break;}
                    for(const auto& M:midstory)if(PhysicalConflict(P,M)){blocked=true;break;}
                    for(const auto& B:bedrock)if(PhysicalConflict(P,B)){blocked=true;break;}
                    for(unsigned a=0;a<8&&!blocked;++a){
                        const double theta=2.*Pi*a/8.,rr=std::max(.35,Radius);
                        const auto T=sample(X+rr*std::cos(theta),Y+rr*std::sin(theta));
                        if(!Safe(T,.26,3.)||T.Wet||T.WaterDepthM>.001||std::abs(T.HeightM-H.HeightM)>.11)blocked=true;
                    }
                    if(blocked){if(own)++plan.OakClearanceRejected;continue;}
                    const double Score=(.45+.55*H.Moisture)*(1.-.55*H.RockPotential)*(.75+.25*Region(X,Y,24.,seed,0x4f414b03ull))*(.92+.08*Unit(k^Mix(order)));
                    if(Score>Best.Score)Best={P,Score};
                }
                return Best.P;
            };
            // Freeze canonical canopy during all evaluations; no iteration-order
            // influence, owner-cell result equal across adjacent tile views.
            std::vector<Placement> Extra;
            for(int oy=ty-1;oy<=ty+1;++oy)for(int ox=tx-1;ox<=tx+1;++ox){
                auto P=Cohort(ox,oy);if(!P.Id)continue;Extra.push_back(P);
                if(Owns(P,tx,ty)){plan.Items.push_back(P);++plan.OakAccepted;}
            }
            crowns.insert(crowns.end(),Extra.begin(),Extra.end());
        }
    }
    // A narrow bank may lie between every ordinary 5.3m crown anchor.
    // Only an actual shoreline/root-safe seat inside one signed 8m cell
    // can nominate a second, sparse riparian candidate. Existing canonical
    // crowns are immutable vetoes; a losing bank cell never deletes one.
    if(mapped&&coherent&&metrics->HanamiWoodlandExpansion&&metrics->HanamiRiparianNomination&&metrics->Valid()){
        constexpr double Cell=8.,BankSpacing=6.,CanonicalSpacing=4.4,BankHalo=10.;
        const int LX=int(std::floor((minX-BankHalo)/Cell))-1,HX=int(std::ceil((maxX+BankHalo)/Cell))+1;
        const int LY=int(std::floor((minY-BankHalo)/Cell))-1,HY=int(std::ceil((maxY+BankHalo)/Cell))+1;
        std::vector<Placement> Banks;
        for(int J=LY;J<=HY;++J)for(int I=LX;I<=HX;++I){
            const double CX=(I+.5)*Cell,CY=(J+.5)*Cell;
            const auto Center=sample(CX,CY);
            // Distance is only a broad candidate limiter, NEVER wet proof.
            if(!Center.Valid||(!Center.Wet&&Center.DrainageDistanceM>6.5))continue;
            const auto K=Key(I,J,seed,UINT64_C(0x524950415249414e));
            double Best=-1.;Placement Chosen;
            // One physically suitable local bank nomination per signed cell.
            // Finer deterministic seat search is confined to the near-drainage
            // cells; no broad landscape density increase.
            for(double DY:{-3.,-2.,-1.,0.,1.,2.,3.})for(double DX:{-3.,-2.,-1.,0.,1.,2.,3.}){
                const double X=CX+DX,Y=CY+DY;const auto H=sample(X,Y);const auto& B=H.Biome;
                if(!Safe(H,.38,0.)||H.Wet||H.WaterDepthM>.001||H.DrainageDistanceM>=1.9)continue;
                const bool SignatureBank=B.Active&&(B.SignatureCore>.18||B.SignatureGroveIntent>.35||B.SignatureDistrictInterior>.42);
                // A physically dry narrow bank is a different ecological
                // niche even inside the flowering domain. Never replace an
                // actual signature crown, move its root, or spend its mass.
                // The existing reviewed Yoshino source has a strict >=3m
                // drainage gap; do not weaken that native root contract.
                // Use only approved moisture-suited Aspen at a signature
                // bank boundary, not a new broad conifer invasion. Elsewhere
                // the independent riparian species opportunity still applies.
                for(const Role Kind:{Role::Aspen,Role::Spruce}){
                    if(SignatureBank&&Kind!=Role::Aspen)continue;
                    const auto Species=Kind==Role::Aspen?HanamiBankTreeSeats::Species::Aspen:HanamiBankTreeSeats::Species::Spruce;
                    const double Opportunity=HanamiBankTreeSeats::RiparianOpportunity(H,Species);
                    if(Opportunity<=0.)continue;
                    const unsigned First=CrownVariant(Kind,K,H,1.,metrics);
                    // Existing approved native-scale forms only; if selected
                    // form lacks exact bank fit, try the same species' other
                    // forms in its stable sequence, never scale the source.
                    for(unsigned Attempt=0;Attempt<3;++Attempt){
                        const unsigned V=(First+Attempt)%3;const auto* D=metrics->Scan(Kind,V);if(!D)continue;
                        Placement P{Mix(K),K,Assembly::Canopy,Kind,V,X,Y,0.,0.,0.,1.,2.*Pi*Unit(K^8u),1.,0.,.60,.035,Contact::Trunk};
                        P.BankSeat=HanamiBankTreeSeats::Admit(X,Y,H,Species,P.HeelRadiusM,P.Scale,D->WidthM,D->DepthM,D->HeightM,sample);
                        if(!P.BankSeat.Valid)continue;
                        // Keep the actual route and physical owner clearance;
                        // the dedicated riparian guild alone does not consume
                        // upland BiomeAdmits. No other role bypasses that gate.
                        apply(P,H);if(!ArtClear(P))continue;
                        bool Blocked=false;for(const auto& C:crowns){
                            const double Sep=std::max(CanonicalSpacing,C.HeelRadiusM+P.HeelRadiusM);
                            if(std::abs(C.X-X)>=Sep||std::abs(C.Y-Y)>=Sep)continue;
                            if(std::hypot(C.X-X,C.Y-Y)<Sep||PhysicalConflict(C,P)){Blocked=true;break;}
                        }
                        for(const auto& C:midstory)if(PhysicalConflict(C,P)){Blocked=true;break;}
                        for(const auto& C:bedrock)if(PhysicalConflict(C,P)){Blocked=true;break;}
                        if(Blocked)break;
                        // Actual substrate quality and proximity select the
                        // cell's one candidate; variation is bounded and
                        // deterministic, not a second upland lottery.
                        const double Rank=Opportunity+.14*(1.-P.BankSeat.WetProbeM/P.BankSeat.EnvelopeRadiusM)+
                            .025*Unit(K^std::uint64_t(unsigned(Kind)+1u));
                        if(Rank>Best){Best=Rank;Chosen=P;}
                        break;
                    }
                }
            }
            // Refine only the already nominated native-scale root within its
            // own signed cell. Actual dry root and all physical owner vetoes
            // are repeated, not inferred from the original seat. This lets
            // a root safely approach a narrow bank between coarse 1m seats.
            if(Best>=0.){
                const Placement Coarse=Chosen;
                const auto Species=Coarse.Kind==Role::Aspen?HanamiBankTreeSeats::Species::Aspen:HanamiBankTreeSeats::Species::Spruce;
                const auto* D=metrics->Scan(Coarse.Kind,Coarse.Variant);
                const auto WetReach=[&](const Placement& P){
                    const double Stop=P.BankSeat.EnvelopeRadiusM;
                    for(double R=P.BankSeat.RootRadiusM+.125;R<=Stop;R+=.125)
                        for(unsigned A=0;A<16;++A){
                            const double Angle=double(A)*Pi/8.;
                            const auto Q=sample(P.X+R*std::cos(Angle),P.Y+R*std::sin(Angle));
                            if(Q.Valid&&Q.Wet&&std::isfinite(Q.WaterDepthM)&&Q.WaterDepthM>.025)return R;
                        }
                    return 1.e9; // no actually sampled water deeper than the optical wet criterion
                };
                const double OriginalOpportunity=HanamiBankTreeSeats::RiparianOpportunity(sample(Coarse.X,Coarse.Y),Species);
                const double CoarseWet=WetReach(Coarse);
                double NearestWet=CoarseWet,BestOpportunity=OriginalOpportunity;
                if(D)for(int FY=-3;FY<=3;++FY)for(int FX=-3;FX<=3;++FX){
                    if(!FX&&!FY)continue;
                    Placement P=Coarse;P.X+=.25*FX;P.Y+=.25*FY;
                    if(int(std::floor(P.X/Cell))!=I||int(std::floor(P.Y/Cell))!=J)continue;
                    const auto H=sample(P.X,P.Y);const auto& B=H.Biome;
                    if(!Safe(H,.38,0.)||H.Wet||H.WaterDepthM>.001||H.DrainageDistanceM>=1.9)continue;
                    if(B.Active&&(B.SignatureCore>.18||B.SignatureGroveIntent>.35||B.SignatureDistrictInterior>.42)&&P.Kind!=Role::Aspen)continue;
                    const double Opportunity=HanamiBankTreeSeats::RiparianOpportunity(H,Species);
                    if(Opportunity<=0.||Opportunity<.90*OriginalOpportunity)continue;
                    P.BankSeat=HanamiBankTreeSeats::Admit(P.X,P.Y,H,Species,P.HeelRadiusM,P.Scale,D->WidthM,D->DepthM,D->HeightM,sample);
                    if(!P.BankSeat.Valid)continue;
                    apply(P,H);if(!ArtClear(P))continue;
                    bool Blocked=false;for(const auto& C:crowns){
                        const double Sep=std::max(CanonicalSpacing,C.HeelRadiusM+P.HeelRadiusM);
                        if(std::abs(C.X-P.X)>=Sep||std::abs(C.Y-P.Y)>=Sep)continue;
                        if(std::hypot(C.X-P.X,C.Y-P.Y)<Sep||PhysicalConflict(C,P)){Blocked=true;break;}
                    }
                    for(const auto& C:midstory)if(PhysicalConflict(C,P)){Blocked=true;break;}
                    for(const auto& C:bedrock)if(PhysicalConflict(C,P)){Blocked=true;break;}
                    if(Blocked)continue;
                    const double Wet=WetReach(P);
                    // Require a real quarter-metre improvement over the coarse
                    // seat; ties never initiate a movement solely for noise.
                    if(Wet<1.e9&&Wet+.25<=CoarseWet+1.e-8&&(Wet<NearestWet-1.e-8||
                        (std::abs(Wet-NearestWet)<1.e-8&&Opportunity>BestOpportunity))){
                        Chosen=P;NearestWet=Wet;BestOpportunity=Opportunity;
                    }
                }
                Banks.push_back(Chosen);
            }
        }
        // Resolve the immutable nominations once, not a streaming-order
        // cascade. existing canonical halo and adjacent Oak cells cover each
        // owned root and its immediate 6m contender neighbourhood.
        const auto AllBanks=Banks;
        std::erase_if(Banks,[&](const Placement& P){for(const auto& Q:AllBanks)if(Q.Id<P.Id&&std::hypot(Q.X-P.X,Q.Y-P.Y)<BankSpacing)return true;return false;});
        unsigned NativeMature=unsigned(std::count_if(plan.Items.begin(),plan.Items.end(),[](const Placement& P){return Mature(P.Kind);}));
        for(const auto& P:Banks){
            if(!Owns(P,tx,ty))continue; // only committed local owner affects further ecology
            if(NativeMature>=20u)break; // never displace a canonical crown
            plan.Items.push_back(P);crowns.push_back(P);++NativeMature;
        }
    }
    if(layered&&farOnly){if(metrics&&metrics->HorizonCaptureHalo){plan.HorizonCrownHalo=crowns;plan.HorizonMidstoryHalo=midstory;}std::sort(plan.Items.begin(),plan.Items.end(),[](const Placement&a,const Placement&b){return a.Id<b.Id;});return plan;}
    // A root collar is an authored child of its actual tree, not a second
    // unrelated scatter point nor a collision envelope around the crown.
    for(const auto& c:crowns)
    {
        if(c.Kind==Role::OakCohort||c.Kind==Role::Yoshino||c.BankSeat.Valid)continue; // no unqualified procedural root collar on a measured bank seat
        if(c.X<minX-patchHalo||c.X>maxX+patchHalo||c.Y<minY-patchHalo||c.Y>maxY+patchHalo)continue;
        const auto s=sample(c.X,c.Y);
        if(Safe(s,.48,1.5)&&Unit(c.Id^0xaa613ull)<.42+.35*s.Moisture)
        {
            Placement r{Mix(c.Id^0x1563ull),c.AssemblyId,Assembly::Canopy,Role::Root,Variant(Role::Root,c.Id,true),c.X,c.Y,0.,0.,0.,1.,c.Yaw,1.,1.55,.45,.11,Contact::None};
            apply(r,s);if(Accept(r))candidates.push_back(r);
        }
    }
    // Four metre parent lattice with deterministic jitter & landscape-level
    // weighting. Child points inherit parent orientation, scale and role.
    for(int j=int(std::floor((minY-patchHalo-1.5)/PatchStepM))-1;j<=int(std::floor((maxY+patchHalo+1.5)/PatchStepM))+1;++j)
      for(int i=int(std::floor((minX-patchHalo-1.5)/PatchStepM))-1;i<=int(std::floor((maxX+patchHalo+1.5)/PatchStepM))+1;++i)
      {
        const auto k=Key(i,j,seed,0xa774ull);const double x=(i+.5)*PatchStepM+1.4*(Unit(k^0x1ull)-.5),y=(j+.5)*PatchStepM+1.4*(Unit(k^0x2ull)-.5);
        if(x<minX-patchHalo||x>maxX+patchHalo||y<minY-patchHalo||y>maxY+patchHalo)continue;
        const Site s=sample(x,y);const double authoredYaw=2.*Pi*Unit(k^0x3ull),spread=.92+.30*Unit(k^0x4ull);
        const bool local=std::floor(x/TileM)==tx&&std::floor(y/TileM)==ty;if(local)++plan.RootCells;
        if(!Safe(s,.72,1.2)){if(local)++plan.RejectedHabitat;continue;}
        const auto group=Choose(s,Region(x,y,18.,seed,0x19a1ull),Unit(k^0x5ull));
        if(Unit(k^0x6ull)>=group.Weight){if(local)++plan.RejectedHabitat;continue;}
        if(local)++plan.AcceptedAssemblies;
        const double angular=(s.Slope>.22&&group.Group==Assembly::RockRidge)?std::atan2(s.NormalY,s.NormalX)+Pi*.5+.28*(Unit(k^0x19ull)-.5):
            (s.Slope>.26&&group.Group==Assembly::Deadfall)?std::atan2(s.NormalY,s.NormalX)+.70*(Unit(k^0x19ull)-.5):authoredYaw;
        const double co=std::cos(angular),si=std::sin(angular);
        const auto spawn=[&](const auto& children)
        {
            unsigned index=0;
            for(const Child& c:children)
            {
                const auto ck=Mix(k^Mix(++index));
                const double nx=x+spread*(co*c.X-si*c.Y)+.14*(Unit(ck^0x2ull)-.5),ny=y+spread*(si*c.X+co*c.Y)+.14*(Unit(ck^0x3ull)-.5);
                const auto h=sample(nx,ny);
                const bool Ledge=!coherent&&group.Group==Assembly::RockRidge&&index==1&&h.RockPotential>.65&&h.Slope>.34;
                const Role Kind=Ledge?Role::Cliff:c.Kind;
                const double slope=c.How==Contact::Obstacle?.53:Rooted(c.Kind)?.57:Young(c.Kind)?.48:.70;
                if(!Safe(h,slope,c.How==Contact::Obstacle?1.5:.9)){if(local)++plan.RejectedHabitat;continue;}
                Placement p{ck,k,group.Group,Kind,Variant(Kind,ck,c.Interior),nx,ny,0.,0.,0.,1.,angular+.42*(Unit(ck^0x4ull)-.5),c.Scale*(.92+.15*Unit(ck^0x5ull)),(Ledge?2.35:c.Target)*(.90+.18*Unit(ck^0x6ull)),Ledge?.95:c.Heel,Ledge?.36:c.Embed,c.How};
                apply(p,h);if(!Accept(p)){if(local)++plan.RejectedClearance;continue;}
                bool blocked=false;for(const auto& t:crowns)if(std::hypot(p.X-t.X,p.Y-t.Y)<Gap(p.Kind,t.Kind,p.Interaction,t.Interaction,p.HeelRadiusM,t.HeelRadiusM)){blocked=true;break;}
                if(blocked){if(local)++plan.RejectedClearance;continue;}candidates.push_back(p);
            }
        };
        switch(group.Group){case Assembly::FernBed:spawn(FernBed);break;case Assembly::Deadfall:spawn(Deadfall);break;case Assembly::Regrowth:spawn(Regrowth);break;case Assembly::RockRidge:spawn(RockRidge);break;case Assembly::EdgeMeadow:spawn(EdgeMeadow);break;default:break;}
      }
    // A second composition level built from actual local crown spacing and
    // admitted physical parent assets, not a pile of unrelated colored points.
    const auto rank=[](const Placement& p){return std::pair<unsigned,std::uint64_t>{p.SlopePocket?8u:p.Group==Assembly::CC0Visual?6u:p.Group==Assembly::GroundMass?5u:p.Group==Assembly::Scree?7u:Ecological(p.Group)?((p.ParentId||p.Group==Assembly::RiverShelf)?4u:3u):p.Interaction==Contact::Obstacle?0u:Young(p.Kind)?1u:2u,p.Id};};
    const auto overlapMid=[&](const Placement& p){for(const auto& m:midstory)if(PhysicalConflict(p,m))return true;for(const auto& r:bedrock)if(PhysicalConflict(p,r))return true;return false;};
    const auto overlaps=[&](const Placement& p,const Placement& higher){
        if(p.ParentId==higher.Id&&p.Interaction==Contact::None)return false;
        if(p.AssemblyId==higher.AssemblyId&&p.Interaction==Contact::None&&higher.Interaction==Contact::Obstacle)return false;
        return PhysicalConflict(p,higher);
    };
    if(layered)std::erase_if(candidates,overlapMid);
    if(denseGround&&ecology)
    {
        const auto context=[&](double x,double y){
            Ecology::CanopyContext c;
            for(const auto& tree:crowns){const double dx=tree.X-x,dy=tree.Y-y;if(std::abs(dx)>10.||std::abs(dy)>10.)continue;const double d=std::hypot(dx,dy);if(d>10.)continue;
                const auto* CherryScan=metrics&&tree.Kind==Role::Yoshino?metrics->Scan(tree.Kind,tree.Variant):nullptr;
                const double w=CherryScan?std::sqrt(CherryScan->WidthM*CherryScan->DepthM)*tree.Scale:metrics&&metrics->Valid()?(tree.Kind==Role::Aspen?metrics->AspenWidthM[tree.Variant]:metrics->SpruceWidthM[tree.Variant])*tree.Scale:5.*tree.Scale;
                c.Add(d,w,tree.Kind==Role::Aspen||tree.Kind==Role::Yoshino);}
            return c;
        };
        const auto eligible=[&](const Placement& p,const Site& h,double slope,double gap){
            if(!Safe(h,slope,gap)||h.Wet||h.WaterDepthM>.001||!Accept(p)||overlapMid(p))return false;
            for(const auto& t:crowns){if(p.ParentId==t.Id&&p.Interaction==Contact::None)continue;
                if(PhysicalConflict(p,t))return false;}
            return true;
        };
        // Parent candidates occupy the same global signed lattice regardless
        // of streaming order. Parent cells are sparse and ecological; only
        // true dry gaps or fitted long western/eastern slope pieces qualify.
        constexpr double Step=7.5;
        for(int j=int(std::floor((minY-8.5)/Step));j<=int(std::floor((maxY+8.5)/Step));++j)
          for(int i=int(std::floor((minX-8.5)/Step));i<=int(std::floor((maxX+8.5)/Step));++i)
          {
            const auto k=Key(i,j,seed,0xd14f3ull);const double x=(i+.5)*Step+2.4*(Unit(k^0x14ull)-.5),y=(j+.5)*Step+2.4*(Unit(k^0x26ull)-.5);
            if(x<minX-8.2||x>maxX+8.2||y<minY-8.2||y>maxY+8.2)continue;
            const Site h=sample(x,y);if(!Safe(h,.49,1.7)||h.Wet||h.WaterDepthM>.001)continue;
            const auto c=context(x,y);const double roll=Unit(k^0x52ull);Placement p;
            if(roll<.80*Ecology::SuccessionWeight(h,c))
            {
                const double broad=std::clamp(.22+.52*c.BroadleafShare()+.17*h.Moisture-.13*h.Exposure,.24,.86);
                Role role=Unit(k^0x118bull)<broad?Role::AspenYoung:Role::SpruceYoung;
                unsigned variant=0;
                const unsigned alder=unsigned(k%2u); // only the two actual observed saplings
                if(role==Role::AspenYoung&&AlderHabitat(h,Region(x,y,21.,seed,0xa17eull),metrics,alder)&&Unit(k^0x8d1bull)<.58)
                {role=Role::AlderYoung;variant=alder;}
                const auto* dim=metrics?metrics->Scan(role,variant):nullptr;const double height=dim?dim->HeightM:2.5;
                const double target=1.4+1.9*Unit(k^0x13full);
                const double scale=StaticYoung(role)?AlderNativeScale(k):std::clamp(target/height,.72,1.35);
                p={Mix(k),k,Assembly::GapSuccession,role,variant,x,y,0.,0.,0.,1.,2.*Pi*Unit(k^0x444ull),scale,0.,.30,.025,Contact::Trunk};
            }
            else if(roll>.80&&Unit(k^0x70ull)<.83*Ecology::DeadfallWeight(h,c))
            {
                const double yaw=h.Slope>.08?std::atan2(h.NormalY,h.NormalX)+.48*(Unit(k^0x32ull)-.5):2.*Pi*Unit(k^0x3full);
                const double target=4.0+1.45*Unit(k^0x51ull);
                Role wood=Role::Deadwood;
                if(metrics&&metrics->CC0Production){if(Unit(k^0x4cc01ull)<.78&&metrics->Scan(Role::ScanDeadfall,0))wood=Role::ScanDeadfall;}
                const auto* d=metrics?metrics->Scan(wood,0):nullptr;
                // Native target scaling caps at2; use that exact effective
                // length when measuring endpoints and collision clearance.
                const double length=d?std::min(2.,target/std::max({d->WidthM,d->DepthM,d->HeightM}))*std::max(d->WidthM,d->DepthM):target;
                const double width=d?std::min(2.,target/std::max({d->WidthM,d->DepthM,d->HeightM}))*std::min(d->WidthM,d->DepthM):.70;
                const double axis=yaw+(d&&d->DepthM>d->WidthM?Pi*.5:0.);
                if(!Ecology::FitsAxis(sample,h,x,y,axis,.5*length,.5*width,.22))continue;
                p={Mix(k),k,Assembly::LargeDeadfall,wood,0,x,y,0.,0.,0.,1.,yaw,1.,target,.52*length,.17,Contact::Obstacle};
                p.HalfLengthM=.5*length;p.HalfWidthM=.5*width;p.FootprintYaw=axis;
            }
            else if(!coherent&&h.RockPotential>.65&&h.Slope>.18&&Unit(k^0x8a1ull)<.44*h.RockPotential)
            {
                const double yaw=std::atan2(h.NormalY,h.NormalX)+Pi*.5;
                const double target=4.8+2.3*Unit(k^0x11full);const auto* d=metrics?metrics->Scan(Role::Cliff,0):nullptr;
                const double extent=d?std::min(2.,target/std::max({d->WidthM,d->DepthM,d->HeightM}))*std::max(d->WidthM,d->DepthM):target;
                const double width=d?std::min(2.,target/std::max({d->WidthM,d->DepthM,d->HeightM}))*std::min(d->WidthM,d->DepthM):1.1;
                const double axis=yaw+(d&&d->DepthM>d->WidthM?Pi*.5:0.);
                if(!Ecology::FitsAxis(sample,h,x,y,axis,extent*.50,width*.50,.30))continue;
                p={Mix(k),k,Assembly::RockCompanion,Role::Cliff,0,x,y,0.,0.,0.,1.,yaw,1.,target,.51*extent,.22,Contact::Obstacle};
                p.HalfLengthM=.5*extent;p.HalfWidthM=.5*width;p.FootprintYaw=axis;
            }
            else continue;
            apply(p,h);if(eligible(p,h,.49,1.7))candidates.push_back(p);
          }
        // Distinct geological nomination: rocky terrain can host a fitted
        // ledge even when the separate succession generator selected a tree.
        // Physical precedence and measured shape clearance resolve overlap;
        // terrain dry/slope/15-sample fit requirements remain identical.
        constexpr double GeologyStep=9.4;
        if(!coherent)for(int j=int(std::floor((minY-8.5)/GeologyStep));j<=int(std::floor((maxY+8.5)/GeologyStep));++j)
          for(int i=int(std::floor((minX-8.5)/GeologyStep));i<=int(std::floor((maxX+8.5)/GeologyStep));++i)
          {
            const auto k=Key(i,j,seed,0xb313full);const double x=(i+.5)*GeologyStep+3.0*(Unit(k^0x14ull)-.5),y=(j+.5)*GeologyStep+3.0*(Unit(k^0x26ull)-.5);
            if(x<minX-8.2||x>maxX+8.2||y<minY-8.2||y>maxY+8.2)continue;
            const Site h=sample(x,y);if(!Safe(h,.49,1.7)||h.Wet||h.WaterDepthM>.001||h.RockPotential<=.65||h.Slope<=.18||Unit(k^0xa13bull)>.65*h.RockPotential)continue;
            const double yaw=std::atan2(h.NormalY,h.NormalX)+Pi*.5;
            const double target=4.8+2.3*Unit(k^0x11full);const auto* d=metrics?metrics->Scan(Role::Cliff,0):nullptr;
            const double scale=d?std::min(2.,target/std::max({d->WidthM,d->DepthM,d->HeightM})):1.;
            const double length=d?scale*std::max(d->WidthM,d->DepthM):target,width=d?scale*std::min(d->WidthM,d->DepthM):1.1;
            const double axis=yaw+(d&&d->DepthM>d->WidthM?Pi*.5:0.);
            if(!Ecology::FitsAxis(sample,h,x,y,axis,.5*length,.5*width,.30))continue;
            Placement p{Mix(k),k,Assembly::RockCompanion,Role::Cliff,0,x,y,0.,0.,0.,1.,yaw,1.,target,.51*length,.22,Contact::Obstacle};
            p.HalfLengthM=.5*length;p.HalfWidthM=.5*width;p.FootprintYaw=axis;
            apply(p,h);if(eligible(p,h,.49,1.7))candidates.push_back(p);
          }
        // Root plates are exposed storm-fall structures, not interchangeable
        // log shapes. Give their much wider native footprint a separate sparse
        // nomination lattice, especially on damp, gentle, sheltered ground.
        // Identical physical precedence, 15 terrain samples and dry clearance
        // still decide admission. No change to terrain or canonical trunks.
        if(metrics&&metrics->CC0Production)if(const auto* d=metrics->Scan(Role::ScanRoot,0))
        {
            constexpr double RootStep=10.5;
            for(int j=int(std::floor((minY-8.5)/RootStep));j<=int(std::floor((maxY+8.5)/RootStep));++j)
              for(int i=int(std::floor((minX-8.5)/RootStep));i<=int(std::floor((maxX+8.5)/RootStep));++i)
              {
                const auto k=Key(i,j,seed,0xcc028ull);
                const double x=(i+.5)*RootStep+3.*(Unit(k^1ull)-.5),y=(j+.5)*RootStep+3.*(Unit(k^2ull)-.5);
                if(x<minX-8.2||x>maxX+8.2||y<minY-8.2||y>maxY+8.2)continue;
                const auto h=sample(x,y);
                if(!Safe(h,.28,2.5)||h.Wet||h.WaterDepthM>.001||h.Moisture<.48||h.CanopyPotential<.25||Unit(k^3ull)>.25+.35*h.Moisture)continue;
                const double scale=.90+.10*Unit(k^4ull);
                const double length=std::max(d->WidthM,d->DepthM)*scale,width=std::min(d->WidthM,d->DepthM)*scale;
                const double yaw=2.*Pi*Unit(k^5ull),axis=yaw+(d->DepthM>d->WidthM?Pi*.5:0.);
                if(!Ecology::FitsAxis(sample,h,x,y,axis,.5*length,.5*width,.22))continue;
                Placement q{Mix(k),k,Assembly::LargeDeadfall,Role::ScanRoot,0,x,y,0.,0.,0.,1.,yaw,scale,0.,.52*length,.17,Contact::Obstacle};
                q.HalfLengthM=.5*length;q.HalfWidthM=.5*width;q.FootprintYaw=axis;
                apply(q,h);if(eligible(q,h,.28,2.5))candidates.push_back(q);
              }
        }
        // Freeze candidate root admission before any companions. Distinct
        // children depend on a real admitted root, not merely a selected seed.
        auto roots=candidates;
        std::sort(roots.begin(),roots.end(),[&](const Placement&a,const Placement&b){return rank(a)<rank(b);});
        std::vector<Placement> admitted;
        for(const auto& p:roots){if(!(Ecological(p.Group)||DeadfallRole(p.Kind)||p.Kind==Role::Cliff||(p.Kind==Role::Stone&&p.Interaction==Contact::Obstacle)))continue;
            bool blocked=false;for(const auto& prior:roots){if(rank(prior)>=rank(p))break;if(overlaps(p,prior)){blocked=true;break;}}if(!blocked)admitted.push_back(p);}
        const auto attach=[&](const Placement& parent,Assembly group,Role kind,unsigned index,double x,double y,double target,double scale,double heel,double embed,Contact how,bool interior){
            if(x<minX-1.9||x>maxX+1.9||y<minY-1.9||y>maxY+1.9)return;
            const auto key=Mix(parent.Id^Mix(0x418100ull+index));const auto h=sample(x,y);
            Placement p{key,parent.AssemblyId,group,kind,Variant(kind,key,interior),x,y,0.,0.,0.,1.,parent.Yaw+2.*Pi*Unit(key^0x5ull),scale,target,heel,embed,how,parent.Id};
            apply(p,h);if(eligible(p,h,Rooted(kind)?.57:.58,1.55))candidates.push_back(p);
        };
        for(const auto& parent:crowns)
        {
            const Site h=sample(parent.X,parent.Y);if(Unit(parent.Id^0x314eull)>Ecology::TrunkBedWeight(h,parent.Kind==Role::Aspen))continue;
            const double angle=parent.Yaw+Pi*.6*Unit(parent.Id^0xa1ull),co=std::cos(angle),si=std::sin(angle);
            const double growth=parent.Kind==Role::Aspen?1.16:.95;
            // Actual parent trunk -> exposed root spur + fungal/moist stone
            // at collar + grouped living leaves under its canopy fringe.
            attach(parent,Assembly::TrunkGrove,Role::Root,1,parent.X+.91*co,parent.Y+.91*si,1.15*growth,1.,.27,.075,Contact::None,true);
            attach(parent,Assembly::TrunkGrove,Role::Moss,2,parent.X+.66*co-.43*si,parent.Y+.66*si+.43*co,.46,1.,.17,.035,Contact::None,true);
            for(unsigned n=0;n<3;++n){const double a=angle+(.46+double(n)*.64);const double radius=1.30+.38*double(n);
                attach(parent,Assembly::TrunkGrove,Role::Fern,4+n,parent.X+radius*std::cos(a),parent.Y+radius*std::sin(a),0.,1.05*growth,.15,.01,Contact::Rooted,true);}
        }
        for(const auto& parent:admitted)
        {
            const auto* dims=metrics?metrics->Scan(parent.Kind,parent.Variant):nullptr;
            const double axis=parent.Yaw+(dims&&dims->DepthM>dims->WidthM?Pi*.5:0.);
            const double co=std::cos(axis),si=std::sin(axis);
            const Assembly group=parent.Group==Assembly::GapSuccession?Assembly::GapSuccession:DeadfallRole(parent.Kind)?Assembly::LargeDeadfall:Assembly::RockCompanion;
            const bool log=DeadfallRole(parent.Kind);
            const double radius=log?std::max(1.2,parent.HeelRadiusM*.72):parent.Kind==Role::Cliff?1.50:.76;
            // Attach siblings along a fitted parent rather than random piles.
            for(unsigned n=0;n<3;++n){const double along=(double(n)-1.)*radius*.72,side=(n%2?1.:-1.)*(log?.65:.55);
                attach(parent,group,Role::Moss,20+n,parent.X+along*co-side*si,parent.Y+along*si+side*co,.36+.10*double(n),1.,.16,.05,Contact::None,true);
                attach(parent,group,Role::Fern,30+n,parent.X+along*co-(side+(side>0?.72:-.72))*si,parent.Y+along*si+(side+(side>0?.72:-.72))*co,0.,1.04,.17,.01,Contact::Rooted,true);}
            if(log)attach(parent,group,Role::Root,40,parent.X-radius*co,parent.Y-radius*si,.95,1.,.24,.065,Contact::None,true);
        }
        // Meandering dry bank shelves: coherent ferns and stones parallel to
        // natural contour, without new blockers or changes to the stream.
        constexpr double BankStep=3.5;
        for(int j=int(std::floor(minY/BankStep))-1;j<=int(std::floor(maxY/BankStep))+1;++j)for(int i=int(std::floor(minX/BankStep))-1;i<=int(std::floor(maxX/BankStep))+1;++i){
            const auto k=Key(i,j,seed,0x76c1ull);const double x=(i+.5)*BankStep+1.2*(Unit(k^0x11ull)-.5),y=(j+.5)*BankStep+1.2*(Unit(k^0x22ull)-.5);
            if(x<minX-1.8||x>maxX+1.8||y<minY-1.8||y>maxY+1.8)continue;
            const auto h=sample(x,y);if(!Safe(h,.55,1.7)||h.Wet||h.WaterDepthM>.001||Unit(k^0x3ull)>.75*Ecology::RiverShelfWeight(h))continue;
            Placement p=MassPlant(k,k,x,y,h,.62,metrics);p.Group=Assembly::RiverShelf;p.Id=Mix(k^0x914ull);p.Yaw=std::atan2(h.NormalY,h.NormalX)+Pi*.5;
            // Small actual observed alder seedling replaces only a non-solid
            // visual bank choice; never its own false trunk blocker.
            if(AlderHabitat(h,Region(x,y,15.,seed,0x191aull),metrics,2)&&Unit(k^0x87ull)<.34)
            {p.Kind=Role::AlderYoung;p.Variant=2;p.Scale=AlderNativeScale(k);p.TargetLengthM=0.;p.HeelRadiusM=.16;p.EmbedM=.012;p.Z=h.HeightM-p.EmbedM;p.Interaction=Contact::None;p.Yaw=2.*Pi*Unit(k^0x78ull);}
            if(eligible(p,h,.55,1.7))candidates.push_back(p);
        }
    }
    if(geological&&denseGround)
    {
        for(const auto& parent:bedrock)
        {
            if(parent.ParentId||parent.X<minX-8.||parent.X>maxX+8.||parent.Y<minY-8.||parent.Y>maxY+8.)continue;
            const double co=std::cos(parent.FootprintYaw),si=std::sin(parent.FootprintYaw);
            // Loose nested chips follow the exposed downhill toe and fade
            // toward neighbouring soil; not large smooth balls on top of rock.
            for(unsigned i=0;i<8;++i)
            {
                const auto k=Mix(parent.Id^Mix(0x67e04ull+i));
                const double along=(2.*Unit(k^1ull)-1.)*(parent.HalfLengthM+.45);
                const double downslope=(-si*parent.NX+co*parent.NY)>=0.?1.:-1.;
                const double downhill=(i<6?downslope:-downslope)*(parent.HalfWidthM+.22+.85*Unit(k^2ull));
                const double x=parent.X+along*co-downhill*si,y=parent.Y+along*si+downhill*co;
                const auto h=sample(x,y);if(!h.Valid||h.RockPotential<.30)continue;
                const Role role=Unit(k^3ull)<.20+.65*h.Moisture?Role::Moss:Role::Stone;
                const unsigned v=Variant(role,k,false);
                Placement q;
                if(!MakeRock(q,sample,h,*metrics,role,v,Mix(k),parent.AssemblyId,x,y,parent.FootprintYaw+2.*Pi*Unit(k^4ull),
                    .17+.26*Unit(k^5ull),Assembly::Scree,.47,.85,1.55,Contact::None))continue;
                q.ParentId=parent.Id;q.Geology=GeologyBand::Scree;q.HabitatPriority=h.RockPotential;
                bool blocked=!Accept(q)||overlapMid(q);
                for(const auto& t:crowns)if(PhysicalConflict(q,t)){blocked=true;break;}
                if(!blocked)candidates.push_back(q);
            }
        }
    }
    // A distinct, lower-priority ecologically coherent near-ground layer
    // fills the empty spaces around the original authored macro-assemblies.
    // No new collision obstacle; mature and original assembly IDs unchanged.
    const double massStep=layered?.86:GroundMassStepM;
    if(denseGround)for(int j=int(std::floor((minY-2.)/massStep));j<=int(std::floor((maxY+2.)/massStep));++j)
      for(int i=int(std::floor((minX-2.)/massStep));i<=int(std::floor((maxX+2.)/massStep));++i)
      {
        const auto k=Key(i,j,seed,0x613abull);
        const double x=(i+.5)*massStep+(layered?.42:.54)*(Unit(k^0x179ull)-.5),y=(j+.5)*massStep+(layered?.42:.54)*(Unit(k^0x42ull)-.5);
        if(x<minX-1.8||x>maxX+1.8||y<minY-1.8||y>maxY+1.8)continue;
        const double warpX=2.1*(Region(x,y,15.,seed,0xb23aull)-.5),warpY=2.1*(Region(x,y,15.,seed,0x21a3ull)-.5);
        const double region=Region(x+warpX,y+warpY,8.5,seed,0x9231ull),local=Region(x,y,2.8,seed,0x18f7ull);
        const double roll=Unit(k^0x22b1ull);if(roll>.90)continue;
        const Site h=sample(x,y);
        const bool hanami=h.Biome.Active&&h.Biome.HanamiFloor>0.&&metrics&&metrics->Yoshino&&metrics->Valid();
        const bool canopyResponse=(layered&&metrics->CanopyGroundResponse)||hanami;
        double light=-1.,admission=MassHabitat(h,region,local,layered);Role selected=Role::Count;
        if(canopyResponse&&Safe(h,.57,1.4)&&!h.Wet&&h.WaterDepthM<=.001){
            light=GroundLightAt(x,y,h,*metrics,crowns,midstory);
            auto response=Ecology::GroundCommunity(h,light,region,local,admission);
            if(hanami){
                bool flowerSource=false;for(unsigned V=0;V<Variants(Role::Flower);++V)flowerSource|=metrics->Scan(Role::Flower,V)!=nullptr;
                const double blossoms=Region(x+warpX,y+warpY,7.2,seed,0x48414e41ull);
                response=HanamiSpringFloor::Compose(h,light,blossoms,local,h.Biome.HanamiFloor,response,flowerSource);
            }
            admission=response.RootedAdmission();
            if(roll<response.Grass)selected=Role::Grass;
            else if(roll<response.Grass+response.Fern)selected=Role::Fern;
            else if(roll<admission)selected=Role::Flower;
            if(x>=minX&&x<maxX&&y>=minY&&y<maxY){const auto band=GroundLightBand(light);++plan.CanopyGroundOpportunity[band];if(selected==Role::Count)++plan.CanopyGroundUnplanted[band];}
        }
        const bool standard=Safe(h,.57,1.4)&&!h.Wet&&h.WaterDepthM<=.001&&roll<=admission&&(!canopyResponse||selected!=Role::Count);
        const auto parent=Key(int(std::floor((x+warpX)/4.5)),int(std::floor((y+warpY)/4.5)),seed,0x16dfull);
        Placement p;
        if(standard){
            p=MassPlant(k,parent,x,y,h,local,metrics,selected,light);
            p.GroundCanopyLight=light;
            p.HabitatPriority=admission+.10*Unit(k^0x8c11ull);
        }else{
            if(!layered||!metrics->SlopePockets||h.Slope<=.57)continue;
            const double patch=Region(x+warpX,y+warpY,4.8,seed,0x1c41ull);
            const double fertility=std::clamp(.20+.65*h.Moisture+.20*h.FernPotential-.40*h.RockPotential,0.,1.);
            const double slopeAdmission=Smooth(std::clamp((patch-.31)/.50,0.,1.))*(.16+.40*fertility);
            if(roll>slopeAdmission||!StableSlopePocket(h,x,y,sample)||!SlopePocketPlant(p,k,parent,x,y,h,patch,*metrics))continue;
        }
        if(!Accept(p))continue;
        bool blocked=false;
        for(const auto& t:crowns)if(std::hypot(p.X-t.X,p.Y-t.Y)<Gap(p.Kind,t.Kind,p.Interaction,t.Interaction,p.HeelRadiusM,t.HeelRadiusM)){blocked=true;break;}
        if(!blocked)candidates.push_back(p);
      }
    // CC0 layers use the actual admitted source sizes. Medium underwood is
    // a sparse regional gap/edge colony, micro growth a distinct fringe,
    // never a substitute for broad fern cover. No authored source is enlarged
    // into a different ecological role. Native-only opt-in until render proof.
    if(denseGround&&ecology&&metrics&&metrics->CC0Production)
    {
        constexpr double Step=2.15;
        for(int j=int(std::floor((minY-2.)/Step));j<=int(std::floor((maxY+2.)/Step));++j)
          for(int i=int(std::floor((minX-2.)/Step));i<=int(std::floor((maxX+2.)/Step));++i)
          {
            const auto k=Key(i,j,seed,0xcc021ull);
            const double x=(i+.5)*Step+.9*(Unit(k^1ull)-.5),y=(j+.5)*Step+.9*(Unit(k^2ull)-.5);
            if(x<minX-1.8||x>maxX+1.8||y<minY-1.8||y>maxY+1.8)continue;
            const auto h=sample(x,y);if(!Safe(h,.46,2.)||h.Wet||h.WaterDepthM>.001)continue;
            const double colony=Region(x,y,11.,seed,0xcc022ull);
            const double light=std::clamp(.25+.30*h.Exposure+.32*(1.-h.CanopyPotential),0.,1.);
            const double canopyLight=metrics->CanopyGroundResponse?GroundLightAt(x,y,h,*metrics,crowns,midstory):-1.;
            const double shrubAdmission=metrics->CanopyGroundResponse?(.12+.70*colony)*Ecology::GroundCommunity(h,canopyLight,colony,.5).Shrub:(.12+.70*colony)*(.28+.68*h.Moisture)*(.45+.55*light);
            if(Unit(k^3ull)>shrubAdmission)continue;
            const unsigned v=unsigned(k%Variants(Role::ShrubMiddle));const auto* d=metrics->Scan(Role::ShrubMiddle,v);if(!d)continue;
            const double scale=.93+.14*Unit(k^4ull);
            Placement q{Mix(k^0xcc023ull),k,Assembly::CC0Visual,Role::ShrubMiddle,v,x,y,0.,0.,0.,1.,2.*Pi*Unit(k^5ull),scale,0.,.33*std::max(d->WidthM,d->DepthM)*scale,.015,Contact::Rooted};
            q.HabitatPriority=.8+colony+.3*h.Moisture;q.GroundCanopyLight=canopyLight;apply(q,h);
            bool blocked=!Accept(q);for(const auto& t:crowns)if(PhysicalConflict(q,t)){blocked=true;break;}
            if(!blocked)candidates.push_back(q);
          }
        // Tiny actual moss is concentrated around real trunks/deadfall; only
        // a handful of centimetres per plant. The colony is a localized
        // decorative group, not a painted carpet and not a giant moss boulder.
        for(const auto& t:crowns)
        {
            if(t.X<minX-2.||t.X>maxX+2.||t.Y<minY-2.||t.Y>maxY+2.)continue;
            const auto h=sample(t.X,t.Y);if(!Safe(h,.46,2.)||h.Wet||h.Moisture<.47||Unit(t.Id^0xcc024ull)>.60*h.Moisture)continue;
            const double angle=t.Yaw+2.*Pi*Unit(t.Id^0xcc025ull);
            for(unsigned n=0;n<8;++n)
            {
                const auto k=Mix(t.Id^Mix(0xcc026ull+n));const bool moss=n<4;
                const double a=angle+(moss?.12*n:.43*n),radius=moss?.92+.04*Unit(k^1ull):1.35+.23*(n-4);
                const double x=t.X+radius*std::cos(a),y=t.Y+radius*std::sin(a);
                const auto qh=sample(x,y);if(!Safe(qh,.46,2.)||qh.Wet||qh.WaterDepthM>.001)continue;
                const Role role=moss?Role::LivingMoss:(n%2?Role::Nettle:Role::ShrubFringe);
                const double canopyLight=metrics->CanopyGroundResponse?GroundLightAt(x,y,qh,*metrics,crowns,midstory):-1.;
                if(metrics->CanopyGroundResponse){
                    const auto response=Ecology::GroundCommunity(qh,canopyLight,.65,.70);
                    const double retain=role==Role::LivingMoss?response.Moss:role==Role::Nettle?response.Nettle:response.Shrub;
                    if(Unit(k^0xcca27ull)>retain)continue;
                }
                const unsigned v=Variant(role,k,true);const auto* d=metrics->Scan(role,v);if(!d)continue;
                const double scale=.92+.16*Unit(k^2ull);
                Placement q{Mix(k^3ull),t.AssemblyId,Assembly::CC0Visual,role,v,x,y,0.,0.,0.,1.,2.*Pi*Unit(k^4ull),scale,0.,std::max(.012,.32*std::max(d->WidthM,d->DepthM)*scale),.002,Contact::Rooted,t.Id};
                q.HabitatPriority=.2+qh.Moisture+.25*Unit(k^5ull);q.GroundCanopyLight=canopyLight;apply(q,qh);
                bool blocked=!Accept(q);for(const auto& other:crowns)if(other.Id!=t.Id&&PhysicalConflict(q,other)){blocked=true;break;}
                if(!blocked)candidates.push_back(q);
            }
        }
    }
    // Pairwise priority suppression over a stable halo, not accepted-order
    // dependent. A neighbour with a higher immutable key reserves its heel.
    // This guarantees seam agreement even when tiles stream out of order.
    std::sort(candidates.begin(),candidates.end(),[&](const Placement& a,const Placement& b){return rank(a)<rank(b);});
    std::vector<Placement> optionalMass,optionalCC0,optionalScree,optionalSlope;
    for(const auto& p:candidates)
    {
        if(!Owns(p,tx,ty))continue;bool blocked=overlapMid(p);
        for(const auto& higher:candidates)
        {
            if(rank(higher)>=rank(p))break;
            if(overlaps(p,higher)){blocked=true;break;}
        }
        if(blocked){++plan.RejectedSuperseded;continue;}
        if(p.SlopePocket){optionalSlope.push_back(p);continue;}
        if(p.Group==Assembly::GroundMass){optionalMass.push_back(p);continue;}
        if(p.Group==Assembly::Scree){optionalScree.push_back(p);continue;}
        if(p.Group==Assembly::CC0Visual){optionalCC0.push_back(p);continue;}
        if(plan.Items.size()>=TileBudget){++plan.Truncated;continue;}
        plan.Items.push_back(p);
    }
    plan.GroundMassRequested=unsigned(optionalMass.size());
    // Preserve at least 80% of available low-layer capacity for broad
    // authored fern/grass coverage; stratify new roles within the balance.
    plan.CC0Requested=unsigned(optionalCC0.size());
    const auto available=TileBudget-plan.Items.size();
    const auto cc0Capacity=std::min<std::size_t>(optionalCC0.size(),std::max(available/5,available>optionalMass.size()?available-optionalMass.size():0));
    auto acceptedCC0=AdmitGroundMass(seed^0xcc027ull,tx,ty,std::move(optionalCC0),cc0Capacity);
    plan.CC0BudgetRejected=plan.CC0Requested-unsigned(acceptedCC0.size());
    auto acceptedMass=AdmitGroundMass(seed,tx,ty,std::move(optionalMass),available-acceptedCC0.size());
    // Never trade away a rooted plant for a decorative chip. Fill only
    // spare low-layer capacity, no more than 24 chips per tile.
    plan.ScreeRequested=unsigned(optionalScree.size());
    const auto screeCapacity=std::min<std::size_t>(24,available-acceptedCC0.size()-acceptedMass.size());
    auto acceptedScree=AdmitGroundMass(seed^0x67e05ull,tx,ty,std::move(optionalScree),screeCapacity);
    plan.ScreeBudgetRejected=plan.ScreeRequested-unsigned(acceptedScree.size());
    plan.Items.insert(plan.Items.end(),acceptedCC0.begin(),acceptedCC0.end());
    plan.GroundMassBudgetRejected=plan.GroundMassRequested-unsigned(acceptedMass.size());
    plan.Items.insert(plan.Items.end(),acceptedMass.begin(),acceptedMass.end());
    plan.Items.insert(plan.Items.end(),acceptedScree.begin(),acceptedScree.end());
    // This transition layer consumes only room left after the existing rooted
    // and geology admissions. It never displaces old cohorts or raises cap.
    plan.SlopePocketRequested=unsigned(optionalSlope.size());
    const auto slopeCapacity=std::min<std::size_t>(24,TileBudget-plan.Items.size());
    auto acceptedSlope=AdmitGroundMass(seed^0x1c42ull,tx,ty,std::move(optionalSlope),slopeCapacity);
    plan.SlopePocketAccepted=unsigned(acceptedSlope.size());
    plan.Items.insert(plan.Items.end(),acceptedSlope.begin(),acceptedSlope.end());
    // The typed long-walk planner asks only for original physical owners.
    // All canonical/optional budget admissions above are identical. The
    // admitted scope excludes any late replacement/experimental source and
    // later V8 fern/understory/meadow, broad field and guild recovery
    // children are nonblocking Rooted/None; every canonical physical owner
    // has already passed the same original budgets.
    if(physicalRouteOnly&&metrics&&metrics->HanamiSpringHabitatV8&&!metrics->GroundArtTrial&&!metrics->GroundArtVariations&&
       !metrics->MossColonies&&!metrics->BeachRoseTrial&&!metrics->HanamiUnderstoryGuilds&&
       std::none_of(plan.Items.begin(),plan.Items.end(),[](const Placement& Item){return Item.Kind==Role::Fern&&(Item.Interaction==Contact::Trunk||Item.Interaction==Contact::Obstacle);})){
        std::erase_if(plan.Items,[](const Placement& Item){return Item.Interaction!=Contact::Trunk&&Item.Interaction!=Contact::Obstacle;});
        std::sort(plan.Items.begin(),plan.Items.end(),[](const Placement& a,const Placement& b){return a.Id<b.Id;});
        return plan;
    }
    // New actual geometry is append-only, filling spare capacity after every
    // existing root, parent, scan, and scree admission is complete. Keep a
    // conservative seam margin so no adjacent tile can claim the same heel.
    if(denseGround&&ecology&&metrics&&metrics->GroundArtTrial&&!farOnly)
    {
        const GroundArtCandidate::Admission admission{true,true,true}; // from native exact gate
        constexpr double Step=1.8;
        std::vector<Placement> accents;
        for(int j=int(std::floor(minY/Step));j<=int(std::floor(maxY/Step));++j)
        for(int i=int(std::floor(minX/Step));i<=int(std::floor(maxX/Step));++i)
        {
            const auto k=Key(i,j,seed,0x6a0761ull);
            const double x=(i+.5)*Step+.55*(ForestArt::Unit(k^1ull)-.5),y=(j+.5)*Step+.55*(ForestArt::Unit(k^2ull)-.5);
            if(x<minX+1.2||x>maxX-1.2||y<minY+1.2||y>maxY-1.2)continue;
            const auto h=sample(x,y);if(!Safe(h,.46,2.)||h.Wet||h.WaterDepthM>.001)continue;
            const auto choice=GroundArtCandidate::Pick(admission,{h.Moisture,h.CanopyPotential,h.Exposure,h.Slope,h.WaterDepthM,true,false,true},
                static_cast<std::uint32_t>(k),static_cast<std::uint32_t>(Key(int(std::floor(x/5.)),int(std::floor(y/5.)),seed,0x6a0762ull)),0);
            if(choice.Kind==GroundArtCandidate::Role::None)continue;
            const Role role=choice.Kind==GroundArtCandidate::Role::Branch?Role::GroundBranch:
                choice.Kind==GroundArtCandidate::Role::Tuft?Role::GroundTuft:Role::GroundCelandine;
            const auto* d=metrics->Scan(role,choice.Variant);if(!d){++plan.GroundAccentRejected;continue;}
            const double scale=.92+.16*ForestArt::Unit(k^3ull),radius=.5*std::hypot(d->WidthM,d->DepthM)*scale;
            if(radius>.78){++plan.GroundAccentRejected;continue;}
            const bool branch=role==Role::GroundBranch;
            // No invisible obstacle: only genuinely low seated branches.
            // Larger forked specimen remains unplaced until a real body/contact
            // owner is qualified. No synthetic fracture or pretend collision.
            const double embed=branch?std::max(.012,d->HeightM*scale-.08):.002;
            if(branch&&(h.Slope>.24||embed>.065)){++plan.GroundAccentRejected;continue;}
            Placement p{Mix(k^0x6a0763ull),k,Assembly::GroundAccent,role,choice.Variant,x,y,0.,0.,0.,1.,2.*Pi*ForestArt::Unit(k^4ull),
                scale,0.,radius,embed,branch?Contact::None:Contact::Rooted};
            apply(p,h);
            bool blocked=!Accept(p);
            // Existing accepted geometry plus the complete cross-seam halo
            // reserve the actual footprint. New candidates cannot displace it.
            for(const auto& prior:crowns)if(PhysicalConflict(p,prior)){blocked=true;break;}
            for(const auto& prior:candidates)if(PhysicalConflict(p,prior)){blocked=true;break;}
            for(const auto& prior:plan.Items)if(PhysicalConflict(p,prior)){blocked=true;break;}
            // The physical support plane is evaluated at the actual rotated
            // bounding rectangle corners before admitting a shallow scan.
            const double co=std::cos(p.Yaw),si=std::sin(p.Yaw),dot=co*h.NormalX+si*h.NormalY;
            const double ax=co-dot*h.NormalX,ay=si-dot*h.NormalY,az=-dot*h.NormalZ;
            const double len=std::sqrt(ax*ax+ay*ay+az*az);if(len<1.e-8){++plan.GroundAccentRejected;continue;}
            const double ux=ax/len,uy=ay/len,uz=az/len;
            const double vx=h.NormalY*uz-h.NormalZ*uy,vy=h.NormalZ*ux-h.NormalX*uz,vz=h.NormalX*uy-h.NormalY*ux;
            for(double a:{-1.,1.})for(double b:{-1.,1.}){
                const double xx=a*.5*d->WidthM*scale,yy=b*.5*d->DepthM*scale;
                const auto q=sample(x+ux*xx+vx*yy,y+uy*xx+vy*yy);
                const double expected=h.HeightM+uz*xx+vz*yy;
                if(!Safe(q,.46,2.)||q.Wet||q.WaterDepthM>.001||std::abs(q.HeightM-expected)>(branch?.022:.055))blocked=true;
            }
            if(blocked){++plan.GroundAccentRejected;continue;}
            accents.push_back(p);
        }
        std::sort(accents.begin(),accents.end(),[](const Placement&a,const Placement&b){return a.Id<b.Id;});
        for(const auto& p:accents){
            if(plan.GroundAccents>=GroundArtCandidate::PerNearTileBudget||plan.Items.size()>=TileBudget){++plan.GroundAccentRejected;continue;}
            bool blocked=false;for(const auto& prior:plan.Items)if(PhysicalConflict(p,prior)){blocked=true;break;}
            if(blocked){++plan.GroundAccentRejected;continue;}
            plan.Items.push_back(p);++plan.GroundAccents;
        }
    }
    if(denseGround&&ecology&&metrics&&metrics->MossColonies&&!farOnly)AppendMossColonies(plan,seed,sample,Accept,*metrics,crowns);
    if(denseGround&&ecology&&metrics&&metrics->GroundArtTrial&&metrics->GroundArtVariations&&!farOnly)
    {
        std::vector<std::size_t> order;order.reserve(plan.Items.size());
        for(std::size_t i=0;i<plan.Items.size();++i)order.push_back(i);
        std::sort(order.begin(),order.end(),[&](std::size_t a,std::size_t b){return Mix(plan.Items[a].Id^0xadce704ull)<Mix(plan.Items[b].Id^0xadce704ull);});
        for(auto index:order){
            if(plan.GroundVariantReplaced>=GroundVariantBudget)break;
            auto& p=plan.Items[index];if(SelectGroundVisual(p,sample(p.X,p.Y),*metrics,seed))++plan.GroundVariantReplaced;
        }
    }
    if(denseGround&&ecology&&metrics&&metrics->GrassSwardTier&&!farOnly&&!metrics->HanamiSpringHabitatV8)AppendGrassSward(plan,seed,sample,Accept,*metrics,crowns,midstory);
    // Final visual-only pass after canonical identity and clearance are committed.
    // Same role, physical root, heel envelope, orientation, assembly and contact.
    // Never expand any original source dimension or change nonfern placements.
    if(denseGround&&ecology&&metrics&&metrics->FernNaturalScale&&!farOnly)
    {
        std::array<Ecology::FernNatural::Dimensions,4> D{};
        for(unsigned v=0;v<D.size();++v)if(const auto* S=metrics->Scan(Role::Fern,v))D[v]={S->WidthM,S->DepthM,S->HeightM};
        for(auto& p:plan.Items)
        {
            if(p.Kind!=Role::Fern||p.Interaction!=Contact::Rooted||p.Variant>=D.size()||!D[p.Variant].Valid()||p.OriginalVisualRole!=Role::Count)continue;
            const auto H=sample(p.X,p.Y);if(!H.Valid||H.Wet||H.Channel||H.WaterDepthM>.001)continue;
            const double Shade=p.GroundCanopyLight>=0.?1.-p.GroundCanopyLight:H.CanopyPotential*(1.-.45*H.Exposure);
            const double Patch=Region(p.X,p.Y,5.8,seed,0xca019ull);
            const auto C=Ecology::FernNatural::Select(p.Id,p.Variant,p.Scale,D,{H.Moisture,Shade,H.Exposure,H.DrainageDistanceM,Patch});
            ++plan.FernNaturalSeen;++plan.FernNaturalClasses[unsigned(C.Class)];
            plan.FernOldMaxWidth=std::max(plan.FernOldMaxWidth,p.Scale*std::max(D[p.Variant].X,D[p.Variant].Y));
            if(C.Changed){p.Variant=C.Variant;p.Scale=C.Scale;++plan.FernNaturalAdjusted;}
            plan.FernNewMaxWidth=std::max(plan.FernNewMaxWidth,p.Scale*std::max(D[p.Variant].X,D[p.Variant].Y));
        }
    }
    if(denseGround&&ecology&&metrics&&metrics->HanamiSpringHabitatV8&&!farOnly){
        // Preserve every canonical placement ID, native variant, root, heel,
        // parent and seat. Only reduce selected existing fern visual scale.
        for(auto& p:plan.Items)if(p.Kind==Role::Fern&&p.TargetLengthM==0.){
            const Site H=sample(p.X,p.Y);
            if(!HanamiSpringHabitat::Eligible(H))continue;
            const auto* D=metrics->Scan(p.Kind,p.Variant);if(!D)continue;
            const double Light=GroundLightAt(p.X,p.Y,H,*metrics,crowns,midstory);
            const double S=HanamiSpringHabitat::FernScale(p.Scale,std::max(D->WidthM,D->DepthM),Light,Unit(p.Id^0x48414e3801ull));
            if(S<p.Scale){p.Scale=S;++plan.HanamiV8FernAdjusted;}
        }
        // Still the same canonical owners, caps and signed cells; create
        // low shade children before the separate open-meadow sward budget.
        AppendShadeUnderstory(plan,seed,sample,Accept,*metrics,crowns,midstory);
        if(metrics->HanamiMeadowV9)AppendHanamiMeadowV9(plan,seed,sample,Accept,*metrics,crowns,midstory);
        else AppendGrassSward(plan,seed,sample,Accept,*metrics,crowns,midstory);
    }else if(denseGround&&ecology&&metrics&&metrics->ShadeUnderstory&&!farOnly)AppendShadeUnderstory(plan,seed,sample,Accept,*metrics,crowns,midstory);
    if(denseGround&&ecology&&metrics&&metrics->ShadeCoverage&&!farOnly)PlanShadeCoverage(plan,seed,sample,Accept,*metrics,crowns,midstory);
    if(denseGround&&ecology&&metrics&&metrics->BeachRoseTrial&&!farOnly)ApplyBeachRose(plan,seed,sample,Accept,*metrics,crowns,midstory);
    // Additive grass is the final optional population owner; it cannot affect
    // earlier native shrub/fern/rose decisions or replace baseline grass IDs.
    if(denseGround&&ecology&&metrics&&metrics->HanamiMeadowV9&&metrics->HanamiMeadowIrregular&&metrics->HanamiMeadowEcotone&&!farOnly)
        AppendHanamiMeadowV9Phase(plan,seed,sample,Accept,*metrics,crowns,midstory,true);
    if(denseGround&&ecology&&metrics&&metrics->HanamiBroadField&&!farOnly)AppendHanamiBroadField(plan,seed,sample,Accept,*metrics,crowns,midstory);
    if(mapped&&denseGround&&ecology&&metrics&&metrics->HanamiGroundGuildRecovery&&!farOnly)AppendHabitatGuildRecovery(plan,seed,sample,ArtClear,*metrics,crowns,midstory);
    if(mapped&&denseGround&&ecology&&metrics&&metrics->HanamiLushGuild&&!farOnly)AppendLushGuild(plan,seed,sample,ArtClear,*metrics,crowns,midstory);
    if(mapped&&denseGround&&ecology&&metrics&&metrics->HanamiLowForestApron&&!farOnly)AppendHanamiLowForestAprons(plan,seed,sample,Accept,*metrics,crowns,midstory);
    // Last, spare ordinary budget only: genuine low woody debris below real
    // crown cover. Never displace or rescale the existing living stock.
    if(mapped&&denseGround&&ecology&&metrics&&metrics->HanamiDryBranches&&!metrics->GroundArtTrial&&!farOnly){
        struct BranchChoice{Placement Item;double Weight;};std::vector<BranchChoice> Branchchoices;
        constexpr double BranchPitch=3.2;constexpr unsigned BranchCap=4;
        for(int Branchj=int(std::floor(minY/BranchPitch));Branchj<=int(std::floor(maxY/BranchPitch));++Branchj)
        for(int Branchi=int(std::floor(minX/BranchPitch));Branchi<=int(std::floor(maxX/BranchPitch));++Branchi){
            const auto Branchk=Key(Branchi,Branchj,seed,0x48444252414eull);
            const double Branchx=(Branchi+.5)*BranchPitch+.8*(Unit(Branchk^1ull)-.5),Branchy=(Branchj+.5)*BranchPitch+.8*(Unit(Branchk^2ull)-.5);
            if(Branchx<minX+1.2||Branchx>maxX-1.2||Branchy<minY+1.2||Branchy>maxY-1.2)continue;
            const auto BranchH=sample(Branchx,Branchy);if(!Safe(BranchH,.24,2.)||BranchH.Wet||BranchH.WaterDepthM>.001||!BranchH.Biome.Active||BranchH.Biome.Litter<=0.||
                BranchH.CanopyPotential<.20||BranchH.Moisture<.22||BranchH.Moisture>.88||BranchH.RockPotential>.42)continue;
            const double BranchLight=GroundLightAt(Branchx,Branchy,BranchH,*metrics,crowns,midstory),BranchPatch=Region(Branchx,Branchy,7.6,seed,0x48444252ull);
            if(BranchLight>.68||BranchPatch<.35||Unit(Branchk^3ull)>.55)continue;
            double BranchNearest=1.e20;for(const auto& BranchCrown:crowns)if(Mature(BranchCrown.Kind))BranchNearest=std::min(BranchNearest,std::hypot(BranchCrown.X-Branchx,BranchCrown.Y-Branchy));
            if(BranchNearest<1.4||BranchNearest>8.5)continue;
            // Native B/C low branches only; source A is 34cm tall and lacks
            // an independently qualified real obstacle/contact body.
            const unsigned BranchVariantIndex=Unit(Branchk^4ull)<.33?1u:2u;
            const auto* BranchD=metrics->Scan(Role::GroundBranch,BranchVariantIndex);if(!BranchD){++plan.GroundAccentRejected;continue;}
            const double BranchRadius=.5*std::hypot(BranchD->WidthM,BranchD->DepthM),BranchEmbed=std::max(.012,BranchD->HeightM-.08);
            if(BranchRadius>.78||BranchEmbed>.065){++plan.GroundAccentRejected;continue;}
            Placement BranchP{Mix(Branchk^0x484442524944ull),Branchk,Assembly::GroundAccent,Role::GroundBranch,BranchVariantIndex,Branchx,Branchy,0.,0.,0.,1.,2.*Pi*Unit(Branchk^5ull),1.,0.,BranchRadius,BranchEmbed,Contact::None};
            apply(BranchP,BranchH);bool Branchblocked=!Accept(BranchP);
            for(const auto& BranchPrior:crowns)if(PhysicalConflict(BranchP,BranchPrior)){Branchblocked=true;break;}
            for(const auto& BranchPrior:candidates)if(PhysicalConflict(BranchP,BranchPrior)){Branchblocked=true;break;}
            // Exact same original four-corner physical plane residual for
            // low nonblocking dry branches, no terrain or collision rewrite.
            const double BranchCo=std::cos(BranchP.Yaw),BranchSi=std::sin(BranchP.Yaw),BranchDot=BranchCo*BranchH.NormalX+BranchSi*BranchH.NormalY;
            const double BranchAX=BranchCo-BranchDot*BranchH.NormalX,BranchAY=BranchSi-BranchDot*BranchH.NormalY,BranchAZ=-BranchDot*BranchH.NormalZ;
            const double BranchLen=std::sqrt(BranchAX*BranchAX+BranchAY*BranchAY+BranchAZ*BranchAZ);if(BranchLen<1.e-8){++plan.GroundAccentRejected;continue;}
            const double BranchUX=BranchAX/BranchLen,BranchUY=BranchAY/BranchLen,BranchUZ=BranchAZ/BranchLen,BranchVX=BranchH.NormalY*BranchUZ-BranchH.NormalZ*BranchUY,BranchVY=BranchH.NormalZ*BranchUX-BranchH.NormalX*BranchUZ,BranchVZ=BranchH.NormalX*BranchUY-BranchH.NormalY*BranchUX;
            for(double BranchA0:{-1.,1.})for(double BranchB0:{-1.,1.}){
                const double BranchXX=BranchA0*.5*BranchD->WidthM,BranchYY=BranchB0*.5*BranchD->DepthM;const auto BranchQ=sample(Branchx+BranchUX*BranchXX+BranchVX*BranchYY,Branchy+BranchUY*BranchXX+BranchVY*BranchYY);
                if(!Safe(BranchQ,.46,2.)||BranchQ.Wet||BranchQ.WaterDepthM>.001||std::abs(BranchQ.HeightM-(BranchH.HeightM+BranchUZ*BranchXX+BranchVZ*BranchYY))>.022)Branchblocked=true;
            }
            if(Branchblocked){++plan.GroundAccentRejected;continue;}
            Branchchoices.push_back({BranchP,(1.-BranchLight)*(.45+.55*BranchPatch)});
        }
        std::sort(Branchchoices.begin(),Branchchoices.end(),[](const BranchChoice& BranchL,const BranchChoice& BranchR){return BranchL.Weight!=BranchR.Weight?BranchL.Weight>BranchR.Weight:BranchL.Item.Id<BranchR.Item.Id;});
        for(const auto& BranchPick:Branchchoices){
            const auto BranchOrdinary=plan.Items.size()-plan.GrassSwardAccepted-plan.HanamiFieldRoots;
            if(plan.GroundAccents>=BranchCap||BranchOrdinary>=TileBudget)break;
            bool Branchblocked=false;for(const auto& BranchPrior:plan.Items)if(BranchPrior.Id==BranchPick.Item.Id||PhysicalConflict(BranchPick.Item,BranchPrior)){Branchblocked=true;break;}
            if(Branchblocked){++plan.GroundAccentRejected;continue;}
            plan.Items.push_back(BranchPick.Item);++plan.GroundAccents;
        }
    }
    if(mapped&&denseGround&&ecology&&metrics&&metrics->HanamiPhysicalMicroClasts&&!farOnly&&!physicalRouteOnly)plan.FloorClastCrowns=crowns;
    std::sort(plan.Items.begin(),plan.Items.end(),[](const Placement& a,const Placement& b){return a.Id<b.Id;});
    return plan;
}
}
