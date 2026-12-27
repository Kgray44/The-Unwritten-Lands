#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CollisionQueryParams.h"
#include "StudioRoute.h"
#include "ForestArtNative.h"
#include "StudioHanamiMaterialEvidence.h"
#include "../Verdant/Zephyr/HanamiGroundDeposit.h"
#include "HanamiBloomPockets.h"
#include "StudioHanamiSpringCarpetNative.h"
#include "StudioHanamiPetalDepositMaskNative.h"
#include "HanamiCrownFallFloor.h"
#include "StudioHanamiPetalAggregateNative.h"
#include "Async/Async.h"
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
    SpringCarpet::FNative Carpet;
    AggregateNative::FOwner Aggregate;
    SpringCarpet::DepositUndercoat::FMaskOwner DepositMask;
    using FDepositMask=SpringCarpet::DepositUndercoat::Mask;
    using FCrownFootprint=SpringCarpet::DepositUndercoat::CrownFall::CrownFootprint;
    TFuture<std::optional<FDepositMask>> DepositPlanning;
    bool DepositEnabled=false,DepositDiscarded=false,CrownFallEnabled=false,PhysicalMantle=false;
    TMap<FIntPoint,TArray<TWeakObjectPtr<Group>>> Resident;
    TMap<FIntPoint,unsigned> Counts;
    // Stable source token and actual settled local pose, not component/index
    // identity. Bounded per-session continuity; existing save owner not bound.
    static constexpr int32 MaxSettled=8192;
    TMap<uint64,FTransform> Settled;
    TMap<Group*,TArray<uint64>> GroupIds;
    TMap<Group*,FIntPoint> GroupTiles;
    struct FWork
    {
        FIntPoint Key;std::vector<Token> Plan;std::size_t Index=0;SpringCarpet::FNative::Work CarpetWork;bool CarpetComplete=false,DepositSubmitted=false;
        TArray<FBox> DepositObstacles;std::vector<Bloom::CoverRect> DepositCover,DepositSolid;std::vector<FCrownFootprint> DepositCrowns;
        AggregateNative::Snapshot AggregateContext;bool AggregatePrepared=false;
        TArray<FTransform> Poses[3];TArray<uint64> Ids[3];uint64 Digest=0;unsigned Sources=0,Reentry=0;
        unsigned CommitIndex=0,Committed=0,ActualCore=0;double Area=0.;TMap<uint64,unsigned> CoreCounts;TMap<uint64,double> CoreAreas;
        TArray<TWeakObjectPtr<Group>> Groups;unsigned SourcePockets=0,RejectedSpacing=0,RejectedHabitat=0,RejectedCover=0,CoverBoxes=0,SolidBoxes=0;
    };
    struct FPlanJob {FIntPoint Key;std::vector<Token> Tokens;SpringCarpet::Plan CarpetPlan;TArray<FBox> DepositObstacles;std::vector<Bloom::CoverRect> DepositCover,DepositSolid;std::vector<FCrownFootprint> DepositCrowns;unsigned Sources=0,Pockets=0,RejectedSpacing=0,RejectedHabitat=0,RejectedCover=0,CoverBoxes=0,SolidBoxes=0;};
    TFuture<FPlanJob> Planning;
    TUniquePtr<FWork> Pending;
    bool Active=false,Requested=false,Failed=false,BloomTrial=false,BloomCandidate=false,VisibleGap=false;
    double NextBuild=0.;
    static void Destroy(Group* Batch){if(Batch){if(auto* Parent=Batch->GetOwner())Parent->RemoveInstanceComponent(Batch);Batch->DestroyComponent();}}
    ~FInitialGroundOwner(){FinishPlanning();FinishDepositPlanning();}
    // Caller must first establish exact typed fixture and fresh private derivative receipt.
    bool BeginUndercoat(UMaterialInstanceDynamic& Material,bool ReviewedNativeDerivative){
        if(!ReviewedNativeDerivative||!Active||!Carpet.Active||DepositEnabled||Pending||!Counts.IsEmpty())return false;
        if(!DepositMask.Begin(Material))return false;Carpet.CaptureDepositSeats=DepositEnabled=true;CrownFallEnabled=WildwoodStudio::HanamiPreview02CrownFallUndercoat();return true;
    }
    bool BeginAggregate(const WildwoodStudio::AdaptiveMesh& Mesh,FVector2D Spawn,double Yaw,const AggregateNative::RoutePoint& Approach,const AggregateNative::RoutePoint& Grove,const AggregateNative::RoutePoint& Bank){
        return Active&&PhysicalMantle&&DepositEnabled&&CrownFallEnabled&&WildwoodStudio::HanamiPreview02ArtCarpetBankApronScope()&&FApp::IsUnattended()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPetalAggregateSurface"))&&Aggregate.Begin(Mesh,Spawn,Yaw,Approach,Grove,Bank);
    }
    void FinishDepositPlanning(){if(DepositPlanning.IsValid()){DepositPlanning.Wait();DepositPlanning.Reset();}}
    void FinishPlanning(){if(Planning.IsValid()){Planning.Wait();Planning.Reset();}}
    void ResetPending(){if(DepositPlanning.IsValid())DepositDiscarded=true;if(Pending){Aggregate.Retire(Pending->Key);if(DepositEnabled&&!DepositMask.Retire(Pending->Key))Failed=true;Carpet.Drop(Pending->CarpetWork);Carpet.Retire(Pending->Key);for(const auto& w:Pending->Groups)if(auto* g=w.Get()){GroupIds.Remove(g);GroupTiles.Remove(g);Destroy(g);}Pending.Reset();}}
    bool Begin()
    {
        const bool TypedBloom=WildwoodStudio::HanamiPreview02Has(WildwoodStudio::HanamiPreview02::BloomPockets);
        Requested=TypedBloom||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPetalGroundTrial"));
        FString Invalid;if(FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiPetalGroundTrial="),Invalid)){Requested=true;return false;}
        FString BloomArm;const bool RawBloom=FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiBloomPockets="),BloomArm);
        if(TypedBloom&&RawBloom)return false;
        BloomTrial=TypedBloom||RawBloom;BloomCandidate=TypedBloom||(BloomTrial&&BloomArm==TEXT("candidate"));
        if(BloomTrial&&(!Requested||(!BloomCandidate&&BloomArm!=TEXT("control")))){Requested=true;return false;}
        const bool CarpetArt=WildwoodStudio::HanamiPreview02ArtOverhaul();
        PhysicalMantle=FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02PhysicalPetalMantle"));
        if(PhysicalMantle&&(!WildwoodStudio::HanamiPreview02ArtCarpetBankScope()||!CarpetArt||!TypedBloom||!BloomCandidate||!WildwoodStudio::HanamiPreview02GroupedScope()||!WildwoodStudio::HanamiPreview02CrownFallUndercoat()||!FApp::IsUnattended())){Requested=true;return false;}
        VisibleGap=CarpetArt||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02PetalGap"));
        if(VisibleGap&&(!TypedBloom||!BloomCandidate||!WildwoodStudio::HanamiPreview02RichMapComposite()||!FApp::IsUnattended())){Requested=true;return false;}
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
        if(!Carpet.Begin(CarpetArt))return false;
        Carpet.SupportPlaneFit=PhysicalMantle&&WildwoodStudio::HanamiPreview02ArtCarpetBankApronScope();
        Active=true;if(BloomTrial)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_BLOOM_POCKETS admitted=1 candidate=%d actual_source_forms=3 botanical_scale=%.6f reserve_per_tree=%u legacy_tile_cap=%u candidate_tile_cap=%u resident_parent_cap=%u async=1 same_ground_contact_owner=1 initial_game_prior=1 measured_shedding=0 carpet_source=0 release=0"),int32(BloomCandidate),IndividualPetalScale,InitialSeasonReserve,TileVisualCap,Bloom::TileCap,Bloom::ResidentCap);return true;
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
        if(BloomTrial){
            // Actual small native support plane; no petal may bridge a seam
            // larger than the natural 14-15mm source footprint.
            for(unsigned j=0;j<4;++j){const double angle=j*1.5707963267948966;
                const FVector probe=Hit.ImpactPoint+Q.RotateVector(FVector(.8*FMath::Cos(angle),.8*FMath::Sin(angle),0.));
                FHitResult support;if(!Surface.LineTraceComponent(support,probe+FVector(0,0,3),probe-FVector(0,0,3),FCollisionQueryParams::DefaultQueryParam)||
                    support.GetComponent()!=&Surface||FMath::Abs(support.ImpactPoint.Z-probe.Z)>.20||support.ImpactNormal.Z<.90)return false;
            }
        }
        End=FTransform(Q,Hit.ImpactPoint-Q.RotateVector(FVector(0.,0.,Mesh.GetBoundingBox().Min.Z*IndividualPetalScale)),FVector(IndividualPetalScale));
        return !End.ContainsNaN();
    }
    template<class Sample>
    bool ContactSeat(UPrimitiveComponent& Surface,const Sample& Query,Group* G,int32 Index,const FVector& Target,FTransform& End,const AActor* Walker)const
    {
        const auto* Key=GroupTiles.Find(G);
        const FVector Local=Surface.GetComponentTransform().InverseTransformPosition(Target);
        if(Aggregate.Blocks(Local.X*.01,Local.Y*.01))return false; // no new loose-petal seat on fixed visual aggregate; stock unchanged
        auto* Mesh=G?G->GetStaticMesh().Get():nullptr;
        return CanDisturb(G,Index)&&Key&&Mesh&&SeatLocal(Surface,Query,*Key,*Mesh,Target,End,Walker);
    }
    void Retire(FIntPoint Key){
        Aggregate.Retire(Key);
        if(Pending&&Pending->Key==Key)ResetPending();
        if(auto* Groups=Resident.Find(Key))for(const auto& W:*Groups)if(auto* G=W.Get()){GroupIds.Remove(G);GroupTiles.Remove(G);Destroy(G);}
        Resident.Remove(Key);Counts.Remove(Key);Carpet.Retire(Key);if(DepositEnabled&&!DepositMask.Retire(Key))Failed=true;
    }
    template<class ContactOwner> void Prune(UPrimitiveComponent& Surface,const FVector& Eye,ContactOwner& Contact){
        if(!BloomTrial)return;const auto L=Surface.GetComponentTransform().InverseTransformPosition(Eye);const FIntPoint center(FMath::FloorToInt(L.X/1600.),FMath::FloorToInt(L.Y/1600.));
        TOptional<FIntPoint> stale;for(const auto& q:Resident)if(FMath::Abs(q.Key.X-center.X)>1||FMath::Abs(q.Key.Y-center.Y)>1)
            if(!stale.IsSet()||q.Key.X<stale.GetValue().X||(q.Key.X==stale.GetValue().X&&q.Key.Y<stale.GetValue().Y))stale=q.Key;
        if(stale.IsSet()){TArray<Group*> groups;AddContactGroups(stale.GetValue(),groups);Contact.ReleaseGroups(groups);Retire(stale.GetValue());}
    }
    void End(){FinishPlanning();ResetPending();FinishDepositPlanning();Aggregate.End();DepositDiscarded=false;DepositMask.End();DepositEnabled=false;CrownFallEnabled=false;PhysicalMantle=false;Carpet.End();for(auto& P:Resident)for(const auto& W:P.Value)Destroy(W.Get());Resident.Reset();Counts.Reset();GroupIds.Reset();GroupTiles.Reset();Settled.Reset();for(auto& M:Palette)M.Reset();Active=false;}
    bool ReadyAt(FIntPoint Key)const{
        if(!Requested)return true;if(!Active||Failed)return false;
        for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X)if(!Counts.Contains(Key+FIntPoint(X,Y))||(DepositEnabled&&!DepositMask.IdleAt(Key+FIntPoint(X,Y))))return false;
        return true;
    }
    unsigned CarpetActualCount()const{return Carpet.Count()+(Pending&&!Pending->CarpetComplete?Pending->CarpetWork.Actual:0u);}
    unsigned CarpetTriangleUpper()const{return Carpet.Triangles()+(Pending&&!Pending->CarpetComplete?Pending->CarpetWork.Triangles:0u);}
    unsigned CountAt(FIntPoint Key)const{const auto* N=Counts.Find(Key);return N?*N:0u;}
    template<class Sample>
    void Tick(AActor& Owner,UPrimitiveComponent& Surface,const TileMap& Near,const TileMap& Structural,const FVector& Eye,const Sample& Query,double Now,const AActor* Walker)
    {
        if(!Active||Failed)return;
        Aggregate.PollDiscard();
        if(DepositEnabled&&!DepositMask.Tick()){Failed=true;return;}
        if(DepositDiscarded){if(DepositPlanning.IsValid()&&!DepositPlanning.IsReady())return;if(DepositPlanning.IsValid())DepositPlanning.Consume();DepositDiscarded=false;}
        const FTransform Frame=Surface.GetComponentTransform();
        const auto Focus=Frame.InverseTransformPosition(Eye);const FIntPoint Center(FMath::FloorToInt(Focus.X/1600.),FMath::FloorToInt(Focus.Y/1600.));
        const auto Outside=[&](FIntPoint k){return FMath::Abs(k.X-Center.X)>1||FMath::Abs(k.Y-Center.Y)>1;};
        if(BloomTrial&&Pending&&Outside(Pending->Key))ResetPending();
        if(BloomTrial&&Planning.IsValid()){
            if(!Planning.IsReady())return;auto job=Planning.Consume();
            if(Outside(job.Key)||!Near.Contains(job.Key))return;
            if(Counts.Num()>=int32(Bloom::ResidentCap)){Failed=true;return;}
            Pending=MakeUnique<FWork>();Pending->Key=job.Key;Pending->Sources=job.Sources;Pending->Plan=MoveTemp(job.Tokens);Pending->CarpetWork.Source=MoveTemp(job.CarpetPlan);
            Pending->DepositObstacles=MoveTemp(job.DepositObstacles);Pending->DepositCover=MoveTemp(job.DepositCover);Pending->DepositSolid=MoveTemp(job.DepositSolid);Pending->DepositCrowns=MoveTemp(job.DepositCrowns);
            if(Aggregate.IsTarget(Pending->Key)){
                Pending->AggregateContext.Crowns=Pending->DepositCrowns;Pending->AggregateContext.Cover=Pending->DepositCover;Pending->AggregateContext.Solid=Pending->DepositSolid;
                for(const auto& WorldBox:Pending->DepositObstacles){const FBox B=WorldBox.TransformBy(Frame.Inverse());
                    if(!B.IsValid||B.Min.ContainsNaN()||B.Max.ContainsNaN()){ResetPending();Failed=true;return;}
                    Pending->AggregateContext.Solid.push_back({B.Min.X*.01-.03,B.Min.Y*.01-.03,B.Max.X*.01+.03,B.Max.Y*.01+.03});}
            }
            Pending->SourcePockets=job.Pockets;Pending->RejectedSpacing=job.RejectedSpacing;Pending->RejectedHabitat=job.RejectedHabitat;Pending->RejectedCover=job.RejectedCover;Pending->CoverBoxes=job.CoverBoxes;Pending->SolidBoxes=job.SolidBoxes;
        }
        if(!Pending){
            if(Now<NextBuild||(BloomTrial&&Counts.Num()>=int32(Bloom::ResidentCap)))return;
            // Require the entire canonical root halo actual registered before
            // producing a signed tile. Initial tile streaming order cannot
            // change source set or deposit identity.
            FIntPoint Choice;double Best=1.e20;bool Found=false;
            for(const auto& Entry:Near){const auto Key=Entry.Key;if(Counts.Contains(Key)||(BloomTrial&&Outside(Key)))continue;bool Complete=true;
                for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X){const auto Cell=Key+FIntPoint(X,Y);const auto* C=Structural.Find(Cell);const auto* N=Near.Find(Cell);Complete&=C&&C->IsValid()&&N&&N->IsValid();if(BloomTrial&&Complete)Complete=unsigned((*C)->SeatedItems.Num())==(*C)->Instances&&unsigned((*N)->SeatedItems.Num())==(*N)->Instances;}
                if(!Complete)continue;const auto Local=Frame.InverseTransformPosition(Eye);
                const double D=FMath::Square((Key.X+.5)*1600.-Local.X)+FMath::Square((Key.Y+.5)*1600.-Local.Y);
                if(!FMath::IsFinite(D))continue;
                if(!Found||D<Best||(D==Best&&(Key.Y<Choice.Y||(Key.Y==Choice.Y&&Key.X<Choice.X)))){Best=D;Choice=Key;Found=true;}}
            if(!Found)return;
            const double SnapshotStart=VisibleGap?FPlatformTime::Seconds():0.;
            std::vector<Crown> Roots;std::vector<FCrownFootprint> CrownFootprints;TSet<uint64> Ids;TArray<FBox> Obstacles;
            std::vector<Bloom::CoverRect> CoverBoxes,SolidBoxes;bool SnapshotOK=true;unsigned StaticCoverRead=0,SkinCoverRead=0;
            const auto ToRect=[&](const FBox& Local,std::vector<Bloom::CoverRect>& Out){
                if(!Local.IsValid||Local.Min.ContainsNaN()||Local.Max.ContainsNaN()){SnapshotOK=false;return;}
                const auto Size=Local.GetSize()*.01;
                if(Size.X<=0.||Size.Y<=0.||Size.X>12.||Size.Y>12.)return;
                if(CoverBoxes.size()+SolidBoxes.size()>=Bloom::CoverField::MaxSnapshotRects){SnapshotOK=false;return;}
                Out.push_back({Local.Min.X*.01,Local.Min.Y*.01,Local.Max.X*.01,Local.Max.Y*.01});
            };
            const auto Add=[&](const WildwoodStudio::ForestArt::FNativeTile& Tile,bool Canopy){
                for(const auto& Item:Tile.SeatedItems){
                    if(auto* Collider=Item.PhysicalCollider.Get();Collider&&Collider->IsRegistered()){
                        Obstacles.Add(Collider->Bounds.GetBox());
                        if(VisibleGap&&Collider->IsQueryCollisionEnabled())ToRect(Collider->Bounds.GetBox().TransformBy(Frame.Inverse()),SolidBoxes);
                    }
                    if(VisibleGap&&!Canopy){
                        using R=WildwoodStudio::ForestArt::Role;
                        const bool ScreenSource=Item.Kind==R::Fern||Item.Kind==R::Grass||Item.Kind==R::Flower||Item.Kind==R::ShrubMiddle||Item.Kind==R::ShrubFringe||Item.Kind==R::Nettle||Item.Kind==R::LivingMoss;
                        if(ScreenSource){
                            auto* Native=Item.Component.Get();FTransform Pose;FBox SourceBounds(ForceInit);bool Read=false;
                            if(auto* Static=Cast<Group>(Native)){
                                if(Static->IsRegistered()&&Static->GetStaticMesh()&&Item.StaticIndex>=0&&Static->GetInstanceTransform(Item.StaticIndex,Pose,true)&&!Pose.ContainsNaN()){
                                    SourceBounds=Static->GetStaticMesh()->GetBoundingBox();Read=true;++StaticCoverRead;
                                }
                            }else if(auto* Skin=Cast<UInstancedSkinnedMeshComponent>(Native)){
                                // Qualified native fern and shrub variants retain a real SkinId, not a static index.
                                // Use the exact instance's actual transform and its actual asset bounds, never the batch AABB.
                                const auto* Asset=Cast<USkeletalMesh>(Skin->GetSkinnedAsset());
                                if(Skin->IsRegistered()&&Asset&&Item.SkinId.IsValid()&&Skin->GetInstanceTransform(Item.SkinId,Pose,true)&&!Pose.ContainsNaN()&&
                                    FVector::Dist(Pose.TransformPosition(Item.SourceHeel),Item.InitialHeelWorld)<=.20){
                                    SourceBounds=Asset->GetBounds().GetBox();Read=true;++SkinCoverRead;
                                }
                            }
                            if(!Read||!SourceBounds.IsValid||SourceBounds.Min.ContainsNaN()||SourceBounds.Max.ContainsNaN()){
                                UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_PETAL_GAP_SOURCE_HOLD id=%016llx role=%u component=%s registered=%d skin_id=%d static_index=%d exact_source_bounds=0"),
                                    static_cast<unsigned long long>(Item.Id),unsigned(Item.Kind),Native?*Native->GetClass()->GetName():TEXT("missing"),int32(Native&&Native->IsRegistered()),int32(Item.SkinId.IsValid()),Item.StaticIndex);
                                SnapshotOK=false;continue;
                            }
                            const FBox Local=SourceBounds.TransformBy(Pose.GetRelativeTransform(Frame));const auto Size=Local.GetSize()*.01;
                            if(!Local.IsValid||Local.Min.ContainsNaN()||Local.Max.ContainsNaN()){SnapshotOK=false;continue;}
                            if(Size.Z>=.10&&Size.X>=.12&&Size.Y>=.12)ToRect(Local,CoverBoxes);
                        }
                    }
                    if(!Canopy||Item.Kind!=WildwoodStudio::ForestArt::Role::Yoshino||Ids.Contains(Item.Id))continue;
                    auto* C=Cast<UInstancedSkinnedMeshComponent>(Item.Component.Get());
                    if(!C||!C->IsRegistered()||!Item.PhysicalCollider.IsValid()||!C->GetSkinnedAsset()||!C->GetSkinnedAsset()->GetPathName().EndsWith(TEXT("SK_Yoshino_Cherry_01_A.SK_Yoshino_Cherry_01_A")))continue;
                    const auto P=Frame.InverseTransformPosition(Item.InitialHeelWorld)*.01;Ids.Add(Item.Id);Roots.push_back({Item.Id,P.X,P.Y,true});
                    if(CrownFallEnabled){
                        const auto* Mesh=Cast<USkeletalMesh>(C->GetSkinnedAsset());FTransform CrownPose;
                        if(!Mesh||!Item.SkinId.IsValid()||!C->GetInstanceTransform(Item.SkinId,CrownPose,true)||CrownPose.ContainsNaN()||
                           FVector::Dist(CrownPose.TransformPosition(Item.SourceHeel),Item.InitialHeelWorld)>.20){SnapshotOK=false;continue;}
                        const auto LocalPose=CrownPose.GetRelativeTransform(Frame);const auto Bounds=Mesh->GetBounds();
                        const FVector Center=LocalPose.TransformPosition(Bounds.Origin)*.01,Scale=LocalPose.GetScale3D(),Axis=LocalPose.GetRotation().GetAxisX();
                        const double RX=Bounds.BoxExtent.X*FMath::Abs(Scale.X)*.01,RY=Bounds.BoxExtent.Y*FMath::Abs(Scale.Y)*.01;
                        if(!FMath::IsFinite(RX+RY)||RX<.2||RY<.2||RX>12.||RY>12.||!FMath::IsNearlyEqual(Axis.Z,0.,.02)||CrownFootprints.size()>=SpringCarpet::DepositUndercoat::CrownFall::CrownCap){SnapshotOK=false;continue;}
                        CrownFootprints.push_back({Item.Id,Center.X,Center.Y,RX,RY,FMath::Atan2(Axis.Y,Axis.X),P.X,P.Y,true});
                    }
                }
            };
            for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X){const auto Key=Choice+FIntPoint(X,Y);Add(**Structural.Find(Key),true);if(const auto* N=Near.Find(Key);N&&N->IsValid())Add(**N,false);}
            if(VisibleGap){
                if(!SnapshotOK){UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_PETAL_GAP_HOLD tile=%d,%d incomplete_actual_native_bounds=1"),Choice.X,Choice.Y);Failed=true;return;}
                UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PETAL_GAP_SNAPSHOT tile=%d,%d actual_cover_bounds=%d actual_solid_bounds=%d snapshot_ms=%.3f actual_static_read=%u actual_skin_read=%u complete_registered_halo=1 camera_independent=1 optical=0"),Choice.X,Choice.Y,int32(CoverBoxes.size()),int32(SolidBoxes.size()),(FPlatformTime::Seconds()-SnapshotStart)*1000.,StaticCoverRead,SkinCoverRead);
            }
            const auto Clear=[&](double X,double Y){const auto W=Frame.TransformPosition(FVector(X*100.,Y*100.,0.));for(const auto& B:Obstacles)if(W.X>=B.Min.X-3.&&W.X<=B.Max.X+3.&&W.Y>=B.Min.Y-3.&&W.Y<=B.Max.Y+3.)return false;return true;};
            if(CrownFallEnabled){uint64 CrownDigest=0;for(const auto& CrownSource:CrownFootprints)CrownDigest=WildwoodStudio::Mix64(CrownDigest^CrownSource.Id);UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_CROWN_FALL_HALO tile=%d,%d actual_crowns=%u ids=%016llx exact_mesh_pose_bounds=1 prior_spring_layer=1 new_stock=0 release=0"),Choice.X,Choice.Y,unsigned(CrownFootprints.size()),static_cast<unsigned long long>(CrownDigest));}
            if(BloomTrial){
                // Immutable physical world sampler plus actual registered
                // root/obstacle snapshot; all UObject work stays on game thread.
                const bool candidate=BloomCandidate,gap=VisibleGap,carpet=Carpet.Active,deposit=DepositEnabled,crownFall=CrownFallEnabled,physical=PhysicalMantle;
                Planning=Async(EAsyncExecution::ThreadPool,[Choice,Frame,Query,Roots=MoveTemp(Roots),CrownFootprints=MoveTemp(CrownFootprints),Obstacles=MoveTemp(Obstacles),CoverBoxes=MoveTemp(CoverBoxes),SolidBoxes=MoveTemp(SolidBoxes),candidate,gap,carpet,deposit,crownFall,physical]() mutable {
                    const auto Allowed=[&](double X,double Y){const auto W=Frame.TransformPosition(FVector(X*100.,Y*100.,0.));for(const auto& B:Obstacles)if(W.X>=B.Min.X-3.&&W.X<=B.Max.X+3.&&W.Y>=B.Min.Y-3.&&W.Y<=B.Max.Y+3.)return false;return true;};
                    FPlanJob job;job.Key=Choice;job.Sources=unsigned(Roots.size());
                    if(candidate){const Bloom::CoverField Cover(CoverBoxes,SolidBoxes);auto proposal=Bloom::PlanPockets(Choice.X,Choice.Y,Roots,Query,Allowed,gap?&Cover:nullptr,carpet?SpringCarpet::LooseCap:Bloom::TileCap);if(carpet)job.CarpetPlan=SpringCarpet::Build(Choice.X,Choice.Y,Roots,Query,Allowed,Cover,physical);job.Tokens=MoveTemp(proposal.Tokens);job.Pockets=proposal.Pockets;job.RejectedSpacing=proposal.RejectedSpacing;job.RejectedHabitat=proposal.RejectedHabitat;job.RejectedCover=proposal.RejectedCover;job.CoverBoxes=unsigned(Cover.CoverCount());job.SolidBoxes=unsigned(Cover.SolidCount());}
                    else job.Tokens=Plan(Choice.X,Choice.Y,Roots,Query,Allowed);
                    if(deposit){job.DepositObstacles=MoveTemp(Obstacles);job.DepositCover=MoveTemp(CoverBoxes);job.DepositSolid=MoveTemp(SolidBoxes);if(crownFall)job.DepositCrowns=MoveTemp(CrownFootprints);}
                    return job;
                });NextBuild=Now+.20;return;
            }
            Pending=MakeUnique<FWork>();Pending->Key=Choice;Pending->Sources=unsigned(Roots.size());Pending->Plan=Plan(Choice.X,Choice.Y,Roots,Query,Clear);NextBuild=Now+.20;
        }
        if(!Near.Contains(Pending->Key)){ResetPending();return;}
        if(Carpet.Active&&!Pending->CarpetComplete){
            if(!Carpet.Advance(Owner,Surface,Query,Pending->CarpetWork,Walker,Pending->Key,Pending->CarpetComplete)){ResetPending();Failed=true;return;}
            return; // alternate independently bounded physical work, never both phases same slice
        }
        if(DepositEnabled&&Pending->CarpetComplete&&!Pending->DepositSubmitted){
            if(!DepositPlanning.IsValid()){
                const auto K=Pending->Key;
                auto Accepted=MoveTemp(Pending->CarpetWork.Accepted);
                auto Obstacles=MoveTemp(Pending->DepositObstacles);auto Covers=MoveTemp(Pending->DepositCover);auto Solids=MoveTemp(Pending->DepositSolid);auto CrownFootprints=MoveTemp(Pending->DepositCrowns);const bool CrownFall=CrownFallEnabled,Physical=PhysicalMantle;
                DepositPlanning=Async(EAsyncExecution::ThreadPool,[K,Frame,Query,Accepted=MoveTemp(Accepted),Obstacles=MoveTemp(Obstacles),Covers=MoveTemp(Covers),Solids=MoveTemp(Solids),CrownFootprints=MoveTemp(CrownFootprints),CrownFall,Physical]() mutable {
                    const auto Allowed=[&](double X,double Y){const auto P=Frame.TransformPosition(FVector(X*100.,Y*100.,0.));for(const auto& B:Obstacles)if(P.X>=B.Min.X-3.&&P.X<=B.Max.X+3.&&P.Y>=B.Min.Y-3.&&P.Y<=B.Max.Y+3.)return false;return true;};
                    const Bloom::CoverField Cover(Covers,Solids);
                    if(CrownFall)return SpringCarpet::DepositUndercoat::CrownFall::Build(K.X,K.Y,Accepted,MoveTemp(CrownFootprints),Query,Allowed,Cover,Physical);
                    return SpringCarpet::DepositUndercoat::Build(K.X,K.Y,Accepted,Query,Allowed,Cover);
                });return;
            }
            if(!DepositPlanning.IsReady())return;
            auto Mask=DepositPlanning.Consume();
            if(!Mask||!DepositMask.Submit(MoveTemp(*Mask),Pending->CarpetWork.Actual)){ResetPending();Failed=true;return;}
            Pending->DepositSubmitted=true;return;
        }
        if(DepositEnabled&&Pending->DepositSubmitted&&!DepositMask.IdleAt(Pending->Key))return;
        // Bound collision work; no GPU/scene operation on a background worker.
        constexpr unsigned PerFrame=64;const unsigned SeatSlice=BloomTrial?24u:PerFrame;unsigned Work=0;
        while(Pending->Index<Pending->Plan.size()&&Work++<SeatSlice){
            const auto& T=Pending->Plan[Pending->Index++];const auto H=Query(T.X,T.Y);if(!H.Valid||H.Wet||H.Channel||H.WaterDepthM>.001)continue;
            const auto Local=FVector(T.X*100.,T.Y*100.,H.HeightM*100.);const FVector World=Frame.TransformPosition(Local);FHitResult Hit;
            if(!Surface.LineTraceComponent(Hit,World+FVector(0,0,12),World-FVector(0,0,12),FCollisionQueryParams::DefaultQueryParam)||Hit.GetComponent()!=&Surface||FVector::Dist(World,Hit.ImpactPoint)>1.5)continue;
            auto* Mesh=Palette[T.Variant].Get();if(!Mesh){Failed=true;return;}
            const FVector Normal=Frame.InverseTransformVectorNoScale(Hit.ImpactNormal).GetSafeNormal(),Aim(FMath::Cos(T.Yaw),FMath::Sin(T.Yaw),0.);
            const FQuat Q=FRotationMatrix::MakeFromZX(Normal,Aim).ToQuat();
            const FVector Pos=Frame.InverseTransformPosition(Hit.ImpactPoint)-Q.RotateVector(FVector(0,0,Mesh->GetBoundingBox().Min.Z*IndividualPetalScale));
            FTransform Pose(Q,Pos,FVector(IndividualPetalScale));
            if(BloomTrial){FTransform WorldPose=Pose*Frame;if(!SeatLocal(Surface,Query,Pending->Key,*Mesh,Hit.ImpactPoint,WorldPose,Walker))continue;Pose=WorldPose.GetRelativeTransform(Frame);}
            if(const auto* Cached=Settled.Find(T.Id))
            {
                FTransform WorldPose=*Cached*Frame;const auto Target=WorldPose.TransformPosition(FVector(0.,0.,Mesh->GetBoundingBox().Min.Z));
                if(!SeatLocal(Surface,Query,Pending->Key,*Mesh,Target,WorldPose,Walker))continue;
                Pose=WorldPose.GetRelativeTransform(Frame);++Pending->Reentry;
            }
            Pending->Poses[T.Variant].Add(Pose);Pending->Ids[T.Variant].Add(T.Id);Pending->Digest=WildwoodStudio::Mix64(Pending->Digest^T.Id);
            if(BloomTrial){const double area=Bloom::SourceProjectedM2[T.Variant];Pending->Area+=area;if(T.Core){++Pending->ActualCore;++Pending->CoreCounts.FindOrAdd(T.Pocket);Pending->CoreAreas.FindOrAdd(T.Pocket)+=area;}}
        }
        if(Pending->Index<Pending->Plan.size())return;
        const FIntPoint Key=Pending->Key;
        for(;Pending->CommitIndex<3;){const unsigned I=Pending->CommitIndex++;if(Pending->Poses[I].IsEmpty())continue;
            auto* Batch=NewObject<Group>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);if(!Batch){ResetPending();Failed=true;return;}
            Batch->SetupAttachment(&Surface);Owner.AddInstanceComponent(Batch);Batch->SetMobility(EComponentMobility::Movable);Batch->SetStaticMesh(Palette[I].Get());
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);Batch->SetGenerateOverlapEvents(false);Batch->SetCanEverAffectNavigation(false);Batch->SetEvaluateWorldPositionOffset(false);Batch->SetCastShadow(true);Batch->SetCullDistances(800,1400);
            Batch->ComponentTags.Add(TEXT("StudioHanamiInitialPetals"));Batch->ComponentTags.Add(TEXT("GroundContactPetal"));Batch->AddInstances(Pending->Poses[I],false,false,false);if(BloomTrial)Batch->SetVisibility(false);Batch->RegisterComponent();
            FTransform FirstPose,LastPose;const bool ScaleRead=Batch->GetInstanceTransform(0,FirstPose,false)&&Batch->GetInstanceTransform(Batch->GetInstanceCount()-1,LastPose,false)&&FirstPose.GetScale3D().Equals(FVector(IndividualPetalScale),.0001)&&LastPose.GetScale3D().Equals(FVector(IndividualPetalScale),.0001);
            bool AllPoses=true;if(BloomTrial)for(int32 i=0;i<Pending->Poses[I].Num()&&AllPoses;++i){FTransform Actual;AllPoses=Batch->GetInstanceTransform(i,Actual,false)&&Actual.Equals(Pending->Poses[I][i],.02);}
            if(Pending->Ids[I].Num()!=Pending->Poses[I].Num()||!ScaleRead||!AllPoses||!Batch->IsRegistered()||Batch->GetInstanceCount()!=Pending->Poses[I].Num()||Batch->GetStaticMesh().Get()!=Palette[I].Get()||Batch->IsQueryCollisionEnabled()||Batch->bEvaluateWorldPositionOffset||Batch->GetGenerateOverlapEvents()||Batch->CanEverAffectNavigation()){Destroy(Batch);ResetPending();Failed=true;return;}
            Pending->Committed+=unsigned(Batch->GetInstanceCount());Pending->Groups.Add(Batch);GroupIds.Add(Batch,MoveTemp(Pending->Ids[I]));GroupTiles.Add(Batch,Key);
            if(BloomTrial)return;
        }
        if(Aggregate.IsTarget(Key)){
            if(!Pending->AggregatePrepared){
                const auto* CarpetTile=Carpet.Tiles.Find(Key);
                if(!CarpetTile||!AggregateNative::FOwner::CaptureOverlay(CarpetTile->Groups,Frame,Pending->AggregateContext)||
                   !AggregateNative::FOwner::CaptureOverlay(Pending->Groups,Frame,Pending->AggregateContext)){
                    ResetPending();Failed=true;return;}
                Pending->AggregatePrepared=true;
            }
            const auto Step=Aggregate.Advance(Owner,Surface,Key,MoveTemp(Pending->AggregateContext),Query);
            if(Step==AggregateNative::Step::Waiting)return;
            if(Step==AggregateNative::Step::Hold){UE_LOG(LogTemp,Error,TEXT("STUDIO_HANAMI_PETAL_AGGREGATE_HOLD tile=%d,%d actual_source_or_registered_support=0"),Key.X,Key.Y);ResetPending();Failed=true;return;}
        }
        const unsigned Count=Pending->Committed;
        if(BloomTrial)for(auto& weak:Pending->Groups)if(auto* batch=weak.Get())batch->SetVisibility(true);
        Resident.Add(Key,MoveTemp(Pending->Groups));Counts.Add(Key,Count);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PETAL_GROUND_TILE tile=%d,%d initial_game_prior=1 measured_prior_shed=0 sources=%u reserve_per_tree=%u cap=%u planned=%llu actual=%u id_digest=%016llx scale=%.6f actual_registered=1 actual_terrain_support=1 airborne=0 harvestable=0"),
            Key.X,Key.Y,Pending->Sources,InitialSeasonReserve,BloomCandidate?Bloom::TileCap:TileVisualCap,static_cast<uint64>(Pending->Plan.size()),Count,Pending->Digest,IndividualPetalScale);
        if(BloomTrial){
            double peak=0.;for(const auto& row:Pending->CoreAreas)peak=FMath::Max(peak,row.Value/(VisibleGap?Bloom::GapNominalPocketM2:Bloom::NominalPocketM2));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_BLOOM_POCKET_TILE tile=%d,%d candidate=%d actual=%u actual_core=%u source_pockets=%u actual_pockets=%d spacing_rejected=%u habitat_rejected=%u source_projected_m2=%.8f peak_core_source_projection=%.8f resident_parent_tiles=%d biological_stock=0 actual_native_pose=1 actual_terrain_support=1 release=0"),Key.X,Key.Y,int32(BloomCandidate),Count,Pending->ActualCore,Pending->SourcePockets,Pending->CoreCounts.Num(),Pending->RejectedSpacing,Pending->RejectedHabitat,Pending->Area,peak,Resident.Num());
        }
        if(VisibleGap)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PETAL_GAP_TILE tile=%d,%d actual=%u actual_core=%u actual_cover_boxes=%u actual_solid_boxes=%u rejected_cover=%u pitch_m=%.5f min_separation_m=%.5f native_source_scale=%.5f finite_reserve=%u tile_cap=%u projected_source_m2=%.8f actual_terrain_support=1 camera_independent=1 wet_deposit=0 optical=0 release=0"),Key.X,Key.Y,Count,Pending->ActualCore,Pending->CoverBoxes,Pending->SolidBoxes,Pending->RejectedCover,Bloom::GapPitch,Bloom::MinSeparationM,IndividualPetalScale,InitialSeasonReserve,Bloom::TileCap,Pending->Area);
        if(Pending->Reentry)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PETAL_REENTRY tile=%d,%d actual_restored=%u session_cache=%d no_replay=1"),Key.X,Key.Y,Pending->Reentry,Settled.Num());
        Pending.Reset();
    }
};
}
