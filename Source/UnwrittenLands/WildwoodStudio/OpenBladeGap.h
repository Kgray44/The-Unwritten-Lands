#pragma once
#include "BermudaFeatheredBeds.h"
#include <set>

namespace WildwoodStudio::Ecology::OpenBladeGap
{
// The six existing Lantern tiny scans are not a new species. A/B/C are 4/1/2
// real upright source components. Native source/material/root readback MUST
// authorize the three rows before any runtime use. No authored scaling.
inline constexpr unsigned NativeVariantFirst=11,Parts=3;
inline constexpr double PitchM=.11,EdgeM=.30,RootResidualM=.008;
inline constexpr BermudaMicroPatch::Budget TileCap{384,30336,1536},NearCap{1536,121344,6144};
inline constexpr std::array<unsigned,Parts> ExactTriangles{79,28,40},ExactRoots{4,1,2};
struct Point3{double X=0.,Y=0.,Z=0.;};
struct Root{Point3 Nominal,Bottom;};
struct Part{unsigned NativeVariant=0,Triangles=0;double RadiusM=0.,MinZ=0.,MaxZ=0.;std::vector<Root> Roots;};
struct Source{std::array<Part,Parts> Mesh;bool NativeGeometryMaterialVerified=false;};
struct Unit{BermudaSeat::Seat Pose;unsigned Variant=0,Roots=0,Triangles=0;double RadiusM=0.;};
struct Plan{std::vector<Unit> Seats;BermudaMicroPatch::Budget Submitted{};unsigned Considered=0,HabitatRejected=0,GapRejected=0,FitRejected=0,ClearanceRejected=0,RootRejected=0,BudgetRejected=0;};
inline bool Valid(const Source& S)
{
    if(!S.NativeGeometryMaterialVerified)return false;
    for(unsigned I=0;I<Parts;++I){const auto& P=S.Mesh[I];if(P.NativeVariant!=NativeVariantFirst+I||P.Triangles!=ExactTriangles[I]||P.Roots.size()!=ExactRoots[I]||
        !std::isfinite(P.RadiusM+P.MinZ+P.MaxZ)||P.RadiusM<=0.||P.RadiusM>.10||P.MinZ<-.01||P.MaxZ<=P.MinZ||P.MaxZ-P.MinZ>.13)return false;
        for(const auto& R:P.Roots){for(const auto& X:{R.Nominal,R.Bottom})if(!std::isfinite(X.X+X.Y+X.Z)||std::hypot(X.X,X.Y)>P.RadiusM||X.Z<P.MinZ-1.e-6||X.Z>P.MinZ+.004)return false;
          if(std::hypot(R.Nominal.X-R.Bottom.X,R.Nominal.Y-R.Bottom.Y)>.004)return false;}}
    return true;
}
inline Point3 World(const Unit& S,const Point3& P)
{
    // Original small upright mesh, yaw only; preserve true blade vertical axis.
    const double C=std::cos(S.Pose.Yaw),Q=std::sin(S.Pose.Yaw);
    return {S.Pose.X+C*P.X-Q*P.Y,S.Pose.Y+Q*P.X+C*P.Y,S.Pose.Z+P.Z};
}
inline std::vector<BermudaOrganicBeds::Point> Points(const Unit& S,const Part& P)
{
    std::vector<BermudaOrganicBeds::Point> Out;for(const auto& R:P.Roots)for(const auto& X:{R.Nominal,R.Bottom}){const auto W=World(S,X);Out.push_back({W.X,W.Y});}return Out;
}
inline bool Admit(BermudaMicroPatch::Budget& Used,const Unit& S,BermudaMicroPatch::Budget Cap)
{
    BermudaMicroPatch::Seat P;P.Triangles=S.Triangles;P.Roots=S.Roots;
    return BermudaMicroPatch::Admit(Used,P,Cap);
}
template<class Sampler,class LightAt,class PatchAt,class ClearPatch,class ClearRoot>
Plan Build(int TileX,int TileY,std::uint64_t Seed,const Source& Data,const BermudaFeatheredBeds::Source& FeatherSource,
           const std::vector<BermudaMicroPatch::Seat>& Feathered,bool Enabled,const Sampler& Sample,const LightAt& Light,const PatchAt& Patch,const ClearPatch& Clear,const ClearRoot& RootClear)
{
    namespace O=BermudaOrganicBeds;Plan Out;
    if(!Enabled||!Valid(Data)||!BermudaFeatheredBeds::Valid(FeatherSource)||Feathered.empty()||TileX< -16||TileX>=16||TileY< -16||TileY>=16)return Out;
    O::RootIndex Used;for(const auto& S:Feathered){if(S.Variant>=FeatherSource.Mesh.size())return {};const auto Points=O::RootPoints(S,FeatherSource.Mesh[S.Variant]);if(Points.empty())return {};Used.Add(Points);}
    const double MinX=TileX*ForestArt::TileM,MinY=TileY*ForestArt::TileM,MaxX=MinX+ForestArt::TileM,MaxY=MinY+ForestArt::TileM;
    struct Candidate{Unit S;double Rank=0.;};std::vector<Candidate> Candidates;
    // Generate only near real feathered parent edges, not every cell in a
    // forest tile. Signed global keys deduplicate overlaps without order noise.
    std::set<std::pair<int,int>> Cells;
    for(const auto& S:Feathered){const double R=S.RadiusM+.103+EdgeM+.035;
        const int I0=int(std::ceil(std::max(MinX,S.Pose.X-R)/PitchM)),I1=int(std::floor(std::min(MaxX,S.Pose.X+R)/PitchM));
        const int J0=int(std::ceil(std::max(MinY,S.Pose.Y-R)/PitchM)),J1=int(std::floor(std::min(MaxY,S.Pose.Y+R)/PitchM));
        for(int J=J0;J<=J1;++J)for(int I=I0;I<=I1;++I)Cells.emplace(J,I);}
    for(const auto& Cell:Cells){const int J=Cell.first,I=Cell.second;
        const auto Key=ForestArt::Mix(Seed^ForestArt::Mix(std::uint64_t(std::uint32_t(I)))^(ForestArt::Mix(std::uint64_t(std::uint32_t(J)))<<32)^0xd74dab38230c779bull);
        const double X=I*PitchM+.035*(2.*ForestArt::Unit(Key^1ull)-1.),Y=J*PitchM+.035*(2.*ForestArt::Unit(Key^2ull)-1.);
        if(X<MinX||X>=MaxX||Y<MinY||Y>=MaxY)continue;
        ++Out.Considered;const auto H=Sample(X,Y);const double W=BermudaSeat::Habitat(H,Light(X,Y,H),Patch(X,Y));
        if(W<=0.||!O::InBed(W,O::BedField(X,Y,Seed))){++Out.HabitatRejected;continue;}
        const unsigned V=unsigned(Key%Parts);const auto& P=Data.Mesh[V];const double Radius=P.RadiusM+.003;
        if(X-Radius<MinX||X+Radius>=MaxX||Y-Radius<MinY||Y+Radius>=MaxY){++Out.ClearanceRejected;continue;}
        double Gap=1.e9;for(const auto& S:Feathered)Gap=std::min(Gap,std::hypot(X-S.Pose.X,Y-S.Pose.Y)-S.RadiusM-Radius);
        // Only genuine open inter-clump shoulder/gaps, not an unrelated carpet.
        if(Gap<0.||Gap>EdgeM){++Out.GapRejected;continue;}
        if(!Clear(X,Y,Radius)){++Out.ClearanceRejected;continue;}
        Unit S{{Key?Key:1ull,X,Y,H.HeightM,0.,0.,1.,2.*ForestArt::Pi*ForestArt::Unit(Key^3ull),0.,W},V,unsigned(P.Roots.size()),P.Triangles,Radius};
        double Lo=0.,Hi=0.;bool Fit=true,Cleared=true;
        for(const auto& R:P.Roots)for(const auto& Q:{R.Nominal,R.Bottom}){const auto A=World(S,Q);const auto G=Sample(A.X,A.Y);if(BermudaSeat::Habitat(G,Light(A.X,A.Y,G),Patch(A.X,A.Y))<=0.||!std::isfinite(G.HeightM)){Fit=false;continue;}
            if(!RootClear(A.X,A.Y,.004))Cleared=false;
            const double Z=G.HeightM-A.Z;Lo=std::min(Lo,Z);Hi=std::max(Hi,Z);}
        if(!Fit||!std::isfinite(H.HeightM)||!std::isfinite(Lo+Hi)||(Hi-Lo)*.5>RootResidualM){++Out.FitRejected;continue;}
        if(!Cleared){++Out.ClearanceRejected;continue;}
        S.Pose.Z+=(Hi+Lo)*.5;S.Pose.MaxResidualM=(Hi-Lo)*.5;
        Candidates.push_back({S,W*(1.-Gap/EdgeM)});
    }
    std::sort(Candidates.begin(),Candidates.end(),[](const Candidate& A,const Candidate& B){return A.Rank==B.Rank?A.S.Pose.Id<B.S.Pose.Id:A.Rank>B.Rank;});
    for(const auto& C:Candidates){const auto& S=C.S;const auto R=Points(S,Data.Mesh[S.Variant]);if(!Used.Clears(R)){++Out.RootRejected;continue;}
        if(!Admit(Out.Submitted,S,TileCap)){++Out.BudgetRejected;continue;}Used.Add(R);Out.Seats.push_back(S);}
    return Out;
}
inline std::vector<Unit> Near(const std::vector<Unit>& Candidates,double X,double Y,const std::vector<std::uint64_t>& Previous,BermudaMicroPatch::Budget& Used)
{
    Used={};std::vector<Unit> Order,Out;if(!std::isfinite(X+Y))return Out;
    for(const auto& S:Candidates)if(std::hypot(X-S.Pose.X,Y-S.Pose.Y)<=(std::find(Previous.begin(),Previous.end(),S.Pose.Id)==Previous.end()?BermudaSeat::NearM:BermudaSeat::ExitM))Order.push_back(S);
    std::sort(Order.begin(),Order.end(),[&](const Unit& A,const Unit& B){const double DA=std::hypot(A.Pose.X-X,A.Pose.Y-Y),DB=std::hypot(B.Pose.X-X,B.Pose.Y-Y);return DA==DB?A.Pose.Id<B.Pose.Id:DA<DB;});
    for(const auto& S:Order)if(Admit(Used,S,NearCap))Out.push_back(S);return Out;
}
}
