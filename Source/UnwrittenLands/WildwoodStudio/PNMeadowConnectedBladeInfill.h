#pragma once
#include "PNMeadowConnectedBladeSeat.h"
namespace WildwoodStudio::PNMeadowConnectedBlade {
// One owner contributes both tall authored clumps and inexpensive real
// individual source blades. All costs debit the SAME triangle/root ledger.
// The old unit cap remains on the old expensive clumps; the new explicitly
// reviewed unit limit corresponds to cheap 21-63 triangle blades.
inline constexpr unsigned MaxCombinedUnits=16000,NearBladeUnits=400,MediumBladeUnits=260;
inline constexpr unsigned NearEndpointBudget=800,MediumEndpointBudget=520;
inline constexpr double CandidateSpacingM=.20;
struct InfillPlan {
 std::vector<Seat> Seats;W::Budget Total;
 unsigned CandidateCount=0,HabitatRejected=0,FootRejected=0,RootRejected=0;
 bool Valid=false;
};
template<class Sample,class Light,class Foot,class Clear>
InfillPlan BuildInfill(int TX,int TY,std::uint64_t Seed,bool Near,const std::vector<Source>& SourceData,
 const W::Plan& Tall,const std::vector<W::Source>& TallSources,W::Budget GlobalUsed,W::Budget GlobalLimit,
 const Sample& Query,const Light& Sun,const Foot& FootClear,const Clear& HeelClear,bool SparseTallAccents=false){
 InfillPlan Out;
 if(TX< -16||TX>=16||TY< -16||TY>=16||SourceData.size()!=14||
    GlobalLimit.Units>MaxCombinedUnits||GlobalLimit.Roots>W::MaxRoots||GlobalLimit.Source>W::MaxSource||
    GlobalLimit.Fallback>W::MaxFallback||GlobalUsed.Units>GlobalLimit.Units||GlobalUsed.Roots>GlobalLimit.Roots||
    GlobalUsed.Source>GlobalLimit.Source||GlobalUsed.Fallback>GlobalLimit.Fallback)return Out;
 for(const auto& S:SourceData)if(!Valid(S))return Out;
 // Seed shared root index from exact existing tall source transforms; no
 // separate stock owner and no duplicate roots. Tile seams remain exclusive.
 O::RootIndex Roots;
 for(const auto& T:Tall.Seats){
  if(T.SourceIndex>=TallSources.size())return Out;
  const auto& G0=TallSources[T.SourceIndex];
  A::Site H;H.NormalX=T.Pose.NX;H.NormalY=T.Pose.NY;H.NormalZ=T.Pose.NZ;
  const auto B=W::Frame(H,T.Pose.Yaw);if(!B.Valid)return Out;
  std::vector<O::Point> R;R.reserve(G0.Data.Roots.size());
  for(const auto& V:G0.Data.Roots){const auto Q=W::Offset(B,V);R.push_back({T.Pose.X+Q.X,T.Pose.Y+Q.Y});}
  if(!Roots.Clears(R))return Out;
  Roots.Add(R);
 }
 // GlobalUsed includes the full proposed tall plan plus all resident tiles.
 // Existing tall stock is not removed if the supplemental budget is exhausted.
 Out.Total=GlobalUsed;Out.Valid=true;
 const unsigned UnitCap=SparseTallAccents&&Near?48u:Near?NearBladeUnits:MediumBladeUnits,RootCap=SparseTallAccents&&Near?96u:Near?NearEndpointBudget:MediumEndpointBudget;
 const double X0=TX*A::TileM,Y0=TY*A::TileM;
 // Each one-metre cell gets a deterministic candidate before its next
 // infill pass, avoiding a visible rectangular cutoff within one tile.
 for(unsigned Pass=0;Pass<25&&Out.Seats.size()<UnitCap;++Pass){
  struct Candidate{std::uint64_t Id;int X,Y;};std::array<Candidate,256> Cells{};
  for(int Y=0;Y<16;++Y)for(int X=0;X<16;++X){const auto K=A::Key(TX*16+X,TY*16+Y,Seed,0x0f125b00ull+Pass);Cells[unsigned(Y*16+X)]={K?K:1ull,X,Y};}
  std::sort(Cells.begin(),Cells.end(),[](const Candidate& L,const Candidate& R){return L.Id<R.Id;});
  for(const auto& C:Cells){
   if(Out.Seats.size()>=UnitCap||Out.Total.Roots-GlobalUsed.Roots>=RootCap||Out.Total.Units>=GlobalLimit.Units||GlobalLimit.Roots-Out.Total.Roots<2)break;
   ++Out.CandidateCount;
   // Multiplicative modulo 25 permutes each native one-metre cell's
   // subcells; no duplicate subcell between passes.
   const auto K=A::Key(TX*16+C.X,TY*16+C.Y,Seed,0x0f125affull);
   const unsigned Sub=(Pass*7+unsigned(K%25))%25;
   const double X=X0+C.X+CandidateSpacingM*(double(Sub%5)+.5+.6*(A::Unit(C.Id^1ull)-.5));
   const double Y=Y0+C.Y+CandidateSpacingM*(double(Sub/5)+.5+.6*(A::Unit(C.Id^2ull)-.5));
   const auto H=Query(X,Y);const double L=Sun(X,Y,H),Slow=A::Region(X,Y,12.,Seed,0x83ba6211ull),D=W::Density(H,L,Slow);
   if(D<=0.||A::Unit(C.Id^3ull)>D||(SparseTallAccents&&Near&&(D<.55||Slow<.50||A::Unit(C.Id^0x41434345ull)>.35))){++Out.HabitatRejected;continue;}
   if(!FootClear(X,Y,.012)){++Out.FootRejected;continue;}
   const auto SeamClear=[&](double RX,double RY,double R){
    return RX>=X0+W::Seam&&RX<=X0+A::TileM-W::Seam&&RY>=Y0+W::Seam&&RY<=Y0+A::TileM-W::Seam&&HeelClear(RX,RY,R);
   };
   const unsigned Start=unsigned(A::Mix(C.Id^5ull)%SourceData.size());
   bool Placed=false;
   for(unsigned I=0;I<SourceData.size();++I){
    const auto& S=SourceData[(Start+I)%SourceData.size()];
    if(auto Seat0=Place(S,C.Id,X,Y,2.*A::Pi*A::Unit(C.Id^6ull),Slow,Query,Sun,SeamClear,Roots,Out.Total,GlobalLimit)){
     Out.Seats.push_back(*Seat0);Placed=true;break;}
   }
   if(!Placed)++Out.RootRejected;
  }
 }
 return Out;
}
}
