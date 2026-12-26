#include "StudioRiverSmallRockNativeWitness.h"
#include "StudioRiverShoreContactQuery.h"
#include "StudioRoute.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "PhysicsEngine/BodySetup.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "HAL/PlatformTime.h"
#include "StaticMeshResources.h"
namespace WildwoodStudio::RiverSuccession {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
namespace {
namespace S=BedrockTriangleSeat;
bool Scoped(AActor& Owner){
 FString Dir,Value;const auto* Args=FCommandLine::Get();
 if(!Owner.HasAuthority()||!Owner.GetWorld()||!WildwoodStudio::Visiting(Owner.GetWorld())||!WildwoodStudio::HanamiPreview02ArtOverhaul()||!FApp::IsUnattended()||
 !FParse::Param(Args,TEXT("StudioHanamiShoreSmall008Witness"))||FParse::Value(Args,TEXT("StudioHanamiShoreSmall008Witness="),Value)||!FParse::Value(Args,TEXT("UserDir="),Dir))return false;
 FPaths::NormalizeDirectoryName(Dir);
 return !FPaths::IsRelative(Dir)&&FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))&&FPaths::GetCleanFilename(Dir).Contains(TEXT("-Small008Witness-"),ESearchCase::CaseSensitive);
}
bool ReadSource(UStaticMesh& Mesh,S::Indexed& Out,S::Rim& Rim){
 if(Mesh.GetPathName()!=TEXT("/Game/Realistic_RiverRock/Meshs/Rocks/SM_smallRock_008.SM_smallRock_008")||Mesh.IsCompiling()||Mesh.GetNumTriangles(0)!=4616||!Mesh.GetRenderData()||!Mesh.GetRenderData()->HasValidNaniteData())return false;
 const auto* Desc=Mesh.GetMeshDescription(0);if(!Desc||Desc->Triangles().Num()!=4616||Desc->Vertices().Num()<=0)return false;
 const FStaticMeshConstAttributes Attr(*Desc);const auto P=Attr.GetVertexPositions();if(!P.IsValid())return false;
 TMap<int32,unsigned> Ids;FBox Bounds(ForceInit);
 for(const FVertexID V:Desc->Vertices().GetElementIDs()){const FVector Pt(P[V]);if(Pt.ContainsNaN())return false;Bounds+=Pt;Ids.Add(V.GetValue(),unsigned(Out.Points.size()));Out.Points.push_back({Pt.X*.01,Pt.Y*.01,Pt.Z*.01});}
 for(const FTriangleID T:Desc->Triangles().GetElementIDs()){const auto V=Desc->GetTriangleVertices(T);if(V.Num()!=3)return false;std::array<unsigned,3> Row{};for(int32 I=0;I<3;++I){const auto* J=Ids.Find(V[I].GetValue());if(!J)return false;Row[unsigned(I)]=*J;}Out.Triangles.push_back(Row);}
 Rim=S::Boundary(Out);const auto* Body=Mesh.GetBodySetup();
 return Rim.Valid&&Rim.Components==1&&Rim.Edges.size()==152u&&Body&&Body->AggGeom.GetElementCount()==4&&Body->GetCollisionTraceFlag()==CTF_UseDefault&&Bounds.IsValid&&Bounds.GetCenter().Equals(FVector(-14.14201355,-11.90654755,19.84296870),.02)&&Bounds.GetSize().Equals(FVector(150.11492920,138.07099915,46.77734995),.02);
}
template<class Fn> bool VisitExact(const AdaptiveMesh& M,const S::Box& B,const Fn& Visit){
 const double E=M.HalfExtent();if(B.X0< -E||B.Y0< -E||B.X1>=E||B.Y1>=E)return false;
 const int32 Width=int32(E*2.);const int32 X0=FMath::Max(0,int32(FMath::FloorToInt(B.X0+E))-1),X1=int32(FMath::FloorToInt(B.X1+E)),Y0=FMath::Max(0,int32(FMath::FloorToInt(B.Y0+E))-1),Y1=int32(FMath::FloorToInt(B.Y1+E));
 const auto& V=M.Vertices();const auto& Ind=M.Indices();const auto& Off=M.CellFaceOffsets();
 if(Off.size()!=std::size_t(Width)*std::size_t(Width)+1u)return false;
 for(int32 Y=Y0;Y<=Y1;++Y)for(int32 X=X0;X<=X1;++X){const auto K=std::size_t(Y)*std::size_t(Width)+std::size_t(X);const auto Begin=Off[K],End=Off[K+1];if(Begin>=End||End>Ind.size()||Begin%3u||End%3u)return false;
  for(std::size_t I=Begin;I<End;I+=3){S::Facet F;S::Triangle T;for(unsigned J=0;J<3;++J){const auto& Q=V[Ind[I+J]];T[J]={M.X(Q),M.Y(Q),Q.HeightM};F[J]={T[J],Q.WaterM,Q.DrainageM,Q.Channel};}
   const auto A=S::Bounds(T);if(A.X1<B.X0-1.e-10||A.X0>B.X1+1.e-10||A.Y1<B.Y0-1.e-10||A.Y0>B.Y1+1.e-10)continue;if(!Visit(F))return false;
  }
 }return true;
}
struct FDestroyWitnessActor {AActor* Actor=nullptr;UStaticMeshComponent* Probe=nullptr;~FDestroyWitnessActor(){if(Probe){Probe->SetCollisionEnabled(ECollisionEnabled::NoCollision);Probe->UnregisterComponent();}if(Actor)Actor->Destroy();}};
}
#endif
bool SelectSmall008CurrentTile(AActor& Owner,UStaticMesh& Asset,const AdaptiveMesh& Terrain,int32 TileX,int32 TileY,TFunctionRef<bool(const BedrockTriangleSeat::Pose&,const FTransform&,const FBox&,const BedrockTriangleSeat::Fit&)> Clear,BedrockTriangleSeat::Pose& OutPose){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 if(!Scoped(Owner))return false;S::Indexed Source;S::Rim Rim;if(!ReadSource(Asset,Source,Rim))return false;
 struct Candidate{double X,Y,Yaw,Rank;};std::vector<Candidate> Rows;constexpr double Pi=3.141592653589793;
 for(int32 J=1;J<16;J+=2)for(int32 I=1;I<16;I+=2){const double X=16.*TileX+I,Y=16.*TileY+J;const auto Q=Terrain.Query(X,Y);
  if(!Q.Valid||Q.Wet||Q.Channel||Q.DepthM>.001||Q.DrainageM<3.||Q.NZ<=.02||std::hypot(Q.NX,Q.NY)/Q.NZ>.25)continue;
  double Nearest=7.,Yaw=0.;for(double Radius:{1.5,3.,4.5,6.})for(unsigned K=0;K<8;++K){const double A=2.*Pi*double(K)/8.;const auto Wet=Terrain.Query(X+Radius*std::cos(A),Y+Radius*std::sin(A));if(Wet.Valid&&Wet.Wet&&Wet.DepthM>=.10&&Radius<Nearest){Nearest=Radius;Yaw=A+Pi*.5;}}
  if(Nearest<=6.)Rows.push_back({X,Y,Yaw,4.*(1.-Q.NZ)+Nearest*.035});
 }
 std::sort(Rows.begin(),Rows.end(),[](const auto& A,const auto& B){return A.Rank!=B.Rank?A.Rank<B.Rank:A.X!=B.X?A.X<B.X:A.Y<B.Y;});
 const auto Frame=Owner.GetActorTransform();if(!Frame.GetScale3D().Equals(FVector::OneVector,.000001))return false;
 const auto Visit=[&](const S::Box& B,const auto& F){return VisitExact(Terrain,B,F);};const FBox Bounds=Asset.GetBoundingBox();
 unsigned Tried=0,FitCount=0;for(const auto& R:Rows)for(double Extra:{0.,Pi*.5,Pi,Pi*1.5}){
  if(Tried>=24u)break;++Tried;const S::Pose Pose{R.X,R.Y,R.Yaw+Extra};
  const FTransform Local(FRotator(0.,FMath::RadiansToDegrees(Pose.Yaw),0.),FVector(Pose.X*100.,Pose.Y*100.,0.),FVector::OneVector);
  const auto PlanBounds=Bounds.TransformBy(Local).ExpandBy(FVector(35.,35.,0.));
  if(PlanBounds.Min.X<1600.*TileX||PlanBounds.Max.X>1600.*(TileX+1)||PlanBounds.Min.Y<1600.*TileY||PlanBounds.Max.Y>1600.*(TileY+1))continue;
  const auto Fit=S::Seat(Source,Rim,Pose,Visit);if(!Fit.Valid)continue;++FitCount;
  const FTransform Native=FTransform(Local.GetRotation(),FVector(Pose.X*100.,Pose.Y*100.,Fit.Z*100.),FVector::OneVector)*Frame;const FBox WorldBounds=Bounds.TransformBy(Native).ExpandBy(FVector(35.,35.,5.));
  if(!Clear(Pose,Native,WorldBounds,Fit))continue;OutPose=Pose;
  UE_LOG(LogTemp,Display,TEXT("STUDIO_SHORE_SMALL008_CURRENT_SEAT tile=%d,%d x_m=%.8f y_m=%.8f yaw=%.8f z_m=%.8f tries=%u fits=%u native_clear=1"),TileX,TileY,Pose.X,Pose.Y,Pose.Yaw,Fit.Z,Tried,FitCount);return true;
 }
 UE_LOG(LogTemp,Display,TEXT("STUDIO_SHORE_SMALL008_CURRENT_TILE tile=%d,%d candidates=%llu tries=%u physical_fits=%u actual_clear=0"),TileX,TileY,static_cast<uint64>(Rows.size()),Tried,FitCount);return false;
#else
 (void)Owner;(void)Asset;(void)Terrain;(void)TileX;(void)TileY;(void)Clear;(void)OutPose;return false;
#endif
}
bool WitnessSmall008Native(AActor& Owner,UPrimitiveComponent& Surface,UStaticMesh& Asset,const AdaptiveMesh& Terrain,const BedrockTriangleSeat::Pose& Seat,FSmall008ActualWitness& Out){
 Out={};
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 if(!Scoped(Owner)||!Surface.IsRegistered()||Surface.GetOwner()!=&Owner)return false;
 const auto Frame=Surface.GetComponentTransform();if(!Frame.GetScale3D().Equals(FVector::OneVector,.000001)||!Frame.Equals(Owner.GetActorTransform(),.001))return false;
 const auto StartTime=FPlatformTime::Seconds();S::Indexed Source;S::Rim Rim;
 if(!ReadSource(Asset,Source,Rim))return false;Out.SourceExact=true;
 const auto Visit=[&](const S::Box& B,const auto& F){return VisitExact(Terrain,B,F);};
 Out.Fit=S::Seat(Source,Rim,Seat,Visit);if(!Out.Fit.Valid)return false;
 FCollisionQueryParams GroundParams(SCENE_QUERY_STAT(StudioSmall008Ground),true);
 for(const auto& Edge:Rim.Edges)for(unsigned Id:Edge){const auto P=S::Transform(Source.Points[Id],Seat);const auto Q=Terrain.Query(P.X,P.Y);if(!Q.Valid||Q.Wet||Q.Channel||Q.DepthM>.001||Q.DrainageM<3.)return false;
  const FVector Expected=Frame.TransformPosition(FVector(P.X*100.,P.Y*100.,Q.HeightM*100.));FHitResult Hit;
  ShoreContactReadback Proof;if(!ExactShoreTerrainContact(Surface,Expected+FVector(0,0,50.),Expected-FVector(0,0,50.),GroundParams,Hit,Proof))return false;
  Out.MaxTerrainDeltaM=FMath::Max(Out.MaxTerrainDeltaM,FVector::Distance(Expected,Hit.ImpactPoint)*.01);++Out.NativeRimEndpoints;
 }
 Out.ActualTerrain=Out.NativeRimEndpoints==304u&&Out.MaxTerrainDeltaM<=.015;if(!Out.ActualTerrain)return false;
 auto* World=Owner.GetWorld();auto* Temp=World->SpawnActor<AActor>();if(!Temp)return false;FDestroyWitnessActor Lifetime{Temp,nullptr};Temp->SetActorHiddenInGame(true);
 auto* C=NewObject<UStaticMeshComponent>(Temp);if(!C)return false;Lifetime.Probe=C;Temp->SetRootComponent(C);Temp->AddInstanceComponent(C);
 C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(&Asset);C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);C->SetCollisionResponseToAllChannels(ECR_Block);
 const FTransform Pose=FTransform(FRotator(0.,FMath::RadiansToDegrees(Seat.Yaw),0.),FVector(Seat.X*100.,Seat.Y*100.,Out.Fit.Z*100.),FVector::OneVector)*Frame;
 C->SetWorldTransform(Pose);C->RegisterComponent();if(!C->IsRegistered()||!C->GetComponentTransform().Equals(Pose,.001)||C->GetCollisionEnabled()!=ECollisionEnabled::QueryOnly||C->CanEverAffectNavigation())return false;
 FCollisionQueryParams Simple(SCENE_QUERY_STAT(StudioSmall008Simple),false),Complex(SCENE_QUERY_STAT(StudioSmall008Complex),true);
 const auto B=Asset.GetBoundingBox();const auto Span=B.GetSize();constexpr int32 GridSide=19;
 struct Column{double X,Y,Top;};std::vector<Column> Exposed;
 for(int32 Row=0;Row<GridSide;++Row)for(int32 Col=0;Col<GridSide;++Col){
  const double X=(B.Min.X+(Col+.5)*Span.X/GridSide)*.01,Y=(B.Min.Y+(Row+.5)*Span.Y/GridSide)*.01;double Top=-1.e20;
  for(const auto& I:Source.Triangles){const auto A=Source.Points[I[0]],D=Source.Points[I[1]],E=Source.Points[I[2]];const double Den=S::Cross(S::Sub(D,A),S::Sub(E,A));if(std::abs(Den)<1.e-12)continue;
   const S::P Q{X,Y,0.};const double U=S::Cross(S::Sub(Q,A),S::Sub(E,A))/Den,V=S::Cross(S::Sub(D,A),S::Sub(Q,A))/Den;if(U< -1.e-9||V< -1.e-9||U+V>1.+1.e-9)continue;Top=std::max(Top,A.Z+U*(D.Z-A.Z)+V*(E.Z-A.Z));}
  const FVector Begin=Pose.TransformPosition(FVector(X*100.,Y*100.,B.Max.Z+200.)),End=Pose.TransformPosition(FVector(X*100.,Y*100.,B.Min.Z-200.));FHitResult Hs,Hc;
  const bool SH=C->LineTraceComponent(Hs,Begin,End,Simple)&&Hs.GetComponent()==C,CH=C->LineTraceComponent(Hc,Begin,End,Complex)&&Hc.GetComponent()==C;
  if(Top< -1.e19){Out.SimpleEmpty+=unsigned(SH);Out.ComplexEmpty+=unsigned(CH);continue;}++Out.SourceSurface;
  if(SH){++Out.SimpleSurface;const double D=FMath::Abs(Pose.InverseTransformPosition(Hs.ImpactPoint).Z*.01-Top);Out.MaxSimpleDeltaM=FMath::Max(Out.MaxSimpleDeltaM,D);Out.NearSimple+=unsigned(D<=.08);}
  if(CH){++Out.ComplexSurface;const double D=FMath::Abs(Pose.InverseTransformPosition(Hc.ImpactPoint).Z*.01-Top);Out.MaxComplexDeltaM=FMath::Max(Out.MaxComplexDeltaM,D);Out.NearComplex+=unsigned(D<=.02);}
  const auto Q=S::Transform({X,Y,Top},Seat);const auto G=Terrain.Query(Q.X,Q.Y);if(G.Valid&&Top+Out.Fit.Z-G.HeightM>=.10)Exposed.push_back({X,Y,Top});
 }
 Out.AuthoredSimpleAgrees=Out.SourceSurface>0&&Out.SimpleSurface==Out.SourceSurface&&Out.NearSimple==Out.SourceSurface&&Out.SimpleEmpty==0&&Out.ComplexSurface==Out.SourceSurface&&Out.NearComplex==Out.SourceSurface&&Out.ComplexEmpty==0;
 UE_LOG(LogTemp,Display,TEXT("STUDIO_SHORE_SMALL008_HULL simple_surface=%u complex_surface=%u source=%u simple_empty=%u complex_empty=%u max_simple_m=%.8f max_complex_m=%.8f agreement=%d release=0"),Out.SimpleSurface,Out.ComplexSurface,Out.SourceSurface,Out.SimpleEmpty,Out.ComplexEmpty,Out.MaxSimpleDeltaM,Out.MaxComplexDeltaM,int32(Out.AuthoredSimpleAgrees));
 if(!Out.AuthoredSimpleAgrees)return false;TArray<double> Times;
 for(const auto& E:Exposed){const FVector Top=Pose.TransformPosition(FVector(E.X*100.,E.Y*100.,E.Top*100.));const FVector Begin=Top+FVector(0,0,250.),End=Top-FVector(0,0,5.);FHitResult Hit;
  const double T0=FPlatformTime::Seconds();const bool Rock=World->LineTraceSingleByChannel(Hit,Begin,End,ECC_Visibility,Simple)&&Hit.GetComponent()==C;Times.Add(1000.*(FPlatformTime::Seconds()-T0));if(!Rock)return false;
  Out.MaxWorldDeltaM=FMath::Max(Out.MaxWorldDeltaM,FMath::Abs(Hit.ImpactPoint.Z-Top.Z)*.01);++Out.WorldSurface;
  if(Out.PawnSweeps<12){const double T1=FPlatformTime::Seconds();FHitResult Pawn;const bool Bump=World->SweepSingleByChannel(Pawn,Begin+FVector(0,0,100.),End+FVector(0,0,40.),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(42.f,96.f),Simple)&&Pawn.GetComponent()==C;Times.Add(1000.*(FPlatformTime::Seconds()-T1));if(!Bump)return false;++Out.PawnSweeps;}
 }
 Times.Sort();Out.QueryP95Ms=Times.IsEmpty()?1.e20:Times[FMath::Clamp(int32(FMath::CeilToInt(.95*Times.Num()))-1,0,Times.Num()-1)];
 Out.ActualWorldQuery=Out.WorldSurface>=24u&&Out.PawnSweeps==12u&&Out.MaxWorldDeltaM<=.08;Out.WitnessMs=1000.*(FPlatformTime::Seconds()-StartTime);Out.PhysicalQueryPass=Out.ActualWorldQuery&&Out.QueryP95Ms>0.&&Out.QueryP95Ms<=.50;
 UE_LOG(LogTemp,Display,TEXT("STUDIO_SHORE_SMALL008_ACTUAL_CONTACT rim=%u terrain_m=%.8f crest_m=%.8f world=%u capsule=%u world_delta_m=%.8f query_p95_ms=%.6f diagnostic_ms=%.6f pass=%d no_optical=1 release=0"),Out.NativeRimEndpoints,Out.MaxTerrainDeltaM,Out.Fit.Crest,Out.WorldSurface,Out.PawnSweeps,Out.MaxWorldDeltaM,Out.QueryP95Ms,Out.WitnessMs,int32(Out.PhysicalQueryPass));
 return Out.PhysicalQueryPass;
#else
 (void)Owner;(void)Surface;(void)Asset;(void)Terrain;(void)Seat;return false;
#endif
}
}
