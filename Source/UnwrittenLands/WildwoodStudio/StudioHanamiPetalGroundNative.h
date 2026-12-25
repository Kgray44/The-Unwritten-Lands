#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CollisionQueryParams.h"
#include "StudioRoute.h"
#include "ForestArtNative.h"
#include "StudioHanamiMaterialEvidence.h"
#include "../Verdant/Zephyr/HanamiGroundDeposit.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "UObject/StrongObjectPtr.h"
#if WITH_EDITOR
#include "StaticMeshCompiler.h"
#endif
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("StudioHanamiPetalPrivate.h")
#include "StudioHanamiPetalPrivate.h"
#define STUDIO_HANAMI_PETAL_PIN 1
#else
#define STUDIO_HANAMI_PETAL_PIN 0
#endif

namespace Verdant::Zephyr::HanamiGround
{
// Native batched initial ground deposits, owned and retired by the existing
// Studio GroundLife (Zephyr ground-contact owner). No detached branch event,
// extra weather clock, actor per petal, pickup or fabricated historical fall.
struct FInitialGroundOwner
{
    using TileMap=TMap<FIntPoint,TUniquePtr<WildwoodStudio::ForestArt::FNativeTile>>;
    using Group=UHierarchicalInstancedStaticMeshComponent;
    TStrongObjectPtr<UStaticMesh> Palette[3];
    TMap<FIntPoint,TArray<TWeakObjectPtr<Group>>> Resident;
    TMap<FIntPoint,unsigned> Counts;
    // Stable source token ÃƒÂ¢Ã¢â‚¬Â Ã¢â‚¬â„¢ actual settled local pose, not component/index
    // identity. Bounded per-session continuity; existing save owner not bound.
    static constexpr int32 MaxSettled=8192;
    TMap<uint64,FTransform> Settled;
    TMap<Group*,TArray<uint64>> GroupIds;
    TMap<Group*,FIntPoint> GroupTiles;
    struct FWork
    {
        FIntPoint Key;std::vector<Token> Plan;std::size_t Index=0;
        TArray<FTransform> Poses[3];TArray<uint64> Ids[3];uint64 Digest=0;unsigned Sources=0,Reentry=0;
    };
    TUniquePtr<FWork> Pending;
    bool Active=false,Requested=false,Failed=false;
    double NextBuild=0.;
    static void Destroy(Group* Batch){if(Batch){if(auto* Parent=Batch->GetOwner())Parent->RemoveInstanceComponent(Batch);Batch->DestroyComponent();}}
    bool Begin()
    {
        Requested=FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPetalGroundTrial"));
        FString Invalid;if(FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPetalGroundTrial="),Invalid)){Requested=true;return false;}
        if(!Requested)return true;
#if STUDIO_HANAMI_PETAL_PIN
        if(!WildwoodStudio::HanamiYoshinoCommandScope()||!HanamiPetalsPrivate::ApprovedSurfaceSources)return false;
        FString Dir;if(!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir))return false;
        const auto Match=[](const FString& Path,const TCHAR* Expected){
            TArray<uint8> Bytes;if(!Expected||FCString::Strlen(Expected)!=40||!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.IsEmpty())return false;
            uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);return BytesToHex(Digest,20).Equals(Expected,ESearchCase::IgnoreCase);};
        if(!Match(Dir/TEXT("StudioHanamiPetalReceipt.json"),HanamiPetalsPrivate::ReceiptSHA1)||UE_ARRAY_COUNT(HanamiPetalsPrivate::ContentFiles)<3||
           UE_ARRAY_COUNT(HanamiPetalsPrivate::ContentFiles)!=UE_ARRAY_COUNT(HanamiPetalsPrivate::ContentSHA1))return false;
        TSet<FString> Seen;
        const int32 FileCount=int32(UE_ARRAY_COUNT(HanamiPetalsPrivate::ContentFiles));
        for(int32 I=0;I<FileCount;++I){
            const FString File=HanamiPetalsPrivate::ContentFiles[I];
            if(!File.StartsWith(TEXT("Content/Foundry/StudioHanami/Blossom/"))||File.Contains(TEXT(".."))||Seen.Contains(File)||!Match(FPaths::ProjectDir()/File,HanamiPetalsPrivate::ContentSHA1[I]))return false;Seen.Add(File);
        }
        const TCHAR* Objects[]={
           TEXT("/Game/Foundry/StudioHanami/Blossom/LoosePetals/SM_YoshinoLoosePetal_06.SM_YoshinoLoosePetal_06"),
           TEXT("/Game/Foundry/StudioHanami/Blossom/LoosePetals/SM_YoshinoLoosePetal_12.SM_YoshinoLoosePetal_12"),
           TEXT("/Game/Foundry/StudioHanami/Blossom/LoosePetals/SM_YoshinoLoosePetal_16.SM_YoshinoLoosePetal_16")};
        for(unsigned I=0;I<3;++I){
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,Objects[I]);
            if(Mesh&&Mesh->IsCompiling()){TStrongObjectPtr<UStaticMesh> Keep(Mesh);TArray<UStaticMesh*> Wait{Mesh};FStaticMeshCompilingManager::Get().FinishCompilation(Wait);}
            if(!Mesh||Mesh->GetPathName()!=Objects[I]||Mesh->IsCompiling()||!Mesh->HasValidRenderData(true)||!Mesh->GetBoundingBox().IsValid||!Mesh->GetMaterial(0))return false;
            auto* Mat=Mesh->GetMaterial(0);const auto Bounds=Mesh->GetBoundingBox();
            const double NativeSpan=Bounds.GetSize().GetMax(),RenderedSpan=NativeSpan*IndividualPetalScale;
            if(RenderedSpan<1.3||RenderedSpan>1.51||Bounds.GetCenter().Size()>5.||
               Mat->GetPathName()!=HanamiPetalsPrivate::MaterialObject||int32(Mat->GetBlendMode())!=HanamiPetalsPrivate::ExpectedBlend||!Mat->IsTwoSided())return false;
            WildwoodStudio::HanamiMaterialEvidence::FSurface SurfaceProof;
            if(!WildwoodStudio::HanamiMaterialEvidence::ReadRuntimeSurface(Mat,SurfaceProof)||
                SurfaceProof.Blend!=HanamiPetalsPrivate::ExpectedBlend||SurfaceProof.TwoSided!=1)return false;
            Palette[I].Reset(Mesh);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PETAL_SOURCE variant=%u mesh=%s material=%s native_maximum_cm=%.6f rendered_maximum_cm=%.6f scale=%.6f blend=%d two_sided=%d approved_source_geometry=1 exact_material_slot=1 migrated_runtime_parent_readback=1 material_parent=%s shading_mask=%u opacity_clip=%.8f"),I,*Mesh->GetPathName(),*Mat->GetPathName(),NativeSpan,RenderedSpan,IndividualPetalScale,SurfaceProof.Blend,SurfaceProof.TwoSided,*SurfaceProof.ParentPath,SurfaceProof.ShadingMask,SurfaceProof.OpacityMaskClip);
        }
        Active=true;return true;
#else
        return false; // no native petal material/mesh admission; no placeholder
#endif
    }
    void AddContactGroups(FIntPoint Key,TArray<Group*>& Out)const
    {
        if(const auto* Groups=Resident.Find(Key))for(const auto& W:*Groups)if(auto* G=W.Get())Out.Add(G);
    }
    bool CanDisturb(Group* G,int32 Index)const
    {
        const auto* Ids=GroupIds.Find(G);
        return Active&&!Failed&&Ids&&Ids->IsValidIndex(Index)&&(*Ids)[Index]&&
            (Settled.Contains((*Ids)[Index])||Settled.Num()+8<MaxSettled);
    }
    void RememberSettled(Group* G,int32 Index)
    {
        const auto* Ids=GroupIds.Find(G);FTransform Actual;
        if(!Ids||!Ids->IsValidIndex(Index)||!G||!G->GetInstanceTransform(Index,Actual,false)||
           Actual.ContainsNaN()||!Actual.GetScale3D().Equals(FVector(IndividualPetalScale),.0001))return;
        const auto Id=(*Ids)[Index];if(!Id||(!Settled.Contains(Id)&&Settled.Num()>=MaxSettled))return;
        Settled.Add(Id,Actual);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PETAL_SETTLED id=%016llx group_id=%u index=%d x_cm=%.6f y_cm=%.6f z_cm=%.6f actual_pose=1 stable_session=1"),static_cast<unsigned long long>(Id),G->GetUniqueID(),Index,Actual.GetLocation().X,Actual.GetLocation().Y,Actual.GetLocation().Z);
    }
    template<class Sample>
    bool SeatLocal(UPrimitiveComponent& Surface,const Sample& Query,FIntPoint Key,UStaticMesh& Mesh,const FVector& Target,FTransform& End,const AActor* IgnoreWalker)const
    {
        const auto Frame=Surface.GetComponentTransform();const auto Local=Frame.InverseTransformPosition(Target);
        if(FMath::FloorToInt(Local.X/1600.)!=Key.X||FMath::FloorToInt(Local.Y/1600.)!=Key.Y)return false;
        const auto Site=Query(Local.X*.01,Local.Y*.01);
        // ArtSite uses the shared adaptive triangle water depth (including ponds),
        // not the analytic TerrainSample pond classification.
        if(!Site.Valid||Site.Wet||Site.Channel||!FMath::IsFinite(Site.HeightM)||!FMath::IsFinite(Site.WaterDepthM)||Site.WaterDepthM<0.||Site.WaterDepthM>.001||Site.Slope>.45||Site.NormalZ<.90)return false;
        const FVector Expected=Frame.TransformPosition(FVector(Local.X,Local.Y,Site.HeightM*100.));FHitResult Hit;
        if(!Surface.LineTraceComponent(Hit,Expected+FVector(0,0,12),Expected-FVector(0,0,12),FCollisionQueryParams::DefaultQueryParam)||
           Hit.GetComponent()!=&Surface||FVector::Dist(Expected,Hit.ImpactPoint)>1.5||Hit.ImpactNormal.Z<.90||FMath::Abs(Target.Z-Hit.ImpactPoint.Z)>8.)return false;
        const auto Normal=Hit.ImpactNormal.GetSafeNormal(),Aim=End.GetRotation().GetAxisX();
        const auto Q=FRotationMatrix::MakeFromZX(Normal,Aim).ToQuat();
        auto* World=Surface.GetWorld();if(!World)return false;
        FCollisionQueryParams Obstacle(SCENE_QUERY_STAT(HanamiPetalContactClearance),false);Obstacle.AddIgnoredComponent(&Surface);if(IgnoreWalker)Obstacle.AddIgnoredActor(IgnoreWalker);
        if(World->OverlapBlockingTestByChannel(Hit.ImpactPoint+Normal*1.5,Q,ECC_Pawn,FCollisionShape::MakeSphere(.9f),Obstacle))return false;
        End=FTransform(Q,Hit.ImpactPoint-Q.RotateVector(FVector(0.,0.,Mesh.GetBoundingBox().Min.Z*IndividualPetalScale)),FVector(IndividualPetalScale));
        return !End.ContainsNaN();
    }
    template<class Sample>
    bool ContactSeat(UPrimitiveComponent& Surface,const Sample& Query,Group* G,int32 Index,const FVector& Target,FTransform& End,const AActor* Walker)const
    {
        const auto* Key=GroupTiles.Find(G);
        auto* Mesh=G?G->GetStaticMesh().Get():nullptr;
        return CanDisturb(G,Index)&&Key&&Mesh&&SeatLocal(Surface,Query,*Key,*Mesh,Target,End,Walker);
    }
    void Retire(FIntPoint Key){
        if(Pending&&Pending->Key==Key)Pending.Reset();
        if(auto* Groups=Resident.Find(Key))for(const auto& W:*Groups)if(auto* G=W.Get()){GroupIds.Remove(G);GroupTiles.Remove(G);Destroy(G);}
        Resident.Remove(Key);Counts.Remove(Key);
    }
    void End(){Pending.Reset();for(auto& P:Resident)for(const auto& W:P.Value)Destroy(W.Get());Resident.Reset();Counts.Reset();GroupIds.Reset();GroupTiles.Reset();Settled.Reset();for(auto& M:Palette)M.Reset();Active=false;}
    bool ReadyAt(FIntPoint Key)const{
        if(!Requested)return true;if(!Active||Failed)return false;
        for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X)if(!Counts.Contains(Key+FIntPoint(X,Y)))return false;
        return true;
    }
    unsigned CountAt(FIntPoint Key)const{const auto* N=Counts.Find(Key);return N?*N:0u;}
    template<class Sample>
    void Tick(AActor& Owner,UPrimitiveComponent& Surface,const TileMap& Near,const TileMap& Structural,const FVector& Eye,const Sample& Query,double Now,const AActor* Walker)
    {
        if(!Active||Failed)return;
        const FTransform Frame=Surface.GetComponentTransform();
        if(!Pending){
            if(Now<NextBuild)return;
            // Require the entire canonical root halo actual registered before
            // producing a signed tile. Initial tile streaming order cannot
            // change source set or deposit identity.
            FIntPoint Choice;double Best=1.e20;bool Found=false;
            for(const auto& Entry:Near){const auto Key=Entry.Key;if(Counts.Contains(Key))continue;bool Complete=true;
                for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X){const auto Cell=Key+FIntPoint(X,Y);const auto* C=Structural.Find(Cell);const auto* N=Near.Find(Cell);Complete&=C&&C->IsValid()&&N&&N->IsValid();}
                if(!Complete)continue;const auto Local=Frame.InverseTransformPosition(Eye);
                const double D=FMath::Square((Key.X+.5)*1600.-Local.X)+FMath::Square((Key.Y+.5)*1600.-Local.Y);
                if(!FMath::IsFinite(D))continue;
                if(!Found||D<Best||(D==Best&&(Key.Y<Choice.Y||(Key.Y==Choice.Y&&Key.X<Choice.X)))){Best=D;Choice=Key;Found=true;}}
            if(!Found)return;
            std::vector<Crown> Roots;TSet<uint64> Ids;TArray<FBox> Obstacles;
            const auto Add=[&](const WildwoodStudio::ForestArt::FNativeTile& Tile,bool Canopy){
                for(const auto& Item:Tile.SeatedItems){
                    if(auto* Collider=Item.PhysicalCollider.Get();Collider&&Collider->IsRegistered())Obstacles.Add(Collider->Bounds.GetBox());
                    if(!Canopy||Item.Kind!=WildwoodStudio::ForestArt::Role::Yoshino||Ids.Contains(Item.Id))continue;
                    auto* C=Cast<UInstancedSkinnedMeshComponent>(Item.Component.Get());
                    if(!C||!C->IsRegistered()||!Item.PhysicalCollider.IsValid()||!C->GetSkinnedAsset()||!C->GetSkinnedAsset()->GetPathName().EndsWith(TEXT("SK_Yoshino_Cherry_01_A.SK_Yoshino_Cherry_01_A")))continue;
                    const auto P=Frame.InverseTransformPosition(Item.InitialHeelWorld)*.01;Ids.Add(Item.Id);Roots.push_back({Item.Id,P.X,P.Y,true});
                }
            };
            for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X){const auto Key=Choice+FIntPoint(X,Y);Add(**Structural.Find(Key),true);if(const auto* N=Near.Find(Key);N&&N->IsValid())Add(**N,false);}
            const auto Clear=[&](double X,double Y){const auto W=Frame.TransformPosition(FVector(X*100.,Y*100.,0.));for(const auto& B:Obstacles)if(W.X>=B.Min.X-3.&&W.X<=B.Max.X+3.&&W.Y>=B.Min.Y-3.&&W.Y<=B.Max.Y+3.)return false;return true;};
            Pending=MakeUnique<FWork>();Pending->Key=Choice;Pending->Sources=unsigned(Roots.size());Pending->Plan=Plan(Choice.X,Choice.Y,Roots,Query,Clear);NextBuild=Now+.20;
        }
        if(!Near.Contains(Pending->Key)){Pending.Reset();return;}
        // Bound collision work; no GPU/scene operation on a background worker.
        constexpr unsigned PerFrame=64;unsigned Work=0;
        while(Pending->Index<Pending->Plan.size()&&Work++<PerFrame){
            const auto& T=Pending->Plan[Pending->Index++];const auto H=Query(T.X,T.Y);if(!H.Valid||H.Wet||H.Channel||H.WaterDepthM>.001)continue;
            const auto Local=FVector(T.X*100.,T.Y*100.,H.HeightM*100.);const FVector World=Frame.TransformPosition(Local);FHitResult Hit;
            if(!Surface.LineTraceComponent(Hit,World+FVector(0,0,12),World-FVector(0,0,12),FCollisionQueryParams::DefaultQueryParam)||Hit.GetComponent()!=&Surface||FVector::Dist(World,Hit.ImpactPoint)>1.5)continue;
            auto* Mesh=Palette[T.Variant].Get();if(!Mesh){Failed=true;return;}
            const FVector Normal=Frame.InverseTransformVectorNoScale(Hit.ImpactNormal).GetSafeNormal(),Aim(FMath::Cos(T.Yaw),FMath::Sin(T.Yaw),0.);
            const FQuat Q=FRotationMatrix::MakeFromZX(Normal,Aim).ToQuat();
            const FVector Pos=Frame.InverseTransformPosition(Hit.ImpactPoint)-Q.RotateVector(FVector(0,0,Mesh->GetBoundingBox().Min.Z*IndividualPetalScale));
            FTransform Pose(Q,Pos,FVector(IndividualPetalScale));
            if(const auto* Cached=Settled.Find(T.Id))
            {
                FTransform WorldPose=*Cached*Frame;const auto Target=WorldPose.TransformPosition(FVector(0.,0.,Mesh->GetBoundingBox().Min.Z));
                if(!SeatLocal(Surface,Query,Pending->Key,*Mesh,Target,WorldPose,Walker))continue;
                Pose=WorldPose.GetRelativeTransform(Frame);++Pending->Reentry;
            }
            Pending->Poses[T.Variant].Add(Pose);Pending->Ids[T.Variant].Add(T.Id);Pending->Digest=WildwoodStudio::Mix64(Pending->Digest^T.Id);
        }
        if(Pending->Index<Pending->Plan.size())return;
        const FIntPoint Key=Pending->Key;unsigned Count=0;TArray<TWeakObjectPtr<Group>> Groups;
        for(unsigned I=0;I<3;++I)if(!Pending->Poses[I].IsEmpty()){
            auto* Batch=NewObject<Group>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
            Batch->SetupAttachment(&Surface);Owner.AddInstanceComponent(Batch);Batch->SetMobility(EComponentMobility::Movable);Batch->SetStaticMesh(Palette[I].Get());
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);Batch->SetGenerateOverlapEvents(false);Batch->SetCanEverAffectNavigation(false);Batch->SetEvaluateWorldPositionOffset(false);Batch->SetCastShadow(true);Batch->SetCullDistances(800,1400);
            Batch->ComponentTags.Add(TEXT("StudioHanamiInitialPetals"));Batch->ComponentTags.Add(TEXT("GroundContactPetal"));Batch->AddInstances(Pending->Poses[I],false,false,false);Batch->RegisterComponent();
            FTransform FirstPose,LastPose;const bool ScaleRead=Batch->GetInstanceTransform(0,FirstPose,false)&&Batch->GetInstanceTransform(Batch->GetInstanceCount()-1,LastPose,false)&&FirstPose.GetScale3D().Equals(FVector(IndividualPetalScale),.0001)&&LastPose.GetScale3D().Equals(FVector(IndividualPetalScale),.0001);
            if(Pending->Ids[I].Num()!=Pending->Poses[I].Num()||!ScaleRead||!Batch->IsRegistered()||Batch->GetInstanceCount()!=Pending->Poses[I].Num()||Batch->GetStaticMesh().Get()!=Palette[I].Get()||Batch->IsQueryCollisionEnabled()||Batch->bEvaluateWorldPositionOffset||Batch->GetGenerateOverlapEvents()||Batch->CanEverAffectNavigation()){Destroy(Batch);for(const auto& W:Groups)if(auto* G=W.Get()){GroupIds.Remove(G);GroupTiles.Remove(G);Destroy(G);}Failed=true;return;}
            Count+=unsigned(Batch->GetInstanceCount());Groups.Add(Batch);GroupIds.Add(Batch,MoveTemp(Pending->Ids[I]));GroupTiles.Add(Batch,Key);
        }
        Resident.Add(Key,MoveTemp(Groups));Counts.Add(Key,Count);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PETAL_GROUND_TILE tile=%d,%d initial_game_prior=1 measured_prior_shed=0 sources=%u reserve_per_tree=%u cap=%u planned=%llu actual=%u id_digest=%016llx scale=%.6f actual_registered=1 actual_terrain_support=1 airborne=0 harvestable=0"),
            Key.X,Key.Y,Pending->Sources,InitialSeasonReserve,TileVisualCap,static_cast<uint64>(Pending->Plan.size()),Count,Pending->Digest,IndividualPetalScale);
        if(Pending->Reentry)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PETAL_REENTRY tile=%d,%d actual_restored=%u session_cache=%d no_replay=1"),Key.X,Key.Y,Pending->Reentry,Settled.Num());
        Pending.Reset();
    }
};
}
