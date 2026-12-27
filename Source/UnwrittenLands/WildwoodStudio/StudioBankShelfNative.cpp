#include "StudioBankShelfNative.h"
#include "StudioAdaptiveMesh.h"
#include "StudioRiverSedimentFragments.h"
#include "StudioRiverShoreContactQuery.h"
#include "Async/Async.h"
#include "Components/StaticMeshComponent.h"
#include "PhysicsEngine/BodySetup.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "StaticMeshResources.h"
#include "MeshDescription.h"
#include "Math/RotationMatrix.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "HAL/PlatformTime.h"
#if WITH_EDITOR
#include "StaticMeshCompiler.h"
#endif
#if __has_include("StudioS07BankShelfPrivate.h")
#include "StudioS07BankShelfPrivate.h"
#else
namespace WildwoodStudio::RiverSuccession::BankShelfApproval {
inline constexpr bool Approved=false;inline constexpr const TCHAR* TerrainSHA1=TEXT("");
inline constexpr const TCHAR* GeometrySHA1=TEXT("");inline constexpr const TCHAR* Object=TEXT("");
inline constexpr const TCHAR* Paths[8]={};inline constexpr const TCHAR* SHA1[8]={};
inline constexpr uint64 Seed=0,SeatId=0;inline constexpr unsigned Vertices=0,Indices=0,Triangles=0;
inline constexpr double Pivot[3]={},AxisX[3]={},AxisY[3]={},AxisZ[3]={},Box[4]={};
}
#endif
namespace WildwoodStudio::RiverSuccession {
namespace B=BedrockTriangleSeat;
namespace {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
bool FileExact(const FString& Path,const TCHAR* Expected){
 if(!Expected||FCString::Strlen(Expected)!=40)return false;TArray<uint8> Bytes;
 if(!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.IsEmpty())return false;
 uint8 Hash[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Hash);return BytesToHex(Hash,20).Equals(Expected,ESearchCase::IgnoreCase);
}
FVector V(const B::P& P){return FVector(P.X,P.Y,P.Z);}
FVector V(const double(&P)[3]){return FVector(P[0],P[1],P[2]);}
FVector LocalM(const FTransform& T,const B::P& P){return T.TransformPosition(V(P)*100.)*.01;}
bool TerrainExact(const AdaptiveMesh& T,const FString& Expected){
 FSHA1 H;for(const auto& P:T.Vertices()){const std::array<double,3> A{{T.X(P)*100.,T.Y(P)*100.,double(P.HeightM)*100.}};H.Update(reinterpret_cast<const uint8*>(A.data()),uint32(sizeof(A)));}
 for(const auto I:T.Indices()){const int32 Index=int32(I);H.Update(reinterpret_cast<const uint8*>(&Index),sizeof(Index));}H.Final();uint8 Digest[20];H.GetHash(Digest);return BytesToHex(Digest,20).Equals(Expected,ESearchCase::IgnoreCase);
}
double SourceTop(double X,double Y,const TArray<FVector>& P,const B::Indexed& G){
 double Top=-1.e20;
 for(const auto& I:G.Triangles){const auto A=P[int32(I[0])],C=P[int32(I[1])],D=P[int32(I[2])];
  if(X<FMath::Min3(A.X,C.X,D.X)-1.e-9||X>FMath::Max3(A.X,C.X,D.X)+1.e-9||Y<FMath::Min3(A.Y,C.Y,D.Y)-1.e-9||Y>FMath::Max3(A.Y,C.Y,D.Y)+1.e-9)continue;
  const double Ux=C.X-A.X,Uy=C.Y-A.Y,Vx=D.X-A.X,Vy=D.Y-A.Y,Den=Ux*Vy-Uy*Vx;if(FMath::Abs(Den)<1.e-12)continue;
  const double U=((X-A.X)*Vy-(Y-A.Y)*Vx)/Den,W=(Ux*(Y-A.Y)-Uy*(X-A.X))/Den;
  if(U>=-1.e-9&&W>=-1.e-9&&U+W<=1.+1.e-9)Top=FMath::Max(Top,A.Z+U*(C.Z-A.Z)+W*(D.Z-A.Z));
 }
 return Top;
}
bool Dry(const AdaptiveQuery& Q){return Q.Valid&&!Q.Channel&&!Q.Wet&&Q.DepthM<=.001&&Q.DrainageM>=3.;}
bool SurfacePoint(const B::Indexed& G,const FVector& P){
 for(const auto& I:G.Triangles){const FVector A=V(G.Points[I[0]])*100.,C=V(G.Points[I[1]])*100.,D=V(G.Points[I[2]])*100.;const FBox Bounds=FBox(ForceInit)+A+C+D;
  if(!Bounds.ExpandBy(.2).IsInsideOrOn(P))continue;
  if(FVector::DistSquared(FMath::ClosestPointOnTriangleToPoint(P,A,C,D),P)<=.2*.2)return true;}
 return false;
}
#endif
}
bool FStudioBankShelfNative::Begin(AActor& Owner,const FString& Dir,bool TypedAdmitted){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 namespace A=BankShelfApproval;
 if(!TypedAdmitted||!FApp::IsUnattended()||!Owner.HasAuthority()||!A::Approved||A::SeatId==0||A::Seed==0||A::Triangles!=9727u||
    A::Vertices!=834603u||A::Indices!=5001468u||!FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests")))return false;
 const FVector AX=V(A::AxisX),AY=V(A::AxisY),AZ=V(A::AxisZ),Pivot=V(A::Pivot);
 if(AX.ContainsNaN()||AY.ContainsNaN()||AZ.ContainsNaN()||Pivot.ContainsNaN()||
    FMath::Abs(AX.SizeSquared()-1.)>1.e-9||FMath::Abs(AY.SizeSquared()-1.)>1.e-9||FMath::Abs(AZ.SizeSquared()-1.)>1.e-9||
    FMath::Abs(FVector::DotProduct(AX,AY))>1.e-9||!FVector::CrossProduct(AX,AY).Equals(AZ,1.e-9))return false;
 LocalPose=FTransform(FRotationMatrix::MakeFromXY(AX,AY).ToQuat(),Pivot*100.,FVector::OneVector);
 if(!LocalPose.TransformVector(FVector(1,0,0)).Equals(AX,1.e-9)||!LocalPose.TransformVector(FVector(0,1,0)).Equals(AY,1.e-9)||!LocalPose.TransformVector(FVector(0,0,1)).Equals(AZ,1.e-9))return false;
 for(int32 I=0;I<8;++I){if(!A::Paths[I]||!A::SHA1[I])return false;const FString P=A::Paths[I];
  if(!P.StartsWith(TEXT("Content/"))||P.Contains(TEXT(".."))||P.Contains(TEXT("\\"))||!P.EndsWith(TEXT(".uasset"))||!FileExact(FPaths::ProjectDir()/P,A::SHA1[I]))return false;}
 const FString GeometryPath=Dir/TEXT("StudioS07ShelfGeometry.bin");if(!FileExact(GeometryPath,A::GeometrySHA1))return false;
 TArray<uint8> D;if(!FFileHelper::LoadFileToArray(D,*GeometryPath)||D.Num()<12||FMemory::Memcmp(D.GetData(),"RRS1",4)!=0)return false;
 uint32 NV=0,NT=0;FMemory::Memcpy(&NV,D.GetData()+4,4);FMemory::Memcpy(&NT,D.GetData()+8,4);
 if(NV!=4931u||NT!=A::Triangles||D.Num()!=int32(12u+NV*24u+NT*12u))return false;
 Geometry.Points.resize(NV);Geometry.Triangles.resize(NT);int32 Offset=12;
 for(auto& P:Geometry.Points){for(double* N:{&P.X,&P.Y,&P.Z}){FMemory::Memcpy(N,D.GetData()+Offset,8);Offset+=8;}if(!B::Finite(P))return false;}
 for(auto& I:Geometry.Triangles)for(auto& K:I){FMemory::Memcpy(&K,D.GetData()+Offset,4);Offset+=4;if(K>=NV)return false;}
 Rim=B::Boundary(Geometry);if(!Rim.Valid||Rim.Edges.size()!=141u)return false;
 UStaticMesh* Asset=LoadObject<UStaticMesh>(nullptr,A::Object);if(!Asset||Asset->GetPathName()!=A::Object)return false;
 if(Asset->IsCompiling()){TArray<UStaticMesh*> Pending={Asset};FStaticMeshCompilingManager::Get().FinishCompilation(Pending);}
 const auto* Desc=Asset->GetMeshDescription(0);const auto* Body=Asset->GetBodySetup();
 if(Asset->IsCompiling()||!Desc||Desc->Triangles().Num()!=int32(NT)||Asset->GetNumTriangles(0)!=int32(NT)||
    !Body||Body->GetCollisionTraceFlag()!=CTF_UseComplexAsSimple||Body->AggGeom.GetElementCount()!=0||
    !Asset->GetRenderData()||!Asset->GetRenderData()->HasValidNaniteData())return false;
 Mesh.Reset(Asset);Enabled=true;
 UE_LOG(LogTemp,Display,TEXT("STUDIO_S07_SHELF_ADMIT id=%016llx source_triangles=%u native_complex=1 source_receipt=1 actual_world=0 release=0"),A::SeatId,A::Triangles);return true;
#else
 (void)Owner;(void)Dir;(void)TypedAdmitted;return false;
#endif
}
void FStudioBankShelfNative::InvalidateHalo(FIntPoint Key){const auto P=LocalPose.GetLocation()*.01;const FIntPoint Own(int32(FMath::FloorToInt(P.X/16.)),int32(FMath::FloorToInt(P.Y/16.)));if(Registered&&FMath::Max(FMath::Abs(Key.X-Own.X),FMath::Abs(Key.Y-Own.Y))<=1)NeedsClearance=true;}
void FStudioBankShelfNative::Remove(AActor& Owner){if(auto* C=Component.Get()){Owner.RemoveInstanceComponent(C);C->DestroyComponent();}Component.Reset();Registered=false;}
bool FStudioBankShelfNative::Hold(AActor& Owner,const TCHAR* Reason){Remove(Owner);Held=true;UE_LOG(LogTemp,Error,TEXT("STUDIO_S07_SHELF_HOLD id=%016llx reason=%s checks=%d release=0"),BankShelfApproval::SeatId,Reason,ContactIndex);return true;}
bool FStudioBankShelfNative::BlocksEnvelope(const FBox& WorldBounds,const FTransform& Frame)const{
 if(!Reserved()||!Mesh.IsValid())return false;
 const auto P=LocalPose*Frame;const FBox B0=Mesh->GetBoundingBox().TransformBy(P).ExpandBy(FVector(70.,70.,5.));
 return B0.Intersect(WorldBounds);
}
bool FStudioBankShelfNative::Advance(AActor& Owner,UPrimitiveComponent& Surface,const AdaptiveMesh& Terrain,uint64 Seed,const FVector2D& Walker,
    TFunctionRef<int32(const FBox&,const FTransform&,const FBox&)> ClearActual){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 namespace A=BankShelfApproval;
 if(!Enabled||Held||LastFrame==GFrameCounter)return false;LastFrame=GFrameCounter;
 if(Seed!=A::Seed||Terrain.Vertices().size()!=A::Vertices||Terrain.Indices().size()!=A::Indices||!Mesh.IsValid())return Hold(Owner,TEXT("exact_seed_geometry_counts"));
 const auto Frame=Surface.GetComponentTransform();if(!Frame.GetScale3D().Equals(FVector::OneVector,1.e-9))return Hold(Owner,TEXT("native_terrain_frame"));
 const auto Pose=LocalPose*Frame;
 if(Registered){
  if(!Component.IsValid()||!Component->IsRegistered()||!Component->GetComponentTransform().Equals(Pose,.001))return Hold(Owner,TEXT("registered_pose_changed"));
  const auto Envelope=Work.Bounds.TransformBy(Frame).ExpandBy(FVector(70.,70.,5.));
  if(NeedsClearance&&FVector2D::Distance(Walker,FVector2D(LocalPose.GetLocation().X*.01,LocalPose.GetLocation().Y*.01))<=40.){const int32 Status=ClearActual(Envelope,Pose,Mesh->GetBoundingBox());if(Status<0)return Hold(Owner,TEXT("reentry_root_prop_clearance"));if(Status>0)NeedsClearance=false;}
  // Existing actual gameplay/coverage camera only. Never move it or
  // fabricate a raster: record real view projection and blocking source ray.
  if(!ViewWitness&&GFrameCounter%15u==0u&&Surface.GetWorld()){
   if(auto* PC=Surface.GetWorld()->GetFirstPlayerController();PC&&PC->PlayerCameraManager){
    const auto Camera=PC->PlayerCameraManager->GetCameraLocation();const auto Direction=PC->PlayerCameraManager->GetCameraRotation().Vector();
    int32 Width=0,Height=0;PC->GetViewportSize(Width,Height);
    for(const auto& Local:Work.Top){const auto Target=Frame.TransformPosition(Local*100.);const auto D=Target-Camera;FVector2D Screen;
     if(D.Size()>6500.||FVector::DotProduct(Direction,D.GetSafeNormal())<.25||Width<=0||Height<=0||
        !PC->ProjectWorldLocationToScreen(Target,Screen,false)||Screen.X<0.||Screen.X>=Width||Screen.Y<0.||Screen.Y>=Height)continue;
     FHitResult H;FCollisionQueryParams Q(SCENE_QUERY_STAT(S07ActualView),true);if(!Surface.GetWorld()->LineTraceSingleByChannel(H,Camera,Target+D.GetSafeNormal()*5.,ECC_Visibility,Q)||!H.bBlockingHit||H.GetComponent()!=Component.Get())continue;
     ViewWitness=true;UE_LOG(LogTemp,Display,TEXT("STUDIO_S07_SHELF_VIEW id=%016llx frame=%llu camera_cm=%s source_hit_cm=%s pixel=%.3f,%.3f viewport=%d,%d distance_m=%.6f actual_occlusion_clear=1 raster_pending=1 release=0"),A::SeatId,GFrameCounter,*Camera.ToString(),*H.ImpactPoint.ToString(),Screen.X,Screen.Y,Width,Height,D.Size()*.01);break;}
   }
  }
  return false; // stable one source persists through near tile streaming
 }
 if(!Prepared){
  if(!Planning){Planning=true;const auto G=Geometry;const auto Edges=Rim.Edges;const auto T=LocalPose;const auto* Field=&Terrain;const FString Expected=A::TerrainSHA1;
   Future=Async(EAsyncExecution::ThreadPool,[G,Edges,T,Field,Expected](){
    FWork R;if(!TerrainExact(*Field,Expected))return R;TArray<FVector> Points;Points.Reserve(int32(G.Points.size()));
    for(const auto& P:G.Points){const auto X=LocalM(T,P);Points.Add(X);R.Bounds+=X*100.;}
    if(!R.Bounds.IsValid||FMath::Abs(R.Bounds.Min.X*.01-A::Box[0])>1.e-7||FMath::Abs(R.Bounds.Min.Y*.01-A::Box[1])>1.e-7||FMath::Abs(R.Bounds.Max.X*.01-A::Box[2])>1.e-7||FMath::Abs(R.Bounds.Max.Y*.01-A::Box[3])>1.e-7)return R;
    for(const auto& E:Edges){const auto S=Points[int32(E[0])],D=Points[int32(E[1])];
     if(!SedimentFragments::VisitTerrainEdge(*Field,{S.X,S.Y,S.Z},{D.X,D.Y,D.Z},[&](double X,double Y,double Z){
      const auto Q=Field->Query(X,Y);const double Burial=Q.HeightM-Z;
      if(!Dry(Q)||!FMath::IsFinite(Burial)||Burial<.02-1.e-7||Burial>.35+1.e-7||R.Rim.Num()>=4096)return false;
      R.Rim.Add(FVector(X,Y,Z));return true;}))return R;}
    if(R.Rim.Num()<int32(Edges.size()*3u))return R;
    TArray<FVector> Candidates;
    for(int32 Y=0;Y<19;++Y)for(int32 X=0;X<19;++X){
     const double PX=FMath::Lerp(R.Bounds.Min.X,R.Bounds.Max.X,(double(X)+.5)/19.)*.01,PY=FMath::Lerp(R.Bounds.Min.Y,R.Bounds.Max.Y,(double(Y)+.5)/19.)*.01;
     const double Z=SourceTop(PX,PY,Points,G);const auto Q=Field->Query(PX,PY);if(Dry(Q)&&Z-Q.HeightM>=.25)Candidates.Add(FVector(PX,PY,Z));}
    Candidates.Sort([](const FVector& P,const FVector& Q){return P.Z!=Q.Z?P.Z>Q.Z:(P.X!=Q.X?P.X<Q.X:P.Y<Q.Y);});
    for(const auto& P:Candidates){if(!R.Top.ContainsByPredicate([&](const FVector& Q){return FVector2D::Distance(FVector2D(P.X,P.Y),FVector2D(Q.X,Q.Y))<.45;}))R.Top.Add(P);if(R.Top.Num()==6)break;}
    if(R.Top.Num()!=6)return R;
    R.Negative=FVector(R.Bounds.Max.X*.01+1.,R.Bounds.Max.Y*.01+1.,R.Bounds.Max.Z*.01);R.Valid=true;return R;
   });return false;}
  if(!Future.IsReady())return false;Work=Future.Get();Planning=false;if(!Work.Valid)return Hold(Owner,TEXT("actual_geometry_or_source_support_probes"));Prepared=true;
  UE_LOG(LogTemp,Display,TEXT("STUDIO_S07_SHELF_GEOMETRY id=%016llx exact_sha=1 rim_points=%d exposed_probes=%d"),A::SeatId,Work.Rim.Num(),Work.Top.Num());
 }
 if(FVector2D::Distance(Walker,FVector2D(LocalPose.GetLocation().X*.01,LocalPose.GetLocation().Y*.01))>40.)return false;
 const FBox Envelope=Work.Bounds.TransformBy(Frame).ExpandBy(FVector(70.,70.,5.));
 const auto Clear=ClearActual(Envelope,Pose,Mesh->GetBoundingBox());if(Clear==0)return false;if(Clear<0)return Hold(Owner,TEXT("actual_root_prop_clearance"));
 UWorld* World=Surface.GetWorld();if(!World||!Surface.IsRegistered()||!Surface.IsPhysicsStateCreated())return Hold(Owner,TEXT("actual_surface"));
 // Native terrain component AND world blocking contact at each true source
 // rim interval; no support ray substitutes the already exact all-face fit.
 if(ContactIndex<Work.Rim.Num()){
  const int32 End=FMath::Min(ContactIndex+8,Work.Rim.Num());
  FCollisionQueryParams Params(SCENE_QUERY_STAT(S07Terrain),true);
  for(;ContactIndex<End;++ContactIndex){const auto P=Work.Rim[ContactIndex];const auto Q=Terrain.Query(P.X,P.Y);if(!Dry(Q))return Hold(Owner,TEXT("rim_wet"));
   const FVector Ground=Frame.TransformPosition(FVector(P.X,P.Y,Q.HeightM)*100.);FHitResult Hit;ShoreContactReadback Proof;
   if(!ExactShoreTerrainContact(Surface,Ground+Frame.TransformVector(FVector(0,0,100.)),Ground-Frame.TransformVector(FVector(0,0,100.)),Params,Hit,Proof))return Hold(Owner,TEXT("rim_component_world_contact"));
   const double Error=FVector::Dist(Hit.ImpactPoint,Ground);const FVector HitLocal=Frame.InverseTransformPosition(Hit.ImpactPoint)*.01;const double Burial=HitLocal.Z-P.Z;
   MaxContactError=FMath::Max(MaxContactError,Error);MinBurial=FMath::Min(MinBurial,Burial);MaxBurial=FMath::Max(MaxBurial,Burial);
   if(Error>.2||Proof.DeltaCm>.2||Burial<.02-1.e-6||Burial>.350001)return Hold(Owner,TEXT("actual_rim_support_delta"));
  }return true;
 }
 // Independently test world blocking volume before creating any visible
 // or colliding component. Ignore only the exact already-proven terrain.
 FCollisionQueryParams Overlap(SCENE_QUERY_STAT(S07Occupancy),false);Overlap.AddIgnoredComponent(&Surface);
 if(World->OverlapBlockingTestByChannel(Envelope.GetCenter(),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeBox(Envelope.GetExtent()),Overlap))return Hold(Owner,TEXT("world_pawn_volume_clearance"));
 const double RegisterStart=FPlatformTime::Seconds();
 auto* C=NewObject<UStaticMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);if(!C)return Hold(Owner,TEXT("component_create"));
 Owner.AddInstanceComponent(C);Component=C;C->SetMobility(EComponentMobility::Static);C->SetStaticMesh(Mesh.Get());C->SetCollisionProfileName(TEXT("BlockAll"));C->SetCollisionObjectType(ECC_WorldStatic);C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);C->SetWorldTransform(Pose);C->RegisterComponent();
 const double RegisterMs=(FPlatformTime::Seconds()-RegisterStart)*1000.;
 if(!C->IsRegistered()||!C->IsPhysicsStateCreated()||C->GetStaticMesh()!=Mesh.Get()||!C->GetComponentTransform().Equals(Pose,.001)||C->GetCollisionEnabled()!=ECollisionEnabled::QueryOnly||C->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block||C->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block||C->GetGenerateOverlapEvents()||C->CanEverAffectNavigation())return Hold(Owner,TEXT("native_component_identity_collision"));
 TArray<double> Times;double MaxLine=0.,MaxCaps=0.;
 for(int32 K=0;K<7;++K){
  const bool Positive=K<Work.Top.Num();const FVector P=Positive?Work.Top[K]:Work.Negative;const FVector Expected=Frame.TransformPosition(P*100.);
  const FVector Up=Frame.TransformVector(FVector(0,0,1)),Start=Expected+Up*250.,Stop=Expected-Up*25.;
  FVector LastImpact=FVector::ZeroVector,LastLocation=FVector::ZeroVector;
  for(bool Complex:{false,true}){
   FCollisionQueryParams Params(SCENE_QUERY_STAT(S07ShelfNative),Complex);FHitResult Direct,Blocking,Capsule;double Begin=FPlatformTime::Seconds();
   const bool DirectHit=C->LineTraceComponent(Direct,Start,Stop,Params);Times.Add((FPlatformTime::Seconds()-Begin)*1000.);Begin=FPlatformTime::Seconds();
   const bool WorldHit=World->LineTraceSingleByChannel(Blocking,Start,Stop,ECC_Visibility,Params);Times.Add((FPlatformTime::Seconds()-Begin)*1000.);Begin=FPlatformTime::Seconds();
   const bool CapsuleHit=World->SweepSingleByChannel(Capsule,Start,Expected,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(42.,96.),Params);Times.Add((FPlatformTime::Seconds()-Begin)*1000.);
   if(!Positive){if(DirectHit||(WorldHit&&Blocking.GetComponent()==C)||(CapsuleHit&&Capsule.GetComponent()==C))return Hold(Owner,TEXT("native_empty_source_path"));continue;}
   if(!DirectHit||Direct.GetComponent()!=C||Direct.bStartPenetrating||!WorldHit||!Blocking.bBlockingHit||Blocking.GetComponent()!=C||Blocking.bStartPenetrating||
      !CapsuleHit||!Capsule.bBlockingHit||Capsule.GetComponent()!=C||Capsule.bStartPenetrating)return Hold(Owner,TEXT("native_blocking_source_or_pawn"));
   MaxLine=FMath::Max(MaxLine,FMath::Max(FVector::Dist(Direct.ImpactPoint,Expected),FVector::Dist(Blocking.ImpactPoint,Expected)));
   if(MaxLine>.2||!SurfacePoint(Geometry,Pose.InverseTransformPosition(Capsule.ImpactPoint)))return Hold(Owner,TEXT("native_source_surface_agreement"));
   if(Complex){MaxCaps=FMath::Max(MaxCaps,FMath::Max(FVector::Dist(LastImpact,Capsule.ImpactPoint),FVector::Dist(LastLocation,Capsule.Location)));if(MaxCaps>.2)return Hold(Owner,TEXT("native_pawn_capsule_parity"));}
   else{LastImpact=Capsule.ImpactPoint;LastLocation=Capsule.Location;}
  }
 }
 Times.Sort();const double Query95=Times[FMath::Clamp(FMath::CeilToInt(.95*Times.Num())-1,0,Times.Num()-1)];
 // Keep strict independently measured registration/query gates. No unstable
 // provisional collider persists if native proof fails before next render.
 if(!FMath::IsFinite(RegisterMs+Query95)||RegisterMs<=0.||Query95<=0.||RegisterMs>4.||Query95>.50)return Hold(Owner,TEXT("physical_registration_or_query_budget"));
 Registered=true;ActualPose=Pose;
 UE_LOG(LogTemp,Display,TEXT("STUDIO_S07_SHELF_REGISTER id=%016llx source_triangles=%u local_pivot_cm=%s native_scale=1 actual_rim=%d min_burial_m=%.9f max_burial_m=%.9f terrain_error_cm=%.9f source_line_error_cm=%.9f pawn_capsule_delta_cm=%.9f actual_positive=6 actual_negative=1 registration_ms=%.6f native_query_p95_ms=%.6f rooted_prop_clearance=1 source_world_blocking=1 pawn_blocking=1 nav=0 wet_unchanged=1 optical=0 release=0"),A::SeatId,A::Triangles,*LocalPose.GetLocation().ToString(),ContactIndex,MinBurial,MaxBurial,MaxContactError,MaxLine,MaxCaps,RegisterMs,Query95);
 return true;
#else
 (void)Owner;(void)Surface;(void)Terrain;(void)Seed;(void)Walker;(void)ClearActual;return false;
#endif
}
void FStudioBankShelfNative::End(AActor& Owner){if(Enabled)UE_LOG(LogTemp,Display,TEXT("STUDIO_S07_SHELF_END registered=%d actual_view=%d held=%d persisted=0 release=0"),int32(Registered),int32(ViewWitness),int32(Held));if(Planning){Future.Wait();Planning=false;}Remove(Owner);Enabled=false;Held=false;Prepared=false;NeedsClearance=false;ViewWitness=false;Mesh.Reset();Geometry={};Rim={};Work={};ContactIndex=0;LastFrame=MAX_uint64;MaxContactError=0.;MinBurial=1.e9;MaxBurial=0.;}
}
