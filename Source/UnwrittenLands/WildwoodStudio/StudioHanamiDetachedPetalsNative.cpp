#include "StudioHanamiDetachedPetalsNative.h"
#include "HanamiDetachedPetalStudy.h"
#include "StudioHanamiPetalGroundNative.h"
#include "StudioHanamiPreview02Native.h"
#include "../Horizon.h"
#include "../Atmosphere/LivingField.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/GameStateBase.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformTime.h"
namespace WildwoodStudio {
namespace P=HanamiDetachedPetals;
namespace{
using FPetalGroup=UInstancedStaticMeshComponent;
P::V Pure(FVector V){return {V.X,V.Y,V.Z};}
FVector Native(P::V V){return {V.X,V.Y,V.Z};}
FIntVector Cell(P::V V){return {FMath::FloorToInt32(V.X/8.),FMath::FloorToInt32(V.Y/8.),FMath::FloorToInt32(V.Z/4.)};}
P::V Centre(FIntVector K){return {(K.X+.5)*8.,(K.Y+.5)*8.,(K.Z+.5)*4.};}
struct FCrown{uint64 Id=0;FTransform WorldPose;FBox Bounds{ForceInit};double Range=0.;};
struct FCached{P::Air Air;double Updated=0.;bool Canopy=false;};
const FTransform Hidden(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector);
bool Requested(){return HanamiPreview02ArtOverhaul()||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02DetachedPetals"));}
}
struct FStudioDetachedPetals::FState{
 P::Pool Pool;
 TWeakObjectPtr<FPetalGroup> Groups[P::Variants];
 TArray<FTransform> Prior[P::Variants];std::array<std::array<uint64,P::SlotsPerVariant>,P::Variants> PriorIds{};
 TArray<FCrown> Crowns;TMap<FIntVector,FCached> Air;
 uint64 LastEpoch=0,Emitted=0,Retired=0,AirQueries=0,CanopyQueries=0;
 bool HaveEpoch=false;
 double NextAir=0.,NextCrown=0.,NextStatus=0.,NextUpdate=0.,LastUpdate=0.,PeakMs=0.;
};
FStudioDetachedPetals::FStudioDetachedPetals()=default;
FStudioDetachedPetals::~FStudioDetachedPetals()=default;
void FStudioDetachedPetals::End(AIsland& Owner){
 if(!State)return;
 for(auto& Weak:State->Groups)if(auto* G=Weak.Get()){G->ClearInstances();G->UnregisterComponent();Owner.RemoveInstanceComponent(G);G->DestroyComponent();}
 State.Reset();
}
bool FStudioDetachedPetals::Tick(AIsland& Owner,UPrimitiveComponent& Surface,const TMap<FIntPoint,TUniquePtr<ForestArt::FNativeTile>>& Tiles,
 const Verdant::Zephyr::HanamiGround::FInitialGroundOwner& Approved,const FVector& Walker,double Dt,double Now,TFunctionRef<TerrainSample(double,double)> Sample){
 if(!Requested())return true;
 if(!std::isfinite(Dt)||Dt<=0.)return true;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 if(!HanamiPreview02Scope()||!Owner.HasAuthority()||!FParse::Param(FCommandLine::Get(),TEXT("unattended"))||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||
    !Approved.Active||Approved.Failed||!Surface.IsRegistered()||Surface.GetOwner()!=&Owner||Walker.ContainsNaN())return false;
 const double Started=FPlatformTime::Seconds();
 const auto Frame=Surface.GetComponentTransform();const FVector Eye=Frame.InverseTransformPosition(Walker)*.01;
 const auto* Clock=Owner.GetWorld()->GetGameState();const double Server=Clock?Clock->GetServerWorldTimeSeconds():Now;
 if(!State){
  State=MakeUnique<FState>();
  for(unsigned V=0;V<P::Variants;++V){
   auto* Mesh=Approved.Palette[V].Get();if(!Mesh||!Mesh->GetMaterial(0)||Mesh->IsCompiling()||!Mesh->HasValidRenderData(true)){End(Owner);return false;}
   auto* Group=NewObject<FPetalGroup>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);if(!Group){End(Owner);return false;}
   Group->SetupAttachment(&Surface);Owner.AddInstanceComponent(Group);Group->SetMobility(EComponentMobility::Movable);
   Group->SetStaticMesh(Mesh);Group->SetMaterial(0,Mesh->GetMaterial(0));Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Group->SetCollisionResponseToAllChannels(ECR_Ignore);Group->SetCanEverAffectNavigation(false);Group->SetGenerateOverlapEvents(false);
   Group->SetCullDistances(0,0);Group->ComponentTags.Add(TEXT("StudioHanamiDetachedPetalsStudy"));
   State->Prior[V].Init(Hidden,P::SlotsPerVariant);Group->AddInstances(State->Prior[V],false,false,false);Group->SetHasPerInstancePrevTransforms(true);Group->RegisterComponent();State->Groups[V]=Group;
   if(!Group->IsRegistered()||Group->GetInstanceCount()!=int32(P::SlotsPerVariant)||Group->GetStaticMesh()!=Mesh||Group->GetMaterial(0)!=Mesh->GetMaterial(0)){End(Owner);return false;}
  }
  UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DETACHED_AIR_BEGIN exact_loose_meshes=3 capacity=%u world_fixed=1 source_branch_release=0 visual_prior=1 ground_stock_mutation=0"),P::MaxAlive);
 }
 auto& S=*State;
 if(Now<S.NextUpdate)return true;
 const double StepDt=S.LastUpdate>0.?std::min(Now-S.LastUpdate,P::MaxStepS):std::min(Dt,P::MaxStepS);S.LastUpdate=Now;S.NextUpdate=Now+1./30.;
 if(!(StepDt>0.))return true;
 if(Now>=S.NextCrown){
  S.NextCrown=Now+.5;S.Crowns.Reset();TSet<uint64> Ids;
  const FIntPoint Focus(FMath::FloorToInt(Eye.X/16.),FMath::FloorToInt(Eye.Y/16.));
  for(int Y=-2;Y<=2;++Y)for(int X=-2;X<=2;++X){const auto* Tile=Tiles.Find(Focus+FIntPoint(X,Y));if(!Tile||!Tile->IsValid())continue;
   for(const auto& I:(**Tile).SeatedItems){if(I.Kind!=ForestArt::Role::Yoshino||!I.Id||Ids.Contains(I.Id)||!I.SkinId.IsValid())continue;
    const auto* Scene=Cast<UInstancedSkinnedMeshComponent>(I.Component.Get());const auto* Mesh=Scene?Cast<USkeletalMesh>(Scene->GetSkinnedAsset()):nullptr;
    if(!Scene||!Scene->IsRegistered()||!Mesh||!Mesh->GetPathName().EndsWith(TEXT("SK_Yoshino_Cherry_01_A.SK_Yoshino_Cherry_01_A")))continue;
    FTransform Actual;if(!Scene->GetInstanceTransform(I.SkinId,Actual,true)||Actual.ContainsNaN())continue;
    const FBox Bounds=Mesh->GetBounds().GetBox();if(!Bounds.IsValid||Bounds.GetSize().Z<100.)continue;
    const auto Local=Frame.InverseTransformPosition(Actual.GetLocation())*.01;const double Distance=FVector2D::Distance(FVector2D(Local.X,Local.Y),FVector2D(Eye.X,Eye.Y));
    if(Distance>36.)continue;Ids.Add(I.Id);S.Crowns.Add({I.Id,Actual,Bounds,Distance});
   }}
  S.Crowns.Sort([](const FCrown& L,const FCrown& R){return L.Range!=R.Range?L.Range<R.Range:L.Id<R.Id;});
  if(S.Crowns.Num()>int32(P::MaxCrowns))S.Crowns.SetNum(P::MaxCrowns);
 }
 const auto SourcePoint=[&](const FCrown& C,uint64 Epoch,unsigned Ordinal){
   const auto Key=P::Mix(C.Id^P::Mix(Epoch)^P::Mix(Ordinal));const FVector Centre0=C.Bounds.GetCenter(),Extent=C.Bounds.GetExtent();
   const double Angle=6.283185307179586*P::Unit(Key^3ull),Rad=.65*std::sqrt(P::Unit(Key^4ull));
   // Detached prior within authentic source bounds; never called an occupied
   // spray, branch emission point, inherited bone velocity or measured shed.
   const FVector Local(Centre0.X+Rad*Extent.X*std::cos(Angle),Centre0.Y+Rad*Extent.Y*std::sin(Angle),C.Bounds.Min.Z+C.Bounds.GetSize().Z*(.35+.45*P::Unit(Key^5ull)));
   return Pure(Frame.InverseTransformPosition(C.WorldPose.TransformPosition(Local))*.01);
 };
 if(Now>=S.NextAir){
  S.NextAir=Now+P::AirTurnS;TSet<FIntVector> Needed,Essential;
  for(const auto& C:S.Crowns){Essential.Add(Cell(SourcePoint(C,0,0)));Needed.Add(Cell(SourcePoint(C,0,0)));
   if(Server>=0.&&std::isfinite(Server)){const auto Upcoming=uint64(std::floor(Server/P::EmitTurnS))+1;for(unsigned I=0;I<6;++I)Needed.Add(Cell(SourcePoint(C,Upcoming,I)));}}
  for(const auto& Cohort:S.Pool.Slots)for(const auto& Item:Cohort)if(Item.Id){Needed.Add(Cell(Item.Position));Essential.Add(Cell(Item.Position));}
  TArray<FIntVector> Work=Needed.Array();
  Work.Sort([&](const FIntVector& L,const FIntVector& R){const bool EL=Essential.Contains(L),ER=Essential.Contains(R);if(EL!=ER)return EL>ER;const auto* A=S.Air.Find(L);const auto* B=S.Air.Find(R);const double DL=A?A->Updated:-1.,DR=B?B->Updated:-1.;
    if(DL!=DR)return DL<DR;if(L.X!=R.X)return L.X<R.X;if(L.Y!=R.Y)return L.Y<R.Y;return L.Z<R.Z;});
  for(int I=0;I<FMath::Min(Work.Num(),int32(P::MaxAirQueriesPerTurn));++I){
    const auto K=Work[I];const auto Pos=Centre(K);const auto World=Frame.TransformPosition(Native(Pos)*100.);
    const auto Here=Owner.SampleEnvironment(World);const auto Air=Owner.SampleAtmosphere(World,Here);
    FCached Row;Row.Updated=Now;Row.Canopy=Air.CanopyAvailable;
    Row.Air={P::V{Air.Wind.x,Air.Wind.y,Air.Wind.z},Air.Seconds,Air.GustEnvelope,double(Here.Wetness),double(Here.Rain),Here.bValid&&Air.Valid&&Air.TerrainAvailable};
    if(!S.Air.Contains(K)&&S.Air.Num()>=128){TOptional<FIntVector> Old;double Oldest=Now;for(const auto& Entry:S.Air)if(Entry.Value.Updated<Oldest){Oldest=Entry.Value.Updated;Old=Entry.Key;}if(Old.IsSet())S.Air.Remove(Old.GetValue());else continue;}
    S.Air.Add(K,Row);++S.AirQueries;S.CanopyQueries+=unsigned(Row.Air.Valid&&Row.Canopy);
  }
  for(auto It=S.Air.CreateIterator();It;++It)if(!Needed.Contains(It.Key())&&Now-It.Value().Updated>2.)It.RemoveCurrent();
 }
 const auto ReadAir=[&](P::V V)->P::Air{
  const auto K=Cell(V);if(const auto* Item=S.Air.Find(K);Item&&P::Current(Item->Air,Server))return Item->Air;
  // One nearest genuinely sampled node only within a bounded physical halo.
  // No global wind fallback, no camera-centered sampling or invented gust.
  P::Air Best;double Dist=36.;
  for(int Z=-1;Z<=1;++Z)for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X){const FIntVector N=K+FIntVector(X,Y,Z);const auto* Row=S.Air.Find(N);
    if(!Row||!P::Current(Row->Air,Server))continue;const auto C=Centre(N);const double DX=V.X-C.X,DY=V.Y-C.Y,DZ=V.Z-C.Z,D=DX*DX+DY*DY+DZ*DZ;
    if(std::abs(DZ)<=2.5&&D<Dist){Dist=D;Best=Row->Air;}}
  return Best;
 };
 if(Server>=0.&&std::isfinite(Server)){
  const auto Epoch=uint64(std::floor(Server/P::EmitTurnS));
  if(!S.HaveEpoch){S.HaveEpoch=true;S.LastEpoch=Epoch;}
  else if(Epoch>S.LastEpoch){S.LastEpoch=Epoch; // no missed-bucket replay, even after travel or hitch
   for(const auto& C:S.Crowns){
    const auto CrownAir=ReadAir(SourcePoint(C,0,0));const unsigned Count=P::Opportunity(CrownAir,Server);
    for(unsigned I=0;I<Count;++I){const auto At=SourcePoint(C,Epoch,I);const auto LocalAir=ReadAir(At);
      const auto Floor=Sample(At.X,At.Y);if(!Floor.Valid||At.Z<=std::max(Floor.HeightM,Floor.WaterSurfaceM)+.30)continue;
      auto Item=P::Start(C.Id,Epoch,I,At,LocalAir,Server);if(Item.Id&&S.Pool.Add(unsigned(Item.Id%P::Variants),Item))++S.Emitted;
    }
   }
  }
 }
 for(unsigned V=0;V<P::Variants;++V){
  TArray<FTransform> Current,Previous;Current.Reserve(P::SlotsPerVariant);Previous.Reserve(P::SlotsPerVariant);
  auto* Group=S.Groups[V].Get();if(!Group||!Group->IsRegistered()||Group->GetInstanceCount()!=int32(P::SlotsPerVariant))return false;
  bool Changed=false;
  for(unsigned I=0;I<P::SlotsPerVariant;++I){
   auto& Item=S.Pool.Slots[V][I];FTransform Pose=Hidden;
   if(Item.Id){
    const auto Contact=Sample(Item.Position.X,Item.Position.Y);const double Floor=std::max(Contact.HeightM,Contact.Wet?Contact.WaterSurfaceM:Contact.HeightM);
    const double DX=Item.Position.X-Eye.X,DY=Item.Position.Y-Eye.Y;
    if(DX*DX+DY*DY>55.*55.||!P::Step(Item,ReadAir(Item.Position),Server,StepDt,Floor,Contact.Valid)){Item={};++S.Retired;}
    else{
     const auto NewContact=Sample(Item.Position.X,Item.Position.Y);const double NewFloor=std::max(NewContact.HeightM,NewContact.Wet?NewContact.WaterSurfaceM:NewContact.HeightM);
     if(!NewContact.Valid||Item.Position.Z<=NewFloor+.008){Item={};++S.Retired;}
     else{const double Tilt=40.*std::sin(Item.FlutterPhase+Item.Age*4.);Pose=FTransform(FRotator(Tilt,FMath::RadiansToDegrees(Item.Angle),25.*std::cos(Item.FlutterPhase+Item.Age*3.)),Native(Item.Position)*100.,FVector(Verdant::Zephyr::HanamiGround::IndividualPetalScale));}
    }
   }
   Changed|=Item.Id!=0||S.PriorIds[V][I]!=0;
   Previous.Add(Item.Id&&Item.Id==S.PriorIds[V][I]?S.Prior[V][I]:Pose);Current.Add(Pose);S.PriorIds[V][I]=Item.Id;
  }
  if(Changed&&!Group->BatchUpdateInstancesTransforms(0,Current,Previous,false,true,false))return false;
  S.Prior[V]=MoveTemp(Current);
 }
 S.PeakMs=std::max(S.PeakMs,1000.*(FPlatformTime::Seconds()-Started));
 if(Now>=S.NextStatus){
  S.NextStatus=Now+2.;
  unsigned ValidNodes=0,PoseReadback=0;double MinGust=1.,MaxGust=0.;
  for(const auto& E:S.Air)if(P::Current(E.Value.Air,Server)){++ValidNodes;MinGust=std::min(MinGust,E.Value.Air.Gust);MaxGust=std::max(MaxGust,E.Value.Air.Gust);}
  for(unsigned V=0;V<P::Variants;++V)for(unsigned I=0;I<P::SlotsPerVariant;++I)if(S.Pool.Slots[V][I].Id){FTransform Actual;
     if(!S.Groups[V].Get()->GetInstanceTransform(int32(I),Actual,false)||!Actual.Equals(S.Prior[V][I],.001))return false;
     ++PoseReadback;break;}
  UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DETACHED_AIR_FIELD valid_fixed_nodes=%u gust_min=%.6f gust_max=%.6f actual_pose_samples=%u actual_node_transport=1 temporal_lead=NOT_RUN"),ValidNodes,MinGust,MaxGust,PoseReadback);
  UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DETACHED_AIR_STATUS actual_parent_crowns=%d active=%u emitted=%llu retired=%llu actual_air_queries=%llu canopy_available_queries=%llu peak_cpu_ms=%.6f visual_prior=1 world_fixed=1 actual_branch_release=0 ground_stock_mutation=0 optical=0"),S.Crowns.Num(),S.Pool.Count(),S.Emitted,S.Retired,S.AirQueries,S.CanopyQueries,S.PeakMs);
 }
 return true;
#else
 (void)Owner;(void)Surface;(void)Tiles;(void)Approved;(void)Walker;(void)Dt;(void)Now;(void)Sample;return false;
#endif
}
}
