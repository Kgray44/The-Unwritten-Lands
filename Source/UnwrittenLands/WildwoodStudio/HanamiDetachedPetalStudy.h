#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
namespace WildwoodStudio::HanamiDetachedPetals {
// A bounded, explicitly non-authoritative fixed spring study. Detached
// particles are visual prior stock, NOT a measured branch release or inventory.
inline constexpr unsigned Variants=3,SlotsPerVariant=384,MaxAlive=Variants*SlotsPerVariant;
inline constexpr unsigned MaxCrowns=24,MaxAirQueriesPerTurn=4,FullSlotsPerVariant=1024,FullMaxAlive=Variants*FullSlotsPerVariant,FullMaxCrowns=32,FullAirQueriesPerTurn=8,FullExactSurfaceQueriesPerTurn=96;
inline constexpr double AirTurnS=.2,EmitTurnS=.5,MaxAirAgeS=1.5,MaxAgeS=14.,MaxStepS=.05;
struct V{double X=0.,Y=0.,Z=0.; V operator+(V R)const{return {X+R.X,Y+R.Y,Z+R.Z};}V operator-(V R)const{return {X-R.X,Y-R.Y,Z-R.Z};}V operator*(double S)const{return {X*S,Y*S,Z*S};}};
inline bool Finite(V P){return std::isfinite(P.X+P.Y+P.Z);}
inline std::uint64_t Mix(std::uint64_t X){X+=0x9e3779b97f4a7c15ull;X=(X^(X>>30))*0xbf58476d1ce4e5b9ull;X=(X^(X>>27))*0x94d049bb133111ebull;return X^(X>>31);}
inline double Unit(std::uint64_t X){return double(Mix(X)>>11)*0x1p-53;}
struct Air{V Wind;double Seconds=0.,Gust=0.,Wet=0.,Rain=0.;bool Valid=false;};
inline bool Current(const Air& A,double Now){return A.Valid&&Finite(A.Wind)&&std::isfinite(A.Seconds+Now+A.Gust+A.Wet+A.Rain)&&Now>=A.Seconds&&Now-A.Seconds<=MaxAirAgeS&&A.Gust>=0.&&A.Gust<=1.&&A.Wet>=0.&&A.Wet<=1.&&A.Rain>=0.&&A.Rain<=1.;}
inline unsigned Opportunity(const Air& A,double Now){if(!Current(A,Now)||A.Rain>.85||A.Wet>.90)return 0;const double Gust=std::clamp(A.Gust,0.,1.);return unsigned(std::floor((1.+5.*Gust)*(1.-.75*A.Wet)*(1.-.8*A.Rain)+.5));}
inline unsigned FullerOpportunity(const Air& A,double Now){return std::min(12u,3u*Opportunity(A,Now));}
// Same fixed physical crown roster, only decorative emission LOD. Donate
// half of distant crowns' existing opportunities to nearby root-ranked crowns.
// No view direction, camera emitter, increase in total opportunity or stock cap.
struct CrownOpportunity{double RootRangeM=0.;unsigned Base=0;};
struct LocalEmissionBudget{std::array<unsigned,FullMaxCrowns> Count{};unsigned Original=0,Assigned=0,Donated=0;};
inline LocalEmissionBudget ReallocateLocal(const std::array<CrownOpportunity,FullMaxCrowns>& R,unsigned N){
 LocalEmissionBudget O;if(N>FullMaxCrowns)return O;
 unsigned NearCapacity=0;for(unsigned I=0;I<N;++I){if(!std::isfinite(R[I].RootRangeM)||R[I].RootRangeM<0.||R[I].Base>12)return {};O.Count[I]=R[I].Base;O.Original+=R[I].Base;if(R[I].RootRangeM<=12.)NearCapacity+=R[I].Base;}
 unsigned Available=0;for(unsigned I=0;I<N&&Available<NearCapacity;++I)if(R[I].RootRangeM>=18.){const unsigned Take=std::min(R[I].Base/2,NearCapacity-Available);O.Count[I]-=Take;Available+=Take;}
 O.Donated=Available;
 // Round-robin across real near roots, retaining deterministic native roster order.
 while(Available){bool Changed=false;for(unsigned I=0;I<N&&Available;++I)if(R[I].RootRangeM<=12.&&O.Count[I]<2*R[I].Base){++O.Count[I];--Available;Changed=true;}if(!Changed)return {};}
 for(unsigned I=0;I<N;++I)O.Assigned+=O.Count[I];return O;
}

// Physically rooted visual prior, not a measured branch-release map. The
// local simulation envelope is walker/registered-root distance, never view
// direction. Preserve whole-roster opportunities, botanical size and pool.
inline constexpr unsigned CurtainNearMax=48;
inline LocalEmissionBudget ReallocateCurtain(const std::array<CrownOpportunity,FullMaxCrowns>& R,unsigned N){
 LocalEmissionBudget O;if(N>FullMaxCrowns)return O;
 unsigned Room=0;for(unsigned I=0;I<N;++I){
   if(!std::isfinite(R[I].RootRangeM)||R[I].RootRangeM<0.||R[I].Base>12)return {};
   O.Count[I]=R[I].Base;O.Original+=R[I].Base;
   if(R[I].RootRangeM<=12.)Room+=std::min(CurtainNearMax,4*R[I].Base)-R[I].Base;
 }
 unsigned Available=0;for(unsigned I=0;I<N&&Available<Room;++I)if(R[I].RootRangeM>=14.){
   const unsigned Take=std::min(3*R[I].Base/4,Room-Available);O.Count[I]-=Take;Available+=Take;
 }
 O.Donated=Available;
 while(Available){bool Changed=false;for(unsigned I=0;I<N&&Available;++I)
   if(R[I].RootRangeM<=12.&&O.Count[I]<std::min(CurtainNearMax,4*R[I].Base)){
    ++O.Count[I];--Available;Changed=true;
   }if(!Changed)return {};
 }
 for(unsigned I=0;I<N;++I)O.Assigned+=O.Count[I];return O;
}
// Conserve the exact original weather-dependent opportunities and the same
// maximum per root. First place the existing donated opportunities among
// actual crowns within six metres of the walker, then the existing 12m tier.
// No camera/view selection or higher weather opportunity.
inline LocalEmissionBudget ReallocateFreshCurtain(const std::array<CrownOpportunity,FullMaxCrowns>& R,unsigned N){
 auto O=ReallocateCurtain(R,N);if(O.Assigned!=O.Original||!O.Donated)return O;
 unsigned ToMove=0;
 for(unsigned I=0;I<N;++I)if(R[I].RootRangeM>6.&&R[I].RootRangeM<=12.&&O.Count[I]>R[I].Base)ToMove+=O.Count[I]-R[I].Base;
 unsigned NearRoom=0;for(unsigned I=0;I<N;++I)if(R[I].RootRangeM<=6.)NearRoom+=std::min(CurtainNearMax,4*R[I].Base)-O.Count[I];
 unsigned Transfer=std::min(ToMove,NearRoom);
 for(unsigned I=N;I>0&&Transfer;--I){const unsigned J=I-1;if(R[J].RootRangeM<=6.||R[J].RootRangeM>12.)continue;
   const unsigned Take=std::min(Transfer,O.Count[J]-R[J].Base);O.Count[J]-=Take;Transfer-=Take;
 }
 unsigned Add=std::min(ToMove,NearRoom);
 while(Add){bool Changed=false;for(unsigned I=0;I<N&&Add;++I)if(R[I].RootRangeM<=6.&&O.Count[I]<std::min(CurtainNearMax,4*R[I].Base)){++O.Count[I];--Add;Changed=true;}if(!Changed)return {};}
 return O;
}
// Actual source/air-only allocation prior. Upwind crowns can supply a
// natural near-walker petal corridor even when their roots are farther away.
// This is NOT a predicted realised trajectory: the existing per-step actual
// wind, surface checks, staleness, lifetime and botanical scale stay in force.
inline constexpr double NoPlumeRange=1.e6;
inline double PlumeRange(V Source,V Walker,const Air& A,double Now){
 if(!Finite(Source)||!Finite(Walker)||!Current(A,Now)||Opportunity(A,Now)==0)return NoPlumeRange;
 double Best=NoPlumeRange;
 constexpr double Dt=.5,Tau=.44;
 const double Drag=1.-std::exp(-Dt/Tau);
 for(double Sink:{.40,.75}){
   V Pos=Source,Velocity=A.Wind*.35;V Target=A.Wind;
   Target.Z-=Sink*(1.+.35*A.Wet);
   for(unsigned J=0;J<28;++J){
     // Fixed body-height corridor, never view direction, camera height or aim.
     if(Pos.Z>=Walker.Z-.40&&Pos.Z<=Walker.Z+1.8){
       const auto D=Pos-Walker;Best=std::min(Best,std::sqrt(D.X*D.X+D.Y*D.Y));}
     Velocity=Velocity+(Target-Velocity)*Drag;Pos=Pos+Velocity*Dt;
     if(!Finite(Pos))return NoPlumeRange;
   }
 }
 return Best;
}
struct PlumeOpportunity{CrownOpportunity Crown;double RangeM=NoPlumeRange;};
inline LocalEmissionBudget ReallocatePlume(const std::array<PlumeOpportunity,FullMaxCrowns>& R,unsigned N){
 if(N>FullMaxCrowns)return {};
 std::array<CrownOpportunity,FullMaxCrowns> Legacy{};
 std::array<unsigned,FullMaxCrowns> Targets{};
 unsigned TargetCount=0;LocalEmissionBudget O;
 for(unsigned I=0;I<N;++I){
   const auto& C=R[I].Crown;Legacy[I]=C;
   if(!std::isfinite(C.RootRangeM)||C.RootRangeM<0.||C.Base>12||!std::isfinite(R[I].RangeM)||R[I].RangeM<0.)return {};
   O.Count[I]=C.Base;O.Original+=C.Base;
   if(C.Base&&C.RootRangeM<=36.&&R[I].RangeM<=8.)Targets[TargetCount++]=I;
 }
 if(!TargetCount)return ReallocateFreshCurtain(Legacy,N);
 std::sort(Targets.begin(),Targets.begin()+TargetCount,[&](unsigned I,unsigned J){
    if(R[I].RangeM!=R[J].RangeM)return R[I].RangeM<R[J].RangeM;return I<J;});
 unsigned Room=0;for(unsigned J=0;J<TargetCount;++J){const auto I=Targets[J];Room+=std::min(CurtainNearMax,4*R[I].Crown.Base)-O.Count[I];}
 unsigned Loan=0;
 for(unsigned I=N;I>0&&Loan<Room;--I){const auto J=I-1;const auto& C=R[J].Crown;
   // Preserve ordinary local source and actual near-body plume contributors.
   if(C.RootRangeM<14.||R[J].RangeM<=14.)continue;
   const unsigned Take=std::min(3*C.Base/4,Room-Loan);O.Count[J]-=Take;Loan+=Take;
 }
 if(!Loan)return ReallocateFreshCurtain(Legacy,N);
 O.Donated=Loan;
 while(Loan){bool Changed=false;for(unsigned J=0;J<TargetCount&&Loan;++J){
   const auto I=Targets[J];if(O.Count[I]>=std::min(CurtainNearMax,4*R[I].Crown.Base))continue;
   ++O.Count[I];--Loan;Changed=true;
 }if(!Changed)return {};}
 for(unsigned I=0;I<N;++I)O.Assigned+=O.Count[I];
 return O;
}
// Groups of three individual petals in a pocket; retain their distinct IDs.
// The existing measured asset envelope and .35 lower height remain intact.
// No newly invented branch position, no camera-based offset or oversized petal.
inline V CurtainPocket(std::uint64_t Parent,std::uint64_t Epoch,unsigned Ordinal){
 const auto K=Mix(Parent^Mix(Epoch)^Mix(Ordinal/3));
 const auto J=Mix(Parent^Mix(Epoch)^Mix(Ordinal));
 const double A=6.283185307179586*Unit(K^3ull);
 const double R=.61*std::sqrt(Unit(K^4ull));
 const double X=std::clamp(R*std::cos(A)+.04*(2.*Unit(J^6ull)-1.),-.65,.65);
 const double Y=std::clamp(R*std::sin(A)+.04*(2.*Unit(J^7ull)-1.),-.65,.65);
 const double Z=.35+.23*Unit(K^5ull)+.025*Unit(J^8ull);
 return {X,Y,Z};
}
// Same measured world-air node lattice and eight actual queries per turn.
// Reserve at most six slots for physically nearby source/live-cell continuity;
// at least two remain for the complete roster when available. Oldest first
// inside each tier prevents repeated refresh starvation. No view-angle input.
inline constexpr unsigned FreshNearSlots=6;
struct AirNodePriority{int X=0,Y=0,Z=0;double Updated=-1.;bool Essential=false,Near=false,Incoming=false;};
inline bool Older(const AirNodePriority& A,const AirNodePriority& B){
 if(A.Updated!=B.Updated)return A.Updated<B.Updated;
 if(A.X!=B.X)return A.X<B.X;if(A.Y!=B.Y)return A.Y<B.Y;return A.Z<B.Z;
}
inline bool SameNode(const AirNodePriority& A,const AirNodePriority& B){return A.X==B.X&&A.Y==B.Y&&A.Z==B.Z;}
inline std::vector<AirNodePriority> FreshWork(std::vector<AirNodePriority> Work){
 for(const auto& W:Work)if(!std::isfinite(W.Updated))return {};
 std::sort(Work.begin(),Work.end(),[](const auto& A,const auto& B){
   if(A.Essential!=B.Essential)return A.Essential>B.Essential;return Older(A,B);
 });
 std::vector<AirNodePriority> Out;Out.reserve(FullAirQueriesPerTurn);
 const auto Add=[&](const AirNodePriority& W){
   if(Out.size()>=FullAirQueriesPerTurn||std::any_of(Out.begin(),Out.end(),[&](const auto& A){return SameNode(A,W);}))return;
   Out.push_back(W);
 };
 // Near upcoming source positions are essential too; all share actual fixed
 // cell samples, not a new air source. Far live/source cells use remaining slots.
 for(const auto& W:Work){if(Out.size()>=FreshNearSlots)break;if(W.Near)Add(W);}
 // Give the outer roster a true two-slot opportunity whenever present.
 for(const auto& W:Work){if(Out.size()>=FullAirQueriesPerTurn)break;if(!W.Near)Add(W);}
 for(const auto& W:Work){if(Out.size()>=FullAirQueriesPerTurn)break;Add(W);}
 return Out;
}
// Preserve the six actual near refresh slots and at least one outer slot.
 // A single outer slot may prefetch real airborne particles approaching the
 // existing nearby physical cylinder; no stale extrapolated transport.
inline std::vector<AirNodePriority> PlumeWork(std::vector<AirNodePriority> Work){
 for(const auto& W:Work)if(!std::isfinite(W.Updated))return {};
 std::sort(Work.begin(),Work.end(),[](const auto& A,const auto& B){
   if(A.Essential!=B.Essential)return A.Essential>B.Essential;return Older(A,B);});
 std::vector<AirNodePriority> Out;Out.reserve(FullAirQueriesPerTurn);
 const auto Add=[&](const AirNodePriority& W){
   if(Out.size()>=FullAirQueriesPerTurn||std::any_of(Out.begin(),Out.end(),[&](const auto& A){return SameNode(A,W);}))return;
   Out.push_back(W);
 };
 for(const auto& W:Work){if(Out.size()>=FreshNearSlots)break;if(W.Near)Add(W);}
 for(const auto& W:Work)if(!W.Near&&W.Incoming){Add(W);break;}
 for(const auto& W:Work){if(Out.size()>=FullAirQueriesPerTurn)break;if(!W.Near)Add(W);}
 for(const auto& W:Work){if(Out.size()>=FullAirQueriesPerTurn)break;Add(W);}
 return Out;
}
inline bool ApproachingNearby(V Position,V Velocity,V Walker){
 if(!Finite(Position)||!Finite(Velocity)||!Finite(Walker))return false;
 const auto D=Position-Walker;const double Range=D.X*D.X+D.Y*D.Y;
 if(Range<=14.*14.||Range>26.*26.)return false;
 const double S=Velocity.X*Velocity.X+Velocity.Y*Velocity.Y;
 if(S<1.e-8)return false;
 const double T=std::clamp(-(D.X*Velocity.X+D.Y*Velocity.Y)/S,0.,MaxAirAgeS);
 const auto Q=D+Velocity*T;return T>0.&&Q.X*Q.X+Q.Y*Q.Y<=14.*14.;
}
struct P{std::uint64_t Id=0,Parent=0;V Position,Velocity;double Age=0.,Spin=0.,Angle=0.,FlutterPhase=0.,Sink=.5,Stale=0.;};
inline P Start(std::uint64_t Parent,std::uint64_t Epoch,unsigned Ordinal,V Position,const Air& A,double Now){
 if(!Parent||!Finite(Position)||!Current(A,Now))return {};
 const auto Id=Mix(Parent^Mix(Epoch)^Mix(Ordinal+0x92d8ull));if(!Id)return {};
 P Out;Out.Id=Id;Out.Parent=Parent;Out.Position=Position;Out.Velocity=A.Wind*.35;
 Out.Sink=.30+.55*Unit(Id^1ull);Out.Spin=(Unit(Id^2ull)*2.-1.)*2.5;Out.Angle=Unit(Id^3ull)*6.283185307179586;Out.FlutterPhase=Unit(Id^4ull)*6.283185307179586;return Out;
}
// Actual sampled Living Air is the only transport velocity. Flutter changes
// orientation, not a fabricated gust or horizontal force. Relaxation is a
// bounded decorative drag/settling model, never a solved rigid-body claim.
inline bool Step(P& X,const Air& A,double Now,double Dt,double SurfaceM,bool ValidSurface){
 if(!X.Id||!Finite(X.Position)||!Finite(X.Velocity)||!std::isfinite(Dt)||Dt<=0.||!ValidSurface||!std::isfinite(SurfaceM))return false;
 Dt=std::min(Dt,MaxStepS);X.Age+=Dt;if(X.Age>=MaxAgeS||X.Position.Z<=SurfaceM+.008)return false;
 if(!Current(A,Now)){X.Stale+=Dt;return X.Stale<.4;}X.Stale=0.;
 V Target=A.Wind;Target.Z-=X.Sink*(1.+.35*A.Wet);
 const double Drag=1.-std::exp(-Dt/(.28+.32*Unit(X.Id^5ull)));
 X.Velocity=X.Velocity+(Target-X.Velocity)*Drag;X.Position=X.Position+X.Velocity*Dt;X.Angle+=X.Spin*Dt;
 return Finite(X.Position)&&X.Position.Z>SurfaceM+.008;
}
struct Pool{
 std::array<std::vector<P>,Variants> Slots;
 static constexpr unsigned TableSize=8192,TableMask=TableSize-1;
 std::array<std::uint64_t,TableSize> IDs{};
 std::array<unsigned,Variants> Live{},Cursor{};
 unsigned Limit=SlotsPerVariant,Total=0;bool Fuller=false;
 explicit Pool(bool IsFuller=false):Limit(IsFuller?FullSlotsPerVariant:SlotsPerVariant),Fuller(IsFuller){for(auto& G:Slots)G.resize(Limit);}
 unsigned Find(std::uint64_t Id)const{unsigned K=unsigned(Mix(Id))&TableMask;while(IDs[K]&&IDs[K]!=Id)K=(K+1)&TableMask;return K;}
 bool Add(unsigned Variant,P Item){
    if(Variant>=Variants||!Item.Id||Live[Variant]>=Limit)return false;
    const unsigned H=Find(Item.Id);if(IDs[H])return false;
    const unsigned StartSlot=Fuller?Cursor[Variant]:0;
    for(unsigned J=0;J<Limit;++J){const unsigned K=(StartSlot+J)%Limit;if(Slots[Variant][K].Id)continue;
      Slots[Variant][K]=Item;IDs[H]=Item.Id;Cursor[Variant]=(K+1)%Limit;++Live[Variant];++Total;return true;}
    return false;
 }
 bool Retire(unsigned Variant,unsigned Slot){
    if(Variant>=Variants||Slot>=Limit||!Slots[Variant][Slot].Id)return false;
    const auto Id=Slots[Variant][Slot].Id;unsigned Hole=Find(Id);if(IDs[Hole]!=Id)return false;
    // Back-shift deletion avoids tombstone buildup and any per-petal allocation.
    for(unsigned Next=(Hole+1)&TableMask;IDs[Next];Next=(Next+1)&TableMask){const unsigned Home=unsigned(Mix(IDs[Next]))&TableMask;
      if(((Next-Home)&TableMask)>=((Hole-Home)&TableMask)){IDs[Hole]=IDs[Next];Hole=Next;}}
    IDs[Hole]=0;Slots[Variant][Slot]={};--Live[Variant];--Total;return true;
 }
 unsigned Count()const{return Total;}
};
}
