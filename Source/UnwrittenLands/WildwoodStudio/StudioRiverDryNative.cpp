#include "StudioRiverDryNative.h"
#include "Async/Async.h"
#include "PhysicsEngine/BodySetup.h"
#include <sstream>
#if __has_include("StudioRiverSedimentPrivate.h")
#include "StudioRiverSedimentPrivate.h"
#else
namespace WildwoodStudio::RiverSuccession::SedimentApproval {inline constexpr bool Approved=false;inline constexpr const TCHAR* ReceiptSHA1=TEXT("");inline constexpr const TCHAR* TerrainManifestSHA1=TEXT("");}
#endif
#include "StudioRiverShoreContactQuery.h"
#include "StudioRiverSmallRockNativeWitness.h"
#if __has_include("StudioRiverSmall008Private.h")
#include "StudioRiverSmall008Private.h"
#else
namespace WildwoodStudio::RiverSuccession::Small008Approval {inline constexpr bool Approved=false;inline constexpr const TCHAR* ReceiptSHA1=TEXT("");}
#endif
#include "StudioRiverOrnamentalClearance.h"
#include "StudioRiverRockApproval.h"
#include "StudioRoute.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "StaticMeshResources.h"
#include "Rendering/NaniteResources.h"
#include "StaticMeshAttributes.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "Misc/App.h"
#include "HAL/PlatformTime.h"
#include <iterator>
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
 if(!Owner.HasAuthority()||!WildwoodStudio::Visiting(Owner.GetWorld())||(!WildwoodStudio::RiverRockDryCommandScope()&&!WildwoodStudio::HanamiPreview02ArtOverhaul()))return false;
 if(!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir))return false;FPaths::NormalizeDirectoryName(Dir);return true;
#else
 (void)Owner;(void)Dir;return false;
