#include "StudioVendorGrassTrialNative.h"
#include "VendorGrassDenseSources.h"
#include "VendorGrassConformingSources.h"
#include "ClovirenBladeConformNative.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "StaticMeshResources.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Actor.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "Misc/Paths.h"
#include "Math/RotationMatrix.h"
#if WITH_EDITOR
#include "StaticMeshCompiler.h"
#endif
namespace WildwoodStudio
{
namespace {
namespace G=Ecology::AuthoredGrassFamily;
namespace BladeFit=Ecology::ClovirenBladeConform;
namespace BladeNative=Ecology::ClovirenBladeConformNative;
constexpr unsigned UnitCap=384,RootCap=8192,TriangleCap=1200000,TileCap=128;
constexpr unsigned DenseUnitCap=768,DenseRootCap=32000,DenseTriangleCap=6000000,DenseTileCap=320;
constexpr unsigned MeadowUnitCap=1280,MeadowTileCap=640; // same resident root/triangle budget
bool FileMatches(const FString& Path,const TCHAR* Expected)
{
    TArray<uint8> Bytes;if(!Expected||FCString::Strlen(Expected)!=40||!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.IsEmpty())return false;
    uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);return BytesToHex(Digest,20).Equals(Expected,ESearchCase::IgnoreCase);
}
FTransform GrassPose(const G::Seat& Seat)
{
    const FVector N(Seat.NX,Seat.NY,Seat.NZ),D(FMath::Cos(Seat.Yaw),FMath::Sin(Seat.Yaw),0.);
    const FVector U=(D-FVector::DotProduct(D,N)*N).GetSafeNormal();
    return FTransform(FRotationMatrix::MakeFromXZ(U,N).ToQuat(),FVector(100.*Seat.X,100.*Seat.Y,100.*Seat.Z),FVector::OneVector);
}
}
namespace {
bool FindClovirenInstance(AActor& Owner,uint64 Id,UInstancedStaticMeshComponent*& Selected,int32& Instance)
{
    if(!Id||!Owner.HasAuthority()||!Owner.GetWorld()||!FParse::Param(FCommandLine::Get(),TEXT("StudioClovirenBladeOpticalWitness")))return false;
    TInlineComponentArray<UInstancedStaticMeshComponent*> Batches(&Owner);Selected=nullptr;Instance=INDEX_NONE;
    for(auto* Batch:Batches){if(!IsValid(Batch)||!Batch->IsRegistered()||!Batch->ComponentHasTag(TEXT("StudioClovirenBladeVisualTrial")))continue;
      for(int32 I=0;I<Batch->GetInstanceCount();++I)if(Batch->ComponentHasTag(FName(*FString::Printf(TEXT("StudioClovirenId_%d_%016llx"),I,Id)))){if(Selected)return false;Selected=Batch;Instance=I;}}
    return Selected&&Instance>=0&&Selected->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&!Selected->CanEverAffectNavigation()&&
      Selected->NumCustomDataFloats==int32(BladeFit::CustomFloats)&&Selected->PerInstanceSMCustomData.IsValidIndex(Instance*int32(BladeFit::CustomFloats)+int32(BladeFit::EnableSlot));
}
}
bool ReadStudioClovirenBladeOptical(AActor& Owner,uint64 Id,FStudioClovirenBladeOpticalWitness& Out)
{
    Out={};UInstancedStaticMeshComponent* Batch=nullptr;int32 Instance=INDEX_NONE;
    if(!FindClovirenInstance(Owner,Id,Batch,Instance)||!Batch->GetStaticMesh()||!Batch->GetInstanceTransform(Instance,Out.Pose,true))return false;
    const auto Approved=VendorGrassConformingApproved::Sources();const auto Source=VendorGrassDenseApproved::Sources();
    const auto Row=std::find_if(Approved.begin(),Approved.end(),[&](const auto& R){return Batch->GetStaticMesh()->GetPathName()==R.Mesh;});
    if(Row==Approved.end()||Batch->GetStaticMesh()->bAllowCPUAccess||!Batch->GetStaticMesh()->IsNaniteEnabled())return false;
    const auto Original=std::find_if(Source.begin(),Source.end(),[&](const auto& R){return R.Data.Id==Row->SourceId;});
    if(Original==Source.end()||Original->Data.Roots.size()!=Row->RootCount||Row->TipsCm.Num()!=int32(Row->RootCount))return false;
    auto* MID=Cast<UMaterialInstanceDynamic>(Batch->GetMaterial(0));if(!MID||!MID->Parent||MID->Parent->GetPathName()!=Row->Material)return false;
    const int32 Begin=Instance*int32(BladeFit::CustomFloats);const float Enabled=Batch->PerInstanceSMCustomData[Begin+int32(BladeFit::EnableSlot)];
    if(Enabled!=0.f&&Enabled!=1.f)return false;Out.SeatingEnabled=Enabled==1.f;Out.Id=Id;Out.MID=MID;
    Out.Bounds=Batch->GetStaticMesh()->GetBoundingBox().TransformBy(Out.Pose);
    if(!MID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("02 - Wind Direction")),Out.WindDirection)||
       !MID->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("03 - Wind Intensity")),Out.WindAmplitude))return false;
    for(unsigned I=0;I<Row->RootCount;++I){const auto& R=Original->Data.Roots[I];const FVector Tip=Row->TipsCm[int32(I)];
        const double CM=Batch->PerInstanceSMCustomData[Begin+int32(I)];if(!FMath::IsFinite(CM)||FMath::Abs(CM)>6.000001||Tip.Z<=100.*R.Z)return false;
        const FVector Offset(0.,0.,Out.SeatingEnabled?CM:0.);
        Out.Blades.Add({int32(I),Out.Pose.TransformPosition(FVector(100.*R.X,100.*R.Y,100.*R.Z))+Offset,Out.Pose.TransformPosition(Tip)+Offset,CM});}
    return Out.Blades.Num()==int32(Row->RootCount)&&Out.Bounds.IsValid!=0;
}
bool SetStudioClovirenBladeSeating(AActor& Owner,uint64 Id,bool Enabled)
{
    FStudioClovirenBladeOpticalWitness Verified;if(!ReadStudioClovirenBladeOptical(Owner,Id,Verified))return false;
    UInstancedStaticMeshComponent* Batch=nullptr;int32 Instance=INDEX_NONE;
    if(!FindClovirenInstance(Owner,Id,Batch,Instance))return false;
    if(!Batch->SetCustomDataValue(Instance,int32(BladeFit::EnableSlot),Enabled?1.f:0.f,true))return false;
    return Batch->PerInstanceSMCustomData[Instance*int32(BladeFit::CustomFloats)+int32(BladeFit::EnableSlot)]==(Enabled?1.f:0.f);
}
bool FStudioVendorGrassTrial::Begin(AActor& Owner,const FString& Dir,bool DenseRequested,bool MeadowRequested,bool ConformRequested)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    Dense=DenseRequested;Meadow=MeadowRequested;Conforming=ConformRequested;if((Meadow&&!Dense)||(Conforming&&!Meadow))return false;
    const TCHAR* Prefix=Dense?TEXT("WayfinderTest-Studio-Coverage-Bermuda-VendorGrassDense-"):TEXT("WayfinderTest-Studio-Coverage-Bermuda-VendorGrass-");
    const TCHAR* Receipt=Dense?TEXT("StudioVendorGrassDenseTrialReceipt.json"):TEXT("StudioVendorGrassTrialReceipt.json");
    const TCHAR* Digest=Dense?VendorGrassDenseApproved::ReceiptSHA256:VendorGrassApproved::ReceiptSHA256;
    const TCHAR* Digest1=Dense?VendorGrassDenseApproved::ReceiptSHA1:VendorGrassApproved::ReceiptSHA1;
    const unsigned Count=Dense?VendorGrassDenseApproved::SealCount:VendorGrassApproved::SealCount;
    const auto* FileSeals=Dense?VendorGrassDenseApproved::Seals:VendorGrassApproved::Seals;
    if(!FPaths::GetCleanFilename(Dir).StartsWith(Prefix)||FCString::Strlen(Digest)!=64||!Count||!FileMatches(Dir/Receipt,Digest1))return false;
    for(unsigned I=0;I<Count;++I){const auto& SealRow=FileSeals[I];if(!SealRow.File||!FString(SealRow.File).StartsWith(TEXT("Content/NaniteFoliageGrass/"))||!FileMatches(FPaths::ProjectDir()/SealRow.File,SealRow.SHA1))return false;}
    const auto Data=Dense?VendorGrassDenseApproved::Sources():VendorGrassApproved::Sources();if(Data.empty()||Data.size()>8||(Dense&&Data.size()!=6))return false;
    const auto Derivatives=VendorGrassConformingApproved::Sources();
    if(Conforming){
      if(Derivatives.size()!=2||VendorGrassConformingApproved::SealCount!=4||
         FCString::Strlen(VendorGrassConformingApproved::ReceiptSHA256)!=64||
         !FileMatches(Dir/TEXT("StudioVendorGrassConformingTrialReceipt.json"),VendorGrassConformingApproved::ReceiptSHA1))return false;
      for(unsigned I=0;I<VendorGrassConformingApproved::SealCount;++I){const auto& Row=VendorGrassConformingApproved::Seals[I];
        if(!Row.File||!FString(Row.File).StartsWith(TEXT("Content/UnwrittenLands/Environment/ClovirenBladeConforming/"))||!FileMatches(FPaths::ProjectDir()/Row.File,Row.SHA1))return false;}
    }
    UMaterialInterface* Original=nullptr;UMaterialInterface* ConformOriginal=nullptr;
    for(const auto& S:Data){if(!G::TrialEligible(S.Data)||S.Data.Kind!=G::Family::ClovirenNanite||!S.Mesh||!S.Material||!S.FallbackTriangles)return false;
      auto* Art=LoadObject<UStaticMesh>(nullptr,S.Mesh);
      if(Art&&Art->IsCompiling()){TStrongObjectPtr<UStaticMesh> Keep(Art);TArray<UStaticMesh*> Pending={Art};FStaticMeshCompilingManager::Get().FinishCompilation(Pending);}
      if(!Art||Art->GetPathName()!=S.Mesh||Art->IsCompiling()||!Art->HasValidRenderData(true)||Art->bAllowCPUAccess||!Art->IsNaniteEnabled()||uint32(Art->GetNumTriangles(0))!=S.FallbackTriangles||Art->GetStaticMaterials().Num()!=1||!Art->GetMaterial(0)||Art->GetMaterial(0)->GetPathName()!=S.Material)return false;
      const FVector Dim=Art->GetBoundingBox().GetSize()*.01;
      if(!Dim.Equals(FVector(S.Data.NativeWidthM,S.Data.NativeDepthM,S.Data.NativeHeightM),.001))return false;
      if(Original&&Original!=Art->GetMaterial(0))return false;
      Original=Art->GetMaterial(0);
      const bool Full=Conforming&&S.Data.Roots.size()>=47;
      if(Full){
        const auto Row=std::find_if(Derivatives.begin(),Derivatives.end(),[&](const auto& V){return V.SourceId==S.Data.Id;});
        if(Row==Derivatives.end()||Row->SourceTriangles!=S.Data.NativeTriangles||Row->RootCount!=S.Data.Roots.size()||Row->TipsCm.Num()!=int32(Row->RootCount))return false;
        auto* Derivative=LoadObject<UStaticMesh>(nullptr,Row->Mesh);
        if(Derivative&&Derivative->IsCompiling()){TStrongObjectPtr<UStaticMesh> Keep(Derivative);TArray<UStaticMesh*> Pending={Derivative};FStaticMeshCompilingManager::Get().FinishCompilation(Pending);}
        if(!Derivative||Derivative->GetPathName()!=Row->Mesh||Derivative->IsCompiling()||!Derivative->HasValidRenderData(true)||Derivative->bAllowCPUAccess||!Derivative->IsNaniteEnabled()||Derivative->GetNumTriangles(0)<=0||uint32(Derivative->GetNumTriangles(0))>Row->SourceTriangles||Derivative->GetStaticMaterials().Num()!=1||!Derivative->GetMaterial(0)||Derivative->GetMaterial(0)->GetPathName()!=Row->Material)return false;
        const auto* Render=Derivative->GetRenderData();if(!Render||Render->LODResources.Num()!=1||Render->LODResources[0].VertexBuffers.StaticMeshVertexBuffer.GetNumTexCoords()!=2||!Render->LODResources[0].VertexBuffers.StaticMeshVertexBuffer.GetUseFullPrecisionUVs())return false;
        if(!Derivative->GetBoundingBox().GetSize().Equals(Art->GetBoundingBox().GetSize()+FVector(0.,0.,12.),.15))return false;
        if(ConformOriginal&&ConformOriginal!=Derivative->GetMaterial(0))return false;ConformOriginal=Derivative->GetMaterial(0);Art=Derivative;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVIREN_CONFORM_SOURCE id=%016llx roots=%u source_triangles=%u actual_fallback_triangles=%u actual_uv_channels=2 full_precision=1 original_source_fresh_verified=1 runtime_cpu_access=0"),S.Data.Id,Row->RootCount,Row->SourceTriangles,unsigned(Derivative->GetNumTriangles(0)));
      }
      ConformingVariants.Add(Full);Meshes.Emplace(Art);Sources.push_back(S.Data);
      UE_LOG(LogTemp,Display,TEXT("STUDIO_VENDOR_GRASS_SOURCE id=%016llx mesh=%s fallback_triangles=%u source_triangles=%u roots=%u source_cpu_access=0 nanite=1 source_geometry_from_private_native_readback=1"),S.Data.Id,S.Mesh,S.FallbackTriangles,S.Data.NativeTriangles,unsigned(S.Data.Roots.size()));
    }
    if(!Original)return false;Material.Reset(UMaterialInstanceDynamic::Create(Original,&Owner));if(!Material.Get())return false;
    if(Conforming){if(!ConformOriginal)return false;ConformingMaterial.Reset(UMaterialInstanceDynamic::Create(ConformOriginal,&Owner));if(!ConformingMaterial.Get())return false;ConformingMaterial->SetScalarParameterValue(TEXT("03 - Wind Intensity"),0.f);}
    Material->SetScalarParameterValue(TEXT("03 - Wind Intensity"),0.f);return true;
