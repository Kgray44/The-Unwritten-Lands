#pragma once
#include "BermudaMicroPatch.h"
#include <bitset>

namespace WildwoodStudio::Ecology::BermudaMediumSwardPilot
{
namespace M=BermudaMicroPatch;
// Experimental native-scale dense source cells, never default. Near-only pilot;
// neither this 4-cell envelope nor an unverified alpha proxy proves meadow coverage.
inline constexpr unsigned Parts=2,RootDenominator=4096,CellTriangles=30000,NearTriangles=120000,NearUnits=4,NearRoots=NearUnits*RootDenominator;
inline constexpr unsigned MaximumNewFitAttempts=12; // globally per refresh, not per tile
inline constexpr double SpacingM=1.25,SearchSpacingM=SpacingM/2.,JitterM=.035;
inline constexpr unsigned MaxDiscoveryTilesPerRefresh=2;
struct DiscoveryObservation {unsigned Centers=0,HabitatRejected=0,ClearanceRejected=0,RimRejected=0;};
struct Source{std::array<M::SourcePart,Parts> Part;bool SourceGeometryVerified=false,SourceRootSeparationVerified=false;};
struct Candidate{std::uint64_t Id;unsigned Variant;double X,Y,Yaw,Weight;};
struct Result{std::vector<M::Seat> Seats;M::Budget Actual{};unsigned CheapCandidates=0,Cached=0,FitAttempts=0,ClearanceRejected=0,FitRejected=0,HabitatRejected=0,BudgetRejected=0,Deferred=0;};
inline bool Valid(const Source& Data)
{
    if(!Data.SourceGeometryVerified||!Data.SourceRootSeparationVerified)return false;
    for(unsigned V=0;V<Parts;++V){const auto& P=Data.Part[V];
        if(P.Variant!=V||P.Triangles==0||P.Triangles>CellTriangles||P.Roots.empty()||P.Roots.size()>=RootDenominator||!std::isfinite(P.StaticRadiusM+P.ClearanceRadiusM)||P.StaticRadiusM<=0.||P.ClearanceRadiusM<P.StaticRadiusM+.0019999||P.ClearanceRadiusM>P.StaticRadiusM+.003001||P.ClearanceRadiusM>.80)return false;
        std::bitset<RootDenominator> Seen;
        for(const auto& R:P.Roots){const auto A=R.Local;
            if(R.OriginalOrdinal>=P.Roots.size()||Seen.test(R.OriginalOrdinal)||!std::isfinite(A.X+A.Y+A.BottomX+A.BottomY)||std::hypot(A.X,A.Y)>P.ClearanceRadiusM||std::hypot(A.BottomX,A.BottomY)>P.StaticRadiusM+1.e-8||std::hypot(A.X-A.BottomX,A.Y-A.BottomY)>BermudaSeat::MaxBottomOffsetM)return false;
            Seen.set(R.OriginalOrdinal);}
    }
    return true;
}
// Cheap global signed lattice: actual habitat and full-footprint canonical
// clearance only. Expensive true-root samples are delayed until near selection.
template<class Sampler,class LightAt,class PatchAt,class ClearPatch>
std::vector<Candidate> Discover(int TX,int TY,std::uint64_t Seed,const Source& Data,bool Enabled,const Sampler& Sample,const LightAt& Light,const PatchAt& Patch,const ClearPatch& Clear,DiscoveryObservation* Observation=nullptr)
{
    if(Observation)*Observation={};
    std::vector<Candidate> Out;if(!Enabled||!Valid(Data))return Out;
    const double MinX=TX*ForestArt::TileM,MinY=TY*ForestArt::TileM,MaxX=MinX+ForestArt::TileM,MaxY=MinY+ForestArt::TileM;
    for(int J=int(std::ceil(MinY/SearchSpacingM));J*SearchSpacingM<MaxY;++J)for(int I=int(std::ceil(MinX/SearchSpacingM));I*SearchSpacingM<MaxX;++I){
        // Original grid candidates keep their IDs, yaw and offset. Additional
        // interstitial search points are alternatives, not spatial density.
        const bool Original=(I%2==0&&J%2==0);
        const auto K=ForestArt::Mix(Seed^ForestArt::Mix(std::uint64_t(std::uint32_t(Original?I/2:I)))^(ForestArt::Mix(std::uint64_t(std::uint32_t(Original?J/2:J)))<<32)^(Original?0x71349edb764fc3a1ull:0x8a68347b5c129e0full));const auto V=unsigned(K%Parts);const auto R=Data.Part[V].ClearanceRadiusM;
        const double X=I*SearchSpacingM+JitterM*(2.*ForestArt::Unit(K^1ull)-1.),Y=J*SearchSpacingM+JitterM*(2.*ForestArt::Unit(K^2ull)-1.);
        if(X-R<MinX||X+R>=MaxX||Y-R<MinY||Y+R>=MaxY)continue;
        if(Observation)++Observation->Centers;
        const auto H=Sample(X,Y);const double W=BermudaSeat::Habitat(H,Light(X,Y,H),Patch(X,Y));
        if(W<=0.||ForestArt::Unit(K^3ull)>W){if(Observation)++Observation->HabitatRejected;continue;}
        if(!Clear(X,Y,R)){if(Observation)++Observation->ClearanceRejected;continue;}
        const double Yaw=2.*ForestArt::Pi*ForestArt::Unit(K^4ull);
        // Only a necessary test: exact original fit math on its existing eight
        // mandatory rim samples. No source roots are used in this cheap pass;
        // all nominal/bottom roots and heel clearance remain mandatory later.
        M::SourcePart Rim;Rim.Variant=V;Rim.ClearanceRadiusM=R;
        M::Seat RimSeat;const auto Allow=[](double,double,double){return true;};const auto Known=[](const M::SourcePart&){return true;};
        if(M::FitAtChecked(Rim,K?K:1ull,X,Y,Yaw,W,Sample,Light,Patch,Allow,Allow,RimSeat,Known)!=M::Disposition::Accepted){if(Observation)++Observation->RimRejected;continue;}
        Out.push_back({K?K:1ull,V,X,Y,Yaw,W});
    }
    return Out;
}
// Only 4 selected cells, not an overlay over existing experimental Bermuda
// micro/feathered units. Existing canonical grass/trees/soil remain unchanged.
// Previously proven seats may be cached only while exact tile surface/habitat/
// obstacle authority is unchanged; native owner must invalidate on revision.
template<class Sampler,class LightAt,class PatchAt,class ClearPatch,class ClearRoot>
Result Near(const Source& Data,bool Enabled,const std::vector<Candidate>& Candidates,const std::vector<M::Seat>& Cache,bool CacheAuthorityVerified,double X,double Y,const Sampler& Sample,const LightAt& Light,const PatchAt& Patch,const ClearPatch& Clear,const ClearRoot& RootClear)
{
    Result Out;if(!Enabled||!Valid(Data)||!std::isfinite(X+Y))return Out;
    const std::vector<M::Seat> Empty;const auto& Cached=CacheAuthorityVerified?Cache:Empty;
    std::vector<Candidate> Order;for(const auto& C:Candidates){const bool Was=std::any_of(Cached.begin(),Cached.end(),[&](const M::Seat& S){return S.Pose.Id==C.Id;});
        if(C.Variant<Parts&&std::hypot(C.X-X,C.Y-Y)<=(Was?BermudaSeat::ExitM:BermudaSeat::NearM))Order.push_back(C);}
    Out.CheapCandidates=unsigned(Order.size());
    std::sort(Order.begin(),Order.end(),[&](const Candidate& A,const Candidate& B){const double DA=std::hypot(A.X-X,A.Y-Y),DB=std::hypot(B.X-X,B.Y-Y);return DA==DB?A.Id<B.Id:DA<DB;});
    for(const auto& C:Order){const auto& P=Data.Part[C.Variant];
        if(Out.Actual.Units>=NearUnits||Out.Actual.Triangles+P.Triangles>NearTriangles||Out.Actual.Roots+P.Roots.size()>NearRoots){++Out.BudgetRejected;continue;}
        if(std::any_of(Out.Seats.begin(),Out.Seats.end(),[&](const M::Seat& S){return std::hypot(C.X-S.Pose.X,C.Y-S.Pose.Y)<P.ClearanceRadiusM+S.RadiusM;})){++Out.ClearanceRejected;continue;}
        M::Seat Seat;const auto Prior=std::find_if(Cached.begin(),Cached.end(),[&](const M::Seat& S){return S.Pose.Id==C.Id&&S.Variant==C.Variant&&S.Pose.X==C.X&&S.Pose.Y==C.Y&&S.Pose.Yaw==C.Yaw&&S.Pose.MaxResidualM<=BermudaSeat::RootResidualM&&S.Triangles==P.Triangles&&S.Roots==P.Roots.size()&&S.RadiusM==P.ClearanceRadiusM;});
        if(Prior!=Cached.end()){if(!Clear(C.X,C.Y,P.ClearanceRadiusM)){++Out.ClearanceRejected;continue;}Seat=*Prior;++Out.Cached;}
        else {
            if(Out.FitAttempts>=MaximumNewFitAttempts){++Out.Deferred;continue;}++Out.FitAttempts;
            // Reuse existing strict actual nominal/bottom/tangent physical fitting
            // with same residual .008m and per-heel .004m clearance. Larger cell
            // is rejected on curvature/wetness, never deformed or rooted to air.
            const auto IsVerified=[](const M::SourcePart&){return true;}; // full source Valid above
            const auto Disposition=M::FitAtChecked(P,C.Id,C.X,C.Y,C.Yaw,C.Weight,Sample,Light,Patch,Clear,RootClear,Seat,IsVerified);
            if(Disposition==M::Disposition::Habitat){++Out.HabitatRejected;continue;}
            if(Disposition==M::Disposition::Fit){++Out.FitRejected;continue;}
            if(Disposition==M::Disposition::Clearance){++Out.ClearanceRejected;continue;}
        }
        if(!M::Admit(Out.Actual,Seat,{NearUnits,NearTriangles,NearRoots})){++Out.BudgetRejected;continue;}Out.Seats.push_back(Seat);
    }
    return Out;
}
}
