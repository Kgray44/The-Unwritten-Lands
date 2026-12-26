#include "RiverRockOpticalMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "StaticMeshResources.h"
#include "PrimitiveSceneProxy.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "PhysicsEngine/BodySetup.h"
#include "ProceduralMeshComponent.h"
#include "StaticMeshAttributes.h"
#include "MeshDescription.h"
#include "Materials/MaterialInterface.h"
#include "AssetCompilingManager.h"
#include "ShaderCompiler.h"
#include "RenderingThread.h"
#include "Rendering/NaniteResources.h"
#include "Rendering/NaniteStreamingManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "UnrealClient.h"
#include "Modules/ModuleManager.h"
#include "StudioRiverNativeForms.h"
#include "StudioRiverOpenGravel.h"
#include "HAL/IConsoleManager.h"
#include "Math/RotationMatrix.h"
#include <array>
#include "StudioAdaptiveField.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,RiverRockOptical,"RiverRockOptical");
namespace {
namespace R=WildwoodStudio::RiverSuccession;
using WildwoodStudio::AdaptiveMesh;
constexpr int32 Side=19,Width=1920,Height=1080;
struct FSource {const TCHAR* Name;R::Form Form;};
constexpr FSource Sources[]={
 {TEXT("SM_gravel_001"),R::Form::GravelSheet},{TEXT("SM_gravel_002"),R::Form::GravelSheet},{TEXT("SM_gravel_003"),R::Form::GravelSheet},{TEXT("SM_gravel_004"),R::Form::GravelSheet},
 {TEXT("SM_smallRock_001"),R::Form::LowStoneAggregate},{TEXT("SM_smallRock_002"),R::Form::LowStoneAggregate},{TEXT("SM_smallRock_004"),R::Form::LowStoneAggregate},{TEXT("SM_smallRock_008"),R::Form::LowStoneAggregate},
 {TEXT("SM_midRock_008"),R::Form::ReliefStoneAggregate},{TEXT("SM_midRock_007"),R::Form::ReliefStoneAggregate},{TEXT("SM_largeRock_001"),R::Form::MajorLandform}};
constexpr int32 RiverRockSpecimenCount=UE_ARRAY_COUNT(Sources);
struct FStudy {WildwoodStudio::TerrainField Field;AdaptiveMesh Mesh;WildwoodStudio::AdaptivePlan Plan;bool bReady=false;};
FStudy& Study(){static FStudy Value;return Value;}
struct FColumn {double Low=1.e30,High=-1.e30;int32 Hits=0;};
struct FReadback {std::vector<R::OccupiedColumn> Columns,AllHits;int32 SourceTriangles=0,ProjectedTriangles=0,EmptyColumns=0,ThinColumns=0;FBox SourceBounds=FBox(ForceInit);};
bool ReadGeometry(UStaticMesh& Asset,FReadback& Out){
 const FMeshDescription* Desc=Asset.GetMeshDescription(0);
 if(!Desc||Desc->Triangles().Num()<=0||Desc->Vertices().Num()<=0)return false;
 const FStaticMeshConstAttributes Attr(*Desc);const auto P=Attr.GetVertexPositions();if(!P.IsValid())return false;
 for(const FVertexID V:Desc->Vertices().GetElementIDs()){const FVector Pt(P[V]);if(Pt.ContainsNaN())return false;Out.SourceBounds+=Pt*.01;}
 if(!Out.SourceBounds.IsValid)return false;
 const FVector Low=Out.SourceBounds.Min,Span=Out.SourceBounds.GetSize();if(Span.X<=0.||Span.Y<=0.||Span.Z<=0.)return false;
 FColumn Grid[Side][Side];
 const auto CellX=[&](double V){return FMath::Clamp(int32(FMath::FloorToInt((V-Low.X)/Span.X*Side)),0,Side-1);};
 const auto CellY=[&](double V){return FMath::Clamp(int32(FMath::FloorToInt((V-Low.Y)/Span.Y*Side)),0,Side-1);};
 for(const FTriangleID ID:Desc->Triangles().GetElementIDs()){
  ++Out.SourceTriangles;const auto Vertices=Desc->GetTriangleVertices(ID);if(Vertices.Num()!=3)return false;
  const FVector A=FVector(P[Vertices[0]])*.01,B=FVector(P[Vertices[1]])*.01,C=FVector(P[Vertices[2]])*.01;
  const double Den=(B.X-A.X)*(C.Y-A.Y)-(C.X-A.X)*(B.Y-A.Y);if(FMath::Abs(Den)<1.e-12)continue;++Out.ProjectedTriangles;
  for(int32 J=CellY(FMath::Min3(A.Y,B.Y,C.Y));J<=CellY(FMath::Max3(A.Y,B.Y,C.Y));++J)for(int32 I=CellX(FMath::Min3(A.X,B.X,C.X));I<=CellX(FMath::Max3(A.X,B.X,C.X));++I){
   const double X=Low.X+(I+.5)*Span.X/Side,Y=Low.Y+(J+.5)*Span.Y/Side;
   const double U=((X-A.X)*(C.Y-A.Y)-(Y-A.Y)*(C.X-A.X))/Den,V=((B.X-A.X)*(Y-A.Y)-(B.Y-A.Y)*(X-A.X))/Den;
   if(U< -1.e-9||V< -1.e-9||U+V>1.+1.e-9)continue;
   const double Z=A.Z+U*(B.Z-A.Z)+V*(C.Z-A.Z);auto& Cell=Grid[J][I];Cell.Low=FMath::Min(Cell.Low,Z);Cell.High=FMath::Max(Cell.High,Z);++Cell.Hits;
  }
 }
 for(int32 J=0;J<Side;++J)for(int32 I=0;I<Side;++I){const auto& Cell=Grid[J][I];if(!Cell.Hits){++Out.EmptyColumns;continue;}const R::OccupiedColumn C{Low.X+(I+.5)*Span.X/Side,Low.Y+(J+.5)*Span.Y/Side,Cell.Low,Cell.High};Out.AllHits.push_back(C);if(Cell.High-Cell.Low<=.0001){++Out.ThinColumns;continue;}Out.Columns.push_back(C);}
 return !Out.AllHits.empty()&&Out.SourceTriangles==Desc->Triangles().Num();
}
bool ActualTerrain(){
 auto& S=Study();if(S.bReady)return true;
 WildwoodStudio::TerrainRecipe Spec;Spec.Seed=0x57494c44574f4f44ull;Spec.HalfExtentM=256.;Spec.CellM=4.;Spec.ReliefM=84.;Spec.MicroReliefM=.42;Spec.FineReliefM=.055;
 S.bReady=S.Field.Build(Spec,true,true)&&WildwoodStudio::BuildStudioAdaptive(S.Field,S.Mesh,S.Plan);
 UE_LOG(LogTemp,Display,TEXT("RIVERROCK_TERRAIN recipe_seed=57494c44574f4f44 triangles=%llu native_world_fixture=1 canonical_world_mutation=0"),static_cast<uint64>(S.Plan.Triangles));
 return S.bReady;
}
struct FSeat {R::RockSeat Fit;double X=0.,Y=0.,Yaw=0.;int32 Tried=0;R::ThinSheetSeat Sheet;};
FSeat SelectExactOpen(const R::NativeEnvelope& Env,const FReadback& Read,int32 Index)
{
 FSeat Out;const std::array<unsigned,4> Counts{{265,295,281,280}};
 if(Index<0||Index>=4||Read.AllHits.size()!=Counts[Index]||Read.ThinColumns!=int32(Counts[Index]))return Out;
 const auto Points=R::MarkNativeSheetRim(Read.AllHits,Env);
 if(Points.size()!=Read.AllHits.size())return Out;
 // Native 004 remains held from the actual strict 512-attempt adaptive fit.
 // It has no approved ground pose. Never invent or replace its failed seat.
 if(Index==3)return Out;
 constexpr double Xs[]={-44.,176.,-16.},Ys[]={-168.,-104.,-36.};
 constexpr double Yaws[]={3.14159265358979323846,1.57079632679489661923,3.14159265358979323846};
 constexpr double Zs[]={3.887650669,52.63790881,11.26750694};
 constexpr unsigned Rims[]={52,56,53},Visible[]={108,166,189},Inside[]={213,239,228};
 const auto& Mesh=Study().Mesh;const auto Sample=[&](double X,double Y){return Mesh.Query(X,Y);};
 const auto Clear=[&](double X,double Y){const auto Q=Mesh.Query(X,Y);return Q.Valid&&!Q.Wet&&!Q.Channel&&Q.DepthM<=.001&&Q.DrainageM>.35;};
 const auto C=R::Read(Study().Field,Mesh,Xs[Index],Ys[Index]);
 if(R::DryBankOpportunity(C,.85,.15).Gravel<.07||C.Slope>.12)return Out;
 Out.Tried=1;Out.Sheet=R::SeatOpenGravel(Env,Points,Xs[Index],Ys[Index],Yaws[Index],Sample,Clear);
 if(!Out.Sheet.Valid||std::abs(Out.Sheet.Z-Zs[Index])>1.e-5||Out.Sheet.Rim!=Rims[Index]||Out.Sheet.VisibleInterior!=Visible[Index]||Out.Sheet.Interior!=Inside[Index])return FSeat{};
 Out.X=Xs[Index];Out.Y=Ys[Index];Out.Yaw=Yaws[Index];
 Out.Fit={true,Out.Sheet.Z,Out.Sheet.MaxRimGap,Out.Sheet.MaxBurial,Out.Sheet.VisibleInterior};
 return Out;
}
FSeat SelectDry(const R::NativeEnvelope& Env,R::Form Form,const FReadback& Read){
 FSeat Result;if(Form==R::Form::MajorLandform||Read.Columns.size()<12||Read.ThinColumns>0)return Result;
 auto& S=Study();const auto Sample=[&](double X,double Y){return S.Mesh.Query(X,Y);};
 // No world actors or occupancy in this isolated geographic specimen.
 // Reserve a full dry footprint plus margin; this does NOT prove live-world traversal clearance.
 const auto Clear=[&](double X,double Y){const auto P=S.Mesh.Query(X,Y);return P.Valid&&!P.Wet&&!P.Channel&&P.DepthM<=.001&&P.DrainageM>.35;};
 for(int32 Y=-232;Y<=232;Y+=4)for(int32 X=-232;X<=232;X+=4){
  const auto Context=R::Read(S.Field,S.Mesh,X,Y);const auto Weight=R::DryBankOpportunity(Context,.85,.15);
  const double W=Form==R::Form::GravelSheet?Weight.Gravel:Form==R::Form::LowStoneAggregate?Weight.LowStone:Weight.ReliefStone;
  if(W<.07||Context.Slope>.25)continue;
  for(int32 I=0;I<8;++I){++Result.Tried;const double Yaw=I*UE_PI/4.;const auto Fit=R::SeatDryScan(Env,Form,Read.Columns,X,Y,Yaw,Sample,Clear);if(!Fit.Valid)continue;
   // Thin single-sided hits excluded from fit are unresolved contours; never promote this fixture to native support proof.
   Result.Fit=Fit;Result.X=X;Result.Y=Y;Result.Yaw=Yaw;return Result;
  }
 }
 return Result;
}
}
ARiverRockOpticalMode::ARiverRockOpticalMode(){DefaultPawnClass=nullptr;HUDClass=nullptr;PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.bStartWithTickEnabled=true;}
void ARiverRockOpticalMode::BeginPlay(){Super::BeginPlay();Started=FPlatformTime::Seconds();const auto* Args=FCommandLine::Get();
 if(!FParse::Param(Args,TEXT("RiverRockPrivateOptical"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("unattended"))||!GetWorld()->IsGameWorld()){End(2,TEXT("Private isolated fixture required"));return;}
 bOpenGravel=FParse::Param(Args,TEXT("RiverRockOpenGravelOptical"));
 if(bOpenGravel){
  auto* VP=GetWorld()->GetGameViewport();auto* Target=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationTarget"));
  if(!VP||!Target||!VP->GetEngineShowFlags()||VP->GetEngineShowFlags()->VisualizeBuffer){End(2,TEXT("Exact independent Lit baseline unavailable"));return;}
  PriorBuffer=Target->GetString();
 }
 Folder=FPaths::ProjectSavedDir()/(bOpenGravel?TEXT("RiverRockOpenFloatDepth03"):TEXT("RiverRockOptical"));if(IFileManager::Get().DirectoryExists(*Folder)){End(3,TEXT("Fresh evidence required"));return;}IFileManager::Get().MakeDirectory(*Folder,true);
 auto* Sun=GetWorld()->SpawnActor<ADirectionalLight>(FVector::ZeroVector,FRotator(-32,130,0));auto* Sky=GetWorld()->SpawnActor<ASkyLight>();auto* Air=GetWorld()->SpawnActor<ASkyAtmosphere>();
 if(!Sun||!Sky||!Air){End(4,TEXT("Fixture lighting unavailable"));return;}
 auto* Key=Cast<UDirectionalLightComponent>(Sun->GetLightComponent());Key->SetMobility(EComponentMobility::Movable);Key->SetIntensity(8.f);Key->SetAtmosphereSunLight(true);Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);Sky->GetLightComponent()->SetIntensity(1.f);Sky->GetLightComponent()->SetRealTimeCaptureEnabled(true);
 Camera=GetWorld()->SpawnActor<ACameraActor>();if(!Camera){End(5,TEXT("Camera unavailable"));return;}
 auto* Lens=Camera->GetCameraComponent();Lens->SetConstraintAspectRatio(false);Lens->PostProcessSettings.bOverride_AutoExposureMinBrightness=true;Lens->PostProcessSettings.bOverride_AutoExposureMaxBrightness=true;Lens->PostProcessSettings.AutoExposureMinBrightness=0.f;Lens->PostProcessSettings.AutoExposureMaxBrightness=0.f;Lens->PostProcessSettings.bOverride_MotionBlurAmount=true;Lens->PostProcessSettings.MotionBlurAmount=0.f;
}
void ARiverRockOpticalMode::End(int32 Code,const TCHAR* Why){if(bStopped)return;bStopped=true;
 if(bOpenGravel){
  if(auto* Target=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationTarget")))Target->Set(*PriorBuffer,ECVF_SetByCode);
  if(GetWorld()&&GetWorld()->GetGameViewport())GetWorld()->GetGameViewport()->SetViewMode(VMI_Lit);
 }
 UE_LOG(LogTemp,Display,TEXT("RIVERROCK_OPTICAL_END code=%d reason=%s release=0"),Code,Why);FPlatformMisc::RequestExitWithStatus(false,uint8(Code));}
bool ARiverRockOpticalMode::SetupSpecimen(){
 if(Index>=(bOpenGravel?4:RiverRockSpecimenCount)||!ActualTerrain())return false;
 if(Specimen){Specimen->Destroy();}if(Ground){Ground->Destroy();}GroundMesh=nullptr;Textures.Empty();
 const FSource Src=Sources[Index];const FString Path=FString::Printf(TEXT("/Game/Realistic_RiverRock/Meshs/Rocks/%s.%s"),Src.Name,Src.Name);
 SourceMesh=LoadObject<UStaticMesh>(nullptr,*Path);if(!SourceMesh||SourceMesh->GetPathName()!=Path)return false;
 FAssetCompilingManager::Get().FinishAllCompilation();if(SourceMesh->IsCompiling()||!SourceMesh->GetRenderData()||!SourceMesh->GetRenderData()->HasValidNaniteData()||!SourceMesh->GetRenderData()->NaniteResourcesPtr)return false;
 FReadback Read;if(!ReadGeometry(*SourceMesh,Read))return false;
 const FVector Span=SourceMesh->GetBounds().GetBox().GetSize()*.01;
 const R::NativeEnvelope Env{Span.X,Span.Y,Span.Z,true};if(!R::ReferenceEnvelope(Src.Form,Env))return false;
 const auto Seat=bOpenGravel?SelectExactOpen(Env,Read,Index):SelectDry(Env,Src.Form,Read);const bool Fit=Seat.Fit.Valid;
 if(bOpenGravel){
  if(Fit!=(Index<3)||Read.AllHits.size()!=std::array<unsigned,4>{265,295,281,280}[Index])return false;
  if(Fit){UE_LOG(LogTemp,Display,TEXT("RIVERROCK_OPEN_SEAT index=%d x_m=%.9f y_m=%.9f z_m=%.9f yaw=%.9f rim=%u inside=%u visible=%u gap=%.9f burial=%.9f crest=%.9f solid=0"),Index,Seat.X,Seat.Y,Seat.Fit.Z,Seat.Yaw,Seat.Sheet.Rim,Seat.Sheet.Interior,Seat.Sheet.VisibleInterior,Seat.Sheet.MaxRimGap,Seat.Sheet.MaxBurial,Seat.Sheet.MaxVisibleCrest);}
  else {UE_LOG(LogTemp,Display,TEXT("RIVERROCK_OPEN_HOLD index=3 prior_512_rejected=1 selected_ground=0"));}
 }
 const double X=Fit?Seat.X:0.,Y=Fit?Seat.Y:0.,Z=Fit?Seat.Fit.Z:-Read.SourceBounds.Min.Z;
 FString Rows=TEXT("x_m\ty_m\tlower_m\tupper_m\n");for(const auto& P:Read.AllHits)Rows+=FString::Printf(TEXT("%.8f\t%.8f\t%.8f\t%.8f\n"),P.X,P.Y,P.Lower,P.Upper);
 if(!FFileHelper::SaveStringToFile(Rows,*(Folder/FString(Src.Name)+TEXT("-columns.tsv"))))return false;
 const auto* Body=SourceMesh->GetBodySetup();const int32 Shapes=Body?Body->AggGeom.GetElementCount():0;
 UE_LOG(LogTemp,Display,TEXT("RIVERROCK_SOURCE index=%d name=%s triangles=%d projected=%d occupied=%llu thin=%d empty=%d native_render_triangles=%d collision_shapes=%d body=%d native_scale=1 nanite=%d"),Index,Src.Name,Read.SourceTriangles,Read.ProjectedTriangles,static_cast<uint64>(Read.Columns.size()),Read.ThinColumns,Read.EmptyColumns,SourceMesh->GetNumTriangles(0),Shapes,Body!=nullptr,SourceMesh->IsNaniteEnabled());
 UE_LOG(LogTemp,Display,TEXT("RIVERROCK_SEAT index=%d fit=%d tried=%d x_m=%.8f y_m=%.8f z_m=%.8f yaw=%.8f gap_m=%.8f burial_m=%.8f exposed=%u live_world_clearance=0 hydraulic=0 "),Index,int32(Fit),Seat.Tried,X,Y,Z,Seat.Yaw,Seat.Fit.MaxRootGap,Seat.Fit.MaxBurial,Seat.Fit.Exposed);
 const auto Axis=[](R::ThinSheetAxis A){return FVector(A.X,A.Y,A.Z);};
 const FRotator Rotation=bOpenGravel&&Fit?FRotationMatrix::MakeFromXY(Axis(Seat.Sheet.XAxis),Axis(Seat.Sheet.YAxis)).Rotator():FRotator(0.,FMath::RadiansToDegrees(Seat.Yaw),0.);
 Specimen=GetWorld()->SpawnActor<AStaticMeshActor>(FVector(X*100.,Y*100.,Z*100.),Rotation);if(!Specimen)return false;
 auto* Component=Specimen->GetStaticMeshComponent();Component->SetMobility(EComponentMobility::Movable);Component->SetStaticMesh(SourceMesh);Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);Component->SetCanEverAffectNavigation(false);
 if(bOpenGravel&&Fit){
  const FTransform Pose=Component->GetComponentTransform();
  double MaxDelta=0.;const auto& Mesh=Study().Mesh;const auto Points=R::MarkNativeSheetRim(Read.AllHits,Env);unsigned Verified=0;
  for(const auto& P:Points)for(double H:{P.Surface.Lower,P.Surface.Upper}){
   const FVector Actual=Pose.TransformPosition(FVector(P.Surface.X,P.Surface.Y,H)*100.)*.01;
   const FVector Expected=FVector(X,Y,Z)+Axis(Seat.Sheet.XAxis)*P.Surface.X+Axis(Seat.Sheet.YAxis)*P.Surface.Y+Axis(Seat.Sheet.Normal)*H;
   MaxDelta=FMath::Max(MaxDelta,FVector::Distance(Actual,Expected));
   const auto Q=Mesh.Query(Actual.X,Actual.Y);if(!Q.Valid||Q.Wet||Q.Channel||Q.DepthM>.001||Q.DrainageM<=.35)return false;
   ++Verified;
  }
  if(MaxDelta>1.e-5||!Pose.GetScale3D().Equals(FVector::OneVector,.000001)||Verified!=Points.size()*2)return false;
  UE_LOG(LogTemp,Display,TEXT("RIVERROCK_OPEN_NATIVE_POSE index=%d endpoints=%u max_transform_delta_m=%.9g native_scale=1 pitch=%.9f yaw=%.9f roll=%.9f physical_collision=0"),Index,Verified,MaxDelta,Rotation.Pitch,Rotation.Yaw,Rotation.Roll);
 }
 // Genuine local exact adaptive terrain faces only when selected physical fit succeeds.
 // Held/reference specimen is rendered suspended in neutral sky, never faked as ground-seated.
 if(Fit){
  Ground=GetWorld()->SpawnActor<AActor>();if(!Ground)return false;
  GroundMesh=NewObject<UProceduralMeshComponent>(Ground);Ground->SetRootComponent(GroundMesh);GroundMesh->SetMobility(EComponentMobility::Movable);GroundMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);GroundMesh->SetCanEverAffectNavigation(false);GroundMesh->RegisterComponent();
  const auto& Mesh=Study().Mesh;const auto& V=Mesh.Vertices();const auto& Ind=Mesh.Indices();TArray<FVector> Pos,Normals;TArray<int32> Tri;TArray<FVector2D> UV;TArray<FColor> Col;TArray<FProcMeshTangent> Tangent;
  const double Radius=FMath::Max(Span.X,Span.Y)*1.2+3.;
  for(std::size_t I=0;I<Ind.size();I+=3){const auto& A=V[Ind[I]];if(FMath::Abs(Mesh.X(A)-X)>Radius||FMath::Abs(Mesh.Y(A)-Y)>Radius)continue;
   for(int32 J=0;J<3;++J){const auto& Pt=V[Ind[I+J]];Tri.Add(Pos.Num());Pos.Add(FVector(Mesh.X(Pt)*100.,Mesh.Y(Pt)*100.,Pt.HeightM*100.));Normals.Add(FVector(Pt.NX,Pt.NY,Pt.NZ));UV.Add(FVector2D(Mesh.X(Pt),Mesh.Y(Pt)));}
  }
  if(Tri.Num()<3)return false;GroundMesh->CreateMeshSection(0,Pos,Tri,Normals,UV,Col,Tangent,false);
  if(bOpenGravel){
   const auto* Section=GroundMesh->GetProcMeshSection(0);
   if(!Section||Section->ProcVertexBuffer.Num()!=Pos.Num()||Section->ProcIndexBuffer.Num()!=Tri.Num()||GroundMesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||GroundMesh->CanEverAffectNavigation())return false;
   double MaxTerrainDelta=0.;
   for(int32 Vtx=0;Vtx<Pos.Num();++Vtx)MaxTerrainDelta=FMath::Max(MaxTerrainDelta,FVector::Distance(Section->ProcVertexBuffer[Vtx].Position,Pos[Vtx]));
   if(MaxTerrainDelta>.001)return false;
   const auto Points=R::MarkNativeSheetRim(Read.AllHits,Env);const FTransform ActualPose=Component->GetComponentTransform();
   const FTransform GroundPose=GroundMesh->GetComponentTransform();unsigned Supports=0;double MaxSupportDelta=0.;
   for(const auto& P:Points)for(double H:{P.Surface.Lower,P.Surface.Upper}){
    const FVector Surface=ActualPose.TransformPosition(FVector(P.Surface.X,P.Surface.Y,H)*100.);
    const auto Q=Mesh.Query(Surface.X*.01,Surface.Y*.01);if(!Q.Valid)return false;
    bool Found=false;
    for(int32 T=0;T<Section->ProcIndexBuffer.Num();T+=3){
     const FVector A=GroundPose.TransformPosition(Section->ProcVertexBuffer[Section->ProcIndexBuffer[T]].Position);
     const FVector B=GroundPose.TransformPosition(Section->ProcVertexBuffer[Section->ProcIndexBuffer[T+1]].Position);
     const FVector C=GroundPose.TransformPosition(Section->ProcVertexBuffer[Section->ProcIndexBuffer[T+2]].Position);
     const double Den=(B.X-A.X)*(C.Y-A.Y)-(B.Y-A.Y)*(C.X-A.X);if(FMath::Abs(Den)<1.e-12)continue;
     const double U=((Surface.X-A.X)*(C.Y-A.Y)-(Surface.Y-A.Y)*(C.X-A.X))/Den;
     const double W=((B.X-A.X)*(Surface.Y-A.Y)-(B.Y-A.Y)*(Surface.X-A.X))/Den;
     if(U< -1.e-8||W< -1.e-8||U+W>1.+1.e-8)continue;
     const double SupportHeightCm=A.Z+U*(B.Z-A.Z)+W*(C.Z-A.Z);MaxSupportDelta=FMath::Max(MaxSupportDelta,FMath::Abs(SupportHeightCm-Q.HeightM*100.));Found=true;break;
    }
    if(!Found)return false;++Supports;
   }
   if(MaxSupportDelta>.01||Supports!=Points.size()*2)return false;
   UE_LOG(LogTemp,Display,TEXT("RIVERROCK_OPEN_NATIVE_TERRAIN index=%d triangles=%d vertices=%d buffer_delta_cm=%.9g support_endpoints=%u support_delta_cm=%.9g collision=0 nav=0"),Index,Tri.Num()/3,Pos.Num(),MaxTerrainDelta,Supports,MaxSupportDelta);
  }
  GroundMesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial")));
 }
 for(const auto& Slot:SourceMesh->GetStaticMaterials()){
  if(!Slot.MaterialInterface)return false;TArray<UTexture*> Used;Slot.MaterialInterface->GetUsedTextures(Used);
  for(auto* T:Used)if(auto* T2=Cast<UTexture2D>(T)){Textures.AddUnique(T2);T2->SetForceMipLevelsToBeResident(40.f);}
 }
 if(Textures.IsEmpty())return false;
 UE_LOG(LogTemp,Display,TEXT("RIVERROCK_REGISTER index=%d no_collision=%d no_nav=%d textures=%d actual_terrain=%d ordinary_world_mutation=0"),Index,Component->GetCollisionEnabled()==ECollisionEnabled::NoCollision,!Component->CanEverAffectNavigation(),Textures.Num(),int32(Fit));
 View=0;Stable=0;LastFrame=0;return ConfigureView();
}
bool ARiverRockOpticalMode::PollReady(){
 if(LastFrame==GFrameCounter)return false;const bool Consecutive=LastFrame&&LastFrame+1==GFrameCounter;LastFrame=GFrameCounter;
 if(!GShaderCompilingManager||GShaderCompilingManager->GetNumRemainingJobs()||GShaderCompilingManager->IsCompiling()||FAssetCompilingManager::Get().GetNumRemainingAssets()){Stable=0;return false;}
 for(auto& T:Textures)if(!T||T->IsCompiling()||T->IsDefaultTexture()||!T->IsFullyStreamedIn()||T->GetNumResidentMips()<=0){Stable=0;return false;}
 const auto* Render=SourceMesh->GetRenderData();const auto* Resource=Render?Render->NaniteResourcesPtr.Get():nullptr;const auto* Proxy=Specimen->GetStaticMeshComponent()->GetSceneProxy();
 if(!Resource||!Proxy){Stable=0;return false;}
 bool Ready=false,NativeNanite=false;uint32 Clusters=0,Total=0,RootPages=0;
 ENQUEUE_RENDER_COMMAND(RiverRockActualResidency)([Resource,Proxy,&Ready,&NativeNanite,&Clusters,&Total,&RootPages](FRHICommandListImmediate&){
  NativeNanite=Proxy->IsNaniteMesh();if(!NativeNanite||!Nanite::GStreamingManager.IsInitialized()||Nanite::GStreamingManager.IsAsyncUpdateInProgress())return;
  Clusters=Resource->NumResidentClusters;Total=Resource->NumClusters;RootPages=Resource->NumRootPages;Ready=Total>0&&Clusters>=FMath::Min(Total,FMath::Max(32u,RootPages*16u));
 });FlushRenderingCommands();if(!Ready||!NativeNanite||FPlatformTime::Seconds()<NewAt){Stable=0;return false;}
 Stable=Consecutive?Stable+1:1;if(Stable<12)return false;
 UE_LOG(LogTemp,Display,TEXT("RIVERROCK_READY index=%d view=%d shaders=0 assets=0 textures=%d stable_frames=%d resident_clusters=%u total_clusters=%u root_pages=%u proxy_nanite=1"),Index,View,Textures.Num(),Stable,Clusters,Total,RootPages);return true;
}
bool ARiverRockOpticalMode::ConfigureView(){
 auto* PC=GetWorld()->GetFirstPlayerController();if(!PC||!Camera||!Specimen||!GetWorld()->GetGameViewport())return false;
 const auto Bounds=Specimen->GetStaticMeshComponent()->Bounds;const double D=FMath::Max(300.,Bounds.SphereRadius*3.4);
 if(bOpenGravel){
  auto* VP=GetWorld()->GetGameViewport();auto* Buffer=IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationTarget"));if(!VP||!Buffer)return false;
  Buffer->Set(*PriorBuffer,ECVF_SetByCode);VP->SetViewMode(VMI_Lit);
 }
 const FVector Target=Bounds.Origin;const FVector Direction=View%2==0?FVector(1.,-1.,.72).GetSafeNormal():FVector(1.,-1.,.12).GetSafeNormal();
 Eye=Target+Direction*D;Aim=(Target-Eye).Rotation();Camera->SetActorLocationAndRotation(Eye,Aim);Camera->GetCameraComponent()->SetFieldOfView(54.f);PC->SetViewTarget(Camera);
 NewAt=FPlatformTime::Seconds()+1.;Stable=0;LastFrame=0;return true;
}
bool ARiverRockOpticalMode::Capture(){
 auto* PC=GetWorld()->GetFirstPlayerController();if(!PC||!Camera||!GetWorld()->GetGameViewport())return false;
 FVector ActualEye;FRotator ActualAim;PC->GetPlayerViewPoint(ActualEye,ActualAim);FVector2D Size;GetWorld()->GetGameViewport()->GetViewportSize(Size);
 if(!ActualEye.Equals(Eye,.1)||!ActualAim.Equals(Aim,.01)||Size.X!=Width||Size.Y!=Height||FScreenshotRequest::IsScreenshotRequested())return false;
 if(bOpenGravel){
  auto* VP=GetWorld()->GetGameViewport();const auto* Flags=VP->GetEngineShowFlags();
  if(!Flags||Flags->VisualizeBuffer)return false;
  UE_LOG(LogTemp,Display,TEXT("RIVERROCK_OPEN_BUFFER index=%d view=%d actual=%s"),Index,View,View>=2?TEXT("SceneCaptureDepthFloat32Cm"):TEXT("Lit"));
 }
 Pending=Folder/FString::Printf(TEXT("%02d-view%d.png"),Index,View);if(IFileManager::Get().FileExists(*Pending))return false;
 UE_LOG(LogTemp,Display,TEXT("RIVERROCK_FRAME index=%d view=%d eye=%.8f,%.8f,%.8f aim=%.8f,%.8f,%.8f fov=54"),Index,View,ActualEye.X,ActualEye.Y,ActualEye.Z,ActualAim.Pitch,ActualAim.Yaw,ActualAim.Roll);
 CaptureFrame=GFrameCounter;
 if(bOpenGravel&&View>=2){
  // SceneDepthWorldUnits visualized through an SDR PNG clipped the entire
  // actual prior view to white. Read actual native camera-forward depth in
  // centimeters before tonemapping; fixed-scale PNG is only a visualization.
  auto* DepthTarget=NewObject<UTextureRenderTarget2D>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
  auto* DepthCapture=NewObject<USceneCaptureComponent2D>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
  if(!DepthTarget||!DepthCapture)return false;
  DepthTarget->InitCustomFormat(Width,Height,PF_A32B32G32R32F,true);
  DepthTarget->UpdateResourceImmediate(true);
  DepthCapture->TextureTarget=DepthTarget;DepthCapture->CaptureSource=SCS_SceneDepth;DepthCapture->FOVAngle=54.f;
  DepthCapture->bCaptureEveryFrame=false;DepthCapture->bCaptureOnMovement=false;DepthCapture->bAlwaysPersistRenderingState=true;
  DepthCapture->RegisterComponentWithWorld(GetWorld());
  const auto FailDepth=[&](){DepthCapture->DestroyComponent();return false;};
  if(!DepthCapture->IsRegistered())return FailDepth();
  DepthCapture->SetWorldLocationAndRotation(ActualEye,ActualAim);
  if(!DepthCapture->GetComponentLocation().Equals(ActualEye,.001)||!DepthCapture->GetComponentRotation().Equals(ActualAim,.001)||DepthCapture->FOVAngle!=54.f)return FailDepth();
  DepthCapture->CaptureScene();DepthCapture->CaptureScene();
  auto* Resource=DepthTarget->GameThread_GetRenderTargetResource();
  FReadSurfaceDataFlags DepthFlags(RCM_MinMax);DepthFlags.SetLinearToGamma(false);
  TArray<FLinearColor> Pixels;
  if(!Resource||!Resource->ReadLinearColorPixels(Pixels,DepthFlags)||Pixels.Num()!=Width*Height)return FailDepth();
  FImage Visual(Width,Height,ERawImageFormat::BGRA8,EGammaSpace::sRGB);auto Colors=Visual.AsBGRA8();TArray<float> DepthCm;DepthCm.SetNumUninitialized(Pixels.Num());
  constexpr float DisplayFarCm=1000.f;float NearMin=DisplayFarCm,NearMax=0.f;int32 Foreground=0,Far=0;
  for(int32 I=0;I<Pixels.Num();++I){
   const float D=Pixels[I].R;if(FMath::IsNaN(D)||D<=0.f)return FailDepth();DepthCm[I]=D;
   if(D<DisplayFarCm){++Foreground;NearMin=FMath::Min(NearMin,D);NearMax=FMath::Max(NearMax,D);}else ++Far;
   const uint8 Level=uint8(FMath::RoundToInt(FMath::Min(D,DisplayFarCm)*(255.f/DisplayFarCm)));Colors[I]=FColor(Level,Level,Level,255);
  }
  if(Foreground<100||NearMax-NearMin<10.f)return FailDepth();
  const FString FloatPath=Folder/FString::Printf(TEXT("%02d-view%d-depthcm.f32"),Index,View);
  if(IFileManager::Get().FileExists(*FloatPath)||!FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(reinterpret_cast<const uint8*>(DepthCm.GetData()),int64(DepthCm.Num())*sizeof(float)),*FloatPath)||!FImageUtils::SaveImageByExtension(*Pending,Visual))return FailDepth();
  UE_LOG(LogTemp,Display,TEXT("RIVERROCK_OPEN_NATIVE_DEPTH index=%d view=%d samples=%d foreground=%d far=%d nearest_cm=%.6f farthest_foreground_cm=%.6f display_far_cm=%.0f format=float32_cm_camera_forward actual_scene=1 actual_pose=1"),Index,View,Pixels.Num(),Foreground,Far,NearMin,NearMax,DisplayFarCm);
  DepthCapture->DestroyComponent();bPending=true;return true;
 }
 FScreenshotRequest::RequestScreenshot(Pending,false,false,false,FIntRect(),true);bPending=true;return true;
}
void ARiverRockOpticalMode::Tick(float Dt){
 Super::Tick(Dt);if(bStopped)return;if(FPlatformTime::Seconds()-Started>900.){End(6,TEXT("Bounded fixture timeout"));return;}
 if(!GetWorld()->GetFirstPlayerController()||!GetWorld()->GetGameViewport())return;
 if(!bSetup){if(!SetupSpecimen()){End(7,TEXT("Actual source admission failed"));return;}bSetup=true;return;}
 if(bPending){
  if(FScreenshotRequest::IsScreenshotRequested()||GFrameCounter<=CaptureFrame||!IFileManager::Get().FileExists(*Pending))return;
  FImage Img;if(!FImageUtils::LoadImage(*Pending,Img)||Img.SizeX!=Width||Img.SizeY!=Height){End(8,TEXT("Actual raster unavailable"));return;}
  Img.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);uint8 Low=255,High=0;for(const FColor& C:Img.AsBGRA8()){const uint8 V=FMath::Max3(C.R,C.G,C.B);Low=FMath::Min(Low,V);High=FMath::Max(High,V);}
  if(High-Low<20){End(9,TEXT("Blank raster"));return;}UE_LOG(LogTemp,Display,TEXT("RIVERROCK_RASTER index=%d view=%d nonblank=1"),Index,View);
  bPending=false;NewAt=0.;Stable=0;LastFrame=0;if(++View>=(bOpenGravel?4:2)){if(++Index>=(bOpenGravel?4:RiverRockSpecimenCount)){End(0,TEXT("Actual isolated source geometry/optical witness; manual qualification pending"));return;}bSetup=false;}else if(!ConfigureView()){End(10,TEXT("Actual next camera unavailable"));return;}return;
 }
 if(PollReady()&&!Capture())End(10,TEXT("Actual fixed camera unavailable"));
}
