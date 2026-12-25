#pragma once
#include "BermudaOrganicBeds.h"

namespace WildwoodStudio::Ecology::BermudaFeatheredBeds
{
inline constexpr unsigned Parts=12;
using Part=BermudaMicroPatch::SourcePart;
struct Source {std::array<Part,Parts> Mesh;bool FreshSourceVerified=false;};
inline bool ValidPart(const Part& P)
{
    if(P.Variant>=Parts||P.Triangles==0||P.Triangles>BermudaSeat::ExactTriangles||P.Roots.empty()||P.Roots.size()>BermudaSeat::ExactRoots||
       !std::isfinite(P.StaticRadiusM+P.ClearanceRadiusM)||P.StaticRadiusM<=0.||P.ClearanceRadiusM<P.StaticRadiusM+.0019999||P.ClearanceRadiusM>P.StaticRadiusM+.003001||P.ClearanceRadiusM>=BermudaSeat::OuterRadiusM)return false;
    std::bitset<BermudaSeat::ExactRoots> Seen;
    for(const auto& R:P.Roots){const auto& A=R.Local;if(R.OriginalOrdinal>=BermudaSeat::ExactRoots||Seen.test(R.OriginalOrdinal)||!std::isfinite(A.X+A.Y+A.BottomX+A.BottomY)||
       std::hypot(A.X,A.Y)>P.ClearanceRadiusM||std::hypot(A.BottomX,A.BottomY)>P.StaticRadiusM+1.e-8||std::hypot(A.X-A.BottomX,A.Y-A.BottomY)>BermudaSeat::MaxBottomOffsetM)return false;Seen.set(R.OriginalOrdinal);}
    return true;
}
inline bool Valid(const Source& S)
{
    if(!S.FreshSourceVerified)return false;
    // Membership is per alternative, never a disjoint aggregate source partition.
    // Reusable mesh identity is (actual instance ID, original source ordinal).
    std::array<std::bitset<BermudaSeat::ExactRoots>,Parts> Sets;
    for(unsigned I=0;I<Parts;++I){const auto& P=S.Mesh[I];if(P.Variant!=I||!BermudaFeatheredBeds::ValidPart(P))return false;for(const auto& R:P.Roots)Sets[I].set(R.OriginalOrdinal);
      for(unsigned J=0;J<I;++J)if(Sets[J]==Sets[I])return false;}
    return true;
}
inline unsigned Variant(double BedInterior,std::uint64_t Key)
{
    // Dense authored templates dominate coherent bed interiors. Genuine
    // smaller source variants feather the margin instead of scaling a large one.
    if(BedInterior>=.25)return 8u+unsigned(Key%4u);
    if(BedInterior>=.08)return 3u+unsigned(Key%5u);
    return unsigned(Key%3u);
}
struct Plan {BermudaMicroPatch::Plan Placement;unsigned HardHabitatRejected=0,BedFieldRejected=0,SameSpeciesRootRejected=0;std::array<unsigned,3> AdmittedByClass{};};
template<class Sampler,class LightAt,class PatchAt,class ClearPatch,class ClearRoot>
Plan Build(int TileX,int TileY,std::uint64_t Seed,const Source& Data,bool Enabled,const Sampler& Sample,const LightAt& Light,const PatchAt& Patch,const ClearPatch& Clear,const ClearRoot& RootClear)
{
    namespace M=BermudaMicroPatch;namespace O=BermudaOrganicBeds;
    Plan Out;if(!Enabled||!Valid(Data)||TileX< -16||TileX>=16||TileY< -16||TileY>=16)return Out;auto& P=Out.Placement;
    const double MinX=TileX*ForestArt::TileM,MinY=TileY*ForestArt::TileM,MaxX=MinX+ForestArt::TileM,MaxY=MinY+ForestArt::TileM;
    struct Ranked{M::Seat Item;double Rank=0.;};std::vector<Ranked> Candidates;
    for(int J=int(std::ceil(MinY/O::PitchM));J*O::PitchM<MaxY;++J)for(int I=int(std::ceil(MinX/O::PitchM));I*O::PitchM<MaxX;++I){
      const auto Key=ForestArt::Mix(Seed^ForestArt::Mix(std::uint64_t(std::uint32_t(I)))^ForestArt::Mix(std::uint64_t(std::uint32_t(J))<<32)^0xd3c941f617f3cda7ull);
      // Mixed native silhouette and modest position jitter, no geometric scale.
      const double X=I*O::PitchM+.028*(2.*ForestArt::Unit(Key^1ull)-1.),Y=J*O::PitchM+.028*(2.*ForestArt::Unit(Key^2ull)-1.);
      if(X<MinX||X>=MaxX||Y<MinY||Y>=MaxY)continue;
      ++P.Considered;const auto H=Sample(X,Y);const double Weight=BermudaSeat::Habitat(H,Light(X,Y,H),Patch(X,Y)),Field=O::BedField(X,Y,Seed),Interior=O::BedOccupancy(Weight)-Field;
      if(Weight<=0.){++P.HabitatRejected;++Out.HardHabitatRejected;continue;}
      if(!O::InBed(Weight,Field)){++P.HabitatRejected;++Out.BedFieldRejected;continue;}
      const auto& Part=Data.Mesh[Variant(Interior/std::max(O::BedOccupancy(Weight),1.e-12),Key)];
      // Strict tile containment for the entire actual native silhouette.
      if(X-Part.ClearanceRadiusM<MinX||X+Part.ClearanceRadiusM>=MaxX||Y-Part.ClearanceRadiusM<MinY||Y+Part.ClearanceRadiusM>=MaxY){++P.ClearanceRejected;continue;}
      const double Yaw=2.*ForestArt::Pi*ForestArt::Region(X,Y,3.1,Seed,0xad849ull)+.35*(2.*ForestArt::Unit(Key^4ull)-1.);
      M::Seat S;const auto Status=M::FitAtChecked(Part,Key?Key:1ull,X,Y,Yaw,Weight,Sample,Light,Patch,Clear,RootClear,S,BermudaFeatheredBeds::ValidPart);
      switch(Status){case M::Disposition::Accepted:Candidates.push_back({S,Interior});break;case M::Disposition::Habitat:++P.HabitatRejected;++Out.HardHabitatRejected;break;case M::Disposition::Fit:++P.FitRejected;break;case M::Disposition::Clearance:++P.ClearanceRejected;break;}
    }
    std::sort(Candidates.begin(),Candidates.end(),[](const Ranked& A,const Ranked& B){return A.Rank==B.Rank?A.Item.Pose.Id<B.Item.Pose.Id:A.Rank>B.Rank;});O::RootIndex Roots;
    for(const auto& C:Candidates){const auto& S=C.Item;const auto Points=O::RootPoints(S,Data.Mesh[S.Variant]);
      if(!Roots.Clears(Points)){++P.ClearanceRejected;++Out.SameSpeciesRootRejected;continue;}
      if(!M::Admit(P.Submitted,S,{M::TileUnits,M::TileTriangles,M::TileRoots})){++P.BudgetRejected;continue;}
      Roots.Add(Points);P.Seats.push_back(S);++Out.AdmittedByClass[S.Variant<3?0u:(S.Variant<8?1u:2u)];
    }
    return Out;
}
}
