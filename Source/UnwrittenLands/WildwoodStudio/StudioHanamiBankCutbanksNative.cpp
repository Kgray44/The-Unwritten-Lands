#include "StudioHanamiBankCutbanksNative.h"
#include "HanamiBankCutbanks.h"
#include "StudioRiverShoreContactQuery.h"
#include "Components/PrimitiveComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/EngineTypes.h"
namespace WildwoodStudio::HanamiBankCutbanksNative {
namespace {
struct Row{double X,Y,A,B;};
double Detrended(const std::vector<Row>& Rows,bool New){
 double mx=0.,my=0.,mz=0.;for(const auto& r:Rows){mx+=r.X;my+=r.Y;mz+=New?r.B:r.A;}
 if(Rows.size()<16)return -1.;mx/=double(Rows.size());my/=double(Rows.size());mz/=double(Rows.size());
 double xx=0.,xy=0.,yy=0.,xz=0.,yz=0.;for(const auto& r:Rows){const double x=r.X-mx,y=r.Y-my,z=(New?r.B:r.A)-mz;xx+=x*x;xy+=x*y;yy+=y*y;xz+=x*z;yz+=y*z;}
 const double det=xx*yy-xy*xy;if(det<=1.e-9)return -1.;
 const double gx=(xz*yy-yz*xy)/det,gy=(yz*xx-xz*xy)/det;double sum=0.;
 for(const auto& r:Rows){const double z=(New?r.B:r.A)-mz-gx*(r.X-mx)-gy*(r.Y-my);sum+=z*z;}
 return std::sqrt(sum/double(Rows.size()));
}
}
bool Prepare(AdaptiveMesh& Mesh,const TerrainField& Field,std::uint64_t Seed,Witness& Out){
 const auto Route=HanamiTerrainGeomorphology::ProtectActualWalk(Mesh,Field);
 const auto Authored=Rosewater::FindWalk(Field.GetRosewaterLayout(),[&](double X,double Y){return Field.SampleMesh(X,Y,1.);});
 const auto Bank=MappedHydraulicAnchors::Bank(Authored.Bank,[&](double X,double Y){return Mesh.Query(X,Y);},[](double,double){return true;});
 if(!Route.Valid||!Authored.Found||!Bank||Out.Prepared)return false;
 const auto Read=[&](double X,double Y,double U,double V,bool Half){
  const auto Q=Mesh.Query(X,Y);if(!Q.Valid)return Point{};
  return Point{X,Y,Q.HeightM,Q.WaterM,U,V,Q.Wet,Q.Channel,HanamiBankCutbanks::RouteDistance(Route,X,Y)>.30,Half};
 };
 Out.Samples.reserve(65u*65u);for(int J=-32;J<=32;++J)for(int I=-32;I<=32;++I){
  const double U=.25*I,V=.25*J,X=Bank->P.X+U,Y=Bank->P.Y+V;
  if(!Mesh.Query(X,Y).Valid)return false;Out.Samples.push_back(Read(X,Y,U,V,I%2==0&&J%2==0));
 }
 const double A=Bank->YawDegrees*MappedHydraulicAnchors::Pi/180.,DX=std::cos(A),DY=std::sin(A);
 for(int Lateral:{-5,0,5})for(int Along=-16;Along<=16;++Along){
  const double Offset=.5*Along,X=Bank->P.X-Offset*DY-double(Lateral)*DX,Y=Bank->P.Y+Offset*DX-double(Lateral)*DY;
  if(!Mesh.Query(X,Y).Valid)return false;Out.Transects.push_back({Read(X,Y,Offset,double(Lateral),true),Lateral,Along});
 }
 HanamiBankCutbanks::Stats S;if(!HanamiBankCutbanks::Apply(Mesh,Field,Seed,S)){
  UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_DRY_CUTBANK_HOLD stage=%u release=0"),S.Failure);return false;
 }
 if(S.Above30cm<100||S.Above50cm<30)return false;
 if(S.SteepSeats==0||S.HeightRise<.55||S.HeightCut<.25)return false;
 UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DRY_CUTBANK_SOURCE actual_raised=%llu actual_lowered=%llu above30cm=%llu above50cm=%llu steep_faces=%llu max_rise_m=%.6f max_cut_m=%.6f added_grade=%.6f final_grade=%.6f wet_locked=%llu route_locked=%llu exact_wet=1 physical_geometry=1 optical=0 release=0"),uint64(S.Positive),uint64(S.Negative),uint64(S.Above30cm),uint64(S.Above50cm),uint64(S.SteepSeats),S.HeightRise,S.HeightCut,S.AddedGrade,S.FinalGrade,uint64(S.WetLocked),uint64(S.RouteLocked));
 Out.Prepared=true;return true;
}
bool Validate(const AdaptiveMesh& Mesh,UPrimitiveComponent& Surface,const Witness& W){
 if(!W.Prepared||W.Samples.size()!=65u*65u||W.Transects.size()!=99)return false;
 bool Shape=false;
 for(double Radius:{4.,6.,8.}){
  std::vector<Row> Rows;std::vector<double> Deltas;unsigned Raised=0,Lowered=0,Steep=0,NearWet=0;double Low=0.,High=0.;
  for(const auto& P:W.Samples){
   if(std::abs(P.LocalX)>Radius||std::abs(P.LocalY)>Radius)continue;
   const auto Q=Mesh.Query(P.X,P.Y);if(!Q.Valid||Q.Wet!=P.Wet||Q.WaterM!=P.Water||(P.Wet&&Q.HeightM!=P.Old))return false;
   if(P.Wet||P.Channel||Q.Channel)continue;const double Delta=Q.HeightM-P.Old;
   if(P.HalfGrid){Rows.push_back({P.LocalX,P.LocalY,P.Old,Q.HeightM});Low=std::min(Low,Delta);High=std::max(High,Delta);}
   if(!P.OffRoute)continue;
   Deltas.push_back(std::abs(Delta));Raised+=Delta>=.30;Lowered+=Delta<=-.20;Steep+=Q.NZ>0.&&std::hypot(Q.NX,Q.NY)/Q.NZ>.65;NearWet+=P.Old-P.Water<2.;
  }
  if(Deltas.size()<100)return false;std::sort(Deltas.begin(),Deltas.end());const double P90=Deltas[std::size_t(.90*double(Deltas.size()-1))],OldRms=Detrended(Rows,false),NewRms=Detrended(Rows,true),MaxDelta=std::max(-Low,High);
  const bool Passed=OldRms>=0.&&NewRms>=OldRms+.085&&P90>=.25&&MaxDelta>=.50&&High-Low>=.70&&Raised>=20&&Lowered>=10&&Steep>=10&&NearWet>=30;Shape|=Passed;
  UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DRY_CUTBANK_LOCAL width_m=%.0f off_route=%llu raised30=%u lowered20=%u steep=%u near_stage=%u prior_detrended_rms_m=%.6f actual_detrended_rms_m=%.6f p90_abs_delta_m=%.6f max_delta_m=%.6f signed_span_m=%.6f source_shape_pass=%d optical=0 release=0"),2.*Radius,uint64(Deltas.size()),Raised,Lowered,Steep,NearWet,OldRms,NewRms,P90,MaxDelta,High-Low,int32(Passed));
 }
 if(!Shape)return false;
 const FTransform Frame=Surface.GetComponentTransform();unsigned Wet=0,Dry=0,DryWorldBlocking=0;double MaxContact=0.;
 for(const auto& T:W.Transects){const auto& P=T.P;const auto Q=Mesh.Query(P.X,P.Y);if(!Q.Valid||Q.Wet!=P.Wet||Q.WaterM!=P.Water||(P.Wet&&Q.HeightM!=P.Old))return false;
  const FVector Seat(P.X*100.,P.Y*100.,Q.HeightM*100.);FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioDryCutbank),true);FHitResult Hit;
  const FVector Start=Frame.TransformPosition(Seat+FVector(0,0,100.)),Stop=Frame.TransformPosition(Seat-FVector(0,0,100.));
  if(P.Wet){if(!Surface.LineTraceComponent(Hit,Start,Stop,Params)||Hit.GetComponent()!=&Surface)return false;}
  else{RiverSuccession::ShoreContactReadback Proof;if(!RiverSuccession::ExactShoreTerrainContact(Surface,Start,Stop,Params,Hit,Proof))return false;++DryWorldBlocking;}
  const double Error=std::abs(Frame.InverseTransformPosition(Hit.ImpactPoint).Z-Seat.Z);if(Error>1.5)return false;MaxContact=std::max(MaxContact,Error);if(P.Wet)++Wet;else ++Dry;
  UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DRY_CUTBANK_CONTACT lateral_m=%d along_m=%.1f x_m=%.6f y_m=%.6f old_m=%.6f new_m=%.6f wet=%d native_contact_cm=%.6f actual_shared_collision=1 release=0"),T.Lateral,.5*T.Along,P.X,P.Y,P.Old,Q.HeightM,int32(P.Wet),Error);
 }
 UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DRY_CUTBANK_NATIVE actual_contacts=%u dry=%u wet=%u dry_world_blocking=%u max_contact_cm=%.6f actual_local_shape=1 exact_wet=1 same_shared_collision=1 optical=0 release=0"),Dry+Wet,Dry,Wet,DryWorldBlocking,MaxContact);return Dry+Wet==99&&DryWorldBlocking==Dry;
}
}
