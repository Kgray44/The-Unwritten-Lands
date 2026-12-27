#pragma once
#include "StudioBedrockTriangleSeat.h"
#include <array>
#include <cstdint>
#include <vector>
namespace WildwoodStudio::BankAssembly {
namespace Bedrock=BedrockTriangleSeat;
using Bedrock::P;using Bedrock::Box;
enum class Form : unsigned { Shoulder007=1,Return008=2 };
inline constexpr double MinimumGapM=.85,MaximumGapM=4.0,CapsuleReserveM=.70;
inline constexpr unsigned MaximumSourceAttempts=12;
struct Reach {
    std::uint64_t Id=0;P Anchor{};double DryX=0.,DryY=0.;std::array<std::uint8_t,20> TerrainDigest{};
    bool WetEdge=false,DryShoulder=false,Outlet=false,Landing=false;
};
struct Seat {
    std::uint64_t Id=0;Form Role=Form::Shoulder007;Bedrock::Pose Pose{};Box Footprint{};Bedrock::Fit Support{};
};
struct Proposal {
    bool Valid=false;std::uint64_t ReachId=0;std::array<std::uint8_t,20> TerrainDigest{};
    unsigned Count=0,Attempts=0;Seat Parent{},Follower{};Box ScouredGap{};double ScouredGapM=0.;
};
inline bool ValidReach(const Reach& R) {
    return R.Id&&R.WetEdge&&R.DryShoulder&&!R.Outlet&&!R.Landing&&Bedrock::Finite(R.Anchor)&&
        std::isfinite(R.DryX+R.DryY)&&std::abs(std::hypot(R.DryX,R.DryY)-1.)<1.e-5&&
        std::any_of(R.TerrainDigest.begin(),R.TerrainDigest.end(),[](auto B){return B!=0;});
}
inline bool ValidBox(Box B){return std::isfinite(B.X0+B.X1+B.Y0+B.Y1)&&B.X1>B.X0&&B.Y1>B.Y0;}
inline Box Expand(Box B,double R){return {B.X0-R,B.Y0-R,B.X1+R,B.Y1+R};}
inline double Gap(Box A,Box B) {
    return std::hypot(std::max({0.,A.X0-B.X1,B.X0-A.X1}),std::max({0.,A.Y0-B.Y1,B.Y0-A.Y1}));
}
inline bool ValidSeat(const Seat& S,Form Role) {
    return S.Id&&S.Role==Role&&ValidBox(S.Footprint)&&S.Support.Valid&&
        std::isfinite(S.Support.Crest+S.Support.VisibleSurfaceM2+S.Support.MinRimBurial)&&
        S.Support.MinRimBurial>=.02&&S.Support.VisibleSurfaceM2>=.50&&
        (Role==Form::Shoulder007?S.Support.Crest>=.65:S.Support.Crest>=.20&&S.Support.Crest<=.45);
}
inline P Closest(Box A,Box B) {
    return {std::clamp((B.X0+B.X1)*.5,A.X0,A.X1),std::clamp((B.Y0+B.Y1)*.5,A.Y0,A.Y1),0.};
}
// Permit must be an independently verified current terrain/route/root/obstacle
// owner query against the entire supplied region, not centre-point clearance.
// Gap is a reserved empty interval, not a third object. AABB separation is
// deliberately conservative: no possible hidden shell overlap.
template<class Permit> Proposal Choose(const Reach& R,const Seat& Parent,const std::vector<Seat>& Followers,const Permit& permit) {
    Proposal Out;Out.ReachId=R.Id;Out.TerrainDigest=R.TerrainDigest;
    if(!ValidReach(R)||!ValidSeat(Parent,Form::Shoulder007)||!permit(Expand(Parent.Footprint,CapsuleReserveM)))return Out;
    auto Sorted=Followers;std::sort(Sorted.begin(),Sorted.end(),[](const Seat& A,const Seat& B){return A.Id<B.Id;});
    for(const auto& F:Sorted) {
        if(!ValidSeat(F,Form::Return008)||F.Id==Parent.Id||!permit(Expand(F.Footprint,CapsuleReserveM)))continue;
        const double D=Gap(Parent.Footprint,F.Footprint);if(D<MinimumGapM||D>MaximumGapM)continue;
        const double Across=(F.Pose.X-Parent.Pose.X)*R.DryX+(F.Pose.Y-Parent.Pose.Y)*R.DryY;
        const double Along=-(F.Pose.X-Parent.Pose.X)*R.DryY+(F.Pose.Y-Parent.Pose.Y)*R.DryX;
        if(std::abs(Across)<.4||std::abs(Across)>4.||std::abs(Along)<2.5||std::abs(Along)>8.)continue;
        if(Parent.Support.Crest-F.Support.Crest<.30)continue;
        const P A=Closest(Parent.Footprint,F.Footprint),B=Closest(F.Footprint,Parent.Footprint);
        // Preserve an actual open interval. Query the interior rather than
        // overlapping the seated rocks; no requirement to fill this gap.
        const P Start=Bedrock::Add(A,Bedrock::Mul(Bedrock::Sub(B,A),.25));
        const P End=Bedrock::Add(A,Bedrock::Mul(Bedrock::Sub(B,A),.75));
        Box G=Expand(Bedrock::Bounds(Start,End),.15);
        if(!ValidBox(G)||!permit(G))continue;
        Out.Valid=true;Out.Count=2;Out.Parent=Parent;Out.Follower=F;Out.ScouredGap=G;Out.ScouredGapM=D;return Out;
    }
    return Out;
}
inline std::uint64_t StableId(std::uint64_t X){
    X^=X>>30;X*=0xbf58476d1ce4e5b9ull;X^=X>>27;X*=0x94d049bb133111ebull;return X^(X>>31);
}
inline Box Footprint(const Bedrock::Indexed& M,const Bedrock::Pose& Pose){
    Box B{1.e20,1.e20,-1.e20,-1.e20};
    for(auto P0:M.Points){const auto Q=Bedrock::Transform(P0,Pose);B.X0=std::min(B.X0,Q.X);B.Y0=std::min(B.Y0,Q.Y);B.X1=std::max(B.X1,Q.X);B.Y1=std::max(B.Y1,Q.Y);}
    return B;
}
struct ExactSource {
    const Bedrock::Indexed* Mesh=nullptr;const Bedrock::Rim* Rim=nullptr;
    std::array<std::uint8_t,32> SourceGeometryDigest{},ReviewedGeometryDigest{};
    bool NativeSourceReceipt=false;
};
inline bool SourceQualified(const ExactSource& S,Form Role){
    if(!S.Mesh||!S.Rim||!S.NativeSourceReceipt||!S.Rim->Valid||
       S.Mesh->Triangles.size()!=(Role==Form::Shoulder007?9727u:5324u)||
       S.SourceGeometryDigest!=S.ReviewedGeometryDigest||
       !std::any_of(S.SourceGeometryDigest.begin(),S.SourceGeometryDigest.end(),[](auto B){return B!=0;}))return false;
    const auto R=Bedrock::Boundary(*S.Mesh);
    return R.Valid&&R.Edges==S.Rim->Edges&&R.Components==S.Rim->Components;
}
// One selected real reach only. Query verifies that the wet-side sample and
// dry shoulder are current; currentDigest binds every fit to the exact final
// adaptive geometry. Visit enumerates the whole intersected final facets.
template<class Query,class Visit,class Permit>
Proposal PlanReach(const Reach& R,const std::array<std::uint8_t,20>& CurrentDigest,
    const ExactSource& Primary,const ExactSource& Secondary,const Query& query,const Visit& visit,const Permit& permit)
{
    Proposal Out;Out.ReachId=R.Id;Out.TerrainDigest=R.TerrainDigest;
    if(!ValidReach(R)||R.TerrainDigest!=CurrentDigest||!SourceQualified(Primary,Form::Shoulder007)||!SourceQualified(Secondary,Form::Return008))return Out;
    if(!query(R.Anchor.X-R.DryX*.5,R.Anchor.Y-R.DryY*.5,true)||
       !query(R.Anchor.X+R.DryX*4.,R.Anchor.Y+R.DryY*4.,false))return Out;
    const double TX=-R.DryY,TY=R.DryX,Angle=std::atan2(TY,TX);
    const double Side=(StableId(R.Id)&1)?1.:-1.;
    unsigned Attempts=0;
    const auto Try=[&](const ExactSource& M,Form Role,double Across,double Along,double Yaw,unsigned Ordinal){
        Seat S;S.Role=Role;S.Id=StableId(R.Id^StableId((std::uint64_t(Role)<<32)|Ordinal));
        S.Pose={R.Anchor.X+Across*R.DryX+Along*TX,R.Anchor.Y+Across*R.DryY+Along*TY,Yaw};
        S.Footprint=Footprint(*M.Mesh,S.Pose);
        if(Attempts>=MaximumSourceAttempts||!ValidBox(S.Footprint)||!permit(Expand(S.Footprint,CapsuleReserveM)))return S;
        ++Attempts;S.Support=Bedrock::Seat(*M.Mesh,*M.Rim,S.Pose,visit);return S;
    };
    // Natural shelf sequence: vary hand and yaw deterministically per reach;
    // no spline/ring, no forcing a form onto an ineligible bank.
    for(unsigned Pn=0;Pn<3&&Attempts<MaximumSourceAttempts;++Pn){
        const double A=4.5+1.3*Pn;const double ALong=Side*.6*Pn;
        const Seat P0=Try(Primary,Form::Shoulder007,A,ALong,Angle+Side*(.10-.07*Pn),Pn);
        if(!ValidSeat(P0,Form::Shoulder007))continue;
        std::vector<Seat> Candidates;
        for(unsigned F=0;F<3&&Attempts<MaximumSourceAttempts;++F){
            const double A2=A+(F==1?-1.1:1.0+.35*F),L=ALong+Side*(4.5+.9*F);
            const Seat S=Try(Secondary,Form::Return008,A2,L,Angle+Side*(-.16+.08*F),Pn*3+F);
            if(ValidSeat(S,Form::Return008))Candidates.push_back(S);
        }
        auto Selected=Choose(R,P0,Candidates,permit);if(Selected.Valid){Selected.Attempts=Attempts;return Selected;}
    }
    Out.Attempts=Attempts;return Out;
}
struct NativeProof {
    std::array<std::uint8_t,20> CurrentDigest{};
    Bedrock::NativeGate Parent{},Follower{};
    bool ExactPerSeatSource=false,ActualClearance=false,ActualGap=false,LandingUnchanged=false,OutletUnchanged=false,MatchedOptics=false;
};
inline bool CanActivate(const Proposal& P,const NativeProof& G){
    return P.Valid&&P.Count==2&&P.TerrainDigest==G.CurrentDigest&&G.Parent.Valid()&&G.Follower.Valid()&&
        G.Parent.ResidentTriangles+G.Follower.ResidentTriangles<=180000&&G.ExactPerSeatSource&&G.ActualClearance&&G.ActualGap&&
        G.LandingUnchanged&&G.OutletUnchanged&&G.MatchedOptics;
}
// Independent natural low bar/exposed shelf fallback. The original pair gate
// remains unchanged. A single source shell still needs actual live clearance,
// an exact source collision witness, unchanged landing/outlet and optics.
struct SingleShelf {
    bool Valid=false;std::uint64_t ReachId=0;std::array<std::uint8_t,20> TerrainDigest{};
    Seat Placement{};P SourceOrigin{},AxisX{},AxisY{},AxisZ{},NativePivot{};
    double RigidRimRangeM=0.;
};
struct SingleNativeProof{
    std::array<std::uint8_t,20> CurrentDigest{};Bedrock::NativeGate Source{};
    bool ExactSourceIdentity=false,FullActualClearance=false,ActualTerrainContact=false,ActualPawnClearance=false,
        LandingUnchanged=false,OutletUnchanged=false,MatchedOptics=false;
};
inline bool CanActivateSingle(const SingleShelf& P,const SingleNativeProof& G){
    return P.Valid&&P.ReachId&&P.TerrainDigest==G.CurrentDigest&&std::any_of(P.TerrainDigest.begin(),P.TerrainDigest.end(),[](auto B){return B!=0;})&&
        ValidSeat(P.Placement,P.Placement.Role)&&G.Source.Valid()&&G.ExactSourceIdentity&&G.FullActualClearance&&G.ActualTerrainContact&&
        G.ActualPawnClearance&&G.LandingUnchanged&&G.OutletUnchanged&&G.MatchedOptics;
}

}
