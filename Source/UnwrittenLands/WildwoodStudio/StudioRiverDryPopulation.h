#pragma once
#include "StudioRiverNativeForms.h"
#include "StudioRiverOpenGravel.h"
#include "StudioRiverShoreDeposition.h"
#include <type_traits>
#include <cstddef>
#include <array>
namespace WildwoodStudio::RiverSuccession {
inline constexpr unsigned DryTileCap=2,DryResidentTileCap=9,ShoreTileCap=6,ShoreResidentTileCap=25,ShoreFitAttemptCap=48,ShoreCandidateCheckCap=96;
struct QualifiedForm{
 unsigned Id=0;Form Kind=Form::ReferenceOnly;NativeEnvelope Envelope;
 double MinX=0.,MaxX=0.,MinY=0.,MaxY=0.,MaxZ=0.;
 bool OwnerReview=false,OpticalReview=false,FullNativeGeometry=false,DrySupportReview=false,OpenSheetReview=false;
 std::vector<OccupiedColumn> Columns;
 bool Valid()const{
  const bool Base=Id&&OwnerReview&&OpticalReview&&FullNativeGeometry&&DrySupportReview&&
    (Kind==Form::GravelSheet||Kind==Form::LowStoneAggregate||Kind==Form::ReliefStoneAggregate)&&ReferenceEnvelope(Kind,Envelope)&&
    std::isfinite(MinX+MaxX+MinY+MaxY+MaxZ)&&MaxX>MinX&&MaxY>MinY&&Columns.size()>=12&&Columns.size()<=512&&
    std::abs(MaxX-MinX-Envelope.SpanXM)<.02&&std::abs(MaxY-MinY-Envelope.SpanYM)<.02&&
    std::all_of(Columns.begin(),Columns.end(),[&](const OccupiedColumn&p){return std::isfinite(p.X+p.Y+p.Upper+p.Lower)&&p.X>=MinX&&p.X<=MaxX&&p.Y>=MinY&&p.Y<=MaxY&&p.Upper>=p.Lower&&p.Upper<=MaxZ+.005;});
  if(!Base)return false;
  if(OpenSheetReview)return Id<=3&&Kind==Form::GravelSheet&&Columns.size()>=64&&std::all_of(Columns.begin(),Columns.end(),[](const OccupiedColumn& P){return std::abs(P.Upper-P.Lower)<=.0001;})&&MarkNativeSheetRim(Columns,Envelope).size()==Columns.size();
  return std::all_of(Columns.begin(),Columns.end(),[](const OccupiedColumn& P){return P.Upper>P.Lower;});
 }
 double Radius()const{return std::hypot(std::max(std::abs(MinX),std::abs(MaxX)),std::max(std::abs(MinY),std::abs(MaxY)));}
};
struct DryPlacement {std::uint64_t Id=0;unsigned FormId=0;double X=0.,Y=0.,Z=0.,Yaw=0.,Radius=0.,MaxCrest=0.;bool OpenSheet=false;ThinSheetAxis XAxis,YAxis,Normal;double Scale=1.;bool FittedPlane=false;};
struct DryPlan{unsigned Habitat=0,ClearanceRejected=0,SupportRejected=0,CrestRejected=0,TileEdgeRejected=0,HardEnvelopeRejected=0,SlotOverlapRejected=0,FitAttempts=0,CandidateChecks=0,ScaledAccepted=0,FittedPlaneAccepted=0;std::array<unsigned,unsigned(ThinSheetReject::Count)> FitRejects{};double LargestSupportDeficitM=0.;unsigned BandCandidates=0,BandParentCandidates=0;double BandOccupiedGridAreaProxyM2=0.;std::vector<DryPlacement> Seats;};
inline std::uint64_t Mix64(std::uint64_t q){q^=q>>30;q*=0xbf58476d1ce4e5b9ull;q^=q>>27;q*=0x94d049bb133111ebull;return q^(q>>31);}
inline double Rand01(std::uint64_t q){return double(Mix64(q)>>11)*0x1.0p-53;}
// Authenticated source rectangle, not invented circle. Margin is unchanged
// from the old circumscribed broad-phase. Actual support/crest checks remain.
struct ShoreFootprint{
 double X=0.,Y=0.,Yaw=0.,MinX=0.,MaxX=0.,MinY=0.,MaxY=0.,Radius=0.,CosYaw=1.,SinYaw=0.;
 bool InsideTile(int TX,int TY)const{
  const double C=CosYaw,S=SinYaw;
  for(double U:{MinX,MaxX})for(double V:{MinY,MaxY}){
   const double PX=X+C*U-S*V,PY=Y+S*U+C*V;
   if(PX<16.*TX||PX>16.*(TX+1)||PY<16.*TY||PY>16.*(TY+1))return false;
  }return true;
 }
 double DistanceSquared(double PX,double PY)const{
  const double C=CosYaw,S=SinYaw,DX=PX-X,DY=PY-Y;
  const double U=C*DX+S*DY,V=-S*DX+C*DY;
  const double DU=std::max({MinX-U,0.,U-MaxX}),DV=std::max({MinY-V,0.,V-MaxY});
  return DU*DU+DV*DV;
 }
};
inline ShoreFootprint SourceFootprint(const QualifiedForm& F,double X,double Y,double Yaw,double Scale=1.){
 constexpr double Margin=.35;
 return {X,Y,Yaw,Scale*F.MinX-Margin,Scale*F.MaxX+Margin,Scale*F.MinY-Margin,Scale*F.MaxY+Margin,Scale*F.Radius()+Margin,std::cos(Yaw),std::sin(Yaw)};
}
template<class HabitatSample,class PhysicalSample,class Clear,class FootprintClear=std::nullptr_t,class ParentHint=std::nullptr_t>
DryPlan PlanDryTile(std::uint64_t Seed,int TX,int TY,const std::vector<QualifiedForm>& forms,const HabitatSample& habitat,const PhysicalSample& sample,const Clear& clear,bool shoreArt=false,const FootprintClear& footprintClear=nullptr,bool shoreBands=false,const ParentHint& parentHint=nullptr){
 DryPlan out;if(shoreBands&&!shoreArt)return out;if(TX< -16||TY< -16||TX>=16||TY>=16||forms.empty()||forms.size()>24)return out;
 if(!std::all_of(forms.begin(),forms.end(),[](const QualifiedForm& f){return f.Valid();}))return out;
 std::vector<const QualifiedForm*> Sorted;for(const auto& F:forms)Sorted.push_back(&F);
 std::sort(Sorted.begin(),Sorted.end(),[](const auto* a,const auto* b){return a->Id<b->Id;});
 for(std::size_t I=1;I<Sorted.size();++I)if(Sorted[I-1]->Id==Sorted[I]->Id)return out;
 const std::size_t Count=std::max<std::size_t>(1,Sorted.size());
 std::vector<std::vector<ThinSheetPoint>> Sheets;Sheets.reserve(Sorted.size());
 for(const auto* F:Sorted)Sheets.push_back(F->OpenSheetReview?MarkNativeSheetRim(F->Columns,F->Envelope):std::vector<ThinSheetPoint>{});
 const auto Key=Mix64(Seed^0xe82b5b01dff43127ull^(shoreArt?0x53484f5245415254ull:0ull)^(shoreBands?0x53484f524542414eull:0ull)^(std::uint64_t(std::uint32_t(TX))<<32)^std::uint32_t(TY));
 const unsigned ShoreCandidateGridSide=shoreArt?8u:4u;const double Step=16./ShoreCandidateGridSide;
 const auto Bands=shoreBands?BuildShoreBandCandidates(Seed,TX,TY,sample,parentHint):std::vector<ShoreBandCandidate>{};
 out.BandCandidates=unsigned(Bands.size());for(const auto& C:Bands)out.BandParentCandidates+=unsigned(C.Parent>0.);
 const unsigned SlotCount=shoreBands?unsigned(Bands.size()):ShoreCandidateGridSide*ShoreCandidateGridSide;
 for(unsigned index=0;index<SlotCount&&out.Seats.size()<(shoreArt?ShoreTileCap:DryTileCap)&&(!shoreArt||(out.FitAttempts<ShoreFitAttemptCap&&out.CandidateChecks<ShoreCandidateCheckCap));++index){
  const unsigned slot=shoreBands?Bands[index].Slot:index;
  const auto H=Mix64(Key+std::uint64_t(slot)*0x9e3779b97f4a7c15ull);
  const double X=shoreBands?Bands[index].X:16.*TX+Step*.5+Step*double(slot%ShoreCandidateGridSide)+(Rand01(H^17)-.5)*1.1,Y=shoreBands?Bands[index].Y:16.*TY+Step*.5+Step*double(slot/ShoreCandidateGridSide)+(Rand01(H^29)-.5)*1.1;
  DryFormOpportunity W;double BankYaw=0.;
  if(shoreBands){W.Gravel=Bands[index].Weight;BankYaw=Bands[index].Yaw;}
  else if(shoreArt){
   // A real dry deposit beside actual wet terrain; never manufacture a shore from a noise mask.
   const auto G=sample(X,Y);if(!G.Valid||G.Wet||G.Channel||G.DepthM>.001||G.DrainageM<=.35||G.NZ<=.02||std::hypot(G.NX,G.NY)/G.NZ>.25)continue;
   double Nearest=7.;for(double D:{1.5,3.,4.5,6.})for(unsigned K=0;K<8;++K){const double A=6.283185307179586*K/8.;const auto Z=sample(X+D*std::cos(A),Y+D*std::sin(A));
    if(Z.Valid&&Z.Wet&&Z.DepthM>=.10&&D<Nearest){Nearest=D;BankYaw=A+1.570796326794897;}}
   if(Nearest>6.)continue;
   // Coherent inherited dry bar patches, with deliberate bare breaks. Density is bounded by real fit.
   const auto Cell=Mix64(Seed^std::uint64_t(std::uint32_t(int(std::floor(X/8.))))^(std::uint64_t(std::uint32_t(int(std::floor(Y/8.))))<<32)^0x42414e4b445550ull);
   const double Cluster=Rand01(Cell);if(Cluster<.16)continue;
   W.Gravel=(.68+.30*Cluster)*(1.-.40*Nearest/6.);
  }else{const auto C=habitat(X,Y);W=DryBankOpportunity(C,Rand01(H^43),Rand01(H^47));}
  if(W.Gravel<=.04&&W.LowStone<=.04&&W.ReliefStone<=.04)continue;++out.Habitat;
  for(std::size_t j=0;j<Sorted.size();++j){
   const std::size_t FormIndex=(std::size_t(H%Count)+j)%Count;const auto& F=*Sorted[FormIndex];
   const double Weight=F.Kind==Form::GravelSheet?W.Gravel:F.Kind==Form::LowStoneAggregate?W.LowStone:W.ReliefStone;
   if(Weight<.04||Rand01(H^Mix64(F.Id))>Weight)continue;
   bool AcceptedForm=false;
   const unsigned Tiers=shoreArt&&F.OpenSheetReview?3u:1u;
   // At most 25% uniform size variation, no stretching or substitute asset.
   // Original authentic source forms always tried first.
   for(unsigned Tier=0;Tier<Tiers&&(!shoreArt||(out.FitAttempts<ShoreFitAttemptCap&&out.CandidateChecks<ShoreCandidateCheckCap));++Tier){
   if(shoreArt)++out.CandidateChecks;
   const double Scale=Tier==0?1.:Tier==1?.85:.75;
   const double Radius=F.Radius()*Scale+.35;
   const double Yaw=shoreArt?BankYaw+(Rand01(H^61)-.5)*.8:Rand01(H^61)*6.283185307179586;
   if(Radius>3.8){++out.ClearanceRejected;++out.TileEdgeRejected;continue;}
   bool Oriented=false;
   if constexpr(!std::is_same_v<FootprintClear,std::nullptr_t>){
    if(shoreArt&&F.OpenSheetReview){
     Oriented=true;const auto TrueFoot=SourceFootprint(F,X,Y,Yaw,Scale);
     if(!TrueFoot.InsideTile(TX,TY)){++out.ClearanceRejected;++out.TileEdgeRejected;continue;}
     if(!footprintClear(TrueFoot)){++out.ClearanceRejected;++out.HardEnvelopeRejected;continue;}
    }
   }
   if(!Oriented){
    if(X-Radius<16.*TX||X+Radius>16.*(TX+1)||Y-Radius<16.*TY||Y+Radius>16.*(TY+1)){++out.ClearanceRejected;++out.TileEdgeRejected;continue;}
    if(!clear(X,Y,Radius)){++out.ClearanceRejected;++out.HardEnvelopeRejected;continue;}
   }
   // Neighbor deposit separation stays the previous conservative radius.
   if(std::any_of(out.Seats.begin(),out.Seats.end(),[&](const DryPlacement&P){return std::hypot(X-P.X,Y-P.Y)<Radius+P.Radius;})){++out.ClearanceRejected;++out.SlotOverlapRejected;continue;}
   const auto SmallClear=[&](double A,double B){return clear(A,B,.04);};
   RockSeat Fit;ThinSheetSeat Sheet;
   bool FittedPlane=false;
   if(F.OpenSheetReview){
    if(shoreArt)++out.FitAttempts;
    Sheet=SeatOpenGravel(F.Envelope,Sheets[FormIndex],X,Y,Yaw,sample,SmallClear,{Scale,shoreArt,false});
    const auto NoteReject=[&](){if(!Sheet.Valid){++out.FitRejects[unsigned(Sheet.Reject)];out.LargestSupportDeficitM=std::max(out.LargestSupportDeficitM,Sheet.SupportDeficitM);}};
    NoteReject();
    if(shoreArt&&!Sheet.Valid&&out.FitAttempts<ShoreFitAttemptCap&&(Sheet.Reject==ThinSheetReject::SupportInterval||Sheet.Reject==ThinSheetReject::VisibleRelief)){
     ++out.FitAttempts;Sheet=SeatOpenGravel(F.Envelope,Sheets[FormIndex],X,Y,Yaw,sample,SmallClear,{Scale,true,true});NoteReject();FittedPlane=Sheet.Valid;
    }
    if(!Sheet.Valid){++out.SupportRejected;continue;}
    Fit={true,Sheet.Z,Sheet.MaxRimGap,Sheet.MaxBurial,Sheet.VisibleInterior};
   }else Fit=SeatDryScan(F.Envelope,F.Kind,F.Columns,X,Y,Yaw,sample,SmallClear);
   if(!Fit.Valid){++out.SupportRejected;continue;}
   // No collision on these cosmetic trials: hold any exposed ledge/hazard taller
   // than 10cm even if source contact is otherwise plausible. Use the actual
   // top contour's conservative global height over the whole source rectangle.
   double Crest=0.;bool Dry=true;const double Co=std::cos(Yaw),Si=std::sin(Yaw);
   const unsigned NX=unsigned(std::ceil((F.MaxX-F.MinX)/.20)),NY=unsigned(std::ceil((F.MaxY-F.MinY)/.20));
   if(!NX||!NY||NX>40||NY>40){++out.SupportRejected;continue;}
   for(unsigned V=0;V<=NY&&Dry;++V)for(unsigned U=0;U<=NX;++U){
    const double A=F.MinX+(F.MaxX-F.MinX)*U/NX,B=F.MinY+(F.MaxY-F.MinY)*V/NY;
    const double PX=F.OpenSheetReview?X+Scale*(Sheet.XAxis.X*A+Sheet.YAxis.X*B+Sheet.Normal.X*F.MaxZ):X+Co*A-Si*B;
    const double PY=F.OpenSheetReview?Y+Scale*(Sheet.XAxis.Y*A+Sheet.YAxis.Y*B+Sheet.Normal.Y*F.MaxZ):Y+Si*A+Co*B;
    const auto Q=sample(PX,PY);
    if(!Q.Valid||Q.Wet||Q.Channel||Q.DepthM>.001||(shoreArt&&Q.DrainageM<=.35)||Q.NZ<=.02||std::hypot(Q.NX,Q.NY)/Q.NZ>.30){Dry=false;break;}
    const double Top=F.OpenSheetReview?Scale*(Sheet.XAxis.Z*A+Sheet.YAxis.Z*B+Sheet.Normal.Z*F.MaxZ):F.MaxZ;
    Crest=std::max(Crest,Fit.Z+Top-Q.HeightM);
   }
   if(!Dry){++out.SupportRejected;continue;}if(Crest>.10-(shoreArt?ShoreSeatInteriorMarginM:0.)){++out.CrestRejected;continue;}
   const auto Id=Mix64(Key^Mix64(std::uint64_t(slot)+0x52495645524f434bull)^Mix64(F.Id)^(Tier?Mix64(0x5343414c45464954ull+Tier):0ull));if(!Id)continue;
   out.Seats.push_back({Id,F.Id,X,Y,Fit.Z,Yaw,Radius,Crest,F.OpenSheetReview,Sheet.XAxis,Sheet.YAxis,Sheet.Normal,Scale,FittedPlane});
   if(shoreBands)out.BandOccupiedGridAreaProxyM2+=F.Envelope.SpanXM*F.Envelope.SpanYM*Scale*Scale*double(F.Columns.size())/(19.*19.);
   if(Tier)++out.ScaledAccepted;if(FittedPlane)++out.FittedPlaneAccepted;AcceptedForm=true;break;
   }
   if(AcceptedForm)break;
  }
 }
 return out;
}
}
