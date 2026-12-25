#pragma once
#include "ForestArt.h"
#include "GrassCoverageAdmission.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
namespace WildwoodStudio::Ecology::BermudaSeat
{
// Independent opt-in visual planning. No production owner or asset is enabled.
inline constexpr unsigned ExactRoots=762, ExactTriangles=9995, TileCap=16, NearCap=64;
inline constexpr double CoreM=.50, SpacingM=.65, OuterRadiusM=.395, NearM=10., ExitM=12., RootResidualM=.008;
struct Root {double X=0.,Y=0.,BottomX=0.,BottomY=0.;}; // native UE-handed metres: UV1 nominal and exact zero-height geometry bottom
inline constexpr double MaxBottomOffsetM=.028251; // actual native source correspondence upper bound, not a guessed offset
struct RootSet {std::array<Root,ExactRoots> Roots{}; bool ReceiptVerified=false;bool NativeBottomVerified=false;};
struct Seat {std::uint64_t Id=0; double X=0.,Y=0.,Z=0.,NX=0.,NY=0.,NZ=1.,Yaw=0.,MaxResidualM=0.,Habitat=0.;};
struct Plan {std::vector<Seat> Seats;unsigned Considered=0,HabitatRejected=0,FitRejected=0,ClearanceRejected=0,BudgetRejected=0;};
// Only measured small native grass blades may interleave, never their rooted heel.
// ForestArtNative creates Contact::Rooted grass as NoCollision (solid only for
// Contact::Obstacle); this does not remove or change existing plant/contact owners.
inline bool InterleaveGrass(const ForestArt::Placement& P,const ForestArt::CrownMetrics& Metrics,bool MeasuredVariants=false)
{
    using namespace ForestArt;
    if(P.Kind!=Role::Grass||P.Interaction!=Contact::Rooted||P.Variant>=Variants(Role::Grass)||(!MeasuredVariants&&P.Variant>=3)||
       !std::isfinite(P.Scale+P.HeelRadiusM)||P.Scale<=0.||P.HeelRadiusM<=0.||
       P.TargetLengthM!=0.||P.HalfLengthM!=0.||P.HalfWidthM!=0.)return false;
    // All variants in the reviewed opt-in are actual native dimensions, not
    // guessed silhouettes. The original scope still admits only variants 0–2.
    const auto* A=Metrics.Scan(P.Kind,P.Variant);
    return A&&A->HeightM*P.Scale<=.45&&std::max(A->WidthM,A->DepthM)*P.Scale<=.65;
}
inline bool ClearsGrassHeel(double X,double Y,double Radius,const ForestArt::Placement& P)
{
    return std::hypot(X-P.X,Y-P.Y)>=Radius+P.HeelRadiusM+.025;
}
inline bool Valid(const RootSet& Source)
{
    if(!Source.ReceiptVerified||!Source.NativeBottomVerified)return false;
    for(unsigned I=0;I<ExactRoots;++I){const auto A=Source.Roots[I];if(!std::isfinite(A.X+A.Y+A.BottomX+A.BottomY)||std::abs(A.X)>.25||std::abs(A.Y)>.25||std::hypot(A.BottomX,A.BottomY)>=OuterRadiusM||std::hypot(A.X-A.BottomX,A.Y-A.BottomY)>MaxBottomOffsetM)return false;
      for(unsigned J=0;J<I;++J)if(A.X==Source.Roots[J].X&&A.Y==Source.Roots[J].Y)return false;}
    return true;
}
inline double Habitat(const ForestArt::Site& H,double Light,double Patch)
{
    if(!GrassSwardHabitat(H,Light,Patch))return 0.;
    return GrassCoverage::TargetFraction({H.Valid,H.Wet,H.Channel,H.WaterDepthM,H.Slope,H.NormalZ,H.Moisture,H.RockPotential,H.DrainageDistanceM,Light,Patch});
}
// Sample only the actual terrain surface (physical triangle height, not analytic approximation).
// ClearPatch must test existing role ownership, dry traversal/path exclusion, obstacle/roots and
// already-admitted grass/fern contact; it cannot be a fictional always-true production callback.
// LightAt must use the existing measured crown/midstory attenuation; PatchAt the existing coherent
// grass habitat field; both evaluated at every actual blade root (not just the center).
template<class Sampler,class LightAt,class PatchAt,class ClearPatch,class ClearRoot>
Plan Build(int TileX,int TileY,std::uint64_t Seed,const RootSet& Source,bool Enabled,const Sampler& Sample,const LightAt& Light,const PatchAt& Patch,const ClearPatch& Clear,const ClearRoot& RootClear)
{
    Plan Out;if(!Enabled||!Valid(Source))return Out;
    const double MinX=TileX*ForestArt::TileM,MinY=TileY*ForestArt::TileM;
    const double MaxX=MinX+ForestArt::TileM,MaxY=MinY+ForestArt::TileM;
    const int StartX=int(std::ceil(MinX/SpacingM)),StartY=int(std::ceil(MinY/SpacingM));
    for(int J=StartY;J*SpacingM<MaxY;++J)for(int I=StartX;I*SpacingM<MaxX;++I)
    {
      const auto Key=ForestArt::Mix(Seed^ForestArt::Mix(std::uint64_t(std::uint32_t(I)))^ForestArt::Mix(std::uint64_t(std::uint32_t(J))<<32)^0x8beb7a48e2241053ull);
      // Fixed global lattice with limited jitter and a conservative full geometry footprint.
      const double X=I*SpacingM+.025*(2.*ForestArt::Unit(Key^1ull)-1.),Y=J*SpacingM+.025*(2.*ForestArt::Unit(Key^2ull)-1.);
      if(X-OuterRadiusM<MinX||X+OuterRadiusM>=MaxX||Y-OuterRadiusM<MinY||Y+OuterRadiusM>=MaxY)continue;
      ++Out.Considered;const auto H=Sample(X,Y);const double Weight=Habitat(H,Light(X,Y,H),Patch(X,Y));
      if(Weight<=0.||ForestArt::Unit(Key^3ull)>Weight){++Out.HabitatRejected;continue;}
      if(!std::isfinite(H.HeightM+H.NormalX+H.NormalY+H.NormalZ)||std::abs(H.NormalX*H.NormalX+H.NormalY*H.NormalY+H.NormalZ*H.NormalZ-1.)>.001){++Out.FitRejected;continue;}
      if(!Clear(X,Y,OuterRadiusM)){++Out.ClearanceRejected;continue;}
      const double Yaw=ForestArt::Pi*2.*ForestArt::Unit(Key^4ull),C=std::cos(Yaw),S=std::sin(Yaw);
      // Exact orthonormal tangent basis: start with horizontal yaw and project into normal plane.
      const double Dot=C*H.NormalX+S*H.NormalY,AX=C-Dot*H.NormalX,AY=S-Dot*H.NormalY,AZ=-Dot*H.NormalZ;
      const double Norm=std::sqrt(AX*AX+AY*AY+AZ*AZ);if(Norm<.9){++Out.FitRejected;continue;}
      const double UX=AX/Norm,UY=AY/Norm,UZ=AZ/Norm,VX=H.NormalY*UZ-H.NormalZ*UY,VY=H.NormalZ*UX-H.NormalX*UZ,VZ=H.NormalX*UY-H.NormalY*UX;
      double Low=0.,High=0.; bool Fit=true,ClearFit=true;
      const auto Probe=[&](double LocalX,double LocalY,bool RootProbe){
        const double RX=X+LocalX*UX+LocalY*VX,RY=Y+LocalX*UY+LocalY*VY,Plane=H.HeightM+LocalX*UZ+LocalY*VZ;
        const auto Q=Sample(RX,RY);if(Habitat(Q,Light(RX,RY,Q),Patch(RX,RY))<=0.||!std::isfinite(Q.HeightM)){Fit=false;return;}
        const double Residual=Q.HeightM-Plane;Low=std::min(Low,Residual);High=std::max(High,Residual);
        if(RootProbe&&!RootClear(RX,RY,.004)){ClearFit=false;}
      };
      for(const auto& R:Source.Roots){Probe(R.X,R.Y,true);if(!Fit||!ClearFit)break;Probe(R.BottomX,R.BottomY,true);if(!Fit||!ClearFit)break;}
      // Guard the real protruding blade geometry beyond the .5 m root square.
      for(unsigned A=0;A<8&&Fit&&ClearFit;++A){const double Phi=ForestArt::Pi*A/4.;Probe(OuterRadiusM*std::cos(Phi),OuterRadiusM*std::sin(Phi),false);}
      // Vertical shift of the rigid patch cannot correct local terrain curvature. Midrange shift
      // minimizes worst actual root residual; fail rather than float/bury more than 8 mm.
      const double Residual=(High-Low)/2.;if(!Fit||Residual>RootResidualM){++Out.FitRejected;continue;}if(!ClearFit){++Out.ClearanceRejected;continue;}
      Out.Seats.push_back({Key?Key:1ull,X,Y,H.HeightM+(High+Low)/2.,H.NormalX,H.NormalY,H.NormalZ,Yaw,Residual,Weight});
    }
    std::sort(Out.Seats.begin(),Out.Seats.end(),[](const Seat& A,const Seat& B){return A.Habitat==B.Habitat?A.Id<B.Id:A.Habitat>B.Habitat;});
    // Actual artwork extents may overlap with neighbors at .65 spacing; veto conservative discs,
    // including the small jitter. Cross-tile candidates already inset beyond radius.
    std::vector<Seat> Accepted;for(const auto& P:Out.Seats){bool Occupied=false;for(const auto& Q:Accepted)if(std::hypot(P.X-Q.X,P.Y-Q.Y)<2.*OuterRadiusM){Occupied=true;break;}
      if(Occupied){++Out.ClearanceRejected;continue;}if(Accepted.size()==TileCap){++Out.BudgetRejected;continue;}Accepted.push_back(P);}
    Out.Seats=std::move(Accepted);return Out;
}
// View chooses bounded near-only residency from deterministic immutable seat plans. No far proxy,
// no changes to terrain or canonical placements; existing grass stays authoritative until a distinct
// actual visual/physics-compatible far representation and matching transition are measured.
inline std::vector<Seat> Near(const std::vector<Seat>& Candidates,double PlayerX,double PlayerY,const std::vector<std::uint64_t>& PreviouslyResident)
{
    std::vector<Seat> Out;if(!std::isfinite(PlayerX+PlayerY))return Out;
    for(const auto& P:Candidates){const bool Was=std::find(PreviouslyResident.begin(),PreviouslyResident.end(),P.Id)!=PreviouslyResident.end();if(std::hypot(P.X-PlayerX,P.Y-PlayerY)<=(Was?ExitM:NearM))Out.push_back(P);}
    std::sort(Out.begin(),Out.end(),[&](const Seat& A,const Seat& B){double DA=std::hypot(A.X-PlayerX,A.Y-PlayerY),DB=std::hypot(B.X-PlayerX,B.Y-PlayerY);return DA==DB?A.Id<B.Id:DA<DB;});
    if(Out.size()>NearCap)Out.resize(NearCap);return Out;
}
}