#endif
}
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
constexpr int32 Side=19;
struct FColumn {double Low=1.e30,High=-1.e30;int32 Hits=0;};
struct FReadback {std::vector<OccupiedColumn> Columns,AllHits;int32 SourceTriangles=0,ProjectedTriangles=0,EmptyColumns=0,ThinColumns=0;FBox SourceBounds=FBox(ForceInit);};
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
 for(int32 J=0;J<Side;++J)for(int32 I=0;I<Side;++I){const auto& Cell=Grid[J][I];if(!Cell.Hits){++Out.EmptyColumns;continue;}const OccupiedColumn C{Low.X+(I+.5)*Span.X/Side,Low.Y+(J+.5)*Span.Y/Side,Cell.Low,Cell.High};Out.AllHits.push_back(C);if(Cell.High-Cell.Low<=.0001){++Out.ThinColumns;continue;}Out.Columns.push_back(C);}
 return !Out.AllHits.empty()&&Out.SourceTriangles==Desc->Triangles().Num();
}
bool ExactOpenColumns(UStaticMesh& Mesh,const QualifiedForm& FormData,int32 ExpectedTriangles)
{
    FReadback Actual;if(!ReadGeometry(Mesh,Actual)||Actual.SourceTriangles!=ExpectedTriangles||
       Actual.ThinColumns!=int32(FormData.Columns.size())||Actual.AllHits.size()!=FormData.Columns.size()||!Actual.Columns.empty())return false;
    // Actual source TSV was emitted at 8 decimal metres. Bound only this
    // known serialization quantization, and independently recompute each native hit.
    for(std::size_t I=0;I<Actual.AllHits.size();++I){
        const auto& A=Actual.AllHits[I];const auto& B=FormData.Columns[I];
        if(std::max({std::abs(A.X-B.X),std::abs(A.Y-B.Y),std::abs(A.Lower-B.Lower),std::abs(A.Upper-B.Upper)})>1.e-8)return false;
    }
    return true;
}
#endif
enum class ELiveClear:uint8 {Clear,Blocked,Missing};
using FPlanRows=TMap<FIntPoint,std::vector<ForestArt::Placement>>;
struct FShoreInterleaveReadback {unsigned Roots=0,Rejected=0;double CrestLimitM=.10;uint64 BlockId=0;unsigned BlockRole=unsigned(ForestArt::Role::Count);const TCHAR* Reason=TEXT("none");};
ELiveClear Block(FShoreInterleaveReadback& Proof,const ForestArt::FSeatedItem& Item,const TCHAR* Reason){
 Proof.BlockId=Item.Id;Proof.BlockRole=unsigned(Item.Kind);Proof.Reason=Reason;return ELiveClear::Blocked;
}
// Conservative separating axis test of the real transformed 3D source box's
// horizontal projection against a current native component world AABB. Never
// infer an empty area from sparse gravel source columns. Keep margin in cm.
bool ShoreProjectedOverlap(const FBox& Source,const FTransform& Pose,const FBox& Target){
 if(!Source.IsValid||!Target.IsValid||Pose.ContainsNaN())return true;
 const FVector A=Pose.TransformPosition(Source.GetCenter()),B=Target.GetCenter(),E=Source.GetExtent(),T=Target.GetExtent();
 const FVector Ax=Pose.TransformVector(FVector(E.X,0,0)),Ay=Pose.TransformVector(FVector(0,E.Y,0)),Az=Pose.TransformVector(FVector(0,0,E.Z));
 const FVector2D D(B.X-A.X,B.Y-A.Y);
 const FVector2D X(Ax.X,Ax.Y),Y(Ay.X,Ay.Y),Z(Az.X,Az.Y);
 for(const FVector2D Raw:{FVector2D(1,0),FVector2D(0,1),FVector2D(-X.Y,X.X),FVector2D(-Y.Y,Y.X),FVector2D(-Z.Y,Z.X)}){
  if(Raw.SizeSquared()<1.e-8)continue;
  const auto N=Raw.GetSafeNormal();
  const double RA=FMath::Abs(FVector2D::DotProduct(X,N))+FMath::Abs(FVector2D::DotProduct(Y,N))+FMath::Abs(FVector2D::DotProduct(Z,N))+12.;
  const double RB=FMath::Abs(N.X)*T.X+FMath::Abs(N.Y)*T.Y;
  if(FMath::Abs(FVector2D::DotProduct(D,N))>RA+RB)return false;
 }
 return true;
}
ELiveClear LiveClearance(const FIntPoint& K,const FBox& Envelope,const FStudioRiverDryOwner::FTileMap& LiveNear,const FStudioRiverDryOwner::FTileMap& LiveCanopy,
 const FPlanRows& NearPlans,const FPlanRows& FarPlans,UPrimitiveComponent& Surface,const AdaptiveMesh& Terrain,
 const FBox& SourceBounds,const FTransform& SourcePose,
 const FTransform& Frame,bool AllowOrnamental,double PlanCrestM,FShoreInterleaveReadback& Proof)
{
    for(const auto* Map:{&LiveNear,&LiveCanopy})for(int32 J=-1;J<=1;++J)for(int32 I=-1;I<=1;++I){
        const auto* Entry=Map->Find(K+FIntPoint(I,J));
        if(!Entry||!Entry->IsValid()||unsigned((**Entry).SeatedItems.Num())!=(**Entry).Instances)return ELiveClear::Missing;
        for(const auto& Item:(**Entry).SeatedItems){
            auto* Native=Item.Component.Get();if(!Native||!Native->IsRegistered())return ELiveClear::Missing;
            if(auto* Static=Cast<UHierarchicalInstancedStaticMeshComponent>(Native)){
                FTransform T;if(Item.StaticIndex<0||!Static->GetStaticMesh()||!Static->GetInstanceTransform(Item.StaticIndex,T,true))return ELiveClear::Missing;
                const FBox ActualBounds=Static->GetStaticMesh()->GetBoundingBox().TransformBy(T);
                const bool ExactVisualOnly=AllowOrnamental&&Static->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&!Item.PhysicalCollider.IsValid();
                if(ActualBounds.Intersect(Envelope)&&(!ExactVisualOnly||ShoreProjectedOverlap(SourceBounds,SourcePose,ActualBounds))){
                    if(!AllowOrnamental)return Block(Proof,Item,TEXT("legacy_static_bounds"));
                    const auto& Plans=Map==&LiveNear?NearPlans:FarPlans;
                    const auto* Rows=Plans.Find(K+FIntPoint(I,J));if(!Rows)return ELiveClear::Missing;
                    const auto Found=std::find_if(Rows->begin(),Rows->end(),[&](const ForestArt::Placement& P){return P.Id==Item.Id;});
                    if(Found==Rows->end()||Found->Kind!=Item.Kind||Found->Variant!=Item.Variant)return ELiveClear::Missing;
                    const bool Nonphysical=ShoreOrnamentalPlan(*Found)&&!Item.PhysicalCollider.IsValid()&&Static->GetOwner()==Surface.GetOwner()&&
                         Static->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&!Static->CanEverAffectNavigation()&&!Static->GetGenerateOverlapEvents()&&Static->ComponentHasTag(TEXT("GroundContactRooted"));
                    if(!Nonphysical){++Proof.Rejected;return Block(Proof,Item,TEXT("protected_role_or_native_collision"));}
                    const FVector Heel=T.TransformPosition(Item.SourceHeel);
                    const FVector Local=Frame.InverseTransformPosition(Heel)*.01;
                    const auto Ground=Terrain.Query(Local.X,Local.Y);
                    FHitResult Hit;FCollisionQueryParams RootParams(SCENE_QUERY_STAT(StudioRiverRockOrnamental),true);
                    const FVector Expected=Frame.TransformPosition(FVector(Local.X*100.,Local.Y*100.,Ground.HeightM*100.));
                    const bool DryRoot=Ground.Valid&&!Ground.Wet&&!Ground.Channel&&Ground.DepthM<=.001;
                    const bool SameHeel=FVector::DistSquared2D(Heel,Item.InitialHeelWorld)<=1.5*1.5;
                    const bool SameEmbed=FMath::Abs(Item.EmbedCm-Found->EmbedM*100.)<=.01;
                    ShoreContactReadback RootProof;
                    const bool TraceRoot=DryRoot&&SameHeel&&SameEmbed&&ExactShoreTerrainContact(Surface,Heel+FVector(0,0,50.),Heel-FVector(0,0,50.),RootParams,Hit,RootProof);
                    if(DryRoot&&SameHeel&&SameEmbed&&!TraceRoot){UE_LOG(LogTemp,Display,TEXT("STUDIO_SHORE_CONTACT_PAIR_HOLD role=root id=%016llx component_hit=%d component_block=%d component_identity=%d world_hit=%d world_block=%d world_identity=%d response_blocks=%d pair_delta_cm=%.6f"),static_cast<uint64>(Item.Id),int32(RootProof.ComponentReported),int32(RootProof.ComponentBlocking),int32(RootProof.ComponentIdentity),int32(RootProof.WorldReported),int32(RootProof.WorldBlocking),int32(RootProof.WorldIdentity),int32(RootProof.SurfaceBlocks),RootProof.DeltaCm);}
                    const bool QueryRoot=TraceRoot&&FVector::Distance(Expected,Hit.ImpactPoint)<=1.5;
                    const bool SeatRoot=TraceRoot&&FMath::Abs(Heel.Z-Hit.ImpactPoint.Z+Item.EmbedCm)<=1.5;
                    const bool RootSupported=DryRoot&&SameHeel&&SameEmbed&&TraceRoot&&QueryRoot&&SeatRoot;
                    const FVector Extents=ActualBounds.GetSize()*.01;
                    const double Limit=ShoreOrnamentalCrestLimitM(Extents.X,Extents.Y,(ActualBounds.Max.Z-Hit.ImpactPoint.Z)*.01,RootSupported,Nonphysical);
                    if(!ShoreOrnamentalCrestFits(Limit,PlanCrestM)){++Proof.Rejected;return Block(Proof,Item,RootSupported?TEXT("plant_extent_or_crest"):!DryRoot?TEXT("native_plant_root_not_dry"):!SameHeel?TEXT("native_plant_heel_identity"):!SameEmbed?TEXT("native_plant_embed_identity"):!TraceRoot?TEXT("native_plant_root_trace"):!QueryRoot?TEXT("native_plant_terrain_delta"):TEXT("native_plant_seat_error"));}
                    ++Proof.Roots;Proof.CrestLimitM=FMath::Min(Proof.CrestLimitM,Limit);
                    // The shallow veneer can surround a real rooted blade.
                    // Existing root, collision, transform and stock untouched.
                }
            }else if(auto* Skin=Cast<UInstancedSkinnedMeshComponent>(Native)){
                FTransform T;if(!Item.SkinId.IsValid()||!Skin->GetInstanceTransform(Item.SkinId,T,true)||!Skin->GetSkinnedAsset())return ELiveClear::Missing;
                const FVector Heel=T.TransformPosition(Item.SourceHeel);
                // Overhanging foliage is not an entire solid crown. Protect
                // the actual native rooted stem and separate registered trunk.
                if(Envelope.ExpandBy(FVector(35.,35.,20.)).IsInsideOrOn(Heel))return Block(Proof,Item,TEXT("skinned_root"));
                if(ForestArt::Mature(Item.Kind)&&!Item.PhysicalCollider.IsValid())return ELiveClear::Missing;
            }else return ELiveClear::Missing;
            if(auto* Proxy=Item.PhysicalCollider.Get()){
                if(!Proxy->IsRegistered())return ELiveClear::Missing;
                if(Proxy->Bounds.GetBox().Intersect(Envelope))return Block(Proof,Item,TEXT("physical_proxy"));
            }
        }
    }
    return ELiveClear::Clear;
}
bool SamePlan(const DryPlan& A,const DryPlan& B){
 if(A.Seats.size()!=B.Seats.size())return false;
 for(std::size_t I=0;I<A.Seats.size();++I){const auto& P=A.Seats[I];const auto& Q=B.Seats[I];if(P.Id!=Q.Id||P.FormId!=Q.FormId||P.X!=Q.X||P.Y!=Q.Y||P.Z!=Q.Z||P.Yaw!=Q.Yaw||P.OpenSheet!=Q.OpenSheet||P.XAxis.X!=Q.XAxis.X||P.XAxis.Y!=Q.XAxis.Y||P.XAxis.Z!=Q.XAxis.Z||P.YAxis.X!=Q.YAxis.X||P.YAxis.Y!=Q.YAxis.Y||P.YAxis.Z!=Q.YAxis.Z||P.Normal.X!=Q.Normal.X||P.Normal.Y!=Q.Normal.Y||P.Normal.Z!=Q.Normal.Z||P.Scale!=Q.Scale||P.FittedPlane!=Q.FittedPlane)return false;}return true;
}
}
bool FStudioRiverDryOwner::Begin(AActor& Owner,bool NativeCC0){
 ShoreArt=WildwoodStudio::HanamiPreview02ArtOverhaul();
 ShoreBands=FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiShoreDepositBands"));
 if(ShoreBands){FString Dir,Value;if(!ShoreArt||!FApp::IsUnattended()||FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiShoreDepositBands="),Value)||!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir))return false;FPaths::NormalizeDirectoryName(Dir);if(FPaths::IsRelative(Dir)||!FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||(!HanamiPreview02ArtSurfaceRiparianScope()&&!FPaths::GetCleanFilename(Dir).Contains(TEXT("-ShoreBands-"),ESearchCase::CaseSensitive)))return false;}
 if(FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiS07BankShelf"))&&!FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02SedimentContour")))return false;
 if(!FParse::Param(FCommandLine::Get(),TEXT("StudioRiverRockDryTrial"))&&!ShoreArt)return true;
 if(FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02SedimentContour"))){
  FString Profile;if(!NativeCC0||!HanamiPreview02SedimentContour()||!ShoreBands||FParse::Param(FCommandLine::Get(),TEXT("StudioRiverRockDryTrial"))||!ProfileScope(Owner,Profile)||!BeginSediment(Owner,Profile))return false;
  if(FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiS07BankShelf"))){FString Extra;const bool Admitted=HanamiPreview02ArtSurfaceRiparianScope()&&HanamiPreview02GroupedScope()&&FApp::IsUnattended()&&!FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiS07BankShelf="),Extra);if(!BankShelf.Begin(Owner,Profile,Admitted))return false;}
  Active=SedimentActive=true;return true; // contour exclusively replaces this owner, not canonical terrain/vegetation
 }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 FString Dir;if(!NativeCC0||!ProfileScope(Owner,Dir)||!RiverRockApproval::Enabled||RiverRockApproval::QualifiedModels<1||RiverRockApproval::QualifiedModels>3||!RiverRockApproval::OpenSheetOpticalEnabled)return false;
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
  if(!LexTryParseString(Id,*Row[1])||!Id||Id>3||!LexTryParseString(Triangles,*Row[5])||Triangles<=0||!LexTryParseString(RenderTriangles,*Row[6])||RenderTriangles<=0)return false;
  if(Sources.ContainsByPredicate([Id](const FSource& S){return S.Id==Id;}))return false;
  const FString Name=Names[Id-1];if(Row[2]!=Name+TEXT("-columns.tsv"))return false;
  const FString Src=FString::Printf(TEXT("Content/Realistic_RiverRock/Meshs/Rocks/%s.uasset"),*Name);
  if(!Packages.Contains(Src))return false;
  const FString Object=FString::Printf(TEXT("/Game/Realistic_RiverRock/Meshs/Rocks/%s.%s"),*Name,*Name);
  UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*Object);if(!Mesh||Mesh->GetPathName()!=Object)return false;
  if(Mesh->IsCompiling()){TArray<UStaticMesh*> Pending={Mesh};FStaticMeshCompilingManager::Get().FinishCompilation(Pending);}
  const FMeshDescription* Desc=Mesh->GetMeshDescription(0);
  if(Mesh->IsCompiling()||!Desc||Desc->Triangles().Num()!=Triangles||Mesh->GetNumTriangles(0)!=RenderTriangles||!Mesh->GetRenderData()||!Mesh->GetRenderData()->HasValidNaniteData()||!Mesh->GetRenderData()->NaniteResourcesPtr)return false;
  // The compiled receipt pins the original actual native source-column sidecar
  // and source package graph. Nothing is inferred from source names or AABBs.
  const FString Columns=Dir/Row[2];const bool Open=Row[4]==TEXT("ACTUAL_OPEN_SHEET_OPTICALLY_REVIEWED_DRY");
  if(!Open)return false; // No solid source or 004 actually qualified.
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
  if(!FormData.Valid()||!ExactOpenColumns(*Mesh,FormData,Triangles))return false;Forms.push_back(MoveTemp(FormData));FSource S;S.Id=Id;S.Mesh.Reset(Mesh);Sources.Add(MoveTemp(S));
  UE_LOG(LogTemp,Display,TEXT("STUDIO_RIVERROCK_SOURCE id=%u object=%s triangles=%d native_render=%d columns=%d exact_receipt=1 native_scale=1 native_columns_recomputed=1"),Id,*Object,Triangles,RenderTriangles,Points.Num()-1);
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiShoreSmall008Witness"))){
  FString Value;if(!ShoreArt||!FApp::IsUnattended()||!Dir.Contains(TEXT("-Small008Witness-"),ESearchCase::CaseSensitive)||FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiShoreSmall008Witness="),Value)||!Small008Approval::Approved)return false;
  const FString Seal=Dir/TEXT("StudioRiverSmall008Approval.tsv");if(!MatchFile(Seal,Small008Approval::ReceiptSHA1))return false;
  FString Data;if(!FFileHelper::LoadFileToString(Data,*Seal))return false;TArray<FString> Rows;Data.ParseIntoArrayLines(Rows,true);
  if(Rows.Num()!=9||Rows[0]!=TEXT("RIVER_SMALL008_COLLISION_RESEARCH_ONLY"))return false;
  const TCHAR* Exact[]={TEXT("Content/Realistic_RiverRock/Materials/MF/MF_Material.uasset"),TEXT("Content/Realistic_RiverRock/Materials/MF/MF_NormalStrength.uasset"),TEXT("Content/Realistic_RiverRock/Materials/Master/M_Rock.uasset"),TEXT("Content/Realistic_RiverRock/Materials/Rocks/MI_smallRock_008.uasset"),TEXT("Content/Realistic_RiverRock/Meshs/Rocks/SM_smallRock_008.uasset"),TEXT("Content/Realistic_RiverRock/Textures/Rocks/T_smallRock_008_D.uasset"),TEXT("Content/Realistic_RiverRock/Textures/Rocks/T_smallRock_008_N.uasset"),TEXT("Content/Realistic_RiverRock/Textures/Rocks/T_smallRock_008_ORM.uasset")};
  TSet<FString> Seen;for(int32 I=1;I<Rows.Num();++I){TArray<FString> Row;Rows[I].ParseIntoArray(Row,TEXT("|"),false);if(Row.Num()!=2||Seen.Contains(Row[0])||!std::any_of(std::begin(Exact),std::end(Exact),[&](const TCHAR* P){return Row[0]==P;})||!MatchFile(FPaths::ProjectDir()/Row[0],Row[1]))return false;Seen.Add(Row[0]);}
  const TCHAR* Object=TEXT("/Game/Realistic_RiverRock/Meshs/Rocks/SM_smallRock_008.SM_smallRock_008");auto* Mesh=LoadObject<UStaticMesh>(nullptr,Object);if(!Mesh||Mesh->GetPathName()!=Object)return false;
  if(Mesh->IsCompiling()){TArray<UStaticMesh*> Pending={Mesh};FStaticMeshCompilingManager::Get().FinishCompilation(Pending);}if(Mesh->IsCompiling())return false;Small008.Reset(Mesh);
  UE_LOG(LogTemp,Display,TEXT("STUDIO_SHORE_SMALL008_ADMISSION exact_package_closure=8 private=1 collision_research_only=1 release=0"));
 }
 Active=true;UE_LOG(LogTemp,Display,TEXT("STUDIO_RIVERROCK_ADMISSION models=%d private=1 dry_only=1 collision=0 hydraulic_change=0"),Sources.Num());
 if(ShoreArt){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SHORE_ART_ADMISSION purchased_models=%d native_scale=1 tile_cap=%u resident_cap=%u dry_actual_support=1 wet_geometry_unchanged=1 release=0"),Sources.Num(),ShoreTileCap,ShoreResidentTileCap);}return true;
#else
 (void)Owner;(void)NativeCC0;return false;
#endif
}
void FStudioRiverDryOwner::Remember(FIntPoint Key,bool IsCanopy,const ForestArt::TilePlan& Plan){if(Active)(IsCanopy?CanopyPlans:Near).Add(Key,Plan.Items);}
void FStudioRiverDryOwner::Forget(AActor& Owner,FIntPoint Key,bool IsCanopy){if(!Active)return;if(BankShelf.Active())BankShelf.InvalidateHalo(Key);if(SedimentActive&&FMath::Max(FMath::Abs(Key.X-SedimentKey.X),FMath::Abs(Key.Y-SedimentKey.Y))<=1){SedimentDrop=true;if(SedimentReady){ClearSedimentPending();SedimentReady=false;}}(IsCanopy?CanopyPlans:Near).Remove(Key);for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X)Retire(Owner,Key+FIntPoint(X,Y));}
void FStudioRiverDryOwner::Retire(AActor& Owner,FIntPoint Key){if(auto* Old=Residents.Find(Key)){for(auto& Ref:Old->Components)if(auto* Component=Ref.Get()){Owner.RemoveInstanceComponent(Component);Component->DestroyComponent();}Residents.Remove(Key);UE_LOG(LogTemp,Display,TEXT("STUDIO_RIVERROCK_RETIRE tile=%d,%d"),Key.X,Key.Y);}}
bool FStudioRiverDryOwner::Advance(AActor& Owner,UPrimitiveComponent& Surface,const FVector2D& Walker,const FVector2D& Spawn,double SpawnYaw,double Now,uint64 Seed,const TerrainField& Field,const AdaptiveMesh& Terrain,const FTileMap& LiveNear,const FTileMap& LiveCanopy){
 if(!Active||Failed)return false;
 if(BankShelf.Active()){
  const auto ClearShelf=[&](const FBox& Envelope,const FTransform& Pose,const FBox& Bounds)->int32{
   const auto Frame=Surface.GetComponentTransform();const auto Local=Frame.InverseTransformPosition(Envelope.GetCenter())*.01;
   const FIntPoint Key(int32(FMath::FloorToInt(Local.X/16.)),int32(FMath::FloorToInt(Local.Y/16.)));
   FShoreInterleaveReadback Proof;const auto C=LiveClearance(Key,Envelope,LiveNear,LiveCanopy,Near,CanopyPlans,Surface,Terrain,Bounds,Pose,Frame,false,1.486,Proof);
   if(C==ELiveClear::Blocked){UE_LOG(LogTemp,Display,TEXT("STUDIO_S07_SHELF_ROOT_PROP_HOLD role=%u id=%016llx reason=%s"),Proof.BlockRole,Proof.BlockId,Proof.Reason);return -1;}
   return C==ELiveClear::Clear?1:0;
  };
  if(BankShelf.Advance(Owner,Surface,Terrain,Seed,Walker,ClearShelf))return true;
 }
 if(SedimentActive)return AdvanceSediment(Owner,Surface,Walker,Spawn,SpawnYaw,Seed,Terrain,LiveNear,LiveCanopy);if(Now<Next)return false;Next=Now+.18;
 if(!FMath::IsFinite(Walker.X+Walker.Y)||FMath::Abs(Walker.X)>=256.||FMath::Abs(Walker.Y)>=256.)return false;
 const FIntPoint Focus(int32(FMath::FloorToInt(Walker.X/16.)),int32(FMath::FloorToInt(Walker.Y/16.)));
 const int32 RadiusTiles=ShoreArt?2:1;
 TArray<FIntPoint> Keys;Residents.GetKeys(Keys);
 Keys.Sort([](const FIntPoint& A,const FIntPoint& B){return A.X!=B.X?A.X<B.X:A.Y<B.Y;});
 for(const auto& K:Keys)if(FMath::Max(FMath::Abs(K.X-Focus.X),FMath::Abs(K.Y-Focus.Y))>RadiusTiles){Retire(Owner,K);return true;}
 unsigned HaloNotReady=0;
 for(int32 Ring=0;Ring<=RadiusTiles;++Ring)for(int32 Dy=-Ring;Dy<=Ring;++Dy)for(int32 Dx=-Ring;Dx<=Ring;++Dx){
  if(FMath::Max(FMath::Abs(Dx),FMath::Abs(Dy))!=Ring)continue;const FIntPoint K=Focus+FIntPoint(Dx,Dy);
  if(Residents.Num()>=int32(ShoreArt?ShoreResidentTileCap:DryResidentTileCap)||Residents.Contains(K)||K.X<=-16||K.Y<=-16||K.X>=15||K.Y>=15)continue;
  bool Ready=true;for(int32 J=-1;J<=1;++J)for(int32 I=-1;I<=1;++I){const FIntPoint Q=K+FIntPoint(I,J);const auto* N=LiveNear.Find(Q);const auto* C=LiveCanopy.Find(Q);Ready=Ready&&Near.Contains(Q)&&CanopyPlans.Contains(Q)&&N&&C&&N->IsValid()&&C->IsValid()&&unsigned((**N).SeatedItems.Num())==(**N).Instances&&unsigned((**C).SeatedItems.Num())==(**C).Instances;}if(!Ready){++HaloNotReady;continue;}
  unsigned SoftEnvelopeChecks=0,ProtectedEnvelopeChecks=0,SpawnRejects=0;std::array<unsigned,unsigned(ForestArt::Role::Count)> BlockedRoles{};
  const auto Clear=[&](double X,double Y,double Radius){
   const FVector2D D=FVector2D(X,Y)-Spawn;const double Yaw=FMath::DegreesToRadians(SpawnYaw),Along=D.X*FMath::Cos(Yaw)+D.Y*FMath::Sin(Yaw),Across=FMath::Abs(D.X*FMath::Sin(Yaw)-D.Y*FMath::Cos(Yaw));
   if(D.SizeSquared()<FMath::Square(3.+Radius)||(Along>-Radius&&Along<16.+Radius&&Across<1.2+Radius)){++SpawnRejects;return false;}
   // No deletion or replacement of real canonical trees, debris, foliage or physical rocks.
   for(int32 J=-1;J<=1;++J)for(int32 I=-1;I<=1;++I){const FIntPoint Q=K+FIntPoint(I,J);
     for(const auto* List:{Near.Find(Q),CanopyPlans.Find(Q)}){if(!List)return false;for(const auto& P:*List){
      const double Existing=FMath::Max3(P.HeelRadiusM,P.HalfLengthM,P.HalfWidthM);
      if(FMath::Square(P.X-X)+FMath::Square(P.Y-Y)<FMath::Square(Radius+Existing+.12)){
         if(ShoreArt&&ShoreOrnamentalPlan(P)){++SoftEnvelopeChecks;continue;}
         ++ProtectedEnvelopeChecks;if(unsigned(P.Kind)<BlockedRoles.size())++BlockedRoles[unsigned(P.Kind)];return false;
        }
     }}
   }
   return true;
  };
  const auto ClearTrueFootprint=[&](const ShoreFootprint& Foot){
   const FVector2D D=FVector2D(Foot.X,Foot.Y)-Spawn;const double Yaw=FMath::DegreesToRadians(SpawnYaw),Along=D.X*FMath::Cos(Yaw)+D.Y*FMath::Sin(Yaw),Across=FMath::Abs(D.X*FMath::Sin(Yaw)-D.Y*FMath::Cos(Yaw));
   const double Radius=Foot.Radius;
   // Arrival and traversable reserve remains the same broad safety envelope.
   if(D.SizeSquared()<FMath::Square(3.+Radius)||(Along>-Radius&&Along<16.+Radius&&Across<1.2+Radius)){++SpawnRejects;return false;}
   for(int32 J=-1;J<=1;++J)for(int32 I=-1;I<=1;++I){const FIntPoint Q=K+FIntPoint(I,J);
    for(const auto* List:{Near.Find(Q),CanopyPlans.Find(Q)}){if(!List)return false;for(const auto& P:*List){
     const double Existing=FMath::Max3(P.HeelRadiusM,P.HalfLengthM,P.HalfWidthM);
     if(Foot.DistanceSquared(P.X,P.Y)<FMath::Square(Existing+.12)){
      if(ShoreOrnamentalPlan(P)){++SoftEnvelopeChecks;continue;}
      ++ProtectedEnvelopeChecks;if(unsigned(P.Kind)<BlockedRoles.size())++BlockedRoles[unsigned(P.Kind)];return false;
     }
    }}
   }return true;
  };
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
  if(Small008.IsValid()&&!Small008Attempted){
   BedrockTriangleSeat::Pose Seat;const FTransform Frame=Surface.GetComponentTransform();
   const auto Check=[&](const BedrockTriangleSeat::Pose& P,const FTransform& Native,const FBox& Envelope,const BedrockTriangleSeat::Fit& Fit){
    const auto Bounds=Small008->GetBoundingBox();const double Radius=std::hypot(FMath::Max(FMath::Abs(Bounds.Min.X),FMath::Abs(Bounds.Max.X)),FMath::Max(FMath::Abs(Bounds.Min.Y),FMath::Abs(Bounds.Max.Y)))*.01+.35;
    if(!Clear(P.X,P.Y,Radius))return false;FShoreInterleaveReadback Proof;
    if(LiveClearance(K,Envelope,LiveNear,LiveCanopy,Near,CanopyPlans,Surface,Terrain,Bounds,Native,Frame,false,Fit.Crest,Proof)!=ELiveClear::Clear)return false;
    for(const auto& Pair:Residents)for(const auto& Ref:Pair.Value.Components){auto* Other=Ref.Get();if(!Other||!Other->IsRegistered()||Other->Bounds.GetBox().Intersect(Envelope))return false;}
    return true;
   };
   if(SelectSmall008CurrentTile(Owner,*Small008.Get(),Terrain,K.X,K.Y,Check,Seat)){
    Small008Attempted=true;FSmall008ActualWitness W;Small008Passed=WitnessSmall008Native(Owner,Surface,*Small008.Get(),Terrain,Seat,W);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_SHORE_SMALL008_TERMINAL attempted=1 native_source=%d actual_terrain=%d hull_agrees=%d native_world=%d pass=%d persisted=0 release=0"),int32(W.SourceExact),int32(W.ActualTerrain),int32(W.AuthoredSimpleAgrees),int32(W.ActualWorldQuery),int32(Small008Passed));
   }
  }
#endif
  const auto Habitat=[&](double X,double Y){return Read(Field,Terrain,X,Y);};
  const auto Sample=[&](double X,double Y){return Terrain.Query(X,Y);};
  struct RockParent {double X,Y,Radius;uint64 Id;};std::vector<RockParent> Parents;
  if(ShoreBands){for(int32 J=-1;J<=1;++J)for(int32 I=-1;I<=1;++I){const auto Tile=K+FIntPoint(I,J);
   for(const auto* Map:{&LiveNear,&LiveCanopy}){const auto* Live=Map->Find(Tile);const auto* Plans=(Map==&LiveNear?Near:CanopyPlans).Find(Tile);if(!Live||!Live->IsValid()||!Plans)continue;
    for(const auto& Item:(**Live).SeatedItems){if(Item.Kind!=ForestArt::Role::Stone&&Item.Kind!=ForestArt::Role::Moss)continue;auto* Native=Cast<UHierarchicalInstancedStaticMeshComponent>(Item.Component.Get());if(!Native||!Native->IsRegistered()||!Native->GetStaticMesh()||Item.StaticIndex<0)continue;
     FTransform NativePose;if(!Native->GetInstanceTransform(Item.StaticIndex,NativePose,true))continue;
     const auto P=std::find_if(Plans->begin(),Plans->end(),[&](const auto& S){return S.Id==Item.Id&&S.Kind==Item.Kind&&S.Variant==Item.Variant;});if(P==Plans->end())continue;
     const FTransform Frame=Surface.GetComponentTransform();const auto Heel=Frame.InverseTransformPosition(NativePose.TransformPosition(Item.SourceHeel))*.01;
     if(FVector2D::Distance(FVector2D(Heel.X,Heel.Y),FVector2D(P->X,P->Y))>.02)continue;
     if(std::none_of(Parents.begin(),Parents.end(),[&](const auto& Q){return Q.Id==Item.Id;}))Parents.push_back({P->X,P->Y,std::clamp(P->HeelRadiusM,.05,3.8),Item.Id});
    }
   }
  }}
  const auto ParentHint=[&](double X,double Y){double Score=0.;for(const auto& P:Parents){const double D=std::hypot(X-P.X,Y-P.Y)-P.Radius;if(D<.35||D>4.)continue;Score=std::max(Score,std::clamp(1.-std::abs(D-1.65)/2.35,0.,1.));}return Score;};
  const auto PlanStarted=FPlatformTime::Seconds();
  DryPlan Desired=PlanDryTile(Seed,K.X,K.Y,Forms,Habitat,Sample,Clear,ShoreArt,ClearTrueFootprint,ShoreBands,ParentHint);
  if(ShoreBands){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SHORE_BANDS_PLAN tile=%d,%d candidates=%u parent_candidates=%u actual_stone_moss_parents=%llu planned=%llu occupied_grid_area_proxy_m2=%.6f planning_ms=%.6f actual_terrain=1 release=0"),K.X,K.Y,Desired.BandCandidates,Desired.BandParentCandidates,static_cast<uint64>(Parents.size()),static_cast<uint64>(Desired.Seats.size()),Desired.BandOccupiedGridAreaProxyM2,1000.*(FPlatformTime::Seconds()-PlanStarted));}
  const DryPlan* Former=Frozen.Find(K);if(Former&&!SamePlan(*Former,Desired)){Failed=true;UE_LOG(LogTemp,Error,TEXT("STUDIO_RIVERROCK_FAIL deterministic reentry tile=%d,%d"),K.X,K.Y);FPlatformMisc::RequestExitWithStatus(false,1);return true;}
  if(!Former)Frozen.Add(K,Desired);
  auto& Resident=Residents.Add(K);bool NativeOK=true;unsigned ActualClearanceHeld=0,SoftRootsAccepted=0,SoftRootRejects=0;
  for(const auto& P:Desired.Seats){
   const auto FormIt=std::find_if(Forms.begin(),Forms.end(),[&](const QualifiedForm& F){return F.Id==P.FormId;});const auto* Src=Sources.FindByPredicate([&](const FSource& F){return F.Id==P.FormId;});
   if(FormIt==Forms.end()||!Src||!Src->Mesh.IsValid()){NativeOK=false;break;}
   if(!P.OpenSheet||P.FormId>3){NativeOK=false;break;}
   const auto Points=MarkNativeSheetRim(FormIt->Columns,FormIt->Envelope);
   if(Points.size()!=FormIt->Columns.size()){NativeOK=false;break;}
   const auto Axis=[](ThinSheetAxis V){return FVector(V.X,V.Y,V.Z);};
   const FTransform Frame=Surface.GetComponentTransform();
   if(!Frame.GetScale3D().Equals(FVector::OneVector,.000001)){NativeOK=false;break;}
   const FQuat Rotation=FRotationMatrix::MakeFromXY(Axis(P.XAxis),Axis(P.YAxis)).ToQuat();
   if(!FMath::IsFinite(P.Scale)||P.Scale<.75||P.Scale>1.||(!ShoreArt&&(P.Scale!=1.||P.FittedPlane))||(!P.OpenSheet&&(P.Scale!=1.||P.FittedPlane))){NativeOK=false;break;}
   const FTransform DesiredPose=FTransform(Rotation,FVector(P.X*100.,P.Y*100.,P.Z*100.),FVector(P.Scale))*Frame;
   const FBox WorldEnvelope=Src->Mesh->GetBounds().GetBox().TransformBy(DesiredPose).ExpandBy(FVector(12.,12.,5.));
   FShoreInterleaveReadback Interleave;
    const auto ActualClear=LiveClearance(K,WorldEnvelope,LiveNear,LiveCanopy,Near,CanopyPlans,Surface,Terrain,Src->Mesh->GetBounds().GetBox(),DesiredPose,Frame,ShoreArt&&P.OpenSheet,P.MaxCrest,Interleave);
    SoftRootRejects+=Interleave.Rejected;
   if(ActualClear==ELiveClear::Missing){NativeOK=false;break;}
   if(ActualClear==ELiveClear::Blocked){++ActualClearanceHeld;UE_LOG(LogTemp,Display,TEXT("STUDIO_RIVERROCK_LIVE_HOLD tile=%d,%d id=%016llx reason=actual_registered_art_clearance rejecting_reason=%s rejecting_role=%u rejecting_id=%016llx"),K.X,K.Y,static_cast<uint64>(P.Id),Interleave.Reason,Interleave.BlockRole,static_cast<uint64>(Interleave.BlockId));continue;}
   auto* Component=NewObject<UStaticMeshComponent>(&Owner);if(!Component){NativeOK=false;break;}
   Owner.AddInstanceComponent(Component);Component->SetupAttachment(&Surface);Component->SetMobility(EComponentMobility::Movable);Component->SetStaticMesh(Src->Mesh.Get());
   Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);Component->SetGenerateOverlapEvents(false);Component->SetCanEverAffectNavigation(false);
   Component->SetWorldTransform(DesiredPose);Component->RegisterComponent();
   const auto ActualPose=Component->GetComponentTransform();
   if(!Component->IsRegistered()||Component->GetStaticMesh()!=Src->Mesh.Get()||Component->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Component->GetGenerateOverlapEvents()||Component->CanEverAffectNavigation()||
      !ActualPose.Equals(DesiredPose,.001)||!ActualPose.GetScale3D().Equals(FVector(P.Scale),.000001)){Owner.RemoveInstanceComponent(Component);Component->DestroyComponent();NativeOK=false;break;}
   // Actual registered transformed source points vs real terrain collision.
   // No substitute collision proxy, no changed surface/hydraulic geometry.
   double MaxDelta=0.,MaxTransformDelta=0.,MaxRimGap=0.,MaxBurial=0.,MaxCrest=0.;
   unsigned Visible=0,Interior=0,Rim=0,Endpoints=0;
   FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioRiverRockDry),true);
   bool ContactOK=true;const TCHAR* ContactReason=TEXT("none");double LastDrainage=0.,LastSlope=0.,LastDepth=0.,LastDifference=0.;FVector LastLocal=FVector::ZeroVector;
   for(const auto& PointRow:Points){
    const auto& C=PointRow.Surface;if(PointRow.Rim)++Rim;else ++Interior;
    for(int32 Endpoint=0;Endpoint<2;++Endpoint){
     const double H=Endpoint==0?C.Lower:C.Upper;
     const FVector ExpectedLocal=FVector(P.X,P.Y,P.Z)+P.Scale*(Axis(P.XAxis)*C.X+Axis(P.YAxis)*C.Y+Axis(P.Normal)*H);
     const FVector ActualWorld=ActualPose.TransformPosition(FVector(C.X,C.Y,H)*100.);
     const FVector ActualLocal=Frame.InverseTransformPosition(ActualWorld)*.01;LastLocal=ActualLocal;
     MaxTransformDelta=FMath::Max(MaxTransformDelta,FVector::Distance(ActualLocal,ExpectedLocal));
     if(MaxTransformDelta>1.e-5){ContactOK=false;ContactReason=TEXT("registered_transform_delta");break;}
     const auto Ground=Sample(ActualLocal.X,ActualLocal.Y);
     LastDrainage=Ground.DrainageM;LastDepth=Ground.DepthM;LastSlope=Ground.NZ>.02?FMath::Sqrt(Ground.NX*Ground.NX+Ground.NY*Ground.NY)/Ground.NZ:1.e6;
     if(!Ground.Valid||Ground.Wet||Ground.Channel||Ground.DepthM>.001||Ground.DrainageM<=.35||LastSlope>.25){ContactOK=false;ContactReason=!Ground.Valid?TEXT("actual_query_invalid"):Ground.Wet||Ground.Channel||Ground.DepthM>.001?TEXT("actual_wet_or_channel"):Ground.DrainageM<=.35?TEXT("actual_drainage"):TEXT("actual_slope");break;}
     const FVector TerrainWorld=Frame.TransformPosition(FVector(ActualLocal.X*100.,ActualLocal.Y*100.,Ground.HeightM*100.));
     FHitResult Hit;ShoreContactReadback Proof;if(!ExactShoreTerrainContact(Surface,TerrainWorld+FVector(0,0,50.),TerrainWorld-FVector(0,0,50.),Params,Hit,Proof)){ContactOK=false;ContactReason=TEXT("actual_terrain_trace_pair");UE_LOG(LogTemp,Display,TEXT("STUDIO_SHORE_CONTACT_PAIR_HOLD role=gravel id=%016llx component_hit=%d component_block=%d component_identity=%d world_hit=%d world_block=%d world_identity=%d response_blocks=%d pair_delta_cm=%.6f"),static_cast<uint64>(P.Id),int32(Proof.ComponentReported),int32(Proof.ComponentBlocking),int32(Proof.ComponentIdentity),int32(Proof.WorldReported),int32(Proof.WorldBlocking),int32(Proof.WorldIdentity),int32(Proof.SurfaceBlocks),Proof.DeltaCm);break;}
     if(Endpoints==0){UE_LOG(LogTemp,Display,TEXT("STUDIO_SHORE_CONTACT_PAIR_FIRST id=%016llx component_hit=1 component_block=%d world_block=1 same_surface=1 pair_delta_cm=%.6f"),static_cast<uint64>(P.Id),int32(Proof.ComponentBlocking),Proof.DeltaCm);}
     MaxDelta=FMath::Max(MaxDelta,FVector::Distance(TerrainWorld,Hit.ImpactPoint));if(MaxDelta>1.5){ContactOK=false;ContactReason=TEXT("actual_terrain_delta");break;}
     const double Difference=ActualLocal.Z-Frame.InverseTransformPosition(Hit.ImpactPoint).Z*.01;LastDifference=Difference;
     MaxBurial=FMath::Max(MaxBurial,-Difference);MaxCrest=FMath::Max(MaxCrest,Difference);
     if(PointRow.Rim)MaxRimGap=FMath::Max(MaxRimGap,Difference);
     if(Difference< -.03000001||Difference>.10000001||(PointRow.Rim&&Difference>.01000001)){ContactOK=false;ContactReason=Difference<-.03000001?TEXT("actual_burial"):Difference>.10000001?TEXT("actual_crest"):TEXT("actual_rim_gap");break;}
     if(!PointRow.Rim&&Endpoint==1&&Difference>=.003)++Visible;
     ++Endpoints;
    }
    if(!ContactOK)break;
   }
   if(ContactOK&&Interleave.Roots&&!ShoreOrnamentalCrestFits(Interleave.CrestLimitM,MaxCrest)){ContactOK=false;ContactReason=TEXT("actual_ornamental_crest");++SoftRootRejects;}
   if(!ContactOK||Interior<24||Rim<12||Visible*2<Interior||Endpoints!=Points.size()*2){
    Owner.RemoveInstanceComponent(Component);Component->DestroyComponent();++ActualClearanceHeld;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_RIVERROCK_LIVE_HOLD tile=%d,%d id=%016llx reason=actual_terrain_contact endpoints=%u expected=%u actual_reason=%s local_m=%.6f,%.6f,%.6f depth_m=%.6f drainage_m=%.6f slope=%.6f difference_m=%.6f terrain_delta_cm=%.6f scale=%.3f fitted_plane=%d"),K.X,K.Y,static_cast<uint64>(P.Id),Endpoints,unsigned(Points.size()*2),ContactOK?TEXT("actual_visible_or_endpoint_count"):ContactReason,LastLocal.X,LastLocal.Y,LastLocal.Z,LastDepth,LastDrainage,LastSlope,LastDifference,MaxDelta,P.Scale,int32(P.FittedPlane));continue;}
   UE_LOG(LogTemp,Display,TEXT("STUDIO_RIVERROCK_ACTUAL_CONTACT tile=%d,%d id=%016llx source=%u endpoints=%u native_transform_delta_m=%.9f terrain_delta_cm=%.9f rim=%u interior=%u visible=%u rim_gap_m=%.9f burial_m=%.9f crest_m=%.9f actual_registered=1 actual_terrain_collision=1 source_collision=0 nav=0 water_geometry_changed=0"),K.X,K.Y,static_cast<uint64>(P.Id),P.FormId,Endpoints,MaxTransformDelta,MaxDelta,Rim,Interior,Visible,MaxRimGap,MaxBurial,MaxCrest);
   Resident.Components.Add(Component);
   if(ShoreArt){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SHORE_FIT_SCALE tile=%d,%d id=%016llx source=%u actual_scale=%.6f,%.6f,%.6f fitted_plane=%d actual_transform_delta_m=%.9f exact_source=1 contact_verified=1"),K.X,K.Y,static_cast<uint64>(P.Id),P.FormId,ActualPose.GetScale3D().X,ActualPose.GetScale3D().Y,ActualPose.GetScale3D().Z,int32(P.FittedPlane),MaxTransformDelta);}
   SoftRootsAccepted+=Interleave.Roots;
   if(Interleave.Roots){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SHORE_ORNAMENTAL_ROOTS tile=%d,%d id=%016llx roots=%u crest_limit_m=%.6f actual_crest_m=%.6f canonical_unchanged=1 physical_root_contact=1 source_collision=0"),K.X,K.Y,static_cast<uint64>(P.Id),Interleave.Roots,Interleave.CrestLimitM,MaxCrest);}
   UE_LOG(LogTemp,Display,TEXT("STUDIO_RIVERROCK_SEAT tile=%d,%d id=%016llx source=%u root_m=%.8f,%.8f,%.8f yaw=%.8f crest_m=%.8f terrain_delta_cm=%.8f open_sheet=%d no_collision=1 no_nav=1"),K.X,K.Y,static_cast<uint64>(P.Id),P.FormId,P.X,P.Y,P.Z,P.Yaw,P.MaxCrest,MaxDelta,int32(P.OpenSheet));
  }
  if(!NativeOK){Retire(Owner,K);Failed=true;UE_LOG(LogTemp,Error,TEXT("STUDIO_RIVERROCK_FAIL physical registration tile=%d,%d"),K.X,K.Y);FPlatformMisc::RequestExitWithStatus(false,1);return true;}
  UE_LOG(LogTemp,Display,TEXT("STUDIO_RIVERROCK_TILE tile=%d,%d habitat=%u clear_reject=%u support_reject=%u crest_reject=%u accepted=%d resident=%d reentry=%d dry_only=1"),K.X,K.Y,Desired.Habitat,Desired.ClearanceRejected,Desired.SupportRejected,Desired.CrestRejected,Resident.Components.Num(),Residents.Num(),Former!=nullptr);
  UE_LOG(LogTemp,Display,TEXT("STUDIO_RIVERROCK_ACTUAL_CLEARANCE tile=%d,%d planned=%u accepted=%d actual_held=%u dry_only=1"),K.X,K.Y,unsigned(Desired.Seats.size()),Resident.Components.Num(),ActualClearanceHeld);
  if(ShoreArt){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SHORE_ART_TILE tile=%d,%d near_wet_candidates=%u accepted=%d support_reject=%u physical_clear_reject=%u registered=1 wet_geometry_unchanged=1 release=0"),K.X,K.Y,Desired.Habitat,Resident.Components.Num(),Desired.SupportRejected,Desired.ClearanceRejected+ActualClearanceHeld);}
   if(ShoreArt){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SHORE_ORNAMENTAL_TILE tile=%d,%d soft_envelope_checks=%u protected_envelope_checks=%u actual_soft_roots=%u actual_soft_root_rejects=%u accepted=%d"),K.X,K.Y,SoftEnvelopeChecks,ProtectedEnvelopeChecks,SoftRootsAccepted,SoftRootRejects,Resident.Components.Num());
   UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SHORE_FOOTPRINT_TILE tile=%d,%d edge_rejected=%u hard_rejected=%u same_tile_overlap=%u spawn_rejected_checks=%u halo_not_ready=%u actual_source_box=1 physical_support_unchanged=1"),K.X,K.Y,Desired.TileEdgeRejected,Desired.HardEnvelopeRejected,Desired.SlotOverlapRejected,SpawnRejects,HaloNotReady);
   UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SHORE_ADAPTIVE_FIT_TILE tile=%d,%d candidate_checks=%u fit_attempts=%u scaled_planned=%u plane_planned=%u max_support_deficit_m=%.9f cap=%u actual_registered=%d"),K.X,K.Y,Desired.CandidateChecks,Desired.FitAttempts,Desired.ScaledAccepted,Desired.FittedPlaneAccepted,Desired.LargestSupportDeficitM,ShoreFitAttemptCap,Resident.Components.Num());
   for(unsigned I=1;I<Desired.FitRejects.size();++I)if(Desired.FitRejects[I]){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SHORE_FIT_REJECT tile=%d,%d code=%u count=%u"),K.X,K.Y,I,Desired.FitRejects[I]);}
   for(unsigned I=0;I<BlockedRoles.size();++I)if(BlockedRoles[I]){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SHORE_PROTECTED_ROLE tile=%d,%d role=%u checks=%u plan_only=1"),K.X,K.Y,I,BlockedRoles[I]);}
  }
  return true;
 }
 if(ShoreArt&&HaloNotReady&&Now>=NextHaloLog){NextHaloLog=Now+1.;UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SHORE_HALO_DEFER focus=%d,%d unavailable=%u"),Focus.X,Focus.Y,HaloNotReady);}
 return false;
}
void FStudioRiverDryOwner::End(AActor& Owner){BankShelf.End(Owner);if(SedimentPlanning){SedimentFuture.Wait();SedimentPlanning=false;}ClearSedimentPending();SedimentReady=false;SedimentDrop=false;SedimentGeometryChecked=false;SedimentExpectedGeometry.Reset();SedimentExpectedRecipe.Reset();SedimentExpectedSeed=0;SedimentExpectedVertices=SedimentExpectedIndices=0;SedimentLastFrame=MAX_uint64;SedimentFrozen.Empty();SedimentForms.clear();SedimentActive=false;TArray<FIntPoint> Keys;Residents.GetKeys(Keys);for(const auto& Key:Keys)Retire(Owner,Key);Near.Empty();CanopyPlans.Empty();Frozen.Empty();Forms.clear();Sources.Empty();if(Small008.IsValid()){UE_LOG(LogTemp,Display,TEXT("STUDIO_SHORE_SMALL008_END attempted=%d pass=%d persisted=0 release=0"),int32(Small008Attempted),int32(Small008Passed));}Small008.Reset();Small008Attempted=false;Small008Passed=false;Active=false;ShoreArt=false;ShoreBands=false;}
bool FStudioRiverDryOwner::BeginSediment(AActor& Owner,const FString& Dir)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 const auto Refuse=[](const TCHAR* Why){UE_LOG(LogTemp,Error,TEXT("STUDIO_SEDIMENT_ADMIT_HOLD reason=%s release=0"),Why);return false;};
 if(!Owner.HasAuthority()||!FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))||!SedimentApproval::Approved||!MatchFile(Dir/TEXT("StudioRiverSedimentApproval.tsv"),SedimentApproval::ReceiptSHA1))return Refuse(TEXT("private_receipt"));
 const FString TerrainManifest=Dir/TEXT("StudioRiverSedimentTerrain.tsv");FString TerrainText;
 if(!MatchFile(TerrainManifest,SedimentApproval::TerrainManifestSHA1)||!FFileHelper::LoadFileToString(TerrainText,*TerrainManifest))return Refuse(TEXT("private_terrain_receipt"));
 TArray<FString> TerrainRows;TerrainText.ParseIntoArrayLines(TerrainRows,true);if(TerrainRows.Num()!=1)return Refuse(TEXT("terrain_receipt_rows"));
 TArray<FString> R;TerrainRows[0].ParseIntoArray(R,TEXT("|"),false);
 if(R.Num()!=8||R[0]!=TEXT("SEDIMENT_TERRAIN_V1")||(R[1]!=TEXT("CONTROL_CURRENT")&&R[1]!=TEXT("HUMAN_CURVATURE_POST_MACRO_PRE_CUTBANK_MICRO")&&R[1]!=TEXT("HUMAN_FROZEN_FIELD_POST_MACRO_PRE_CUTBANK_MICRO")&&R[1]!=TEXT("HUMAN_FROZEN_FIELD_SOIL_POST_MACRO_PRE_CUTBANK_MICRO"))||R[2].Len()!=40||R[6].Len()!=64||R[7].Len()!=40||
    !LexTryParseString(SedimentExpectedSeed,*R[3])||!SedimentExpectedSeed||!LexTryParseString(SedimentExpectedVertices,*R[4])||SedimentExpectedVertices<100000u||SedimentExpectedVertices>2000000u||
    !LexTryParseString(SedimentExpectedIndices,*R[5])||SedimentExpectedIndices<300000u||SedimentExpectedIndices>12000000u||SedimentExpectedIndices%3u)return Refuse(TEXT("terrain_receipt_fields"));
 if((R[1]==TEXT("HUMAN_FROZEN_FIELD_SOIL_POST_MACRO_PRE_CUTBANK_MICRO"))!=HanamiPreview02ForestSoilMicrorelief())return Refuse(TEXT("forest_soil_exact_terrain_receipt_mode"));
 SedimentExpectedGeometry=R[2];SedimentExpectedRecipe=R[1];
 UE_LOG(LogTemp,Display,TEXT("STUDIO_SEDIMENT_REVIEWED_TERRAIN recipe=%s digest=%s seed=%016llx vertices=%u indices=%u strict_receipt=%s source=%s release=0"),*SedimentExpectedRecipe,*SedimentExpectedGeometry,SedimentExpectedSeed,SedimentExpectedVertices,SedimentExpectedIndices,*R[6],*R[7]);

 FString Text;if(!FFileHelper::LoadFileToString(Text,*(Dir/TEXT("StudioRiverSedimentApproval.tsv"))))return Refuse(TEXT("receipt_read"));
 TArray<FString> Lines;Text.ParseIntoArrayLines(Lines,true);
 if(Lines.IsEmpty()||Lines[0]!=TEXT("SEDIMENT_CONTOUR_SOURCE_FRAME_V2|FRESH_NATIVE_UV_BASIS_SOURCE_PHYSICAL_PENDING"))return Refuse(TEXT("receipt_version"));
 TMap<FString,FString> Packages;TArray<TArray<FString>> Models;
 for(int32 I=1;I<Lines.Num();++I){TArray<FString> Row;Lines[I].ParseIntoArray(Row,TEXT("|"),false);
  if(Row.Num()==3&&Row[0]==TEXT("P")&&Row[1].StartsWith(TEXT("Content/"))&&Row[1].EndsWith(TEXT(".uasset"))&&!Row[1].Contains(TEXT(".."))&&!Row[1].Contains(TEXT("\\"))&&!Packages.Contains(Row[1]))Packages.Add(Row[1],Row[2]);
  else if(Row.Num()==10&&Row[0]==TEXT("F"))Models.Add(MoveTemp(Row));else return Refuse(TEXT("receipt_row"));
 }
 if(Models.Num()!=6||Packages.Num()<6||Packages.Num()>100)return Refuse(TEXT("receipt_counts"));
 for(const auto& Entry:Packages)if(!MatchFile(FPaths::ProjectDir()/Entry.Key,Entry.Value))return Refuse(TEXT("package_hash"));
 for(const auto& Row:Models){
  unsigned Id=0;int32 Triangles=0;if(!LexTryParseString(Id,*Row[1])||Id!=SedimentForms.size()+1u||!LexTryParseString(Triangles,*Row[3])||Triangles<=0||
   !Row[2].StartsWith(TEXT("/Game/"))||Row[2].Contains(TEXT(".."))||!Row[2].Contains(TEXT(".")))return Refuse(TEXT("form_identity"));
  FString Package,Object;if(!Row[2].Split(TEXT("."),&Package,&Object)||!Package.EndsWith(FString(TEXT("/"))+Object)||!Packages.Contains(FString(TEXT("Content/"))+Package.RightChop(6)+TEXT(".uasset")))return Refuse(TEXT("form_package"));
  for(int32 K:{4,6,8})if(FPaths::GetCleanFilename(Row[K])!=Row[K]||!Row[K].EndsWith(TEXT(".tsv"))||!MatchFile(Dir/Row[K],Row[K+1]))return Refuse(TEXT("geometry_sidecar"));
  FString PointText,EdgeText,FrameText;if(!FFileHelper::LoadFileToString(PointText,*(Dir/Row[4]))||!FFileHelper::LoadFileToString(EdgeText,*(Dir/Row[6]))||!FFileHelper::LoadFileToString(FrameText,*(Dir/Row[8])))return Refuse(TEXT("geometry_sidecar_read"));
  // R07 source-frame asset intentionally retains original mesh coordinates and
  // raw tangent packing. The exact unchanged source->local plane is part of
  // the native instance transform instead of a second author vertex bake.
  std::istringstream FrameInput(TCHAR_TO_UTF8(*FrameText));std::string FrameVersion;FVector Origin=FVector::ZeroVector,AX=FVector::ZeroVector,AY=FVector::ZeroVector,N=FVector::ZeroVector;
  if(!(FrameInput>>FrameVersion>>Origin.X>>Origin.Y>>Origin.Z>>AX.X>>AX.Y>>AX.Z>>AY.X>>AY.Y>>AY.Z>>N.X>>N.Y>>N.Z)||FrameVersion!="SEDIMENT_SOURCE_FRAME_V1"||Origin.ContainsNaN()||AX.ContainsNaN()||AY.ContainsNaN()||N.ContainsNaN())return Refuse(TEXT("source_frame_format"));
  FrameInput>>std::ws;if(!FrameInput.eof()||FMath::Abs(AX.SizeSquared()-1.)>1.e-9||FMath::Abs(AY.SizeSquared()-1.)>1.e-9||FMath::Abs(N.SizeSquared()-1.)>1.e-9||FMath::Abs(FVector::DotProduct(AX,AY))>1.e-9||!FVector::CrossProduct(AX,AY).Equals(N,1.e-9))return Refuse(TEXT("source_frame_non_rigid"));
  const FTransform LocalToSource(FRotationMatrix::MakeFromXY(AX,AY).ToQuat(),Origin*100.,FVector::OneVector);const FTransform SourceToLocal=LocalToSource.Inverse();
  if(!SourceToLocal.TransformPosition(Origin*100.).Equals(FVector::ZeroVector,1.e-8)||!SourceToLocal.TransformVector(AX).Equals(FVector(1,0,0),1.e-9)||!SourceToLocal.TransformVector(AY).Equals(FVector(0,1,0),1.e-9)||!SourceToLocal.TransformVector(N).Equals(FVector(0,0,1),1.e-9))return Refuse(TEXT("source_frame_inverse"));

  SedimentFragments::Form F;unsigned Count=0;
  std::istringstream P(TCHAR_TO_UTF8(*PointText)),E(TCHAR_TO_UTF8(*EdgeText));
  if(!(P>>F.Id>>F.MinX>>F.MaxX>>F.MinY>>F.MaxY>>F.MinZ>>F.MaxZ>>F.Area>>Count)||F.Id!=Id||Count<64u||Count>361u)return Refuse(TEXT("form_header"));
  for(unsigned I=0;I<Count;++I){unsigned Rim=0;ThinSheetPoint V;if(!(P>>Rim>>V.Surface.X>>V.Surface.Y>>V.Surface.Lower>>V.Surface.Upper)||Rim>1)return Refuse(TEXT("form_columns"));V.Rim=Rim==1;F.Points.push_back(V);}
  unsigned EdgeCount=0;if(!(E>>EdgeCount)||EdgeCount<12u||EdgeCount>180u)return Refuse(TEXT("edge_header"));
  for(unsigned I=0;I<EdgeCount;++I){std::array<ThinSheetAxis,2> Edge;for(auto& V:Edge)if(!(E>>V.X>>V.Y>>V.Z))return Refuse(TEXT("edge_coordinates"));F.Edges.push_back(Edge);}
  P>>std::ws;E>>std::ws;if(!P.eof()||!E.eof()||!F.Valid())return Refuse(TEXT("invalid_form"));
  auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Row[2]);if(!Mesh||Mesh->GetPathName()!=Row[2])return Refuse(TEXT("native_mesh"));
  if(Mesh->IsCompiling()){TArray<UStaticMesh*> Pending={Mesh};FStaticMeshCompilingManager::Get().FinishCompilation(Pending);}
  const auto* Desc=Mesh->GetMeshDescription(0);const auto* Body=Mesh->GetBodySetup();
  if(!Desc||Desc->Triangles().Num()!=Triangles||!Body||Body->AggGeom.GetElementCount()!=0||!Mesh->GetRenderData()||!Mesh->GetRenderData()->HasValidNaniteData()||!Mesh->GetRenderData()->NaniteResourcesPtr||Mesh->GetNumTriangles(0)!=Triangles||Mesh->GetStaticMaterials().Num()!=1)return Refuse(TEXT("native_source_render_collision"));
  const FBox Bounds=Mesh->GetBoundingBox();if(!Bounds.IsValid)return Refuse(TEXT("native_source_bounds"));
  const FStaticMeshConstAttributes Attributes(*Desc);const auto Positions=Attributes.GetVertexPositions();if(!Positions.IsValid())return Refuse(TEXT("source_frame_positions"));
  FBox LocalBounds(ForceInit);for(const FVertexID V:Desc->Vertices().GetElementIDs()){const FVector Local=SourceToLocal.TransformPosition(FVector(Positions[V]));if(Local.ContainsNaN())return Refuse(TEXT("source_frame_vertex"));LocalBounds+=Local;}
  if(!LocalBounds.IsValid||!LocalBounds.Min.Equals(FVector(F.MinX,F.MinY,F.MinZ)*100.,.002)||!LocalBounds.Max.Equals(FVector(F.MaxX,F.MaxY,F.MaxZ)*100.,.002))return Refuse(TEXT("native_source_bounds"));
  FSource Source;Source.Id=Id;Source.Mesh=TStrongObjectPtr<UStaticMesh>(Mesh);Source.SourceToLocal=SourceToLocal;Sources.Add(MoveTemp(Source));SedimentForms.push_back(MoveTemp(F));
  UE_LOG(LogTemp,Display,TEXT("STUDIO_SEDIMENT_FORM source=%u native_triangles=%d occupied_points=%u edges=%u area_m2=%.9f native_scale=1 source_collision=0 release=0"),Id,Triangles,Count,EdgeCount,SedimentForms.back().Area);
 }
 UE_LOG(LogTemp,Display,TEXT("STUDIO_SEDIMENT_ADMIT forms=6 packages=%d receipt=1 no_collision=1 release=0"),Packages.Num());return true;
#else
 (void)Owner;(void)Dir;return false;
#endif
}
void FStudioRiverDryOwner::ClearSedimentPending()
{
 SedimentChecks.Reset();SedimentCheckIndex=0;SedimentBurial=SedimentCrest=SedimentRim=SedimentDelta=0.;SedimentVisible=SedimentRimChecks=0;
}

bool FStudioRiverDryOwner::AdvanceSediment(AActor& Owner,UPrimitiveComponent& Surface,const FVector2D& Walker,const FVector2D& Spawn,double SpawnYaw,uint64 Seed,const AdaptiveMesh& Terrain,const FTileMap& LiveNear,const FTileMap& LiveCanopy)
{
 if(SedimentLastFrame==GFrameCounter)return false;SedimentLastFrame=GFrameCounter;
 const auto Fatal=[&](const TCHAR* Why){if(SedimentReady){Retire(Owner,SedimentKey);SedimentReady=false;ClearSedimentPending();}Failed=true;UE_LOG(LogTemp,Error,TEXT("STUDIO_SEDIMENT_RUNTIME_HOLD reason=%s release=0"),Why);return false;};
 if(!SedimentExpectedSeed||SedimentExpectedGeometry.Len()!=40||Seed!=SedimentExpectedSeed||Terrain.Vertices().size()!=SedimentExpectedVertices||Terrain.Indices().size()!=SedimentExpectedIndices)return Fatal(TEXT("strict_geometry_seed_counts"));
 if(!FMath::IsFinite(Walker.X+Walker.Y)||FMath::Abs(Walker.X)>=256.||FMath::Abs(Walker.Y)>=256.)return false;
 const FIntPoint Focus(int32(FMath::FloorToInt(Walker.X/16.)),int32(FMath::FloorToInt(Walker.Y/16.)));
 const auto Distance=[](FIntPoint A,FIntPoint B){return FMath::Max(FMath::Abs(A.X-B.X),FMath::Abs(A.Y-B.Y));};
 const auto HaloReady=[&](const FIntPoint& K){for(int32 J=-1;J<=1;++J)for(int32 I=-1;I<=1;++I){const auto Q=K+FIntPoint(I,J);const auto* N=LiveNear.Find(Q);const auto* C=LiveCanopy.Find(Q);
   if(!Near.Contains(Q)||!CanopyPlans.Contains(Q)||!N||!C||!N->IsValid()||!C->IsValid()||unsigned((**N).SeatedItems.Num())!=(**N).Instances||unsigned((**C).SeatedItems.Num())!=(**C).Instances)return false;}return true;};
 TArray<FIntPoint> Keys;Residents.GetKeys(Keys);Keys.Sort([](const FIntPoint& A,const FIntPoint& B){return A.X!=B.X?A.X<B.X:A.Y<B.Y;});
 for(const auto& K:Keys)if(Distance(K,Focus)>2){Retire(Owner,K);return true;}
 if(SedimentPlanning){
  if(Distance(SedimentKey,Focus)>2)SedimentDrop=true;
  if(!SedimentFuture.IsReady())return false;
  auto Job=SedimentFuture.Get();SedimentPlanning=false;
  if(!Job.GeometryExact)return Fatal(TEXT("strict_geometry_sha1"));
  SedimentGeometryChecked=true;
  if(SedimentDrop||!HaloReady(SedimentKey)){UE_LOG(LogTemp,Display,TEXT("STUDIO_SEDIMENT_PLAN_DROPPED tile=%d,%d"),SedimentKey.X,SedimentKey.Y);SedimentDrop=false;return false;}
  SedimentPlan=MoveTemp(Job.Plan);SedimentIndex=0;SedimentHeld=0;SedimentReady=true;ClearSedimentPending();
  if(SedimentPlan.Seats.size()>SedimentFragments::TileCap||SedimentPlan.Fits>SedimentFragments::FitCap||SedimentPlan.Checks>SedimentFragments::CheckCap)return Fatal(TEXT("actual_plan_budget"));
  TArray<uint64> Ids;for(const auto& P:SedimentPlan.Seats)Ids.Add(P.Id);
  if(const auto* Prior=SedimentFrozen.Find(SedimentKey)){if(*Prior!=Ids)return Fatal(TEXT("deterministic_plan_identity"));}else SedimentFrozen.Add(SedimentKey,MoveTemp(Ids));
  UE_LOG(LogTemp,Display,TEXT("STUDIO_SEDIMENT_PLAN tile=%d,%d planned=%llu area_m2=%.9f candidates=%u fits=%u checks=%u dry_reject=%u slope_reject=%u interval_reject=%u visible_reject=%u rectangle_dry=%u rectangle_crest=%u exact_geometry=1 actual_registered=0"),SedimentKey.X,SedimentKey.Y,static_cast<uint64>(SedimentPlan.Seats.size()),SedimentPlan.Area,SedimentPlan.Candidates,SedimentPlan.Fits,SedimentPlan.Checks,SedimentPlan.Rejects[3],SedimentPlan.Rejects[4],SedimentPlan.Rejects[6],SedimentPlan.Rejects[7],SedimentPlan.RectangleDryRejected,SedimentPlan.RectangleCrestRejected);
  Residents.Add(SedimentKey);return false;
 }
 if(SedimentReady){
  if(SedimentDrop||Distance(SedimentKey,Focus)>2||!HaloReady(SedimentKey)){Retire(Owner,SedimentKey);SedimentReady=SedimentDrop=false;ClearSedimentPending();return true;}
  auto* Resident=Residents.Find(SedimentKey);if(!Resident)return Fatal(TEXT("resident_lifecycle"));
  if(SedimentIndex>=SedimentPlan.Seats.size()){UE_LOG(LogTemp,Display,TEXT("STUDIO_SEDIMENT_TILE tile=%d,%d planned=%llu registered=%d held=%u resident=%d release=0"),SedimentKey.X,SedimentKey.Y,static_cast<uint64>(SedimentPlan.Seats.size()),Resident->Components.Num(),SedimentHeld,Residents.Num());SedimentReady=false;return false;}
  const auto& P=SedimentPlan.Seats[SedimentIndex];const auto& F=SedimentForms[P.FormId-1u];const auto& Src=Sources[int32(P.FormId-1u)];
  const auto Skip=[&](const TCHAR* Why){++SedimentHeld;UE_LOG(LogTemp,Display,TEXT("STUDIO_SEDIMENT_SEAT_HOLD tile=%d,%d id=%016llx form=%u reason=%s rim_m=%.9f burial_m=%.9f crest_m=%.9f native_delta_cm=%.9f"),SedimentKey.X,SedimentKey.Y,static_cast<uint64>(P.Id),P.FormId,Why,SedimentRim,SedimentBurial,SedimentCrest,SedimentDelta);++SedimentIndex;ClearSedimentPending();return false;};
  const auto Axis=[](ThinSheetAxis V){return FVector(V.X,V.Y,V.Z);};const FTransform Frame=Surface.GetComponentTransform();
  if(!Frame.GetScale3D().Equals(FVector::OneVector,.000001)||!Src.Mesh.IsValid())return Fatal(TEXT("native_transform_source"));
  const FTransform DesiredPose=FTransform(FRotationMatrix::MakeFromXY(Axis(P.Fit.XAxis),Axis(P.Fit.YAxis)).ToQuat(),FVector(P.X,P.Y,P.Fit.Z-.0001)*100.,FVector::OneVector)*Frame;
  const FTransform SourcePose=Src.SourceToLocal*DesiredPose;
  const FBox LocalBounds(FVector(F.MinX,F.MinY,F.MinZ)*100.,FVector(F.MaxX,F.MaxY,F.MaxZ)*100.);
  if(!SourcePose.GetScale3D().Equals(FVector::OneVector,.000001))return Fatal(TEXT("source_frame_scale"));
  const auto ClearLive=[&](double Crest){FShoreInterleaveReadback Proof;const auto Envelope=LocalBounds.TransformBy(DesiredPose).ExpandBy(FVector(12.,12.,5.));
    if(BankShelf.BlocksEnvelope(Envelope,Frame))return false;
   const auto Result=LiveClearance(SedimentKey,Envelope,LiveNear,LiveCanopy,Near,CanopyPlans,Surface,Terrain,LocalBounds,DesiredPose,Frame,true,Crest,Proof);
   if(Result!=ELiveClear::Clear)UE_LOG(LogTemp,Display,TEXT("STUDIO_SEDIMENT_CLEAR_HOLD id=%016llx rejecting_role=%u rejecting_id=%016llx reason=%s"),static_cast<uint64>(P.Id),Proof.BlockRole,static_cast<uint64>(Proof.BlockId),Proof.Reason);
   return Result==ELiveClear::Clear&&(!Proof.Roots||ShoreOrnamentalCrestFits(Proof.CrestLimitM,Crest));};
  if(SedimentChecks.IsEmpty()){
   if(!ClearLive(P.Crest))return Skip(TEXT("actual_registered_clearance"));SedimentPose=SourcePose;
   const auto Add=[&](const FVector& V,uint8 Kind){SedimentChecks.Add({V,Kind});};
   bool FrameExact=true;
   const auto Local=[&](double X,double Y,double Z){const FVector LocalPoint=FVector(X,Y,Z)*100.,NativePoint=Src.SourceToLocal.InverseTransformPosition(LocalPoint);
    const FVector Expected=DesiredPose.TransformPosition(LocalPoint),Actual=SourcePose.TransformPosition(NativePoint);FrameExact=FrameExact&&FVector::Distance(Expected,Actual)<=1.e-5;return Frame.InverseTransformPosition(Actual)*.01;};
   for(const auto& Point:F.Points){const auto& C=Point.Surface;Add(Local(C.X,C.Y,C.Lower),Point.Rim?1:0);Add(Local(C.X,C.Y,C.Upper),Point.Rim?1:2);}
   for(const auto& Edge:F.Edges){const FVector A=Local(Edge[0].X,Edge[0].Y,Edge[0].Z),B=Local(Edge[1].X,Edge[1].Y,Edge[1].Z);
    if(!SedimentFragments::VisitTerrainEdge(Terrain,{A.X,A.Y,A.Z},{B.X,B.Y,B.Z},[&](double X,double Y,double Z){Add(FVector(X,Y,Z),1);return SedimentChecks.Num()<=4096;}))return Skip(TEXT("actual_edge_intersections"));
   }
   const unsigned NX=unsigned(std::ceil((F.MaxX-F.MinX)/.10)),NY=unsigned(std::ceil((F.MaxY-F.MinY)/.10));if(!NX||!NY)return Fatal(TEXT("rectangle_shape"));
   for(unsigned V=0;V<=NY;++V)for(unsigned U=0;U<=NX;++U)Add(Local(F.MinX+(F.MaxX-F.MinX)*U/NX,F.MinY+(F.MaxY-F.MinY)*V/NY,F.MaxZ),3);
   if(!FrameExact)return Fatal(TEXT("source_frame_world_mapping"));if(SedimentChecks.Num()>4096)return Fatal(TEXT("contact_point_cap"));
  }
  if(!SedimentPose.Equals(SourcePose,.000001))return Skip(TEXT("pose_changed"));
  FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioSedimentContact),true);
  // A bounded 32 actual component/world trace pairs at most in any call.
  const double ContactStarted=FPlatformTime::Seconds();const int32 StartIndex=SedimentCheckIndex;const int32 Limit=FMath::Min(SedimentCheckIndex+32,SedimentChecks.Num());
  for(;SedimentCheckIndex<Limit;++SedimentCheckIndex){const auto& C=SedimentChecks[SedimentCheckIndex];const auto Q=Terrain.Query(C.Local.X,C.Local.Y);if(!SedimentFragments::Dry(Q))return Skip(TEXT("actual_dry_slope"));
   const FVector Expected=Frame.TransformPosition(FVector(C.Local.X,C.Local.Y,Q.HeightM)*100.);FHitResult Hit;ShoreContactReadback Proof;
   if(!ExactShoreTerrainContact(Surface,Expected+FVector(0,0,50.),Expected-FVector(0,0,50.),Params,Hit,Proof))return Skip(TEXT("actual_component_world_pair"));
   SedimentDelta=FMath::Max(SedimentDelta,FVector::Distance(Expected,Hit.ImpactPoint));if(SedimentDelta>1.5)return Skip(TEXT("actual_terrain_delta"));
   const double Gap=C.Local.Z-Frame.InverseTransformPosition(Hit.ImpactPoint).Z*.01;
   SedimentCrest=FMath::Max(SedimentCrest,Gap);if(C.Kind!=3)SedimentBurial=FMath::Max(SedimentBurial,-Gap);
   if(C.Kind==1){++SedimentRimChecks;SedimentRim=FMath::Max(SedimentRim,Gap);if(Gap>1.e-8)return Skip(TEXT("continuous_rim_gap"));}
   if(Gap>.10||(C.Kind!=3&&Gap<-.03))return Skip(TEXT("burial_or_crest"));
   if(C.Kind==2&&Gap>=.003)++SedimentVisible;
  }
  const double ContactMs=1000.*(FPlatformTime::Seconds()-ContactStarted);if(ContactMs>2.)UE_LOG(LogTemp,Display,TEXT("STUDIO_SEDIMENT_CONTACT_COST frame=%llu id=%016llx pairs=%d ms=%.6f"),static_cast<uint64>(GFrameCounter),static_cast<uint64>(P.Id),SedimentCheckIndex-StartIndex,ContactMs);
  if(SedimentCheckIndex<SedimentChecks.Num())return false;
  if(SedimentVisible*2u<P.Fit.Interior||SedimentRimChecks<P.Fit.Rim*2u||!ClearLive(SedimentCrest))return Skip(TEXT("actual_final_visibility_clearance"));
  auto* C=NewObject<UStaticMeshComponent>(&Owner);if(!C)return Fatal(TEXT("component_create"));
  Owner.AddInstanceComponent(C);C->SetupAttachment(&Surface);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Src.Mesh.Get());C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);C->SetWorldTransform(SourcePose);C->RegisterComponent();
  if(!C->IsRegistered()||C->GetStaticMesh()!=Src.Mesh.Get()||C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||C->CanEverAffectNavigation()||C->GetGenerateOverlapEvents()||!C->GetComponentTransform().Equals(SourcePose,.000001)||!C->GetComponentScale().Equals(FVector::OneVector,.000001)){Owner.RemoveInstanceComponent(C);C->DestroyComponent();return Fatal(TEXT("component_registration_identity"));}
  Resident->Components.Add(C);
  UE_LOG(LogTemp,Display,TEXT("STUDIO_SEDIMENT_REGISTER tile=%d,%d id=%016llx form=%u x=%.9f y=%.9f z=%.9f area_m2=%.9f rim_checks=%u actual_pairs=%d visible=%u interior=%u rim_m=%.9f burial_m=%.9f crest_m=%.9f terrain_delta_cm=%.9f native_scale=1 source_frame=1 collision=0 nav=0 release=0"),SedimentKey.X,SedimentKey.Y,static_cast<uint64>(P.Id),P.FormId,P.X,P.Y,P.Fit.Z-.0001,P.Area,SedimentRimChecks,SedimentCheckIndex,SedimentVisible,P.Fit.Interior,SedimentRim,SedimentBurial,SedimentCrest,SedimentDelta);
  ++SedimentIndex;ClearSedimentPending();return true;
 }
 for(int32 Ring=0;Ring<=2;++Ring)for(int32 DY=-Ring;DY<=Ring;++DY)for(int32 DX=-Ring;DX<=Ring;++DX){if(FMath::Max(FMath::Abs(DX),FMath::Abs(DY))!=Ring)continue;
  const FIntPoint K=Focus+FIntPoint(DX,DY);if(K.X<=-16||K.X>=15||K.Y<=-16||K.Y>=15||Residents.Contains(K)||!HaloReady(K))continue;
  if(Residents.Num()>=25)return false;
  const bool Checked=SedimentGeometryChecked;const auto Models=SedimentForms;const auto* Mesh=&Terrain;const FString ExpectedGeometry=SedimentExpectedGeometry;
  SedimentKey=K;SedimentDrop=false;SedimentPlanning=true;
  SedimentFuture=Async(EAsyncExecution::ThreadPool,[Checked,Models,Mesh,K,Seed,Spawn,SpawnYaw,ExpectedGeometry](){
   FSedimentJob Job;Job.GeometryExact=Checked;
   if(!Checked){FSHA1 Hash;for(const auto& V:Mesh->Vertices()){const std::array<double,3> Point{{Mesh->X(V)*100.,Mesh->Y(V)*100.,double(V.HeightM)*100.}};Hash.Update(reinterpret_cast<const uint8*>(Point.data()),uint32(sizeof(Point)));}
    for(const auto I:Mesh->Indices()){const int32 Index=int32(I);Hash.Update(reinterpret_cast<const uint8*>(&Index),sizeof(Index));}Hash.Final();uint8 Digest[20];Hash.GetHash(Digest);Job.GeometryExact=BytesToHex(Digest,20).Equals(ExpectedGeometry,ESearchCase::IgnoreCase);}
   if(!Job.GeometryExact)return Job;
   const auto Sample=[&](double X,double Y){return Mesh->Query(X,Y);};const double Yaw=FMath::DegreesToRadians(SpawnYaw);
   const auto Clear=[&](double X,double Y,double R){const FVector2D D=FVector2D(X,Y)-Spawn;const double Along=D.X*FMath::Cos(Yaw)+D.Y*FMath::Sin(Yaw),Across=FMath::Abs(D.X*FMath::Sin(Yaw)-D.Y*FMath::Cos(Yaw));return D.SizeSquared()>=FMath::Square(3.+R)&&!(Along>-R&&Along<16.+R&&Across<1.2+R);};
   Job.Plan=SedimentFragments::Build(Seed,K.X,K.Y,Models,*Mesh,Sample,Clear);return Job;
  });return false;
 }
 return false;
}

}