#else
    (void)Owner;(void)Dir;(void)DenseRequested;(void)MeadowRequested;(void)ConformRequested;return false;
#endif
}
bool FStudioVendorGrassTrial::AdvanceWind(const FVector2D& WindOwner)
{
    if(!Material.Get()||!FMath::IsFinite(WindOwner.X)||!FMath::IsFinite(WindOwner.Y))return false;
    const auto Control=G::ClovirenControl(WindOwner.X,WindOwner.Y);if(!Control.Valid)return false;const float Direction=float(Control.DirectionDegrees);
    // Dimensionless artist amplitude, not claim of calibrated physical velocity.
    // Preserve authored breeze pattern and non-wind parameters. One owner only.
    const float Intensity=float(Control.ArtistAmplitude);
    Material->SetScalarParameterValue(TEXT("02 - Wind Direction"),Direction);
    Material->SetScalarParameterValue(TEXT("03 - Wind Intensity"),Intensity);
    float D=0.f,I=0.f;
    if(!Material->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("02 - Wind Direction")),D)||!Material->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("03 - Wind Intensity")),I)||!FMath::IsNearlyEqual(D,Direction,.001f)||!FMath::IsNearlyEqual(I,Intensity,.001f))return false;
    if(Conforming){if(!ConformingMaterial.Get())return false;ConformingMaterial->SetScalarParameterValue(TEXT("02 - Wind Direction"),Direction);ConformingMaterial->SetScalarParameterValue(TEXT("03 - Wind Intensity"),Intensity);float CD=0.f,CI=0.f;
        if(!ConformingMaterial->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("02 - Wind Direction")),CD)||!ConformingMaterial->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("03 - Wind Intensity")),CI)||!FMath::IsNearlyEqual(CD,D,.001f)||!FMath::IsNearlyEqual(CI,I,.001f))return false;
        if(!WindBound||!LastOwner.Equals(WindOwner,.05))UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVIREN_CONFORM_WIND owner_mps=%.6f,%.6f original_mid=%.6f,%.6f conform_mid=%.6f,%.6f actual_shared_owner=1 optical_motion=0"),WindOwner.X,WindOwner.Y,D,I,CD,CI);}
    if(!WindBound||!LastOwner.Equals(WindOwner,.05)){UE_LOG(LogTemp,Display,TEXT("STUDIO_VENDOR_GRASS_WIND actual_owner_mps=%.6f,%.6f mid_direction_deg=%.6f mid_amplitude=%.6f authored_wpo=1 actual_mid_readback=1 optical_motion=0"),WindOwner.X,WindOwner.Y,D,I);LastOwner=WindOwner;WindBound=true;}
    return true;
}
bool FStudioVendorGrassTrial::Needs(FIntPoint Key,const FVector2D& WalkerM)const
{
    const FTile* T=Tiles.Find(Key);return !T||FVector2D::DistSquared(T->Walker,WalkerM)>16.;
}
bool FStudioVendorGrassTrial::Witness(const FVector2D& WalkerM,int32 Station)const
{
    unsigned Units=0,RootCount=0;uint64 Triangles=0;TArray<FString> Ids;TMap<FIntPoint,double> MeadowCellProjection;double Projection=0.;
    for(const auto& Pair:Tiles){unsigned Actual=0;for(const auto& Weak:Pair.Value.Batches){const auto* B=Weak.Get();if(!B||!B->IsRegistered()||(B->GetMaterial(0)!=Material.Get()&&(!Conforming||B->GetMaterial(0)!=ConformingMaterial.Get())))return false;Actual+=unsigned(B->GetInstanceCount());}
      if(Actual!=Pair.Value.Seats.size())return false;
      for(const auto& Seat:Pair.Value.Seats)if(FVector2D::DistSquared(FVector2D(Seat.X,Seat.Y),WalkerM)<=36.){++Units;RootCount+=Seat.Roots;Triangles+=Seat.Triangles;Ids.Add(FString::Printf(TEXT("%016llx"),Seat.Id));if(Meadow){Projection+=Seat.UnionM2;MeadowCellProjection.FindOrAdd(FIntPoint(FMath::FloorToInt(Seat.X),FMath::FloorToInt(Seat.Y)))+=Seat.UnionM2;}}}
    Ids.Sort();const FString Joined=FString::Join(Ids,TEXT(","));
    UE_LOG(LogTemp,Display,TEXT("STUDIO_VENDOR_GRASS_STATION sample=%d xy=%.6f,%.6f units=%u roots=%u source_triangles=%llu ids=%s actual_registered=1 radius_m=6 optical_coverage=0"),Station,WalkerM.X,WalkerM.Y,Units,RootCount,Triangles,*Joined);
    if(Meadow){unsigned Half=0;double CappedSum=0.;for(const auto& Cell:MeadowCellProjection){Half+=unsigned(Cell.Value>=.15);CappedSum+=FMath::Min(1.,Cell.Value);}
      UE_LOG(LogTemp,Display,TEXT("STUDIO_VENDOR_MEADOW_STATION sample=%d radius_m=6 actual_occupied_cells=%d cells_sum_at_least_015m2=%u source_projected_sum_m2=%.6f cell_capped_projection_sum_m2=%.6f overlap_unknown=1 optical_coverage=0"),Station,MeadowCellProjection.Num(),Half,Projection,CappedSum);}
    return true;
}
void FStudioVendorGrassTrial::Retire(AActor& Owner,FIntPoint Key)
{
    if(auto* Item=Tiles.Find(Key)){for(auto& Weak:Item->Batches)if(auto* C=Weak.Get()){C->ClearInstances();C->UnregisterComponent();Owner.RemoveInstanceComponent(C);C->DestroyComponent();}Tiles.Remove(Key);}
}
void FStudioVendorGrassTrial::Cull(AActor& Owner,FIntPoint Focus)
{
    TArray<FIntPoint> Keys;Tiles.GetKeys(Keys);for(const auto Key:Keys)if(FMath::Abs(Key.X-Focus.X)>1||FMath::Abs(Key.Y-Focus.Y)>1)Retire(Owner,Key);
}
void FStudioVendorGrassTrial::End(AActor& Owner)
{
    TArray<FIntPoint> Keys;Tiles.GetKeys(Keys);for(const auto Key:Keys)Retire(Owner,Key);
    Meshes.Reset();Sources.clear();ConformingVariants.Reset();Material.Reset();ConformingMaterial.Reset();WindBound=false;Dense=false;Meadow=false;Conforming=false;
}
bool FStudioVendorGrassTrial::AdvanceTile(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Key,const FVector2D& WalkerM,uint64 Seed,
        const TFunction<ForestArt::Site(double,double)>& Sample,const TFunction<double(double,double,const ForestArt::Site&)>& Light,
        const TFunction<double(double,double)>& Patch,const TFunction<bool(double,double,double)>& Clear,const TFunction<bool(double,double,double)>& ClearRoot)
{
    if(!Needs(Key,WalkerM))return true;
    Retire(Owner,Key);Ecology::BermudaOrganicBeds::RootIndex Index;unsigned Units=0,Roots=0,Tris=0;
    for(const auto& Pair:Tiles){Units+=unsigned(Pair.Value.Seats.size());Roots+=unsigned(Pair.Value.Roots.size());for(const auto& Seat:Pair.Value.Seats)Tris+=Seat.Triangles;if(!Pair.Value.Roots.empty()){if(!Index.Clears(Pair.Value.Roots))return false;Index.Add(Pair.Value.Roots);}}
    const unsigned UCap=Meadow?MeadowUnitCap:(Dense?DenseUnitCap:UnitCap),RCap=Dense?DenseRootCap:RootCap,TCap=Dense?DenseTriangleCap:TriangleCap,KCap=Meadow?MeadowTileCap:(Dense?DenseTileCap:TileCap);
    if(Units>UCap||Roots>RCap||Tris>TCap)return false;
    const auto Nearby=[&](double X,double Y,double R){return FVector2D::DistSquared(FVector2D(X,Y),WalkerM)<100.&&Clear(X,Y,R);};
    const double Start=FPlatformTime::Seconds();
    const auto FitFull=[&](const G::Source& S,double X,double Y,double Yaw,G::Seat& Out,std::vector<Ecology::BermudaOrganicBeds::Point>& Points){
        const auto F=BladeFit::Fit(S,X,Y,Yaw,Sample,Light,Patch,Nearby,ClearRoot,Index);if(!F.Valid)return false;
        Out.SourceId=S.Id;Out.X=F.X;Out.Y=F.Y;Out.Z=F.Z;Out.Yaw=F.Yaw;Out.NX=F.NX;Out.NY=F.NY;Out.NZ=F.NZ;Out.MaxRootResidualM=F.MaxEncodedResidualM;Out.UnionM2=S.ProjectedUnionM2;Out.Triangles=S.NativeTriangles;Out.Roots=F.RootCount;Out.Conformed=true;Out.BladeData=F.Data;Points=F.XY;
        for(const auto& P:F.RootGround)Out.BladeGround.push_back({P.X,P.Y,P.Z});return true;};
    auto Plan=G::Build(Key.X,Key.Y,Seed,Sources,{FMath::Min(KCap,UCap-Units),RCap-Roots,TCap-Tris},Dense?18.:3.,Sample,Light,Patch,Nearby,ClearRoot,Index,{Dense,WalkerM.X,WalkerM.Y,10.,Meadow,Conforming},FitFull);
    const double PlannedMS=1000.*(FPlatformTime::Seconds()-Start);
    auto& Tile=Tiles.Add(Key);Tile.Walker=WalkerM;Tile.Seats=MoveTemp(Plan.Seats);
    const FTransform Frame=Surface.GetComponentTransform();
    for(int32 V=0;V<Meshes.Num();++V){const auto& Source=Sources[std::size_t(V)];TArray<FTransform> Transforms;std::vector<const FSeat*> Seats;
      for(const auto& Seat:Tile.Seats)if(Seat.SourceId==Source.Id){Transforms.Add(GrassPose(Seat));Seats.push_back(&Seat);}
      if(Transforms.IsEmpty())continue;const bool Full=ConformingVariants[V];auto* ActiveMID=Full?ConformingMaterial.Get():Material.Get();if(!ActiveMID)return false;
      auto* Batch=NewObject<UInstancedStaticMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);if(!Batch)return false;
      Batch->SetupAttachment(&Surface);Owner.AddInstanceComponent(Batch);Tile.Batches.Add(Batch);Batch->ComponentTags.Add(TEXT("StudioVendorGrassVisualTrial"));
      Batch->SetStaticMesh(Meshes[V].Get());Batch->SetMaterial(0,ActiveMID);Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);Batch->SetCollisionResponseToAllChannels(ECR_Ignore);Batch->SetCanEverAffectNavigation(false);Batch->SetGenerateOverlapEvents(false);Batch->SetCastShadow(true);Batch->SetEvaluateWorldPositionOffset(true);Batch->SetMobility(EComponentMobility::Movable);if(Full&&!BladeNative::PrepareCustomData(*Batch))return false;
      Batch->AddInstances(Transforms,false,false,false);
      if(Full){Batch->ComponentTags.Add(TEXT("StudioClovirenBladeVisualTrial"));
        for(int32 I=0;I<Transforms.Num();++I){const auto& Seat=*Seats[std::size_t(I)];BladeFit::Seat F;F.Valid=Seat.Conformed;F.RootCount=Seat.Roots;F.Data=Seat.BladeData;if(!BladeNative::UploadAndReadBack(*Batch,I,F))return false;
          Batch->ComponentTags.Add(FName(*FString::Printf(TEXT("StudioClovirenId_%d_%016llx"),I,Seat.Id)));}}
      Batch->RegisterComponent();
      if(!Batch->IsRegistered()||Batch->GetInstanceCount()!=Transforms.Num()||Batch->GetMaterial(0)!=ActiveMID||Batch->GetStaticMesh()!=Meshes[V].Get()||Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Batch->CanEverAffectNavigation()||Batch->GetGenerateOverlapEvents())return false;
      for(int32 I=0;I<Transforms.Num();++I){FTransform Actual;if(!Batch->GetInstanceTransform(I,Actual,false)||!Actual.Equals(Transforms[I],.001))return false;
        if(Full){const auto& Seat=*Seats[std::size_t(I)];BladeFit::Seat F;F.Valid=Seat.Conformed;F.RootCount=Seat.Roots;F.Data=Seat.BladeData;for(const auto& P:Seat.BladeGround){F.RootGround.push_back({P[0],P[1],P[2]});Tile.Roots.push_back({P[0],P[1]});}
          double MaxHit=0.;if(!BladeNative::ActualPhysicalRootWitness(*Batch,I,Surface,Source,F,&MaxHit))return false;
          double MaxTravel=0.;for(unsigned J=0;J<F.RootCount;++J)MaxTravel=FMath::Max(MaxTravel,FMath::Abs(double(F.Data[J])));
          UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVIREN_CONFORM_INSTANCE id=%016llx source=%016llx tile=%d,%d xy=%.6f,%.6f roots=%u root_rays=%u custom_floats=49 max_offset_cm=%.6f max_ray_cm=%.6f actual_registered=1 no_collision=1 source_geometry_preserved=1 gpu_consumption=0"),Seat.Id,Source.Id,Key.X,Key.Y,Seat.X,Seat.Y,Seat.Roots,Seat.Roots,MaxTravel,MaxHit);
          UE_LOG(LogTemp,Display,TEXT("STUDIO_VENDOR_GRASS_INSTANCE id=%016llx source=%016llx tile=%d,%d roots=%u root_rays=%u max_ray_cm=%.6f native_scale=1 actual_registered=1 no_collision=1 no_nav=1 optical_motion=0"),Seat.Id,Source.Id,Key.X,Key.Y,Seat.Roots,Seat.Roots,MaxHit);continue;}
        double Max=0.;for(const auto& R:Source.Roots){const FVector P=Actual.TransformPosition(FVector(R.X*100.,R.Y*100.,R.Z*100.)),Bottom=Frame.TransformPosition(P);FHitResult Hit;
          if(!Surface.LineTraceComponent(Hit,Bottom+FVector(0,0,20.),Bottom-FVector(0,0,20.),FCollisionQueryParams::DefaultQueryParam)||FVector::Dist(Hit.ImpactPoint,Bottom)>.81)return false;
          Max=FMath::Max(Max,FVector::Dist(Hit.ImpactPoint,Bottom));Tile.Roots.push_back({P.X*.01,P.Y*.01});
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_VENDOR_GRASS_INSTANCE id=%016llx source=%016llx tile=%d,%d roots=%u root_rays=%u max_ray_cm=%.6f native_scale=1 actual_registered=1 no_collision=1 no_nav=1 optical_motion=0"),Seats[std::size_t(I)]->Id,Source.Id,Key.X,Key.Y,unsigned(Source.Roots.size()),unsigned(Source.Roots.size()),Max);
      }
    }
    UE_LOG(LogTemp,Display,TEXT("STUDIO_VENDOR_GRASS_TILE tile=%d,%d units=%u roots=%u source_triangles=%llu source_projection_sum_m2=%.6f considered=%u habitat=%u clearance=%u fit=%u spacing=%u budget=%u plan_ms=%.3f registration_ms=%.3f visual_coverage=0"),Key.X,Key.Y,unsigned(Tile.Seats.size()),Plan.Roots,static_cast<uint64>(Plan.Triangles),Plan.SumProjectedUnionM2,Plan.Considered,Plan.HabitatRejected,Plan.ClearanceRejected,Plan.RootFitRejected,Plan.SpacingRejected,Plan.BudgetRejected,PlannedMS,1000.*(FPlatformTime::Seconds()-Start)-PlannedMS);
    if(Conforming)UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVIREN_CONFORM_TILE tile=%d,%d units=%u roots=%u actual_source_roots_seated=1 gpu_consumption=0"),Key.X,Key.Y,Plan.ConformedUnits,Plan.ConformedRoots);
    if(Meadow)for(const auto& Count:Plan.BySource)UE_LOG(LogTemp,Display,TEXT("STUDIO_VENDOR_MEADOW_SOURCE tile=%d,%d source=%016llx tried=%u accepted=%u budget=%u clearance=%u fit=%u spacing=%u"),Key.X,Key.Y,Count.Id,Count.Tried,Count.Accepted,Count.Budget,Count.Clearance,Count.Fit,Count.Spacing);
    if(Meadow)UE_LOG(LogTemp,Display,TEXT("STUDIO_VENDOR_MEADOW_COVER tile=%d,%d source_projected_sum_m2=%.6f encountered_eligible_cells=%u target_met_cells=%u encountered_target_sum_m2=%.6f alternative_fit_attempts=%u same_root_triangle_caps=1 visual_coverage=0"),Key.X,Key.Y,Plan.SumProjectedUnionM2,Plan.MeadowCells,Plan.MeadowGoalMet,Plan.MeadowGoalSumM2,Plan.AlternativeFits);
    return true;
}
}
