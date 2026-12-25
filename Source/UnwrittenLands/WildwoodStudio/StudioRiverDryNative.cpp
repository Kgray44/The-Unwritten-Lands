#include "StudioRiverDryNative.h"
#include "StudioRiverRockApproval.h"
#include "StudioRoute.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "HAL/PlatformMisc.h"
#include "MeshDescription.h"
#if WITH_EDITOR
#include "StaticMeshCompiler.h"
#endif
namespace WildwoodStudio::RiverSuccession {
namespace {
bool MatchFile(const FString& Path,const FString& Expected){
 if(Expected.Len()!=40)return false;TArray<uint8> Bytes;if(!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.IsEmpty())return false;
 uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);return BytesToHex(Digest,20).Equals(Expected,ESearchCase::IgnoreCase);
}
constexpr const TCHAR* Names[]={TEXT("SM_gravel_001"),TEXT("SM_gravel_002"),TEXT("SM_gravel_003"),TEXT("SM_gravel_004"),TEXT("SM_smallRock_001"),TEXT("SM_smallRock_002"),TEXT("SM_smallRock_004"),TEXT("SM_smallRock_008"),TEXT("SM_midRock_008"),TEXT("SM_midRock_007")};
Form NativeForm(unsigned Id){return Id<=4?Form::GravelSheet:Id<=8?Form::LowStoneAggregate:Form::ReliefStoneAggregate;}
bool ProfileScope(AActor& Owner,FString& Dir){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 if(!Owner.HasAuthority()||!WildwoodStudio::Visiting(Owner.GetWorld())||!WildwoodStudio::RiverRockDryCommandScope())return false;
 if(!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir))return false;FPaths::NormalizeDirectoryName(Dir);return true;
#else
 (void)Owner;(void)Dir;return false;
#endif
}
bool SamePlan(const DryPlan& A,const DryPlan& B){
 if(A.Seats.size()!=B.Seats.size())return false;
 for(std::size_t I=0;I<A.Seats.size();++I){const auto& P=A.Seats[I];const auto& Q=B.Seats[I];if(P.Id!=Q.Id||P.FormId!=Q.FormId||P.X!=Q.X||P.Y!=Q.Y||P.Z!=Q.Z||P.Yaw!=Q.Yaw)return false;}return true;
}
}
bool FStudioRiverDryOwner::Begin(AActor& Owner,bool NativeCC0){
 if(!FParse::Param(FCommandLine::Get(),TEXT("StudioRiverRockDryTrial")))return true;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 FString Dir;if(!NativeCC0||!ProfileScope(Owner,Dir)||!RiverRockApproval::Enabled||RiverRockApproval::QualifiedModels<1||RiverRockApproval::QualifiedModels>int32(UE_ARRAY_COUNT(Names)))return false;
 const FString Receipt=Dir/TEXT("StudioRiverRockDryApproval.tsv");
 if(!MatchFile(Receipt,RiverRockApproval::ReceiptSHA1))return false;
 FString Text;if(!FFileHelper::LoadFileToString(Text,*Receipt))return false;TArray<FString> Lines;Text.ParseIntoArrayLines(Lines,true);
 if(Lines.Num()<3||Lines[0]!=TEXT("RIVERROCK_DRY_APPROVAL_V1|OWNER_LICENSE_OPTICAL_DRY_SUPPORT_REVIEWED"))return false;
 TMap<FString,FString> Packages;TArray<TArray<FString>> Models;
 for(int32 I=1;I<Lines.Num();++I){TArray<FString> Row;Lines[I].ParseIntoArray(Row,TEXT("|"),false);
  if(Row.Num()==3&&Row[0]==TEXT("P")&&Row[1].StartsWith(TEXT("Content/Realistic_RiverRock/"))&&Row[1].EndsWith(TEXT(".uasset"))&&!Row[1].Contains(TEXT(".."))&&!Row[1].Contains(TEXT("\\"))&&!Packages.Contains(Row[1])){Packages.Add(Row[1],Row[2]);}
  else if(Row.Num()==7&&Row[0]==TEXT("M")){Models.Add(MoveTemp(Row));}else return false;
 }
 if(Models.Num()!=RiverRockApproval::QualifiedModels||Packages.Num()<Models.Num()||Packages.Num()>100)return false;
 for(const auto& P:Packages)if(!MatchFile(FPaths::ProjectDir()/P.Key,P.Value))return false;
 for(const auto& Row:Models){
  unsigned Id=0;int32 Triangles=0,RenderTriangles=0;
  if(!LexTryParseString(Id,*Row[1])||!Id||Id>UE_ARRAY_COUNT(Names)||!LexTryParseString(Triangles,*Row[5])||Triangles<=0||!LexTryParseString(RenderTriangles,*Row[6])||RenderTriangles<=0)return false;
  if(Sources.ContainsByPredicate([Id](const FSource& S){return S.Id==Id;}))return false;
  const FString Name=Names[Id-1];if(Row[2]!=Name+TEXT("-columns.tsv"))return false;
  const FString Src=FString::Printf(TEXT("Content/Realistic_RiverRock/Meshs/Rocks/%s.uasset"),*Name);
  if(!Packages.Contains(Src))return false;
  const FString Object=FString::Printf(TEXT("/Game/Realistic_RiverRock/Meshs/Rocks/%s.%s"),*Name,*Name);
  UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*Object);if(!Mesh||Mesh->GetPathName()!=Object)return false;
  if(Mesh->IsCompiling()){TArray<UStaticMesh*> Pending={Mesh};FStaticMeshCompilingManager::Get().FinishCompilation(Pending);}
  const FMeshDescription* Desc=Mesh->GetMeshDescription(0);
  if(Mesh->IsCompiling()||!Desc||Desc->Triangles().Num()!=Triangles||Mesh->GetNumTriangles(0)!=RenderTriangles||!Mesh->GetRenderData())return false;
  // The compiled receipt pins the original actual native source-column sidecar
  // and source package graph. Nothing is inferred from source names or AABBs.
  const FString Columns=Dir/Row[2];if(!MatchFile(Columns,Row[3])||Row[4]!=TEXT("ACTUAL_SOLID_COLUMNS_OPTICALLY_REVIEWED_DRY"))return false;
  FString Data;if(!FFileHelper::LoadFileToString(Data,*Columns))return false;TArray<FString> Points;Data.ParseIntoArrayLines(Points,true);
  if(Points.Num()<13||Points.Num()>513||Points[0]!=TEXT("x_m\ty_m\tlower_m\tupper_m"))return false;
  QualifiedForm FormData;FormData.Id=Id;FormData.Kind=NativeForm(Id);const FBox B=Mesh->GetBounds().GetBox();const FVector Size=B.GetSize()*.01;
  FormData.Envelope={Size.X,Size.Y,Size.Z,true};FormData.MinX=B.Min.X*.01;FormData.MaxX=B.Max.X*.01;FormData.MinY=B.Min.Y*.01;FormData.MaxY=B.Max.Y*.01;FormData.MaxZ=B.Max.Z*.01;
  FormData.OwnerReview=FormData.OpticalReview=FormData.FullNativeGeometry=FormData.DrySupportReview=true;
  for(int32 I=1;I<Points.Num();++I){TArray<FString> V;Points[I].ParseIntoArray(V,TEXT("\t"),false);OccupiedColumn C;
   if(V.Num()!=4||!LexTryParseString(C.X,*V[0])||!LexTryParseString(C.Y,*V[1])||!LexTryParseString(C.Lower,*V[2])||!LexTryParseString(C.Upper,*V[3])||C.Upper-C.Lower<=.0001)return false;
   FormData.Columns.push_back(C);
  }
  if(!FormData.Valid())return false;Forms.push_back(MoveTemp(FormData));FSource S;S.Id=Id;S.Mesh.Reset(Mesh);Sources.Add(MoveTemp(S));
  UE_LOG(LogTemp,Display,TEXT("STUDIO_RIVERROCK_SOURCE id=%u object=%s triangles=%d native_render=%d columns=%d exact_receipt=1 native_scale=1"),Id,*Object,Triangles,RenderTriangles,Points.Num()-1);
 }
 Active=true;UE_LOG(LogTemp,Display,TEXT("STUDIO_RIVERROCK_ADMISSION models=%d private=1 dry_only=1 collision=0 hydraulic_change=0"),Sources.Num());return true;
