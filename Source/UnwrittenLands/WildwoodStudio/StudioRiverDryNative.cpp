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
#include "Math/RotationMatrix.h"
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
 for(std::size_t I=0;I<A.Seats.size();++I){const auto& P=A.Seats[I];const auto& Q=B.Seats[I];if(P.Id!=Q.Id||P.FormId!=Q.FormId||P.X!=Q.X||P.Y!=Q.Y||P.Z!=Q.Z||P.Yaw!=Q.Yaw||P.OpenSheet!=Q.OpenSheet||P.XAxis.X!=Q.XAxis.X||P.XAxis.Y!=Q.XAxis.Y||P.XAxis.Z!=Q.XAxis.Z||P.YAxis.X!=Q.YAxis.X||P.YAxis.Y!=Q.YAxis.Y||P.YAxis.Z!=Q.YAxis.Z||P.Normal.X!=Q.Normal.X||P.Normal.Y!=Q.Normal.Y||P.Normal.Z!=Q.Normal.Z)return false;}return true;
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
  const FString Columns=Dir/Row[2];const bool Open=Row[4]==TEXT("ACTUAL_OPEN_SHEET_OPTICALLY_REVIEWED_DRY");
  if(!MatchFile(Columns,Row[3])||(!Open&&Row[4]!=TEXT("ACTUAL_SOLID_COLUMNS_OPTICALLY_REVIEWED_DRY"))||(Open&&Id>3))return false;
  if(Open&&(!RiverRockApproval::OpenSheetOpticalEnabled||!MatchFile(Dir/TEXT("StudioRiverRockOpenNativeOptical.json"),RiverRockApproval::OpenSheetReceiptSHA1)))return false;
  FString Data;if(!FFileHelper::LoadFileToString(Data,*Columns))return false;TArray<FString> Points;Data.ParseIntoArrayLines(Points,true);
  if(Points.Num()<13||Points.Num()>513||Points[0]!=TEXT("x_m\ty_m\tlower_m\tupper_m"))return false;
  QualifiedForm FormData;FormData.Id=Id;FormData.Kind=NativeForm(Id);const FBox B=Mesh->GetBounds().GetBox();const FVector Size=B.GetSize()*.01;
  FormData.Envelope={Size.X,Size.Y,Size.Z,true};FormData.MinX=B.Min.X*.01;FormData.MaxX=B.Max.X*.01;FormData.MinY=B.Min.Y*.01;FormData.MaxY=B.Max.Y*.01;FormData.MaxZ=B.Max.Z*.01;
  FormData.OwnerReview=FormData.OpticalReview=FormData.FullNativeGeometry=FormData.DrySupportReview=true;FormData.OpenSheetReview=Open;
  for(int32 I=1;I<Points.Num();++I){TArray<FString> V;Points[I].ParseIntoArray(V,TEXT("\t"),false);OccupiedColumn C;
   if(V.Num()!=4||!LexTryParseString(C.X,*V[0])||!LexTryParseString(C.Y,*V[1])||!LexTryParseString(C.Lower,*V[2])||!LexTryParseString(C.Upper,*V[3])||(!Open&&C.Upper-C.Lower<=.0001)||(Open&&FMath::Abs(C.Upper-C.Lower)>.0001))return false;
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
   const double Co=FMath::Cos(P.Yaw),Si=FMath::Sin(P.Yaw);double MaxDelta=0.;unsigned Visible=0,Interior=0;
   const auto Points=P.OpenSheet?MarkNativeSheetRim(FormIt->Columns,FormIt->Envelope):std::vector<ThinSheetPoint>{};std::size_t ColumnIndex=0;if(P.OpenSheet&&Points.size()!=FormIt->Columns.size()){NativeOK=false;break;}
   for(const auto& C:FormIt->Columns){const double X=P.X+Co*C.X-Si*C.Y,Y=P.Y+Si*C.X+Co*C.Y;
    const FTransform Frame=Owner.GetActorTransform();
    for(int32 Endpoint=0;Endpoint<2;++Endpoint){
     const double H=Endpoint==0?C.Lower:C.Upper;
     const double AX=P.OpenSheet?P.X+P.XAxis.X*C.X+P.YAxis.X*C.Y+P.Normal.X*H:X;
     const double AY=P.OpenSheet?P.Y+P.XAxis.Y*C.X+P.YAxis.Y*C.Y+P.Normal.Y*H:Y;
     const auto Actual=Sample(AX,AY);
     const FVector Point=Frame.TransformPosition(FVector(AX*100.,AY*100.,Actual.HeightM*100.));
     FHitResult Hit;if(!Actual.Valid||Actual.Wet||Actual.Channel||Actual.DepthM>.001||!Surface.LineTraceComponent(Hit,Point+FVector(0,0,50.),Point-FVector(0,0,50.),FCollisionQueryParams::DefaultQueryParam)){NativeOK=false;break;}
     'MaxDelta=FMath::Max(MaxDelta,FVector::Dist(Point,Hit.ImpactPoint));if(MaxDelta>1.5){NativeOK=false;break;}
     if(P.OpenSheet){
      const double SheetHeight=P.Z+P.XAxis.Z*C.X+P.YAxis.Z*C.Y+P.Normal.Z*H;
      const double Difference=SheetHeight-Frame.InverseTransformPosition(Hit.ImpactPoint).Z*.01;
      const bool Rim=Points[ColumnIndex].Rim;
      if(Difference< -.03000001||Difference>.10000001||(Rim&&Difference>.01000001)){NativeOK=false;break;}
      if(!Rim&&Endpoint==1){++Interior;if(Difference>=.003)++Visible;}
     }'
    }
    if(!NativeOK)break;
    ++ColumnIndex;
   }
   if(!NativeOK||(P.OpenSheet&&(Interior<24||Visible*2<Interior))){NativeOK=false;break;}
   auto* Component=NewObject<UStaticMeshComponent>(&Owner);if(!Component){NativeOK=false;break;}
   Owner.AddInstanceComponent(Component);Component->SetupAttachment(&Surface);Component->SetMobility(EComponentMobility::Movable);Component->SetStaticMesh(Src->Mesh.Get());Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);Component->SetCanEverAffectNavigation(false);Component->RegisterComponent();
   const auto Axis=[](ThinSheetAxis A){return FVector(A.X,A.Y,A.Z);};
   const FQuat Rotation=P.OpenSheet?FRotationMatrix::MakeFromXY(Axis(P.XAxis),Axis(P.YAxis)).ToQuat():FRotator(0.,FMath::RadiansToDegrees(P.Yaw),0.).Quaternion();
   const FTransform DesiredPose=FTransform(Rotation,FVector(P.X*100.,P.Y*100.,P.Z*100.))*Owner.GetActorTransform();
   Component->SetWorldTransform(DesiredPose);
   if(!Component->IsRegistered()||Component->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Component->CanEverAffectNavigation()||!Component->GetComponentTransform().Equals(DesiredPose,.001)){Owner.RemoveInstanceComponent(Component);Component->DestroyComponent();NativeOK=false;break;}
   Resident.Components.Add(Component);
   UE_LOG(LogTemp,Display,TEXT("STUDIO_RIVERROCK_SEAT tile=%d,%d id=%016llx source=%u root_m=%.8f,%.8f,%.8f yaw=%.8f crest_m=%.8f terrain_delta_cm=%.8f open_sheet=%d no_collision=1 no_nav=1"),K.X,K.Y,static_cast<uint64>(P.Id),P.FormId,P.X,P.Y,P.Z,P.Yaw,P.MaxCrest,MaxDelta,int32(P.OpenSheet));
  }
  if(!NativeOK){Retire(Owner,K);Failed=true;UE_LOG(LogTemp,Error,TEXT("STUDIO_RIVERROCK_FAIL physical registration tile=%d,%d"),K.X,K.Y);FPlatformMisc::RequestExitWithStatus(false,1);return;}
  UE_LOG(LogTemp,Display,TEXT("STUDIO_RIVERROCK_TILE tile=%d,%d habitat=%u clear_reject=%u support_reject=%u crest_reject=%u accepted=%d resident=%d reentry=%d dry_only=1"),K.X,K.Y,Desired.Habitat,Desired.ClearanceRejected,Desired.SupportRejected,Desired.CrestRejected,Resident.Components.Num(),Residents.Num(),Former!=nullptr);
  return;
 }
}
void FStudioRiverDryOwner::End(AActor& Owner){TArray<FIntPoint> Keys;Residents.GetKeys(Keys);for(const auto& Key:Keys)Retire(Owner,Key);Near.Empty();CanopyPlans.Empty();Frozen.Empty();Forms.clear();Sources.Empty();Active=false;}
}
