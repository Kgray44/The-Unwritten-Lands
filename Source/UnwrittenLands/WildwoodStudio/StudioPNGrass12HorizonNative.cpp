#include "StudioPNGrass12HorizonNative.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "StaticMeshResources.h"
#include "Math/RotationMatrix.h"

namespace WildwoodStudio {
namespace G=HanamiQualifiedHorizonGrass;
namespace H=HanamiHorizonEcology;
namespace {
constexpr TCHAR MeshPath[]=TEXT("/Game/PN_FoliageCollection/Meshes/grassMesh/grass_12_01_mesh.grass_12_01_mesh");
constexpr TCHAR MaterialPath[]=TEXT("/Game/PN_FoliageCollection/Materials/grassMaterials/grassMaterials/grass_12_01_Mat.grass_12_01_Mat");
bool Match(const FString& Path,const FString& Expected){
    TArray<uint8> Bytes;
    return Expected.Len()==40&&FFileHelper::LoadFileToArray(Bytes,*Path)&&FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num()).ToString().Equals(Expected,ESearchCase::IgnoreCase);
}
FTransform Pose(const G::Seat& P){
    const FVector Normal(P.NX,P.NY,P.NZ);
    const FVector Desired(FMath::Cos(P.Yaw),FMath::Sin(P.Yaw),0.);
    const FVector Tangent=(Desired-Normal*FVector::DotProduct(Desired,Normal)).GetSafeNormal();
    return FTransform(FRotationMatrix::MakeFromZX(Normal,Tangent).ToQuat(),FVector(P.X*100.,P.Y*100.,P.Z*100.),FVector::OneVector);
}
FIntPoint Key(const G::PatchPlan& P){return FIntPoint(P.Cell.X,P.Cell.Y);}
}
bool FStudioPNGrass12Horizon::Begin(AActor& Owner,const Approval& Approved,Budget Residual,bool ExplicitPrivateScope,bool LegacyHorizonActive){
    if(!IsInGameThread()||Active()||!ExplicitPrivateScope||LegacyHorizonActive||!Approved.ActualOpticalAccepted||
       !G::Valid(Approved.Source)||Approved.Source.Variant!=0||G::SupportCount(Approved.Source)!=12||
       Approved.PhysicalSourceAndMotionReceipt.Len()!=64||Approved.RuntimeTransferReceipt.Len()!=64||
       Approved.Packages.Num()!=15||Approved.ActualNativeUVCounts[0]!=3||!Residual.Roots||Residual.Roots>H::ExistingRootBudget||Residual.Triangles>H::ExistingTallBudget)return false;
    auto* W=Owner.GetWorld();if(!W||!W->IsGameWorld())return false;
    TSet<FString> All;
    for(const auto& SealRow:Approved.Packages){
        const FString& Rel=SealRow.Relative;
        if((!Rel.StartsWith(TEXT("PN_FoliageCollection/"))&&Rel!=TEXT("Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.uasset"))||
           Rel.Contains(TEXT(".."))||!Rel.EndsWith(TEXT(".uasset"))||All.Contains(Rel)||!Match(FPaths::ProjectContentDir()/Rel,SealRow.SHA1))return false;
        All.Add(Rel);
    }
    if(!All.Contains(TEXT("PN_FoliageCollection/Meshes/grassMesh/grass_12_01_mesh.uasset"))||
       !All.Contains(TEXT("PN_FoliageCollection/Materials/grassMaterials/grassMaterials/grass_12_01_Mat.uasset"))||
       !All.Contains(TEXT("PN_FoliageCollection/Materials/PN_WindParameters.uasset"))||
       !All.Contains(TEXT("Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.uasset")))return false;
    auto* ActualMesh=LoadObject<UStaticMesh>(nullptr,MeshPath);
    if(!ActualMesh||ActualMesh->GetPathName()!=MeshPath||ActualMesh->GetStaticMaterials().Num()!=1)return false;
    const auto* Mat=ActualMesh->GetMaterial(0);const auto* Data=ActualMesh->GetRenderData();
    if(!Mat||Mat->GetPathName()!=MaterialPath||!Mat->IsTwoSided()||Mat->GetBlendMode()!=BLEND_Masked||
       !Mat->GetShadingModels().HasShadingModel(MSM_TwoSidedFoliage)||!Data||Data->LODResources.Num()!=4)return false;
    constexpr unsigned Exact[4]{68,64,64,64};
    for(int32 L=0;L<4;++L){
        const auto& Lod=Data->LODResources[L];
        const unsigned UVCount=Lod.VertexBuffers.StaticMeshVertexBuffer.GetNumTexCoords();
        if(Lod.GetNumTriangles()!=Exact[L]||UVCount<2||UVCount!=Approved.ActualNativeUVCounts[L])return false;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_PN_GRASS12_HORIZON_LOD lod=%d triangles=%u uv_count=%u audited_channels=2"),L,Exact[L],UVCount);
    }
    if(!Wind.Begin(*W,Approved.Wind,true))return false;
    Source=Approved.Source;Limit=Residual;WorldOwner=&Owner;Mesh.Reset(ActualMesh);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_PN_GRASS12_HORIZON_ADMISSION source_groups=6 source_heel_endpoints=12 lods=4 packages=15 triangles0=68 triangles1=64 triangles2=64 triangles3=64 stock_clumps=%u stock_triangles=%u canonical_near_gate_pending=1 native_cpu_vertices_verified=0 optical_world=0 release=0"),Limit.Roots,Limit.Triangles);
    return true;
}
void FStudioPNGrass12Horizon::Cancel(){Pending={};Generation=0;Cursor=0;FailedRays=0;MaxRayCm=0.;}
bool FStudioPNGrass12Horizon::Queue(Patch Candidate,uint64 CanonicalGeneration){
    if(!IsInGameThread()||!Active()||!CanonicalGeneration||Generation||!Candidate.Cell.Id||Candidate.Cell.Score<=0.||Candidate.Seats.empty()||
       Residents.Contains(Key(Candidate))||Residents.Num()>=int32(G::MaxChunks))return false;
    unsigned Clumps=0,Triangles=0;std::set<uint64> Occupied;
    for(const auto& R:Residents){Clumps+=R.Value.Plan.Used.Clumps;Triangles+=R.Value.Plan.Used.SourceTriangles;for(const auto& S:R.Value.Plan.Seats)Occupied.insert(S.Id);}
    G::Stock U{};
    for(const auto& S:Candidate.Seats){
        if(S.Variant!=0||!S.Id||!Occupied.insert(S.Id).second||!std::isfinite(S.X+S.Y+S.Z+S.Yaw+S.NX+S.NY+S.NZ+S.MaxRootResidualM)||
           S.MaxRootResidualM>G::PhysicalBottomResidualM||S.MaxRootResidualM<0.||
           S.X<Candidate.Cell.X*ForestArt::TileM+.23||S.X>=(Candidate.Cell.X+1)*ForestArt::TileM-.23||
           S.Y<Candidate.Cell.Y*ForestArt::TileM+.23||S.Y>=(Candidate.Cell.Y+1)*ForestArt::TileM-.23||
           std::abs(std::sqrt(S.NX*S.NX+S.NY*S.NY+S.NZ*S.NZ)-1.)>.001||S.NZ<.89||
           !G::Spend(U,Source,{G::MaxClumpsPerChunk,Limit.Triangles}))return false;
    }
    if(Clumps>Limit.Roots||Triangles>Limit.Triangles||U.Clumps>Limit.Roots-Clumps||U.SourceTriangles>Limit.Triangles-Triangles||
       U.Clumps!=Candidate.Used.Clumps||U.SourceTriangles!=Candidate.Used.SourceTriangles||U.SupportRays!=Candidate.Used.SupportRays||
       std::abs(U.MaskedSourceProjectionSumM2-Candidate.Used.MaskedSourceProjectionSumM2)>1.e-7)return false;
    Pending=MoveTemp(Candidate);Generation=CanonicalGeneration;
    return true;
}
bool FStudioPNGrass12Horizon::Advance(AActor& Owner,UPrimitiveComponent& Surface,uint64 CurrentCanonicalGeneration,const FVector2D& OwnerMps){
    if(!IsInGameThread()||!Active()||WorldOwner.Get()!=&Owner||!Surface.IsRegistered()||Surface.GetOwner()!=&Owner)return false;
    if(!Wind.Advance(OwnerMps,false)){Cancel();return false;}
    if(!Generation)return true;
    if(Generation!=CurrentCanonicalGeneration){Cancel();return true;}
    const double Start=FPlatformTime::Seconds();unsigned Rays=0;
    while(Cursor<Pending.Seats.size()&&Rays<24&&FPlatformTime::Seconds()-Start<.001){
        const auto& S=Pending.Seats[Cursor];const FTransform T=Pose(S);
        for(const auto& Root:Source.ActualRoots)for(const auto& Bottom:Root.ActualBottom){
            const FVector W=Surface.GetComponentTransform().TransformPosition(T.TransformPosition(FVector(Bottom.X*100.,Bottom.Y*100.,Bottom.Z*100.)));
            FHitResult Hit;const bool HitOK=Surface.LineTraceComponent(Hit,W+FVector(0,0,20.),W-FVector(0,0,20.),FCollisionQueryParams::DefaultQueryParam)&&Hit.GetComponent()==&Surface;
            const double Error=HitOK?FVector::Dist(W,Hit.ImpactPoint):100.;
            MaxRayCm=FMath::Max(MaxRayCm,Error);++Rays;
            if(Error>100.*G::PhysicalBottomResidualM)++FailedRays;
        }
        ++Cursor;
    }
    if(Cursor!=Pending.Seats.size())return true;
    if(FailedRays){
        UE_LOG(LogTemp,Warning,TEXT("STUDIO_PN_GRASS12_HORIZON_CONTACT_HOLD tile=%d,%d failed=%u max_residual_cm=%.8f"),Pending.Cell.X,Pending.Cell.Y,FailedRays,MaxRayCm);
        Cancel();return false;
    }
    const bool OK=Publish(Owner,Surface);Cancel();return OK;
}
bool FStudioPNGrass12Horizon::Publish(AActor& Owner,UPrimitiveComponent& Surface){
    auto* Group=NewObject<UHierarchicalInstancedStaticMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
    if(!Group)return false;
    Group->SetupAttachment(&Surface);Owner.AddInstanceComponent(Group);Group->SetMobility(EComponentMobility::Movable);
    Group->SetStaticMesh(Mesh.Get());Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);Group->SetCollisionResponseToAllChannels(ECR_Ignore);
    Group->SetCanEverAffectNavigation(false);Group->SetGenerateOverlapEvents(false);Group->SetEvaluateWorldPositionOffset(true);
    Group->SetCullDistances(14800,16000);Group->ComponentTags.Add(TEXT("StudioPNGrass12HorizonQualification"));Group->RegisterComponent();
    const auto Fail=[&](){Group->ClearInstances();Group->UnregisterComponent();Owner.RemoveInstanceComponent(Group);Group->DestroyComponent();return false;};
    if(!Group->IsRegistered()||Group->GetStaticMesh()!=Mesh.Get()||Group->GetMaterial(0)!=Mesh->GetMaterial(0)||
       Group->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Group->CanEverAffectNavigation()||Group->GetGenerateOverlapEvents())return Fail();
    for(const auto& S:Pending.Seats){
        const auto Desired=Pose(S);const int32 Index=Group->AddInstance(Desired,false);FTransform Actual;
        if(Index<0||!Group->GetInstanceTransform(Index,Actual,false)||!Actual.Equals(Desired,.001))return Fail();
    }
    if(Group->GetInstanceCount()!=int32(Pending.Seats.size()))return Fail();
    UE_LOG(LogTemp,Display,TEXT("STUDIO_PN_GRASS12_HORIZON_COMMIT tile=%d,%d id=%016llx clumps=%u root_groups=%u physical_rays=%u source_triangles=%u source_alpha_sum_m2=%.9f max_residual_cm=%.9f registered=1 native_scale=1 original_material=1 optical=0"),Pending.Cell.X,Pending.Cell.Y,Pending.Cell.Id,Pending.Used.Clumps,6*Pending.Used.Clumps,Pending.Used.SupportRays,Pending.Used.SourceTriangles,Pending.Used.MaskedSourceProjectionSumM2,MaxRayCm);
    const FIntPoint ChunkKey=Key(Pending);Residents.Add(ChunkKey,Resident{Group,MoveTemp(Pending)});
    return true;
}
void FStudioPNGrass12Horizon::RetainSelected(AActor& Owner,const std::vector<G::ChunkChoice>& Current){
    if(WorldOwner.Get()!=&Owner)return;
    TSet<FIntPoint> Keep;
    for(const auto& Choice:Current)Keep.Add(FIntPoint(Choice.Tile.X,Choice.Tile.Y));
    if(Generation&&!Keep.Contains(Key(Pending)))Cancel();
    for(auto It=Residents.CreateIterator();It;++It)if(!Keep.Contains(It.Key())){
        if(auto* Group=It.Value().Group.Get()){Group->ClearInstances();Group->UnregisterComponent();Owner.RemoveInstanceComponent(Group);Group->DestroyComponent();}
        It.RemoveCurrent();
    }
}
void FStudioPNGrass12Horizon::Forget(AActor& Owner,FIntPoint Tile){
    if(WorldOwner.Get()!=&Owner)return;
    const auto Affected=[&](FIntPoint Cell){return FMath::Abs(Cell.X-Tile.X)<=1&&FMath::Abs(Cell.Y-Tile.Y)<=1;};
    if(Generation&&Affected(Key(Pending)))Cancel();
    for(auto It=Residents.CreateIterator();It;++It)if(Affected(It.Key())){
        if(auto* Group=It.Value().Group.Get()){Group->ClearInstances();Group->UnregisterComponent();Owner.RemoveInstanceComponent(Group);Group->DestroyComponent();}
        It.RemoveCurrent();
    }
}
void FStudioPNGrass12Horizon::End(AActor& Owner){
    if(WorldOwner.Get()!=&Owner)return;
    TArray<FIntPoint> Keys;Residents.GetKeys(Keys);for(auto K:Keys)Forget(Owner,K);
    Cancel();Wind.End();Mesh.Reset();WorldOwner.Reset();Source={};Limit={};
}
}