#else
 (void)Owner;(void)NativeCC0;return false;
#endif
}
void FStudioRiverDryOwner::Remember(FIntPoint Key,bool IsCanopy,const ForestArt::TilePlan& Plan){if(Active)(IsCanopy?CanopyPlans:Near).Add(Key,Plan.Items);}
void FStudioRiverDryOwner::Forget(AActor& Owner,FIntPoint Key,bool IsCanopy){if(!Active)return;(IsCanopy?CanopyPlans:Near).Remove(Key);for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X)Retire(Owner,Key+FIntPoint(X,Y));}
void FStudioRiverDryOwner::Retire(AActor& Owner,FIntPoint Key){if(auto* Old=Residents.Find(Key)){for(auto& Ref:Old->Components)if(auto* Component=Ref.Get()){Owner.RemoveInstanceComponent(Component);Component->DestroyComponent();}Residents.Remove(Key);UE_LOG(LogTemp,Display,TEXT("STUDIO_RIVERROCK_RETIRE tile=%d,%d"),Key.X,Key.Y);}}
void FStudioRiverDryOwner::Advance(AActor& Owner,UPrimitiveComponent& Surface,const FVector2D& Walker,const FVector2D& Spawn,double SpawnYaw,double Now,uint64 Seed,const TerrainField& Field,const AdaptiveMesh& Terrain){
 if(!Active||Failed||Now<Next)return;Next=Now+.18;
 if(!FMath::IsFinite(Walker.X+Walker.Y)||FMath::Abs(Walker.X)>=256.||FMath::Abs(Walker.Y)>=256.)return;
 const FIntPoint Focus(int32(FMath::FloorToInt(Walker.X/16.)),int32(FMath::FloorToInt(Walker.Y/16.)));
 TArray<FIntPoint> Keys;Residents.GetKeys(Keys);for(const auto& K:Keys)if(FMath::Max(FMath::Abs(K.X-Focus.X),FMath::Abs(K.Y-Focus.Y))>1)Retire(Owner,K);
 for(int32 Ring=0;Ring<=1;++Ring)for(int32 Dy=-Ring;Dy<=Ring;++Dy)for(int32 Dx=-Ring;Dx<=Ring;++Dx){
  if(FMath::Max(FMath::Abs(Dx),FMath::Abs(Dy))!=Ring)continue;const FIntPoint K=Focus+FIntPoint(Dx,Dy);
  if(Residents.Num()>=int32(DryResidentTileCap)||Residents.Contains(K)||K.X<=-16||K.Y<=-16||K.X>=15||K.Y>=15)continue;
  bool Ready=true;for(int32 J=-1;J<=1;++J)for(int32 I=-1;I<=1;++I){const FIntPoint Q=K+FIntPoint(I,J);Ready=Ready&&Near.Contains(Q)&&CanopyPlans.Contains(Q);}if(!Ready)continue;
  const auto Clear=[&](double X,double Y,double Radius){
   const FVector2D D=FVector2D(X,Y)-Spawn;const double Yaw=FMath::DegreesToRadians(SpawnYaw),Along=D.X*FMath::Cos(Yaw)+D.Y*FMath::Sin(Yaw),Across=FMath::Abs(D.X*FMath::Sin(Yaw)-D.Y*FMath::Cos(Yaw));
   if(D.SizeSquared()<FMath::Square(3.+Radius)||(Along>-Radius&&Along<16.+Radius&&Across<1.2+Radius))return false;
   // No deletion or replacement of real canonical trees, debris, foliage or physical rocks.
   for(int32 J=-1;J<=1;++J)for(int32 I=-1;I<=1;++I){const FIntPoint Q=K+FIntPoint(I,J);
     for(const auto* List:{Near.Find(Q),CanopyPlans.Find(Q)}){if(!List)return false;for(const auto& P:*List){
      const double Existing=FMath::Max3(P.HeelRadiusM,P.HalfLengthM,P.HalfWidthM);
      if(FMath::Square(P.X-X)+FMath::Square(P.Y-Y)<FMath::Square(Radius+Existing+.12))return false;
     }}
   }
   return true;
  };
  const auto Habitat=[&](double X,double Y){return Read(Field,Terrain,X,Y);};
  const auto Sample=[&](double X,double Y){return Terrain.Query(X,Y);};
  DryPlan Desired=PlanDryTile(Seed,K.X,K.Y,Forms,Habitat,Sample,Clear);
  const DryPlan* Former=Frozen.Find(K);if(Former&&!SamePlan(*Former,Desired)){Failed=true;UE_LOG(LogTemp,Error,TEXT("STUDIO_RIVERROCK_FAIL deterministic reentry tile=%d,%d"),K.X,K.Y);FPlatformMisc::RequestExitWithStatus(false,1);return;}
  if(!Former)Frozen.Add(K,Desired);
  auto& Resident=Residents.Add(K);bool NativeOK=true;
  for(const auto& P:Desired.Seats){
   const auto FormIt=std::find_if(Forms.begin(),Forms.end(),[&](const QualifiedForm& F){return F.Id==P.FormId;});const auto* Src=Sources.FindByPredicate([&](const FSource& F){return F.Id==P.FormId;});
   if(FormIt==Forms.end()||!Src||!Src->Mesh.IsValid()){NativeOK=false;break;}
   const double Co=FMath::Cos(P.Yaw),Si=FMath::Sin(P.Yaw);double MaxDelta=0.;
   for(const auto& C:FormIt->Columns){const double X=P.X+Co*C.X-Si*C.Y,Y=P.Y+Si*C.X+Co*C.Y;const auto Q=Sample(X,Y);
    const FTransform Frame=Owner.GetActorTransform();const FVector Point=Frame.TransformPosition(FVector(X*100.,Y*100.,Q.HeightM*100.));
    FHitResult Hit;if(!Q.Valid||Q.Wet||Q.Channel||!Surface.LineTraceComponent(Hit,Point+FVector(0,0,50.),Point-FVector(0,0,50.),FCollisionQueryParams::DefaultQueryParam)){NativeOK=false;break;}
    MaxDelta=FMath::Max(MaxDelta,FVector::Dist(Point,Hit.ImpactPoint));if(MaxDelta>1.5){NativeOK=false;break;}
   }
   if(!NativeOK)break;
   auto* Component=NewObject<UStaticMeshComponent>(&Owner);if(!Component){NativeOK=false;break;}
   Owner.AddInstanceComponent(Component);Component->SetupAttachment(&Surface);Component->SetMobility(EComponentMobility::Movable);Component->SetStaticMesh(Src->Mesh.Get());Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);Component->SetCanEverAffectNavigation(false);Component->RegisterComponent();
   Component->SetWorldTransform(FTransform(FRotator(0.,FMath::RadiansToDegrees(P.Yaw),0.),FVector(P.X*100.,P.Y*100.,P.Z*100.))*Owner.GetActorTransform());
   if(!Component->IsRegistered()||Component->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Component->CanEverAffectNavigation()){Owner.RemoveInstanceComponent(Component);Component->DestroyComponent();NativeOK=false;break;}
   Resident.Components.Add(Component);
   UE_LOG(LogTemp,Display,TEXT("STUDIO_RIVERROCK_SEAT tile=%d,%d id=%016llx source=%u root_m=%.8f,%.8f,%.8f yaw=%.8f crest_m=%.8f terrain_delta_cm=%.8f no_collision=1 no_nav=1"),K.X,K.Y,static_cast<uint64>(P.Id),P.FormId,P.X,P.Y,P.Z,P.Yaw,P.MaxCrest,MaxDelta);
  }
  if(!NativeOK){Retire(Owner,K);Failed=true;UE_LOG(LogTemp,Error,TEXT("STUDIO_RIVERROCK_FAIL physical registration tile=%d,%d"),K.X,K.Y);FPlatformMisc::RequestExitWithStatus(false,1);return;}
  UE_LOG(LogTemp,Display,TEXT("STUDIO_RIVERROCK_TILE tile=%d,%d habitat=%u clear_reject=%u support_reject=%u crest_reject=%u accepted=%d resident=%d reentry=%d dry_only=1"),K.X,K.Y,Desired.Habitat,Desired.ClearanceRejected,Desired.SupportRejected,Desired.CrestRejected,Resident.Components.Num(),Residents.Num(),Former!=nullptr);
  return;
 }
}
void FStudioRiverDryOwner::End(AActor& Owner){TArray<FIntPoint> Keys;Residents.GetKeys(Keys);for(const auto& Key:Keys)Retire(Owner,Key);Near.Empty();CanopyPlans.Empty();Frozen.Empty();Forms.clear();Sources.Empty();Active=false;}
}
