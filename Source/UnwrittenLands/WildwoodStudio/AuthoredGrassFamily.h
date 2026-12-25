#pragma once
#include "ForestArt.h"
#include "GrassCoverageAdmission.h"
#include "BermudaOrganicBeds.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace WildwoodStudio::Ecology::AuthoredGrassFamily
{
// Separate private trial. Vendor package names, mesh dimensions, material
// bindings and pivots must come from actual acquired/readback content.
enum class Family : unsigned { ClovirenNanite, ProjectNaturePivot, OtherReviewed };
enum class Role : unsigned { Meadow, Margin, Shade, Damp };
enum class Wind : unsigned { Unverified, AuthoredWPO, PivotHierarchy, Skeletal };
struct ClovirenWindControl {bool Valid=false;double DirectionDegrees=0.,ArtistAmplitude=0.;};
// Trial amplitude normalization only. Actual directional response and temporal
// motion must be measured; this is not a calibrated physical deflection law.
inline ClovirenWindControl ClovirenControl(double X,double Y)
{
    if(!std::isfinite(X)||!std::isfinite(Y))return {};
    const double Speed=std::hypot(X,Y);if(!std::isfinite(Speed))return {};
    return {true,Speed>1.e-6?180.*std::atan2(Y,X)/ForestArt::Pi:0.,std::clamp(Speed/4.5,0.,3.)};
}
struct Range {double Min=0.,Max=0.;bool Contains(double V)const{return std::isfinite(V)&&V>=Min&&V<=Max;}bool Unit()const{return Min>=0.&&Max<=1.&&Min<=Max;}};
struct HabitatProfile {Range Light,Moisture,Patch;double MaxSlope=0.,MinNormalZ=0.,MaxRock=0.,MinDrainageM=0.;bool Reviewed=false;};
struct Root {double X=0.,Y=0.,Z=0.;}; // measured authored mesh-local physical root in metres, never a guessed pivot
struct Source
{
    std::uint64_t Id=0;Family Kind=Family::OtherReviewed;Role Use=Role::Meadow;Wind Mode=Wind::Unverified;
    double NativeWidthM=0.,NativeDepthM=0.,NativeHeightM=0.,NativeRadiusM=0.,ProjectedUnionM2=0.;
    unsigned NativeTriangles=0;bool NativeNanite=false,NativePreserveArea=false;
    bool ExactPackageClosure=false,NativeGeometryReadback=false,RootRosterVerified=false,ProjectionMeasured=false;
    bool AuthoredMaterialReadback=false,OriginalWindMetadataPreserved=false,BindingToLivingAirReviewed=false;
    // Native actual separate image/temporal/rooted contact gates remain required
    // for promotion. An inventoried mesh is not a production asset.
    HabitatProfile Habitat;std::vector<Root> Roots;
};
inline bool FiniteRoot(const Root& R){return std::isfinite(R.X)&&std::isfinite(R.Y)&&std::isfinite(R.Z);}
inline bool TrialEligible(const Source& S)
{
    const auto& H=S.Habitat;
    if(!S.Id||S.Mode==Wind::Unverified||!S.ExactPackageClosure||!S.NativeGeometryReadback||!S.RootRosterVerified||!S.ProjectionMeasured||!S.AuthoredMaterialReadback||!S.OriginalWindMetadataPreserved||!S.BindingToLivingAirReviewed||!H.Reviewed||!H.Light.Unit()||!H.Moisture.Unit()||!H.Patch.Unit()||
       !std::isfinite(H.MaxSlope+H.MinNormalZ+H.MaxRock+H.MinDrainageM)||H.MaxSlope<=0.||H.MaxSlope>.40||H.MinNormalZ<.92||H.MinNormalZ>1.||H.MaxRock<=0.||H.MaxRock>.56||H.MinDrainageM<1.4||
       !std::isfinite(S.NativeWidthM+S.NativeDepthM+S.NativeHeightM+S.NativeRadiusM+S.ProjectedUnionM2)||S.NativeWidthM<=0.||S.NativeDepthM<=0.||S.NativeHeightM<=0.||S.NativeRadiusM<=0.||S.ProjectedUnionM2<=0.||S.ProjectedUnionM2>S.NativeWidthM*S.NativeDepthM||S.NativeTriangles==0||S.Roots.empty())return false;
    for(const auto& R:S.Roots)if(!FiniteRoot(R)||std::hypot(R.X,R.Y)>S.NativeRadiusM)return false;
    return true;
}
inline bool Suitable(const Source& S,const ForestArt::Site& H,double Light,double Patch)
{
    const auto& P=S.Habitat;
    return H.Valid&&!H.Wet&&!H.Channel&&std::isfinite(H.HeightM+H.WaterDepthM+H.Slope+H.NormalZ+H.Moisture+H.RockPotential+H.DrainageDistanceM)&&H.WaterDepthM<=.001&&H.Slope<=P.MaxSlope&&H.NormalZ>=P.MinNormalZ&&H.RockPotential<P.MaxRock&&H.DrainageDistanceM>=P.MinDrainageM&&P.Light.Contains(Light)&&P.Moisture.Contains(H.Moisture)&&P.Patch.Contains(Patch);
}
struct Seat {std::uint64_t Id=0,SourceId=0;double X=0.,Y=0.,Z=0.,Yaw=0.,MaxRootResidualM=0.,UnionM2=0.;unsigned Triangles=0,Roots=0;double NX=0.,NY=0.,NZ=1.;};
struct Caps {unsigned Units=0,Roots=0;std::uint64_t Triangles=0;};
// Separately opted-in, source-native bed enrichment. Coherent field means
// genuine connected local grass stands, not a uniformly random lawn.
struct DensePolicy {bool Enabled=false;double X=0.,Y=0.,RadiusM=0.;};
inline double DenseWeight(double L,double Moisture,double Patch)
{
    if(!std::isfinite(L+Moisture+Patch)||L<.32||Moisture<.12||Moisture>.97)return 0.;
    const double Open=std::clamp((L-.32)/.52,0.,1.);
    const double WetSuit=1.-.35*std::abs(Moisture-.60);
    return std::clamp((.12+.78*Open*Open)*WetSuit*(.75+.25*std::clamp(Patch,0.,1.)),0.,.92);
}
inline bool DenseRootInterleave( ForestArt::Role R,ForestArt::Contact C)
{
    if(C==ForestArt::Contact::Obstacle||C==ForestArt::Contact::Trunk)return false;
    using K=ForestArt::Role;
    return R==K::Grass||R==K::Fern||R==K::Flower||R==K::Nettle||R==K::ShrubMiddle||R==K::ShrubFringe||R==K::GroundTuft||R==K::GroundCelandine;
}
inline bool DenseHeelClear(double X,double Y,double Radius,const ForestArt::Placement& P)
{
    return std::isfinite(P.HeelRadiusM)&&P.HeelRadiusM>=0.&&std::hypot(X-P.X,Y-P.Y)>=Radius+P.HeelRadiusM+.025;
}
struct Plan {std::vector<Seat> Seats;unsigned Considered=0,HabitatRejected=0,ClearanceRejected=0,RootFitRejected=0,SpacingRejected=0,BudgetRejected=0;double SumProjectedUnionM2=0.;unsigned Roots=0;std::uint64_t Triangles=0;bool OpticalCoverageMeasured=false,ProductionAdmitted=false;};
// Native unit-scale authored clumps only. Do not split PivotPainter hierarchy,
// crop vertex colors or change Nanite fallback. Every measured actual root must
// physically seat in one rigid transform; otherwise reject this local clump. A
// future native terrain-conforming vendor implementation requires separate
// verified root metadata and WPO proof. Same-species actual root index is shared.
template<class Sampler,class LightAt,class PatchAt,class ClearFootprint,class ClearRoot>
Plan Build(int TX,int TY,std::uint64_t Seed,const std::vector<Source>& Sources,Caps Limits,double TargetUnionM2,
           const Sampler& Sample,const LightAt& Light,const PatchAt& Patch,const ClearFootprint& Clear,const ClearRoot& RootClear,
           BermudaOrganicBeds::RootIndex& Index,DensePolicy Dense={})
{
    Plan Out;if(!Limits.Units||!Limits.Roots||!Limits.Triangles||!std::isfinite(TargetUnionM2)||TargetUnionM2<=0.)return Out;
    std::vector<const Source*> Eligible;for(const auto& S:Sources)if(TrialEligible(S))Eligible.push_back(&S);
    std::sort(Eligible.begin(),Eligible.end(),[](const Source* A,const Source* B){return A->Id<B->Id;});
    if(Eligible.empty()||std::adjacent_find(Eligible.begin(),Eligible.end(),[](const Source* A,const Source* B){return A->Id==B->Id;})!=Eligible.end())return Out;
    // Alternative sites, never promised density. Bounded deterministic signed
    // lattice, with seed jitter, independent of source enumeration order.
    const double Pitch=Dense.Enabled?.145:.22,Jitter=Dense.Enabled?.028:.035;
    const double MinX=TX*ForestArt::TileM,MinY=TY*ForestArt::TileM,MaxX=MinX+ForestArt::TileM,MaxY=MinY+ForestArt::TileM;
    struct Candidate{std::uint64_t Id;double X,Y,Yaw,Rank,Field;};std::vector<Candidate> Sites;
    for(int J=int(std::ceil(MinY/Pitch));J*Pitch<MaxY;++J)for(int I=int(std::ceil(MinX/Pitch));I*Pitch<MaxX;++I){const auto K=ForestArt::Mix(Seed^ForestArt::Mix(std::uint64_t(std::uint32_t(I)))^(ForestArt::Mix(std::uint64_t(std::uint32_t(J)))<<32)^0x211e5de5b49af123ull);const double X=I*Pitch+Jitter*(2.*ForestArt::Unit(K^1)-1.),Y=J*Pitch+Jitter*(2.*ForestArt::Unit(K^2)-1.);
      if(Dense.Enabled&&(!std::isfinite(Dense.X+Dense.Y+Dense.RadiusM)||Dense.RadiusM<=0.||std::hypot(X-Dense.X,Y-Dense.Y)>Dense.RadiusM))continue;
      const double F=Dense.Enabled?BermudaOrganicBeds::BedField(X,Y,Seed):0.;
      const double Rank=Dense.Enabled?1.-F+.08*ForestArt::Unit(K^4):ForestArt::Unit(K^4);
      const double Yaw=Dense.Enabled?2.*ForestArt::Pi*ForestArt::Region(X,Y,2.3,Seed,0x211e5de5aaull)+.42*(2.*ForestArt::Unit(K^3)-1.):2.*ForestArt::Pi*ForestArt::Unit(K^3);
      Sites.push_back({K?K:1ull,X,Y,Yaw,Rank,F});}
    std::sort(Sites.begin(),Sites.end(),[](const Candidate&A,const Candidate&B){return A.Rank==B.Rank?A.Id<B.Id:A.Rank>B.Rank;});
    for(const auto& C:Sites){if(Out.Seats.size()>=Limits.Units||Out.SumProjectedUnionM2>=TargetUnionM2)break;++Out.Considered;
        const auto H=Sample(C.X,C.Y);const double L=Light(C.X,C.Y,H),B=Patch(C.X,C.Y);const double Weight=Dense.Enabled?DenseWeight(L,H.Moisture,B):0.;if(Dense.Enabled&&(Weight<=0.||C.Field>Weight)){++Out.HabitatRejected;continue;}std::vector<const Source*> Fits;for(const auto* S:Eligible)if(C.X-S->NativeRadiusM>=MinX&&C.X+S->NativeRadiusM<MaxX&&C.Y-S->NativeRadiusM>=MinY&&C.Y+S->NativeRadiusM<MaxY&&Suitable(*S,H,L,B))Fits.push_back(S);
        if(Fits.empty()){++Out.HabitatRejected;continue;}
        // Choose deterministically across actual qualified family/variation,
        // not highest repeated count. Recheck if budget/roots make it unfit.
        const Source* S=Fits[std::size_t(ForestArt::Mix(C.Id^0xab46577ull)%Fits.size())];
        if(Dense.Enabled&&Weight-C.Field>.16){
            // In an actual coherent core prefer authored fuller source tufts,
            // not arbitrary rescale. Edges keep the ordinary mixed palette.
            std::sort(Fits.begin(),Fits.end(),[](const Source* A,const Source* B){return A->ProjectedUnionM2==B->ProjectedUnionM2?A->Id<B->Id:A->ProjectedUnionM2>B->ProjectedUnionM2;});
            if(ForestArt::Unit(C.Id^0x873u)<.8)S=Fits[std::size_t(ForestArt::Mix(C.Id^0x44332ull)%std::min<std::size_t>(2,Fits.size()))];
        }
        if(S->Roots.size()>Limits.Roots-Out.Roots||S->NativeTriangles>Limits.Triangles-Out.Triangles){++Out.BudgetRejected;continue;}
        if(!Clear(C.X,C.Y,S->NativeRadiusM)){++Out.ClearanceRejected;continue;}
        const double Cos=std::cos(C.Yaw),Sin=std::sin(C.Yaw);
        const double NLen=std::sqrt(H.NormalX*H.NormalX+H.NormalY*H.NormalY+H.NormalZ*H.NormalZ);
        if(!std::isfinite(NLen)||NLen<.99||NLen>1.01){++Out.RootFitRejected;continue;}
        const double NX=H.NormalX/NLen,NY=H.NormalY/NLen,NZ=H.NormalZ/NLen,Dot=Cos*NX+Sin*NY;
        const double AX=Cos-Dot*NX,AY=Sin-Dot*NY,AZ=-Dot*NZ,UL=std::sqrt(AX*AX+AY*AY+AZ*AZ);
        if(!std::isfinite(UL)||UL<.9){++Out.RootFitRejected;continue;}
        const double UX=AX/UL,UY=AY/UL,UZ=AZ/UL,VX=NY*UZ-NZ*UY,VY=NZ*UX-NX*UZ,VZ=NX*UY-NY*UX;
        double Low=std::numeric_limits<double>::infinity(),High=-Low;bool Good=true,Clearance=true;std::vector<BermudaOrganicBeds::Point> Points;Points.reserve(S->Roots.size());
        for(const auto& R:S->Roots){const double X=C.X+UX*R.X+VX*R.Y+NX*R.Z,Y=C.Y+UY*R.X+VY*R.Y+NY*R.Z;const auto Q=Sample(X,Y);if(!Suitable(*S,Q,Light(X,Y,Q),Patch(X,Y))){Good=false;break;}if(!RootClear(X,Y,.004)){Clearance=false;break;}
            const double Z=Q.HeightM-(UZ*R.X+VZ*R.Y+NZ*R.Z);Low=std::min(Low,Z);High=std::max(High,Z);Points.push_back({X,Y});}
        if(!Clearance){++Out.ClearanceRejected;continue;}
        if(!Good||!std::isfinite(Low+High)||(High-Low)/2.>BermudaSeat::RootResidualM){++Out.RootFitRejected;continue;}
        if(!Index.Clears(Points)){++Out.SpacingRejected;continue;}
        // Source roots may have several nearby authored vertices; the caller
        // must supply one verified physical root per actual blade/plant, and
        // intact authored within-clump proximity is source topology, not a new
        // placement. The 8mm cross-clump root index remains unchanged.
        Index.Add(Points);const unsigned N=unsigned(S->Roots.size());Out.Seats.push_back({C.Id,S->Id,C.X,C.Y,(High+Low)/2.,C.Yaw,(High-Low)/2.,S->ProjectedUnionM2,S->NativeTriangles,N,NX,NY,NZ});Out.Roots+=N;Out.Triangles+=S->NativeTriangles;Out.SumProjectedUnionM2+=S->ProjectedUnionM2;
    }
    return Out;
}
}
