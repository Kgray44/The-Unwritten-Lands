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
// Existing authored PN05/09 connected blade variants are genuinely 48-82cm
// tall. Preserve the ordinary 48-blade near prefix; optional fine-edge
// colonies only repartition the same shared root/triangle budget.
inline constexpr unsigned FineNearUnits=200,FineNearEndpoints=400,FineAnchorsMax=3,FineSamplesPerAnchor=88;
inline constexpr double FineRadiusM=1.25;
inline unsigned FineRootReserve(bool LowSward,bool FineEcotone,unsigned AvailableRoots){
 return std::min(LowSward&&!FineEcotone?96u:400u,AvailableRoots/3);
}
inline double FineEdgeWeight(const A::Site& H,double Light,double Slow){
 const double D=W::Density(H,Light,Slow);if(D<=0.)return 0.;
 // Existing physical dry-root constraints remain in Density and Place.
 // Near stream/shore shoulder, warm damp openings and thinning canopy
 // support slender grasses. Exposed dry upland retains the old composition.
 const double Moist=A::Smooth(std::clamp((H.Moisture-.40)/.34,0.,1.));
 const double Edge=1.-A::Smooth(std::clamp((H.DrainageDistanceM-2.)/10.,0.,1.));
 const double Open=A::Smooth(std::clamp((Light-.45)/.38,0.,1.));
 return D*(.35+.65*Moist)*(.50+.50*std::max(Edge,Open))*(.65+.35*std::clamp(Slow,0.,1.));
}
struct InfillPlan {
 std::vector<Seat> Seats;W::Budget Total;
 unsigned CandidateCount=0,HabitatRejected=0,FootRejected=0,RootRejected=0,FineAnchors=0,FineUnits=0;
 bool Valid=false;
};
template<class Sample,class Light,class Foot,class Clear>
InfillPlan BuildInfill(int TX,int TY,std::uint64_t Seed,bool Near,const std::vector<Source>& SourceData,
 const W::Plan& Tall,const std::vector<W::Source>& TallSources,W::Budget GlobalUsed,W::Budget GlobalLimit,
 const Sample& Query,const Light& Sun,const Foot& FootClear,const Clear& HeelClear,bool SparseTallAccents=false,bool FineEcotone=false){
 InfillPlan Out;
 if(TX< -16||TX>=16||TY< -16||TY>=16||SourceData.size()!=14||
    GlobalLimit.Units>MaxCombinedUnits||GlobalLimit.Roots>W::MaxRoots||GlobalLimit.Source>W::MaxSource||
    GlobalLimit.Fallback>W::MaxFallback||GlobalUsed.Units>GlobalLimit.Units||GlobalUsed.Roots>GlobalLimit.Roots||
    GlobalUsed.Source>GlobalLimit.Source||GlobalUsed.Fallback>GlobalLimit.Fallback)return Out;
 if(FineEcotone&&(!Near||!SparseTallAccents))return Out;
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
 if(FineEcotone){
  struct FineAnchor{std::uint64_t Id=0;double X=0.,Y=0.,Weight=0.;};
  std::vector<FineAnchor> Choices,Anchors;Choices.reserve(256);Anchors.reserve(FineAnchorsMax);
  // Stable world-fixed 1m candidate lattice, ranked by continuous ecological
  // conditions; colonies have irregular circular boundaries and no camera term.
  for(int Y=0;Y<16;++Y)for(int X=0;X<16;++X){
   const auto K=A::Key(TX*16+X,TY*16+Y,Seed,0x504e46494e4531ull);
   const double MX=X0+X+.5+.4*(A::Unit(K^1ull)-.5),MY=Y0+Y+.5+.4*(A::Unit(K^2ull)-.5);
   if(MX<X0+FineRadiusM||MX>X0+16.-FineRadiusM||MY<Y0+FineRadiusM||MY>Y0+16.-FineRadiusM)continue;
   const auto H=Query(MX,MY);const double Slow=A::Region(MX,MY,4.,Seed,0x504e46494e4532ull),Weight=FineEdgeWeight(H,Sun(MX,MY,H),Slow);
   if(Weight>.20&&FootClear(MX,MY,.012))Choices.push_back({K?K:1ull,MX,MY,Weight});
  }
  std::sort(Choices.begin(),Choices.end(),[](const FineAnchor& L,const FineAnchor& R){return L.Weight!=R.Weight?L.Weight>R.Weight:L.Id<R.Id;});
  for(const auto& C:Choices){if(Anchors.size()>=FineAnchorsMax)break;bool Separated=true;for(const auto& O0:Anchors)if(std::hypot(C.X-O0.X,C.Y-O0.Y)<3.){Separated=false;break;}if(Separated)Anchors.push_back(C);}
  Out.FineAnchors=unsigned(Anchors.size());
  // Interleave distinct colonies so a residual cap fills each naturally.
  // Golden-angle seed phase plus small radius variation avoids repeated rows.
  for(unsigned I=0;I<FineSamplesPerAnchor;++I)for(const auto& C:Anchors){
   if(Out.Seats.size()>=FineNearUnits||Out.Total.Roots-GlobalUsed.Roots>=FineNearEndpoints||Out.Total.Units>=GlobalLimit.Units||GlobalLimit.Roots-Out.Total.Roots<2)break;
   const auto K=A::Mix(C.Id^A::Mix(0x504e46494e4533ull+I));const auto Id=K?K:1ull;
   const double Angle=2.399963229728653*I+2.*A::Pi*A::Unit(C.Id^6ull)+.22*(A::Unit(K^1ull)-.5);
   const double Radius=FineRadiusM*std::sqrt((double(I)+.5)/FineSamplesPerAnchor)*(.88+.24*A::Unit(K^2ull));
   const double X=C.X+Radius*std::cos(Angle),Y=C.Y+Radius*std::sin(Angle);
   if(X<X0+W::Seam||Y<Y0+W::Seam||X>X0+16.-W::Seam||Y>Y0+16.-W::Seam)continue;
   ++Out.CandidateCount;const auto H=Query(X,Y);const double L=Sun(X,Y,H),Slow=A::Region(X,Y,4.,Seed,0x504e46494e4532ull),Weight=FineEdgeWeight(H,L,Slow);
   if(Weight<=.15||A::Unit(Id^3ull)>std::min(1.,Weight*1.7)){++Out.HabitatRejected;continue;}
   if(!FootClear(X,Y,.012)){++Out.FootRejected;continue;}
   const auto SeamClear=[&](double RX,double RY,double R){return RX>=X0+W::Seam&&RX<=X0+16.-W::Seam&&RY>=Y0+W::Seam&&RY<=Y0+16.-W::Seam&&HeelClear(RX,RY,R);};
   // Same original source list, original native scale and contact/wind owner.
   // Do not overlap root endpoints or recreate any prior stock ID.
   if(std::any_of(Out.Seats.begin(),Out.Seats.end(),[&](const auto& Z){return Z.Id==Id;}))continue;
   const unsigned Start=unsigned(A::Mix(Id^5ull)%SourceData.size());bool Placed=false;
   for(unsigned J=0;J<SourceData.size();++J){const auto& S=SourceData[(Start+J)%SourceData.size()];
    if(auto Seat0=Place(S,Id,X,Y,2.*A::Pi*A::Unit(Id^6ull),Slow,Query,Sun,SeamClear,Roots,Out.Total,GlobalLimit)){Out.Seats.push_back(*Seat0);++Out.FineUnits;Placed=true;break;}
   }
   if(!Placed)++Out.RootRejected;
  }
 }
 return Out;
}
}
