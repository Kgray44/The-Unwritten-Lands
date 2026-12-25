#pragma once
#include "BermudaTerrainSeat.h"
#include <array>
#include <bitset>
#include <vector>

namespace WildwoodStudio::Ecology::BermudaMicroPatch
{
// Independent source-geometry planner for four intact native-scale blade
// subsets. Native asset/import/CPU buffer/optical acceptance are NOT implied.
inline constexpr unsigned Parts=4,TileUnits=64,NearUnits=256;
inline constexpr unsigned TileTriangles=BermudaSeat::TileCap*BermudaSeat::ExactTriangles,NearTriangles=BermudaSeat::NearCap*BermudaSeat::ExactTriangles;
inline constexpr unsigned TileRoots=BermudaSeat::TileCap*BermudaSeat::ExactRoots,NearRoots=BermudaSeat::NearCap*BermudaSeat::ExactRoots;
inline constexpr double SpacingM=.325,JitterM=.0125;
struct Root {unsigned OriginalOrdinal=0;BermudaSeat::Root Local{};};
struct SourcePart
{
    unsigned Variant=0,Triangles=0;double StaticRadiusM=0.,ClearanceRadiusM=0.;
    std::vector<Root> Roots;
};
struct Source {std::array<SourcePart,Parts> Part;bool SourceGeometryVerified=false;};
struct Seat {BermudaSeat::Seat Pose;unsigned Variant=0,Triangles=0,Roots=0;double RadiusM=0.;};
struct Budget {unsigned Units=0,Triangles=0,Roots=0;};
struct Plan
{
    std::vector<Seat> Seats;unsigned Considered=0,HabitatRejected=0,FitRejected=0,ClearanceRejected=0,BudgetRejected=0;
    Budget Submitted{};
};
inline bool ValidPart(const SourcePart& P)
{
    if(P.Variant>=Parts||!P.Triangles||P.Roots.empty()||
       !std::isfinite(P.StaticRadiusM+P.ClearanceRadiusM)||P.StaticRadiusM<=0.||
       P.ClearanceRadiusM<P.StaticRadiusM+.0019999||P.ClearanceRadiusM>P.StaticRadiusM+.003001||
       P.ClearanceRadiusM>=BermudaSeat::OuterRadiusM)return false;
    std::bitset<BermudaSeat::ExactRoots> Seen;
    for(const auto& R:P.Roots){const auto A=R.Local;
        if(R.OriginalOrdinal>=BermudaSeat::ExactRoots||Seen.test(R.OriginalOrdinal)||
           !std::isfinite(A.X+A.Y+A.BottomX+A.BottomY)||std::abs(A.X)>.125001||std::abs(A.Y)>.125001||
           std::hypot(A.BottomX,A.BottomY)>P.StaticRadiusM+1.e-8||
           std::hypot(A.X-A.BottomX,A.Y-A.BottomY)>BermudaSeat::MaxBottomOffsetM)return false;
        Seen.set(R.OriginalOrdinal);}
    return true;
}
inline bool Valid(const Source& S)
{
    if(!S.SourceGeometryVerified)return false;
    unsigned Triangles=0,Roots=0;std::bitset<BermudaSeat::ExactRoots> Seen;
    for(unsigned I=0;I<Parts;++I){const auto& P=S.Part[I];if(P.Variant!=I||!ValidPart(P))return false;
        if(P.Triangles>BermudaSeat::ExactTriangles-Triangles||P.Roots.size()>BermudaSeat::ExactRoots-Roots)return false;
        Triangles+=P.Triangles;Roots+=unsigned(P.Roots.size());for(const auto& R:P.Roots){if(Seen.test(R.OriginalOrdinal))return false;Seen.set(R.OriginalOrdinal);}}
    return Triangles==BermudaSeat::ExactTriangles&&Roots==BermudaSeat::ExactRoots&&Seen.all();
}
inline bool Admit(Budget& Used,const Seat& P,Budget Cap)
{
    if(Used.Units>=Cap.Units||Used.Triangles>Cap.Triangles||Used.Roots>Cap.Roots||
       P.Triangles>Cap.Triangles-Used.Triangles||P.Roots>Cap.Roots-Used.Roots)return false;
    ++Used.Units;Used.Triangles+=P.Triangles;Used.Roots+=P.Roots;return true;
}
enum class Disposition { Accepted, Habitat, Fit, Clearance };
// Optional exact observations; legacy callers omit this and retain all prior
// admission and callback order. Counts measure attempted queries, not acceptance.
enum class FitStage : unsigned { None, Input, CenterHabitat, CenterNormal, PatchClearance, Tangent, RootHabitat, RootClearance, RimHabitat, Residual, Accepted };
struct FitObservation {FitStage Stage=FitStage::None;unsigned RootSamples=0,RimSamples=0;double LowM=0.,HighM=0.;};
// Callers must provide the existing actual mesh surface/light/patch/physical
// clearance owner. Both nominal and actual zero-height root are queried, and
// exactly the former fit and heel callback order/thresholds remain in effect.
template<class Sampler,class LightAt,class PatchAt,class ClearPatch,class ClearRoot,class Validator>
Disposition FitAtChecked(const SourcePart& Part,std::uint64_t Id,double X,double Y,double Yaw,double Weight,
                 const Sampler& Sample,const LightAt& Light,const PatchAt& Patch,const ClearPatch& Clear,const ClearRoot& RootClear,Seat& Out,const Validator& IsValid,FitObservation* Observation=nullptr)
{
    Out={};if(Observation)*Observation={};
    const auto Fail=[&](FitStage Stage,Disposition D){if(Observation)Observation->Stage=Stage;return D;};
    if(!Id||!IsValid(Part)||!std::isfinite(X+Y+Yaw+Weight)||Weight<=0.)return Fail(FitStage::Input,Disposition::Habitat);
    const auto H=Sample(X,Y);
    if(BermudaSeat::Habitat(H,Light(X,Y,H),Patch(X,Y))<=0.)return Fail(FitStage::CenterHabitat,Disposition::Habitat);
    if(!std::isfinite(H.HeightM+H.NormalX+H.NormalY+H.NormalZ)||std::abs(H.NormalX*H.NormalX+H.NormalY*H.NormalY+H.NormalZ*H.NormalZ-1.)>.001)return Fail(FitStage::CenterNormal,Disposition::Fit);
    if(!Clear(X,Y,Part.ClearanceRadiusM))return Fail(FitStage::PatchClearance,Disposition::Clearance);
    const double C=std::cos(Yaw),S=std::sin(Yaw),Dot=C*H.NormalX+S*H.NormalY,AX=C-Dot*H.NormalX,AY=S-Dot*H.NormalY,AZ=-Dot*H.NormalZ;
    const double Norm=std::sqrt(AX*AX+AY*AY+AZ*AZ);if(Norm<.9)return Fail(FitStage::Tangent,Disposition::Fit);
    const double UX=AX/Norm,UY=AY/Norm,UZ=AZ/Norm,VX=H.NormalY*UZ-H.NormalZ*UY,VY=H.NormalZ*UX-H.NormalX*UZ,VZ=H.NormalX*UY-H.NormalY*UX;
    double Low=0.,High=0.;bool Fit=true,ClearFit=true;
    const auto Probe=[&](double LocalX,double LocalY,bool RootProbe){
        const double RX=X+LocalX*UX+LocalY*VX,RY=Y+LocalX*UY+LocalY*VY,Plane=H.HeightM+LocalX*UZ+LocalY*VZ;
        if(Observation){if(RootProbe)++Observation->RootSamples;else ++Observation->RimSamples;}
        const auto Q=Sample(RX,RY);if(BermudaSeat::Habitat(Q,Light(RX,RY,Q),Patch(RX,RY))<=0.||!std::isfinite(Q.HeightM)){Fit=false;if(Observation)Observation->Stage=RootProbe?FitStage::RootHabitat:FitStage::RimHabitat;return;}
        const double Residual=Q.HeightM-Plane;Low=std::min(Low,Residual);High=std::max(High,Residual);
        if(RootProbe&&!RootClear(RX,RY,.004)){ClearFit=false;if(Observation)Observation->Stage=FitStage::RootClearance;}
    };
    for(const auto& R:Part.Roots){Probe(R.Local.X,R.Local.Y,true);if(!Fit||!ClearFit)break;Probe(R.Local.BottomX,R.Local.BottomY,true);if(!Fit||!ClearFit)break;}
    for(unsigned A=0;A<8&&Fit&&ClearFit;++A){const double Phi=ForestArt::Pi*A/4.;Probe(Part.ClearanceRadiusM*std::cos(Phi),Part.ClearanceRadiusM*std::sin(Phi),false);}
    const double Residual=(High-Low)/2.;if(Observation){Observation->LowM=Low;Observation->HighM=High;}
    if(!Fit)return Disposition::Fit;
    if(Residual>BermudaSeat::RootResidualM)return Fail(FitStage::Residual,Disposition::Fit);
    if(!ClearFit)return Disposition::Clearance;
    Out={{Id,X,Y,H.HeightM+(High+Low)/2.,H.NormalX,H.NormalY,H.NormalZ,Yaw,Residual,Weight},Part.Variant,Part.Triangles,unsigned(Part.Roots.size()),Part.ClearanceRadiusM};
    if(Observation)Observation->Stage=FitStage::Accepted;
    return Disposition::Accepted;
}
template<class Sampler,class LightAt,class PatchAt,class ClearPatch,class ClearRoot>
Disposition FitAt(const SourcePart& Part,std::uint64_t Id,double X,double Y,double Yaw,double Weight,
                 const Sampler& Sample,const LightAt& Light,const PatchAt& Patch,const ClearPatch& Clear,const ClearRoot& RootClear,Seat& Out)
{
    return FitAtChecked(Part,Id,X,Y,Yaw,Weight,Sample,Light,Patch,Clear,RootClear,Out,ValidPart);
}
template<class Sampler,class LightAt,class PatchAt,class ClearPatch,class ClearRoot>
Plan Build(int TileX,int TileY,std::uint64_t Seed,const Source& Data,bool Enabled,const Sampler& Sample,const LightAt& Light,const PatchAt& Patch,const ClearPatch& Clear,const ClearRoot& RootClear)
{
    Plan Out;if(!Enabled||!Valid(Data))return Out;
    const double MinX=TileX*ForestArt::TileM,MinY=TileY*ForestArt::TileM,MaxX=MinX+ForestArt::TileM,MaxY=MinY+ForestArt::TileM;
    const int StartX=int(std::ceil(MinX/SpacingM)),StartY=int(std::ceil(MinY/SpacingM));
    std::vector<Seat> Candidates;
    for(int J=StartY;J*SpacingM<MaxY;++J)for(int I=StartX;I*SpacingM<MaxX;++I){
        const auto Key=ForestArt::Mix(Seed^ForestArt::Mix(std::uint64_t(std::uint32_t(I)))^ForestArt::Mix(std::uint64_t(std::uint32_t(J))<<32)^0x65ad8920cfbd034full);
        const auto& Part=Data.Part[unsigned(Key%Parts)];
        const double X=I*SpacingM+JitterM*(2.*ForestArt::Unit(Key^1ull)-1.),Y=J*SpacingM+JitterM*(2.*ForestArt::Unit(Key^2ull)-1.);
        if(X-Part.ClearanceRadiusM<MinX||X+Part.ClearanceRadiusM>=MaxX||Y-Part.ClearanceRadiusM<MinY||Y+Part.ClearanceRadiusM>=MaxY)continue;
        ++Out.Considered;const auto H=Sample(X,Y);const double Weight=BermudaSeat::Habitat(H,Light(X,Y,H),Patch(X,Y));
        if(Weight<=0.||ForestArt::Unit(Key^3ull)>Weight){++Out.HabitatRejected;continue;}
        Seat P;const auto Result=FitAt(Part,Key?Key:1ull,X,Y,2.*ForestArt::Pi*ForestArt::Unit(Key^4ull),Weight,Sample,Light,Patch,Clear,RootClear,P);
        switch(Result){case Disposition::Accepted:Candidates.push_back(P);break;case Disposition::Habitat:++Out.HabitatRejected;break;case Disposition::Fit:++Out.FitRejected;break;case Disposition::Clearance:++Out.ClearanceRejected;break;}
    }
    std::sort(Candidates.begin(),Candidates.end(),[](const Seat& A,const Seat& B){return A.Pose.Habitat==B.Pose.Habitat?A.Pose.Id<B.Pose.Id:A.Pose.Habitat>B.Pose.Habitat;});
    for(const auto& P:Candidates){bool Occupied=false;for(const auto& Q:Out.Seats)if(std::hypot(P.Pose.X-Q.Pose.X,P.Pose.Y-Q.Pose.Y)<P.RadiusM+Q.RadiusM){Occupied=true;break;}
        if(Occupied){++Out.ClearanceRejected;continue;}
        if(!Admit(Out.Submitted,P,{TileUnits,TileTriangles,TileRoots})){++Out.BudgetRejected;continue;}Out.Seats.push_back(P);}
    return Out;
}
inline std::vector<Seat> Near(const std::vector<Seat>& Candidates,double X,double Y,const std::vector<std::uint64_t>& PreviouslyResident,Budget& Submitted)
{
    Submitted={};std::vector<Seat> Order,Out;if(!std::isfinite(X+Y))return Out;
    for(const auto& P:Candidates){const bool Was=std::find(PreviouslyResident.begin(),PreviouslyResident.end(),P.Pose.Id)!=PreviouslyResident.end();
        if(std::hypot(P.Pose.X-X,P.Pose.Y-Y)<=(Was?BermudaSeat::ExitM:BermudaSeat::NearM))Order.push_back(P);}
    std::sort(Order.begin(),Order.end(),[&](const Seat& A,const Seat& B){const double DA=std::hypot(A.Pose.X-X,A.Pose.Y-Y),DB=std::hypot(B.Pose.X-X,B.Pose.Y-Y);return DA==DB?A.Pose.Id<B.Pose.Id:DA<DB;});
    for(const auto& P:Order)if(Admit(Submitted,P,{NearUnits,NearTriangles,NearRoots}))Out.push_back(P);
    return Out;
}
}
