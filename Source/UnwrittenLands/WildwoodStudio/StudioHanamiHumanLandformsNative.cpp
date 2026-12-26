#include "StudioHanamiHumanLandformsNative.h"
#include "HanamiHumanLandforms.h"
#include "Components/PrimitiveComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/EngineTypes.h"
namespace WildwoodStudio::HanamiHumanLandformsNative {
namespace G=HanamiTerrainGeomorphology;namespace H=HanamiHumanLandforms;
namespace{
struct Height{double X=0.,Y=0.,A=0.,B=0.;};
struct Window{double X=0.,Y=0.;bool Forest=false;std::vector<Height> Samples;};
double Detrend(const std::vector<Height>& P,bool B){
 double mx=0.,my=0.,mz=0.;for(const auto& q:P){mx+=q.X;my+=q.Y;mz+=B?q.B:q.A;}mx/=double(P.size());my/=double(P.size());mz/=double(P.size());
 double xx=0.,yy=0.,xy=0.,xz=0.,yz=0.;
 for(const auto& q:P){const double x=q.X-mx,y=q.Y-my,z=(B?q.B:q.A)-mz;xx+=x*x;yy+=y*y;xy+=x*y;xz+=x*z;yz+=y*z;}
 const double den=xx*yy-xy*xy;if(den<=1.e-9)return -1.;
 const double ax=(xz*yy-yz*xy)/den,ay=(yz*xx-xz*xy)/den;double res=0.;
 for(const auto& q:P){const double dz=(B?q.B:q.A)-mz-ax*(q.X-mx)-ay*(q.Y-my);res+=dz*dz;}
 return std::sqrt(res/double(P.size()));
}
}
bool CaptureOriginal(const AdaptiveMesh& M,Witness& W){
 if(W.Prepared||!W.OriginalHeights.empty()||M.Vertices().empty())return false;
 W.OriginalHeights.reserve(M.Vertices().size());for(const auto& V:M.Vertices())W.OriginalHeights.push_back(V.HeightM);
 return true;
}
bool Prepare(AdaptiveMesh& M,const G::RouteProtection& Route,std::uint64_t Seed,Witness& W){
 if(W.Prepared||W.OriginalHeights.size()!=M.Vertices().size()||!Route.Valid)return false;
 // Sample exact same fixed two-seed portable witness law on actual baseline
 // macro mesh; no duplicate full mesh and no per-frame work.
 std::vector<Window> Windows;
 for(int y=-228;y<=228;y+=12)for(int x=-228;x<=228;x+=12){
   const auto A=M.Query(x,y);if(!H::Dry(A))continue;
   Window S;S.X=x;S.Y=y;S.Forest=A.Canopy>=.47;
   for(double dy=-2.;dy<=2.;dy+=.5)for(double dx=-2.;dx<=2.;dx+=.5){
      const auto Q=M.Query(x+dx,y+dy);if(Q.Valid&&!Q.Wet&&!Q.Channel)S.Samples.push_back({dx,dy,Q.HeightM,0.});
   }
   if(S.Samples.size()>=60)Windows.push_back(std::move(S));
 }
 // Preserve exact previous native field cross-section before applying the
 // new layer, and check its real source height/normal after the layer.
 struct FrozenPoint{double X,Y;AdaptiveQuery Before;};std::vector<FrozenPoint> Frozen;
 if(Seed==H::FrozenFieldSeed){for(int i=0;i<=32;++i)for(double side:{-.65,0.,.65}){
   const double along=.5*i,x=H::FrozenFieldStart.X+along*H::FrozenFieldDX-side*H::FrozenFieldDY,y=H::FrozenFieldStart.Y+along*H::FrozenFieldDY+side*H::FrozenFieldDX;
   const auto Q=M.Query(x,y);if(!Q.Valid||Q.Wet||Q.Channel)return false;Frozen.push_back({x,y,Q});
 }}
 const auto Design=H::Prepare(M,Route,Seed);G::Stats S;
 if(!H::Apply(M,Seed,Design,S))return false;
 for(const auto& P:Frozen){const auto Q=M.Query(P.X,P.Y);if(!Q.Valid||Q.Wet!=P.Before.Wet||Q.Channel!=P.Before.Channel||Q.HeightM!=P.Before.HeightM||Q.WaterM!=P.Before.WaterM||Q.NX!=P.Before.NX||Q.NY!=P.Before.NY||Q.NZ!=P.Before.NZ)return false;}
 if(!Frozen.empty())UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_HUMAN_FROZEN_FIELD_SOURCE samples=%d same_height_normal_wet=1 previous_native_route=1 physical_final_pending=1 release=0"),int32(Frozen.size()));
 for(std::size_t k=0;k<M.Vertices().size();++k){
   const double dh=double(M.Vertices()[k].HeightM)-double(W.OriginalHeights[k]);
   if(dh>G::MaxRaise+.00002||dh< -G::MaxCut-.00002)return false;
 }
 unsigned ContactCounts[2]={0,0};
 for(auto& Win:Windows){
   for(auto& P:Win.Samples){const auto Q=M.Query(Win.X+P.X,Win.Y+P.Y);if(!Q.Valid||Q.Wet||Q.Channel)return false;P.B=Q.HeightM;}
   const double Before=Detrend(Win.Samples,false),After=Detrend(Win.Samples,true);if(Before<0.||After<0.)return false;
   const bool Gain=After>=Before+.010;W.Loss+=unsigned(After<Before-.015);
   if(Win.Forest){++W.Forest;W.ForestBefore+=Before;W.ForestAfter+=After;W.ForestGain+=unsigned(Gain);}
   else{++W.Open;W.OpenBefore+=Before;W.OpenAfter+=After;W.OpenGain+=unsigned(Gain);}
   const unsigned Class=Win.Forest?1u:0u;
   if(Gain&&ContactCounts[Class]<16){const auto Q=M.Query(Win.X,Win.Y);if(!Q.Valid||Q.Wet||Q.Channel)return false;
      W.Contacts.push_back({Win.X,Win.Y,Q.WaterM,Win.Forest});++ContactCounts[Class];}
 }
 UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_HUMAN_LANDFORMS_SOURCE forest_cells=%llu open_cells=%llu forest_windows=%u forest_gain=%u forest_before=%.6f forest_after=%.6f open_windows=%u open_gain=%u open_before=%.6f open_after=%.6f loss=%u rise=%.6f cut=%.6f added_grade=%.6f final_grade=%.6f exact_wet=1 source_only_contact_pending=1 release=0"),uint64(Design.Forest),uint64(Design.Open),W.Forest,W.ForestGain,W.ForestBefore/std::max(1u,W.Forest),W.ForestAfter/std::max(1u,W.Forest),W.Open,W.OpenGain,W.OpenBefore/std::max(1u,W.Open),W.OpenAfter/std::max(1u,W.Open),W.Loss,S.MaxRise,S.MaxDepth,S.AddedGrade,S.FinalGrade);
 if(W.Forest<20||W.Open<20||W.ForestGain*5<W.Forest||W.OpenGain*5<W.Open||W.ForestAfter<W.ForestBefore||W.OpenAfter<W.OpenBefore||W.Loss*10>W.Forest+W.Open||ContactCounts[0]<4||ContactCounts[1]<4)return false;
 std::vector<float>().swap(W.OriginalHeights);W.Prepared=true;return true;
}
bool Validate(const AdaptiveMesh& M,UPrimitiveComponent& Surface,const Witness& W){
 if(!W.Prepared||!Surface.IsRegistered()||!Surface.IsQueryCollisionEnabled())return false;
 const auto Frame=Surface.GetComponentTransform();unsigned Forest=0,Open=0;double Max=0.;
 for(const auto& P:W.Contacts){const auto Q=M.Query(P.X,P.Y);
   if(!Q.Valid||Q.Wet||Q.Channel||Q.WaterM!=P.Water)return false;
   const FVector Point(P.X*100.,P.Y*100.,Q.HeightM*100.);
   FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioHumanLandform),true);
   if(!Surface.LineTraceComponent(Hit,Frame.TransformPosition(Point+FVector(0,0,100.)),Frame.TransformPosition(Point-FVector(0,0,100.)),Params)||Hit.GetComponent()!=&Surface)return false;
   const double Err=FMath::Abs(Frame.InverseTransformPosition(Hit.ImpactPoint).Z-Point.Z);if(Err>.2)return false;
   Max=FMath::Max(Max,Err);if(P.Forest)++Forest;else ++Open;
 }
 UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_HUMAN_LANDFORMS_NATIVE forest_contacts=%u open_contacts=%u max_error_cm=%.6f actual_shared_collision=1 same_water_stage=1 physical=1 optical=0 release=0"),Forest,Open,Max);
 return Forest>=4&&Open>=4;
}
}
