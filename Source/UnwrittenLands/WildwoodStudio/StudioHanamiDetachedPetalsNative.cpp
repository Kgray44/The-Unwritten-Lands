#include "StudioHanamiDetachedPetalsNative.h"
#include "HanamiDetachedPetalStudy.h"
#include "StudioHanamiPetalGroundNative.h"
#include "StudioHanamiPreview02Native.h"
#include "StudioRoute.h"
#include "../Horizon.h"
#include "../Atmosphere/LivingField.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Math/RotationMatrix.h"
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
struct FCrown{uint64 Id=0;FTransform WorldPose;FBox Bounds{ForceInit};double Range=0.;unsigned Variant=0;};
struct FCached{P::Air Air;double Updated=0.;bool Canopy=false;};
const FTransform Hidden(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector);
bool Requested(){return HanamiPreview02ArtOverhaul()||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02DetachedPetals"));}
bool FullerRequested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02DetachedPetalsFuller"));}
bool LocalLODRequested(){return HanamiPreview02ArtOverhaul()&&FullerRequested()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CrownAirLOD"));}
bool CurtainRequested(){return LocalLODRequested()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CrownAirCurtain"));}
bool FreshRequested(){return CurtainRequested()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CrownAirFresh"));}
bool PlumeRequested(){return FreshRequested()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CrownAirPlume"));}
bool RasterRequested(){return LocalLODRequested()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CrownAirRaster"));}
}
bool HanamiCrownAirRasterExclusive(UWorld& World)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 if(!IsInGameThread()||!RasterRequested())return false;
 const auto* Depth=IConsoleManager::Get().FindConsoleVariable(TEXT("r.CustomDepth"));const auto* Jitter=IConsoleManager::Get().FindConsoleVariable(TEXT("r.CustomDepthTemporalAAJitter"));
 if(!Depth||Depth->GetInt()<=0||!Jitter||Jitter->GetInt()!=1)return false;
 unsigned Groups=0;for(TActorIterator<AActor> It(&World);It;++It){TInlineComponentArray<UPrimitiveComponent*> Components;It->GetComponents(Components);
  for(const auto* C:Components)if(C&&C->IsRegistered()&&C->bRenderCustomDepth){if(!C->ComponentHasTag(TEXT("StudioHanamiDetachedPetalsStudy"))||!Cast<UInstancedStaticMeshComponent>(C))return false;++Groups;}}
 return Groups==P::Variants;
#else
 (void)World;return false;
#endif
}
struct FStudioDetachedPetals::FState{
 P::Pool Pool;unsigned Slots=0;bool Fuller=false,LocalLOD=false,Curtain=false,Fresh=false,Plume=false;uint64 OpportunityTotal=0,AssignedTotal=0,DonatedTotal=0;
 TWeakObjectPtr<FPetalGroup> Groups[P::Variants];
 TArray<FTransform> Prior[P::Variants],CurrentScratch[P::Variants],PreviousScratch[P::Variants];TArray<uint64> PriorIds[P::Variants];
 TMap<FIntPoint,double> SurfaceCeilings;uint64 ExactSurfaceQueries=0,CeilingQueries=0,ConservativeRetire=0;
 uint64 LowerSourceStarts=0,OtherSourceStarts=0,MissingSourceAir=0,SourceFloorReject=0,FullPoolReject=0;
 uint64 RetireRange=0,RetireFloor=0,RetireStale=0,RetireAge=0,RetireOther=0;
 uint64 FreshTurns=0,FreshNearQueries=0,FreshOuterQueries=0,FreshNearStarted=0,FreshNearMissing=0,FreshNearStale=0;unsigned FreshNeededNear=0,FreshValidNear=0;double RetireAgeSum=0.;
 uint64 PlumeTurns=0,PlumeIntercepts=0,PlumeUpwindAdded=0,PlumeAssigned=0,PlumeIncomingQueries=0;
 explicit FState(bool Full,bool Local,bool InCurtain,bool InFresh,bool InPlume):Pool(Full),Slots(Pool.Limit),Fuller(Full),LocalLOD(Local),Curtain(InCurtain),Fresh(InFresh),Plume(InPlume){};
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
 const Verdant::Zephyr::HanamiGround::FInitialGroundOwner& Approved,const FVector& Walker,double Dt,double Now,TFunctionRef<TerrainSample(double,double)> Sample,TFunctionRef<bool(double,double,double&)> SurfaceCeiling){
 if(FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CrownAirPlume"))&&!PlumeRequested())return false;
 if(FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CrownAirFresh"))&&!FreshRequested())return false;
 if(FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CrownAirCurtain"))&&!CurtainRequested())return false;
 if(FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CrownAirRaster"))&&!RasterRequested())return false;
 if(FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02CrownAirLOD"))&&!LocalLODRequested())return false;
 if(!Requested())return !FullerRequested();
 if(FullerRequested()&&!HanamiPreview02ArtOverhaul()&&!FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02DetachedPetals")))return false;
 if(!std::isfinite(Dt)||Dt<=0.)return true;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 if(!HanamiPreview02Scope()||!Owner.HasAuthority()||!FParse::Param(FCommandLine::Get(),TEXT("unattended"))||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||
    !Approved.Active||Approved.Failed||!Surface.IsRegistered()||Surface.GetOwner()!=&Owner||Walker.ContainsNaN())return false;
 const double Started=FPlatformTime::Seconds();
 const auto Frame=Surface.GetComponentTransform();const FVector Eye=Frame.InverseTransformPosition(Walker)*.01;
 const auto* Clock=Owner.GetWorld()->GetGameState();const double Server=Clock?Clock->GetServerWorldTimeSeconds():Now;
 if(!State){
  State=MakeUnique<FState>(FullerRequested(),LocalLODRequested(),CurtainRequested(),FreshRequested(),PlumeRequested());
  for(unsigned V=0;V<P::Variants;++V){
   auto* Mesh=Approved.Palette[V].Get();if(!Mesh||!Mesh->GetMaterial(0)||Mesh->IsCompiling()||!Mesh->HasValidRenderData(true)){End(Owner);return false;}
   auto* Group=NewObject<FPetalGroup>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);if(!Group){End(Owner);return false;}
   Group->SetupAttachment(&Surface);Owner.AddInstanceComponent(Group);Group->SetMobility(EComponentMobility::Movable);
   Group->SetStaticMesh(Mesh);Group->SetMaterial(0,Mesh->GetMaterial(0));Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Group->SetCollisionResponseToAllChannels(ECR_Ignore);Group->SetCanEverAffectNavigation(false);Group->SetGenerateOverlapEvents(false);
   Group->SetCullDistances(0,0);Group->ComponentTags.Add(TEXT("StudioHanamiDetachedPetalsStudy"));if(RasterRequested())Group->SetRenderCustomDepth(true);
   State->Prior[V].Init(Hidden,State->Slots);State->PriorIds[V].Init(0,State->Slots);State->CurrentScratch[V].Reserve(State->Slots);State->PreviousScratch[V].Reserve(State->Slots);Group->AddInstances(State->Prior[V],false,false,false);Group->SetHasPerInstancePrevTransforms(true);Group->RegisterComponent();State->Groups[V]=Group;
   if(!Group->IsRegistered()||Group->GetInstanceCount()!=int32(State->Slots)||Group->GetStaticMesh()!=Mesh||Group->GetMaterial(0)!=Mesh->GetMaterial(0)){End(Owner);return false;}
  }
  UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DETACHED_AIR_BEGIN exact_loose_meshes=3 capacity=%u world_fixed=1 source_branch_release=0 visual_prior=1 ground_stock_mutation=0"),P::Variants*State->Slots);
  if(State->Fuller){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_FULLER_AIR_BEGIN capacity=%u source_crowns_cap=%u exact_surface_budget=%u pooled=1 botanical_scale_unchanged=1 release=0"),P::Variants*State->Slots,P::FullMaxCrowns,P::FullExactSurfaceQueriesPerTurn);}
 }
 auto& S=*State;
 if(Now<S.NextUpdate)return true;
 const double StepDt=S.LastUpdate>0.?std::min(Now-S.LastUpdate,P::MaxStepS):std::min(Dt,P::MaxStepS);S.LastUpdate=Now;S.NextUpdate=Now+1./30.;
 if(!(StepDt>0.))return true;
 struct FFloor{double Height=0.;bool Valid=false,Conservative=false;};unsigned ExactThisTurn=0;
 const auto ReadFloor=[&](P::V V)->FFloor{
  if(S.Fuller){const FIntPoint K(FMath::FloorToInt32(V.X),FMath::FloorToInt32(V.Y));const auto* Found=S.SurfaceCeilings.Find(K);double Top=0.;
   if(Found)Top=*Found;else{if(!SurfaceCeiling(V.X,V.Y,Top))return {};++S.CeilingQueries;if(S.SurfaceCeilings.Num()>=4096)S.SurfaceCeilings.Reset();S.SurfaceCeilings.Add(K,Top);}
   if(V.Z>Top+.15||ExactThisTurn>=P::FullExactSurfaceQueriesPerTurn)return {Top,true,true};
   ++ExactThisTurn;++S.ExactSurfaceQueries;
  }
  const auto Contact=Sample(V.X,V.Y);return {std::max(Contact.HeightM,Contact.Wet?Contact.WaterSurfaceM:Contact.HeightM),Contact.Valid,false};
 };
 if(Now>=S.NextCrown){
  S.NextCrown=Now+.5;S.Crowns.Reset();TSet<uint64> Ids;
  const FIntPoint Focus(FMath::FloorToInt(Eye.X/16.),FMath::FloorToInt(Eye.Y/16.));
  for(int Y=-2;Y<=2;++Y)for(int X=-2;X<=2;++X){const auto* Tile=Tiles.Find(Focus+FIntPoint(X,Y));if(!Tile||!Tile->IsValid())continue;
   for(const auto& I:(**Tile).SeatedItems){if(I.Kind!=ForestArt::Role::Yoshino||!I.Id||Ids.Contains(I.Id)||!I.SkinId.IsValid())continue;
    const auto* Scene=Cast<UInstancedSkinnedMeshComponent>(I.Component.Get());const auto* Mesh=Scene?Cast<USkeletalMesh>(Scene->GetSkinnedAsset()):nullptr;
    if(!Scene||!Scene->IsRegistered()||!Mesh)continue;
    const bool IsA=I.Variant==0&&Mesh->GetPathName().EndsWith(TEXT("SK_Yoshino_Cherry_01_A.SK_Yoshino_Cherry_01_A"));
    const bool IsBC=S.LocalLOD&&HanamiBCScope()&&I.PhysicalCollider.IsValid()&&I.PhysicalCollider->IsQueryCollisionEnabled()&&
       ((I.Variant==YoshinoBC::B&&Mesh->GetPathName().EndsWith(TEXT("SK_Yoshino_Cherry_01_B.SK_Yoshino_Cherry_01_B")))||
        (I.Variant==YoshinoBC::C&&Mesh->GetPathName().EndsWith(TEXT("SK_Yoshino_Cherry_01_C.SK_Yoshino_Cherry_01_C"))));
    if(!IsA&&!IsBC)continue;
    FTransform Actual;if(!Scene->GetInstanceTransform(I.SkinId,Actual,true)||Actual.ContainsNaN())continue;
    const FBox Bounds=Mesh->GetBounds().GetBox();if(!Bounds.IsValid||Bounds.GetSize().Z<100.)continue;
    const auto Local=Frame.InverseTransformPosition(Actual.GetLocation())*.01;const double Distance=FVector2D::Distance(FVector2D(Local.X,Local.Y),FVector2D(Eye.X,Eye.Y));
    if(Distance>36.)continue;Ids.Add(I.Id);S.Crowns.Add({I.Id,Actual,Bounds,Distance,I.Variant});
   }}
  S.Crowns.Sort([](const FCrown& L,const FCrown& R){return L.Range!=R.Range?L.Range<R.Range:L.Id<R.Id;});
  const unsigned CrownCap=S.Fuller?P::FullMaxCrowns:P::MaxCrowns;
  if(S.Crowns.Num()>int32(CrownCap))S.Crowns.SetNum(CrownCap);
 }
 const auto NearWalker=[&](P::V V){const double X=V.X-Eye.X,Y=V.Y-Eye.Y;return X*X+Y*Y<=14.*14.;};
 const auto SourcePoint=[&](const FCrown& C,uint64 Epoch,unsigned Ordinal){
   const auto Key=P::Mix(C.Id^P::Mix(Epoch)^P::Mix(Ordinal));const FVector Centre0=C.Bounds.GetCenter(),Extent=C.Bounds.GetExtent();
   const double Angle=6.283185307179586*P::Unit(Key^3ull),Rad=.65*std::sqrt(P::Unit(Key^4ull));
   // Detached prior within authentic source bounds; never called an occupied
   // spray, branch emission point, inherited bone velocity or measured shed.
   const bool Lower=S.Curtain&&C.Range<=12.&&Ordinal%4!=3;
   const auto Pocket=Lower?P::CurtainPocket(C.Id,Epoch,Ordinal-Ordinal/4):P::V{};
   const FVector Local=Lower?FVector(Centre0.X+Pocket.X*Extent.X,Centre0.Y+Pocket.Y*Extent.Y,C.Bounds.Min.Z+C.Bounds.GetSize().Z*Pocket.Z):
      FVector(Centre0.X+Rad*Extent.X*std::cos(Angle),Centre0.Y+Rad*Extent.Y*std::sin(Angle),C.Bounds.Min.Z+C.Bounds.GetSize().Z*(.35+.45*P::Unit(Key^5ull)));
   return Pure(Frame.InverseTransformPosition(C.WorldPose.TransformPosition(Local))*.01);
 };
 if(Now>=S.NextAir){
  S.NextAir=Now+P::AirTurnS;TSet<FIntVector> Needed,Essential,Near,Incoming;
  const auto Need=[&](P::V Position,bool Base,bool Nearby){
    const auto K=Cell(Position);Needed.Add(K);if(Base)Essential.Add(K);
    if(S.Fresh&&Nearby){Near.Add(K);Essential.Add(K);}
  };
  for(const auto& C:S.Crowns){const auto Root=SourcePoint(C,0,0);Need(Root,true,C.Range<=12.&&NearWalker(Root));
   if(Server>=0.&&std::isfinite(Server)){const auto Upcoming=uint64(std::floor(Server/P::EmitTurnS))+1;for(unsigned I=0;I<(S.LocalLOD&&C.Range<=12.?(S.Curtain?P::CurtainNearMax:24u):S.Fuller?12u:6u);++I){
      const auto At=SourcePoint(C,Upcoming,I);Need(At,false,C.Range<=12.&&NearWalker(At));}}}
  for(const auto& Cohort:S.Pool.Slots)for(const auto& Item:Cohort)if(Item.Id){
      Need(Item.Position,true,NearWalker(Item.Position));
      if(S.Plume&&P::ApproachingNearby(Item.Position,Item.Velocity,Pure(Eye))){
        Incoming.Add(Cell(Item.Position));
        const auto Next=Item.Position+Item.Velocity*P::AirTurnS;
        Need(Next,true,NearWalker(Next));Incoming.Add(Cell(Next));
      }
   }
  TArray<FIntVector> Work=Needed.Array();
  if(S.Fresh){
   std::vector<P::AirNodePriority> Candidates;Candidates.reserve(Work.Num());
   for(const auto& K:Work){const auto* Row=S.Air.Find(K);Candidates.push_back({K.X,K.Y,K.Z,Row?Row->Updated:-1.,Essential.Contains(K),Near.Contains(K),Incoming.Contains(K)});}
   Work.Reset();for(const auto& K:(S.Plume?P::PlumeWork(std::move(Candidates)):P::FreshWork(std::move(Candidates))))Work.Add(FIntVector(K.X,K.Y,K.Z));
   ++S.FreshTurns;S.FreshNeededNear=unsigned(Near.Num());S.FreshValidNear=0;
  }else Work.Sort([&](const FIntVector& L,const FIntVector& R){const bool EL=Essential.Contains(L),ER=Essential.Contains(R);if(EL!=ER)return EL>ER;const auto* A=S.Air.Find(L);const auto* B=S.Air.Find(R);const double DL=A?A->Updated:-1.,DR=B?B->Updated:-1.;
    if(DL!=DR)return DL<DR;if(L.X!=R.X)return L.X<R.X;if(L.Y!=R.Y)return L.Y<R.Y;return L.Z<R.Z;});
  for(int I=0;I<FMath::Min(Work.Num(),int32(S.Fuller?P::FullAirQueriesPerTurn:P::MaxAirQueriesPerTurn));++I){
    const auto K=Work[I];const auto Pos=Centre(K);const auto World=Frame.TransformPosition(Native(Pos)*100.);
    const auto Here=Owner.SampleEnvironment(World);const auto Air=Owner.SampleAtmosphere(World,Here);
    FCached Row;Row.Updated=Now;Row.Canopy=Air.CanopyAvailable;
    Row.Air={P::V{Air.Wind.x,Air.Wind.y,Air.Wind.z},Air.Seconds,Air.GustEnvelope,double(Here.Wetness),double(Here.Rain),Here.bValid&&Air.Valid&&Air.TerrainAvailable};
    if(!S.Air.Contains(K)&&S.Air.Num()>=128){TOptional<FIntVector> Old;double Oldest=Now;for(const auto& Entry:S.Air)if(Entry.Value.Updated<Oldest){Oldest=Entry.Value.Updated;Old=Entry.Key;}if(Old.IsSet())S.Air.Remove(Old.GetValue());else continue;}
    S.Air.Add(K,Row);++S.AirQueries;if(S.Plume&&Incoming.Contains(K))++S.PlumeIncomingQueries;if(S.Fresh){if(Near.Contains(K))++S.FreshNearQueries;else ++S.FreshOuterQueries;}S.CanopyQueries+=unsigned(Row.Air.Valid&&Row.Canopy);
  }
  if(S.Fresh)for(const auto& K:Near){const auto* Row=S.Air.Find(K);if(Row&&P::Current(Row->Air,Server))++S.FreshValidNear;}
  for(auto It=S.Air.CreateIterator();It;++It)if(!Needed.Contains(It.Key())&&Now-It.Value().Updated>2.)It.RemoveCurrent();
 }
 struct FAirCandidate{P::V Position;P::Air Air;};TMap<FIntVector,TArray<FAirCandidate>> NearbyActual;
 const auto ReadAir=[&](P::V V)->P::Air{
  const auto K=Cell(V);if(const auto* Item=S.Air.Find(K);Item&&P::Current(Item->Air,Server))return Item->Air;
  // One nearest genuinely sampled node only within a bounded physical halo.
  // No global wind fallback, no camera-centered sampling or invented gust.
  P::Air Best;double Dist=36.;
  if(S.Fuller){
   auto* Candidates=NearbyActual.Find(K);if(!Candidates){auto& List=NearbyActual.Add(K);
    for(int Z=-1;Z<=1;++Z)for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X){const FIntVector N=K+FIntVector(X,Y,Z);const auto* Row=S.Air.Find(N);
     if(Row&&P::Current(Row->Air,Server))List.Add({Centre(N),Row->Air});}Candidates=&List;}
   for(const auto& Row:*Candidates){const double DX=V.X-Row.Position.X,DY=V.Y-Row.Position.Y,DZ=V.Z-Row.Position.Z,D=DX*DX+DY*DY+DZ*DZ;
    if(std::abs(DZ)<=2.5&&D<Dist){Dist=D;Best=Row.Air;}}
   return Best;
  }
  for(int Z=-1;Z<=1;++Z)for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X){const FIntVector N=K+FIntVector(X,Y,Z);const auto* Row=S.Air.Find(N);
    if(!Row||!P::Current(Row->Air,Server))continue;const auto C=Centre(N);const double DX=V.X-C.X,DY=V.Y-C.Y,DZ=V.Z-C.Z,D=DX*DX+DY*DY+DZ*DZ;
    if(std::abs(DZ)<=2.5&&D<Dist){Dist=D;Best=Row->Air;}}
  return Best;
 };
 if(Server>=0.&&std::isfinite(Server)){
  const auto Epoch=uint64(std::floor(Server/P::EmitTurnS));
  if(!S.HaveEpoch){S.HaveEpoch=true;S.LastEpoch=Epoch;}
  else if(Epoch>S.LastEpoch){S.LastEpoch=Epoch; // no missed-bucket replay, even after travel or hitch
   std::array<P::CrownOpportunity,P::FullMaxCrowns> RootBudget{};P::LocalEmissionBudget Allocation;
   if(S.LocalLOD){for(int32 Index=0;Index<S.Crowns.Num();++Index){const auto& C=S.Crowns[Index];RootBudget[Index]={C.Range,P::FullerOpportunity(ReadAir(SourcePoint(C,0,0)),Server)};}
    if(S.Plume){
      std::array<P::PlumeOpportunity,P::FullMaxCrowns> Plumes{};
      ++S.PlumeTurns;
      for(int32 I=0;I<S.Crowns.Num();++I){
        const auto& Crown=S.Crowns[I];auto& Row=Plumes[I];Row.Crown=RootBudget[I];
        // Only already admitted actual source points, from the real epoch,
        // and cached fresh shared Living Air. No additional air queries.
        const unsigned Probes=std::min(4u,Row.Crown.Base);
        for(unsigned J=0;J<Probes;++J){
          const auto At=SourcePoint(Crown,Epoch,J);
          Row.RangeM=std::min(Row.RangeM,P::PlumeRange(At,Pure(Eye),ReadAir(At),Server));
        }
        if(Row.RangeM<=8.)++S.PlumeIntercepts;
      }
      Allocation=P::ReallocatePlume(Plumes,unsigned(S.Crowns.Num()));
      for(int32 I=0;I<S.Crowns.Num();++I)if(Plumes[I].Crown.RootRangeM>12.&&Plumes[I].RangeM<=8.&&Allocation.Count[I]>Plumes[I].Crown.Base)
        S.PlumeUpwindAdded+=Allocation.Count[I]-Plumes[I].Crown.Base;
      S.PlumeAssigned+=Allocation.Assigned;
    }else Allocation=S.Fresh?P::ReallocateFreshCurtain(RootBudget,unsigned(S.Crowns.Num())):S.Curtain?P::ReallocateCurtain(RootBudget,unsigned(S.Crowns.Num())):P::ReallocateLocal(RootBudget,unsigned(S.Crowns.Num()));
    if(Allocation.Assigned!=Allocation.Original)return false;
    S.OpportunityTotal+=Allocation.Original;S.AssignedTotal+=Allocation.Assigned;S.DonatedTotal+=Allocation.Donated;}
   for(int32 CrownIndex=0;CrownIndex<S.Crowns.Num();++CrownIndex){const auto& C=S.Crowns[CrownIndex];
    const auto CrownAir=ReadAir(SourcePoint(C,0,0));const unsigned Count=S.LocalLOD?Allocation.Count[CrownIndex]:S.Fuller?P::FullerOpportunity(CrownAir,Server):P::Opportunity(CrownAir,Server);
    for(unsigned I=0;I<Count;++I){const auto At=SourcePoint(C,Epoch,I);const auto LocalAir=ReadAir(At);
      if(S.Fuller){const auto Floor=ReadFloor(At);if(!Floor.Valid||At.Z<=Floor.Height+.30){if(S.Curtain)++S.SourceFloorReject;continue;}}else{const auto Floor=Sample(At.X,At.Y);if(!Floor.Valid||At.Z<=std::max(Floor.HeightM,Floor.WaterSurfaceM)+.30)continue;}
      auto Item=S.Curtain&&P::Opportunity(LocalAir,Server)==0?P::P{}:P::Start(C.Id,Epoch,I,At,LocalAir,Server);
      if(!Item.Id){if(S.Curtain)++S.MissingSourceAir;if(S.Fresh&&NearWalker(At))++S.FreshNearMissing;}
      else if(S.Pool.Add(unsigned(Item.Id%P::Variants),Item)){++S.Emitted;if(S.Fresh&&NearWalker(At))++S.FreshNearStarted;if(S.Curtain){if(C.Range<=12.&&I%4!=3)++S.LowerSourceStarts;else ++S.OtherSourceStarts;}}
      else if(S.Curtain)++S.FullPoolReject;
    }
   }
  }
 }
 for(unsigned V=0;V<P::Variants;++V){
  auto& Current=S.CurrentScratch[V];auto& Previous=S.PreviousScratch[V];Current.Reset();Previous.Reset();
  auto* Group=S.Groups[V].Get();if(!Group||!Group->IsRegistered()||Group->GetInstanceCount()!=int32(S.Slots))return false;
  bool Changed=false;
  for(unsigned I=0;I<S.Slots;++I){
   auto& Item=S.Pool.Slots[V][I];FTransform Pose=Hidden;
   if(Item.Id){
    const auto Contact=ReadFloor(Item.Position);const double Floor=Contact.Height;
    const double DX=Item.Position.X-Eye.X,DY=Item.Position.Y-Eye.Y;
    const bool OutOfRange=DX*DX+DY*DY>55.*55.;
    const auto StepAir=OutOfRange?P::Air{}:ReadAir(Item.Position);
    if(OutOfRange||!P::Step(Item,StepAir,Server,StepDt,Floor,Contact.Valid)){
     if(S.Curtain){S.RetireAgeSum+=Item.Age;if(OutOfRange)++S.RetireRange;else if(!Contact.Valid||Item.Position.Z<=Floor+.008)++S.RetireFloor;else if(Item.Age>=P::MaxAgeS)++S.RetireAge;else if(!P::Current(StepAir,Server)){++S.RetireStale;if(S.Fresh&&NearWalker(Item.Position))++S.FreshNearStale;}else ++S.RetireOther;}if(Contact.Conservative&&Item.Position.Z<=Floor+.008)++S.ConservativeRetire;if(!S.Pool.Retire(V,I))return false;++S.Retired;}
    else{
     const auto NewContact=ReadFloor(Item.Position);const double NewFloor=NewContact.Height;
     if(!NewContact.Valid||Item.Position.Z<=NewFloor+.008){if(S.Curtain){++S.RetireFloor;S.RetireAgeSum+=Item.Age;}if(NewContact.Conservative&&Item.Position.Z<=NewFloor+.008)++S.ConservativeRetire;if(!S.Pool.Retire(V,I))return false;++S.Retired;}
     else{const double Tilt=40.*std::sin(Item.FlutterPhase+Item.Age*4.);Pose=FTransform(FRotator(Tilt,FMath::RadiansToDegrees(Item.Angle),25.*std::cos(Item.FlutterPhase+Item.Age*3.)),Native(Item.Position)*100.,FVector(Verdant::Zephyr::HanamiGround::IndividualPetalScale));}
    }
   }
   Changed|=Item.Id!=0||S.PriorIds[V][I]!=0;
   Previous.Add(Item.Id&&Item.Id==S.PriorIds[V][I]?S.Prior[V][I]:Pose);Current.Add(Pose);S.PriorIds[V][I]=Item.Id;
  }
  if(Changed&&!Group->BatchUpdateInstancesTransforms(0,Current,Previous,false,true,false))return false;
  Swap(S.Prior[V],Current);
 }
 S.PeakMs=std::max(S.PeakMs,1000.*(FPlatformTime::Seconds()-Started));
 if(Now>=S.NextStatus){
  S.NextStatus=Now+2.;
  unsigned ValidNodes=0,PoseReadback=0;double MinGust=1.,MaxGust=0.;
  for(const auto& E:S.Air)if(P::Current(E.Value.Air,Server)){++ValidNodes;MinGust=std::min(MinGust,E.Value.Air.Gust);MaxGust=std::max(MaxGust,E.Value.Air.Gust);}
  for(unsigned V=0;V<P::Variants;++V)for(unsigned I=0;I<S.Slots;++I)if(S.Pool.Slots[V][I].Id){FTransform Actual;
     if(!S.Groups[V].Get()->GetInstanceTransform(int32(I),Actual,false)||!Actual.Equals(S.Prior[V][I],.001))return false;
     ++PoseReadback;break;}
  UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DETACHED_AIR_FIELD valid_fixed_nodes=%u gust_min=%.6f gust_max=%.6f actual_pose_samples=%u actual_node_transport=1 temporal_lead=NOT_RUN"),ValidNodes,MinGust,MaxGust,PoseReadback);
  if(S.Fuller){
   unsigned NearAir=0,Projected=0;double UpperArea=0.;unsigned Proximity[3]={},InFrame[3]={};double ProjectedArea[3]={};
   if(auto* PC=UGameplayStatics::GetPlayerController(&Owner,0)){
    FVector EyeWorld;FRotator Aim;PC->GetPlayerViewPoint(EyeWorld,Aim);int32 Width=0,Height=0;PC->GetViewportSize(Width,Height);
    const FVector Right=FRotationMatrix(Aim).GetUnitAxis(EAxis::Y),Up=FRotationMatrix(Aim).GetUnitAxis(EAxis::Z);
    for(unsigned V=0;V<P::Variants;++V){const auto* Mesh=Approved.Palette[V].Get();if(!Mesh)continue;
      const double Radius=Mesh->GetBounds().SphereRadius*Verdant::Zephyr::HanamiGround::IndividualPetalScale;
      for(const auto& Item:S.Pool.Slots[V])if(Item.Id){const auto World=Frame.TransformPosition(Native(Item.Position)*100.);const double M=FVector::Dist(World,EyeWorld)*.01;
       if(M<(S.LocalLOD?.5:2.)||M>8.)continue;const int32 Band=M<2.?0:M<4.?1:2;++Proximity[Band];if(M>=2.)++NearAir;
       FVector2D C,L,R,B,T;if(!PC->ProjectWorldLocationToScreen(World,C)||C.X<0.||C.Y<0.||C.X>=Width||C.Y>=Height)continue;
       if(!PC->ProjectWorldLocationToScreen(World-Right*Radius,L)||!PC->ProjectWorldLocationToScreen(World+Right*Radius,R)||!PC->ProjectWorldLocationToScreen(World-Up*Radius,B)||!PC->ProjectWorldLocationToScreen(World+Up*Radius,T))continue;
       const double Area=FMath::Abs(R.X-L.X)*FMath::Abs(T.Y-B.Y);++InFrame[Band];ProjectedArea[Band]+=Area;if(M>=2.){++Projected;UpperArea+=Area;}}
    }
   }
   if(S.LocalLOD){unsigned RootA=0,RootB=0,RootC=0;for(const auto& C:S.Crowns){if(C.Variant==0)++RootA;else if(C.Variant==YoshinoBC::B)++RootB;else if(C.Variant==YoshinoBC::C)++RootC;}
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_CROWN_AIR_LOD active=%u root_a=%u root_b=%u root_c=%u original_opportunities=%llu assigned_opportunities=%llu donated=%llu near_05_2=%u near_2_4=%u near_4_8=%u projected_05_2=%u projected_2_4=%u projected_4_8=%u area_05_2=%.6f area_2_4=%.6f area_4_8=%.6f botanical_scale=.48 camera_emitter=0 real_wind=1 actual_raster_visibility=0 release=0"),S.Pool.Count(),RootA,RootB,RootC,S.OpportunityTotal,S.AssignedTotal,S.DonatedTotal,Proximity[0],Proximity[1],Proximity[2],InFrame[0],InFrame[1],InFrame[2],ProjectedArea[0],ProjectedArea[1],ProjectedArea[2]);}
   UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_FULLER_AIR_PROJECTION active=%u near_2_to_8m=%u projected_centres=%u projected_bound_area_px2=%.6f exact_surface_queries=%llu exact_ceiling_queries=%llu conservative_retired=%llu actual_camera=1 camera_emitter=0 actual_raster_visibility=0 release=0"),S.Pool.Count(),NearAir,Projected,UpperArea,S.ExactSurfaceQueries,S.CeilingQueries,S.ConservativeRetire);
  }
  if(S.Fresh)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_CROWN_AIR_FRESH turns=%llu nearby_queries=%llu outer_queries=%llu nearby_needed=%u nearby_valid=%u nearby_started=%llu nearby_source_missing=%llu nearby_retired_stale=%llu max_queries_per_turn=%u source_size_unchanged=1 shared_actual_air=1 camera_emitter=0 release=0"),S.FreshTurns,S.FreshNearQueries,S.FreshOuterQueries,S.FreshNeededNear,S.FreshValidNear,S.FreshNearStarted,S.FreshNearMissing,S.FreshNearStale,P::FullAirQueriesPerTurn);
  if(S.Plume)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_CROWN_AIR_PLUME turns=%llu predicted_intercepts=%llu upstream_added_opportunities=%llu incoming_queries=%llu assigned=%llu original=%llu same_pool=1 source_size_unchanged=1 actual_air=1 predicted_priority_only=1 camera_emitter=0 actual_raster_pending=1 release=0"),
      S.PlumeTurns,S.PlumeIntercepts,S.PlumeUpwindAdded,S.PlumeIncomingQueries,S.PlumeAssigned,S.OpportunityTotal);
  if(S.Curtain)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_CROWN_AIR_CURTAIN lower_source=%llu other_source=%llu source_air_missing=%llu floor_reject=%llu pool_reject=%llu retired_range=%llu retired_floor=%llu retired_stale=%llu retired_age=%llu retired_other=%llu retired_age_sum_s=%.6f active=%u capacity=%u fixed_crown_envelope=1 camera_emitter=0 branch_release=0 ground_stock_mutation=0 botanical_scale=.48 release=0"),S.LowerSourceStarts,S.OtherSourceStarts,S.MissingSourceAir,S.SourceFloorReject,S.FullPoolReject,S.RetireRange,S.RetireFloor,S.RetireStale,S.RetireAge,S.RetireOther,S.RetireAgeSum,S.Pool.Count(),P::FullMaxAlive);
  UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DETACHED_AIR_STATUS actual_parent_crowns=%d active=%u emitted=%llu retired=%llu actual_air_queries=%llu canopy_available_queries=%llu peak_cpu_ms=%.6f visual_prior=1 world_fixed=1 actual_branch_release=0 ground_stock_mutation=0 optical=0"),S.Crowns.Num(),S.Pool.Count(),S.Emitted,S.Retired,S.AirQueries,S.CanopyQueries,S.PeakMs);
 }
 return true;
#else
 (void)Owner;(void)Surface;(void)Tiles;(void)Approved;(void)Walker;(void)Dt;(void)Now;(void)Sample;(void)SurfaceCeiling;return false;
#endif
}
}
