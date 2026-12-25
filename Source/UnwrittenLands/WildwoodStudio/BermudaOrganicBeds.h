#pragma once
#include "BermudaMicroPatch.h"
#include <unordered_map>

namespace WildwoodStudio::Ecology::BermudaOrganicBeds
{
// Source-native quarter-cell spacing; actual masked top-down core fraction from
// the verified unscaled 762-root source (raw alpha clip .333), not rendered area.
inline constexpr double PitchM=.25,MinRootSeparationM=.008,SourceCoreMaskedFraction=.402997;
inline constexpr double BedFieldM=1.35;
struct Plan {BermudaMicroPatch::Plan Placement;unsigned HardHabitatRejected=0,BedFieldRejected=0,SameSpeciesRootRejected=0;};
inline double BedOccupancy(double Target)
{
    return std::isfinite(Target)?std::clamp(Target/SourceCoreMaskedFraction,0.,1.):0.;
}
inline double BedField(double X,double Y,std::uint64_t Seed)
{
    // Coherent signed field, independent of candidate roll and tile ownership.
    const double WX=.35*(2.*ForestArt::Region(X,Y,3.7,Seed,0xad845ull)-1.);
    const double WY=.35*(2.*ForestArt::Region(X,Y,3.7,Seed,0xad846ull)-1.);
    return .82*ForestArt::Region(X+WX,Y+WY,BedFieldM,Seed,0xad847ull)+.18*ForestArt::Region(X,Y,2.9,Seed,0xad848ull);
}
inline bool InBed(double Target,double Field) {return BedOccupancy(Target)>0.&&Field<BedOccupancy(Target);}
using Point=std::array<double,2>;
inline std::vector<Point> RootPoints(const BermudaMicroPatch::Seat& S,const BermudaMicroPatch::SourcePart& Part)
{
    const auto& P=S.Pose;const double C=std::cos(P.Yaw),Q=std::sin(P.Yaw),Dot=C*P.NX+Q*P.NY,AX=C-Dot*P.NX,AY=Q-Dot*P.NY,AZ=-Dot*P.NZ;
    const double Norm=std::sqrt(AX*AX+AY*AY+AZ*AZ);if(!std::isfinite(Norm)||Norm<.9)return {};
    const double UX=AX/Norm,UY=AY/Norm,UZ=AZ/Norm,VX=P.NY*UZ-P.NZ*UY,VY=P.NZ*UX-P.NX*UZ;
    std::vector<Point> Out;Out.reserve(2*Part.Roots.size());
    for(const auto& R:Part.Roots){const auto& A=R.Local;Out.push_back({P.X+A.X*UX+A.Y*VX,P.Y+A.X*UY+A.Y*VY});Out.push_back({P.X+A.BottomX*UX+A.BottomY*VX,P.Y+A.BottomX*UY+A.BottomY*VY});}
    return Out;
}
class RootIndex
{
    using Key=std::pair<int,int>;
    struct KeyHash {std::size_t operator()(const Key& K)const noexcept{return std::size_t(ForestArt::Mix((std::uint64_t(std::uint32_t(K.first))<<32)|std::uint32_t(K.second)));}};
    std::unordered_map<Key,std::vector<Point>,KeyHash> Cells;
    static Key Cell(const Point& P){return {int(std::floor(P[0]/MinRootSeparationM)),int(std::floor(P[1]/MinRootSeparationM))};}
public:
    bool Clears(const std::vector<Point>& Points)const
    {
        if(Points.empty())return false;
        for(const auto& P:Points){if(!std::isfinite(P[0]+P[1])||std::abs(P[0])>257.||std::abs(P[1])>257.)return false;
          const auto K=Cell(P);for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X){const auto I=Cells.find({K.first+X,K.second+Y});if(I==Cells.end())continue;
          for(const auto& Q:I->second)if(std::hypot(P[0]-Q[0],P[1]-Q[1])<MinRootSeparationM)return false;}}
        return true;
    }
    void Add(const std::vector<Point>& Points){for(const auto& P:Points)Cells[Cell(P)].push_back(P);}
};
// Conservative ordered canonical spatial broad phase. The actual clearance
// callback still performs its original role/footprint/heel test. No unordered
// iteration determines a candidate or first blocker; cells are append-only in
// original canonical vector order and queried by exact signed coordinates.
class CanonicalClearanceIndex
{
    using Key=std::pair<int,int>;
    struct KeyHash {std::size_t operator()(const Key& K)const noexcept{return std::size_t(ForestArt::Mix((std::uint64_t(std::uint32_t(K.first))<<32)|std::uint32_t(K.second)));}};
    std::unordered_map<Key,std::vector<std::size_t>,KeyHash> Cells;
    std::vector<std::size_t> All,Empty;
    double MaxR=0.;bool Use=false;
    static constexpr double Step=2.;
    static Key Cell(double X,double Y){return {int(std::floor(X/Step)),int(std::floor(Y/Step))};}
public:
    CanonicalClearanceIndex(const std::vector<ForestArt::Placement>& Plants,const ForestArt::CrownMetrics& Metrics,double Radius,bool Enabled,double ReviewedMaximum=.4):MaxR(Radius),Use(Enabled)
    {
        All.reserve(Plants.size());for(std::size_t I=0;I<Plants.size();++I)All.push_back(I);
        if(!Use||!std::isfinite(MaxR)||MaxR<=0.||MaxR>ReviewedMaximum||ReviewedMaximum>.60){Use=false;return;}
        for(std::size_t I=0;I<Plants.size();++I){const auto& P=Plants[I];double Foot=P.HeelRadiusM,Reach=Foot+.15;
          if(!ForestArt::Mature(P.Kind)&&!ForestArt::Young(P.Kind)){
            if(const auto* A=Metrics.Scan(P.Kind,P.Variant))Foot=std::max(Foot,.5*std::hypot(A->WidthM,A->DepthM)*P.Scale);
            Foot=std::max(Foot,std::hypot(P.HalfLengthM,P.HalfWidthM));Reach=Foot+.025;
          }
          // Invalid/extreme values conservatively disable the optimization.
          if(!std::isfinite(P.X+P.Y+P.HeelRadiusM+P.Scale+P.HalfLengthM+P.HalfWidthM+Reach)||std::abs(P.X)>256.||std::abs(P.Y)>256.||Reach<0.||Reach>32.){Use=false;Cells.clear();return;}
          const double R=Reach+MaxR+.000001;const auto Lo=Cell(P.X-R,P.Y-R),Hi=Cell(P.X+R,P.Y+R);
          for(int Y=Lo.second;Y<=Hi.second;++Y)for(int X=Lo.first;X<=Hi.first;++X)Cells[{X,Y}].push_back(I);
        }
    }
    const std::vector<std::size_t>& Query(double X,double Y,double R)const
    {
        if(!Use||!std::isfinite(X+Y+R)||R<0.||R>MaxR||std::abs(X)>256.||std::abs(Y)>256.)return All;
        const auto I=Cells.find(Cell(X,Y));return I==Cells.end()?Empty:I->second;
    }
};
template<class Sampler,class LightAt,class PatchAt,class ClearPatch,class ClearRoot>
Plan Build(int TileX,int TileY,std::uint64_t Seed,const BermudaMicroPatch::Source& Data,bool Enabled,const Sampler& Sample,const LightAt& Light,const PatchAt& Patch,const ClearPatch& Clear,const ClearRoot& RootClear)
{
    using namespace BermudaMicroPatch;
    Plan Out;if(!Enabled||!Valid(Data))return Out;auto& P=Out.Placement;
    if(TileX< -16||TileX>=16||TileY< -16||TileY>=16)return Out;
    const double MinX=TileX*ForestArt::TileM,MinY=TileY*ForestArt::TileM,MaxX=MinX+ForestArt::TileM,MaxY=MinY+ForestArt::TileM;
    struct Ranked {Seat Item;double Rank=0.;};std::vector<Ranked> Candidates;
    for(int J=int(std::ceil(MinY/PitchM));J*PitchM<MaxY;++J)for(int I=int(std::ceil(MinX/PitchM));I*PitchM<MaxX;++I){
      const auto Key=ForestArt::Mix(Seed^ForestArt::Mix(std::uint64_t(std::uint32_t(I)))^ForestArt::Mix(std::uint64_t(std::uint32_t(J))<<32)^0x13cd8920cfbd823full);
      // Native 25cm core cell, same 1:1 source scale and no invented blades.
      // Small coherent directional variation rather than independent random yaw.
      const auto& Part=Data.Part[unsigned(Key%Parts)];
      const double X=I*PitchM+.006*(2.*ForestArt::Unit(Key^1ull)-1.),Y=J*PitchM+.006*(2.*ForestArt::Unit(Key^2ull)-1.);
      if(X-Part.ClearanceRadiusM<MinX||X+Part.ClearanceRadiusM>=MaxX||Y-Part.ClearanceRadiusM<MinY||Y+Part.ClearanceRadiusM>=MaxY)continue;
      ++P.Considered;const auto H=Sample(X,Y);const double Weight=BermudaSeat::Habitat(H,Light(X,Y,H),Patch(X,Y));const double Field=BedField(X,Y,Seed);
      if(Weight<=0.){++P.HabitatRejected;++Out.HardHabitatRejected;continue;}
      if(!InBed(Weight,Field)){++P.HabitatRejected;++Out.BedFieldRejected;continue;}
      // A coherent bed admits every viable core cell rather than thinning each
      // with a separate random coin flip. Target is still the real habitat field.
      const double Yaw=2.*ForestArt::Pi*ForestArt::Region(X,Y,3.1,Seed,0xad849ull)+.08*(2.*ForestArt::Unit(Key^4ull)-1.);
      Seat S;const auto Status=FitAt(Part,Key?Key:1ull,X,Y,Yaw,Weight,Sample,Light,Patch,Clear,RootClear,S);
      switch(Status){case Disposition::Accepted:Candidates.push_back({S,BedOccupancy(S.Pose.Habitat)-Field});break;case Disposition::Habitat:++P.HabitatRejected;++Out.HardHabitatRejected;break;case Disposition::Fit:++P.FitRejected;break;case Disposition::Clearance:++P.ClearanceRejected;break;}
    }
    std::sort(Candidates.begin(),Candidates.end(),[](const Ranked& A,const Ranked& B){
      return A.Rank==B.Rank?A.Item.Pose.Id<B.Item.Pose.Id:A.Rank>B.Rank;});
    RootIndex Roots;
    for(const auto& Candidate:Candidates){const auto& S=Candidate.Item;
      const auto Points=RootPoints(S,Data.Part[S.Variant]);
      // Only same-species blade overhang may interleave. Every nominal AND
      // actual bottom root is spatially indexed; no root discs overlap.
      if(!Roots.Clears(Points)){++P.ClearanceRejected;++Out.SameSpeciesRootRejected;continue;}
      if(!Admit(P.Submitted,S,{TileUnits,TileTriangles,TileRoots})){++P.BudgetRejected;continue;}
      Roots.Add(Points);P.Seats.push_back(S);
    }
    return Out;
}
}
