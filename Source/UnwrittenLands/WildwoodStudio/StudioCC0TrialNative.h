#pragma once
#include "StudioCC0TrialCatalog.h"
#include "StudioRoute.h"
#include "ForestArtNative.h"
#include "Engine/Texture2D.h"
#include "../Horizon.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#if WITH_EDITOR
#include "StaticMeshCompiler.h"
#endif

namespace WildwoodStudio
{
// Explicit private, fresh-source visual review only. Never part of the
// production tile palette; no collision authority granted to source meshes.
struct FStudioCC0Trial
{
    using Group=UHierarchicalInstancedStaticMeshComponent;
    struct Item {TWeakObjectPtr<Group> Batch;FCC0TrialSource Source;FVector Heel,ActualSize;int32 Repeat=0;};
    TArray<Item> Items;
    TArray<Group*> ContactGroups;
    TMap<FString,TWeakObjectPtr<UTexture2D>> Textures;
    bool Active=false;
    static bool Private(UWorld* World)
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        const TCHAR* Args=FCommandLine::Get();FString Dir;
        return Visiting(World)&&FApp::IsUnattended()&&FParse::Param(Args,TEXT("StudioCC0AssetsReview"))&&FParse::Param(Args,TEXT("WildwoodStudioReview"))&&FParse::Param(Args,TEXT("WaymarkTest"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&FParse::Param(Args,TEXT("SaveToUserDir"))&&FParse::Value(Args,TEXT("UserDir="),Dir)&&
            FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))&&FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-"));
#else
        return false;
#endif
    }
    void End()
    {
        for(auto& Entry:Items)if(auto* C=Entry.Batch.Get()){if(auto* Owner=C->GetOwner())Owner->RemoveInstanceComponent(C);C->DestroyComponent();}
        for(auto& Row:Textures)if(auto* T=Row.Value.Get())T->SetForceMipLevelsToBeResident(0.f);
        Textures.Reset();Items.Reset();ContactGroups.Reset();Active=false;
    }
    template<class Sample,class TileMap>
    bool Begin(AIsland& Owner,UPrimitiveComponent& Terrain,FVector2D Arrival,double Yaw,const Sample& Query,const TileMap& Near)
    {
        if(!Private(Owner.GetWorld()))return true;
        if(CC0TrialSourceCount!=28||FCString::Strlen(CC0TrialTransferHash)!=64){UE_LOG(LogTemp,Error,TEXT("STUDIO_CC0_TRIAL rejected no reviewed actual source catalog"));return false;}
        Active=true;TArray<TPair<FVector2D,double>> Occupied;
        const FTransform Frame=Terrain.GetComponentTransform();
        const FVector2D Forward(FMath::Cos(FMath::DegreesToRadians(Yaw)),FMath::Sin(FMath::DegreesToRadians(Yaw))),Right(-Forward.Y,Forward.X);
        const auto Fail=[&](const TCHAR* Why,const FCC0TrialSource& Spec){UE_LOG(LogTemp,Error,TEXT("STUDIO_CC0_TRIAL rejected node=%s reason=%s"),Spec.Node,Why);End();return false;};
        for(int32 I=0;I<CC0TrialSourceCount;++I)
        {
            const auto& Spec=CC0TrialSources[I];
            const bool Medium=FCString::Strcmp(Spec.Id,TEXT("shrub_02"))==0;
            const bool TinyMoss=FCString::Strcmp(Spec.Id,TEXT("moss_01"))==0;
            const bool Rigid=!Spec.Living;
            for(int32 Repeat=0;Repeat<(Medium?4:1);++Repeat)
            {
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,Spec.Mesh);auto* Material=LoadObject<UMaterialInterface>(nullptr,Spec.Material);
#if WITH_EDITOR
            if(Mesh&&Mesh->IsCompiling()){TArray<UStaticMesh*> Pending={Mesh};FStaticMeshCompilingManager::Get().FinishCompilation(Pending);}
#endif
            if(!Mesh||!Material||Mesh->GetPathName()!=Spec.Mesh||Material->GetPathName()!=Spec.Material||Mesh->IsCompiling()||!Mesh->HasValidRenderData(true)||Mesh->GetNumTriangles(0)!=Spec.Triangles)return Fail(TEXT("exact actual native mesh/material"),Spec);
            const FBox Bounds=Mesh->GetBoundingBox();const FVector Size=Bounds.GetSize();
            if(!Bounds.IsValid||!Size.Equals(FVector(Spec.X,Spec.Y,Spec.Z),.05)||Size.GetMin()<=0.||Mesh->GetStaticMaterials().IsEmpty())return Fail(TEXT("actual imported native bounds"),Spec);
            for(int32 M=0;M<Mesh->GetStaticMaterials().Num();++M)if(Mesh->GetMaterial(M)!=Material)return Fail(TEXT("exact authored material slot"),Spec);
            if(Material->IsTwoSided()!=Spec.Living||Material->GetBlendMode()!=(Spec.Living?BLEND_Masked:BLEND_Opaque)||Material->GetShadingModels().HasShadingModel(MSM_TwoSidedFoliage)!=Spec.Living)return Fail(TEXT("actual native shading model"),Spec);
            const double Radius=FMath::Clamp(.005*FMath::Max(Size.X,Size.Y)+(TinyMoss?.015:.10),TinyMoss?.025:.12,5.);
            FVector2D XY;FHitResult Hit;bool Found=false;uint64 ParentId=0;FString ParentSource;
            // Actual physical terrain and native source extents. Diagnostic
            // sample placement only, no change to world identity or terrain.
            // Reserve the normal arrival corridor from rigid test artwork.
            for(int32 N=0;N<1000&&!Found;++N){
                // Signed deterministic jitter around real habitat patches rather
                // than evenly spaced display rows. Medium shrubs form four
                // loose colonies; the actual walking corridor remains open.
                const uint32 H=uint32(I*8191+Repeat*131071+N*104729)*2654435761u;
                const double U=double(H&65535u)/65535.,V=double((H>>16)&65535u)/65535.;
                const int32 Patch=(I+Repeat)%4;
                const double Direction=Patch%2?1.:-1.;
                const double Along=Medium?4.+double(Patch/2)*5.+(U-.5)*(N<160?5.:16.):2.+U*18.;
                const double Across=Medium?Direction*(4.+double(Patch/2)*3.+(V-.5)*(N<160?3.2:14.)):Direction*(2.+V*13.);
                if(Along<1.||FMath::Abs(Across)<1.5+Radius)continue;
                XY=Arrival+Forward*Along+Right*Across;
                bool Free=true;for(const auto& O:Occupied)if(FVector2D::DistSquared(O.Key,XY)<FMath::Square(O.Value+Radius)){Free=false;break;}
                if(!Free)continue;
                const auto Site=Query(XY.X,XY.Y);if(!Site.Valid||Site.Wet||Site.Channel||Site.WaterDepthM>.001||Site.NormalZ<(Rigid?.91:.85))continue;
                if(Medium&&(Site.Moisture<.40||Site.CanopyPotential<.24))continue;
                if(TinyMoss&&Site.Moisture<.50)continue;
                for(int32 K=0;K<8&&Free;++K){
                    const double A=K*UE_PI/4.,Dx=Radius*FMath::Cos(A),Dy=Radius*FMath::Sin(A);
                    const auto Neighbor=Query(XY.X+Dx,XY.Y+Dy);
                    const double Plane=Site.HeightM-(Site.NormalX*Dx+Site.NormalY*Dy)/Site.NormalZ;
                    if(!Neighbor.Valid||Neighbor.Wet||Neighbor.Channel||Neighbor.WaterDepthM>.001||FMath::Abs(Neighbor.HeightM-Plane)>(Spec.Living?.12:.20))Free=false;
                }
                if(!Free)continue;
                const FVector Anchor=Frame.TransformPosition(FVector(XY.X*100.,XY.Y*100.,Site.HeightM*100.));
                FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioCC0TrialFit),false);
                if(!Terrain.LineTraceComponent(Hit,Anchor+FVector(0,0,50),Anchor-FVector(0,0,50),Params)||FMath::Abs(Hit.ImpactPoint.Z-Anchor.Z)>1.5)continue;
                if(Rigid||TinyMoss){
                    ForestArt::FSeatProof Parent;double Best=800.;
                    for(const auto& Pair:Near)if(Pair.Value)for(auto Role:{ForestArt::Role::Spruce,ForestArt::Role::Aspen,ForestArt::Role::Deadwood,ForestArt::Role::Root}){
                        ForestArt::FSeatProof P;
                        if(ForestArt::ReadNearestSeat(*Pair.Value,Terrain,Hit.ImpactPoint,Role,P,Best)&&P.Seated&&P.DistanceCm<Best){Best=P.DistanceCm;Parent=P;}
                    }
                    if(!Parent.Id||Best>(TinyMoss?150.:600.)||(Rigid&&Best<Radius*70.))continue;
                    ParentId=Parent.Id;ParentSource=Parent.Source;
                }
                if((Rigid||Medium)&&Owner.GetWorld()->OverlapBlockingTestByChannel(Hit.ImpactPoint+FVector(0,0,Radius*100.+10.),FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(Radius*100.)))continue;
                Found=true;
            }
            if(!Found)return Fail(TEXT("no actual safe visible terrain seat"),Spec);
            const FVector Heel(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Min.Z);
            const FVector N=Frame.InverseTransformVectorNoScale(Hit.ImpactNormal).GetSafeNormal();
            const double YawOffset=FMath::DegreesToRadians(double((I*47+Repeat*79)%360));
            const FVector Heading=FVector(Forward.X,Forward.Y,0.).RotateAngleAxis(FMath::RadiansToDegrees(YawOffset),FVector::UpVector);
            const FQuat R=FRotationMatrix::MakeFromZX(N,Heading).ToQuat();
            const FVector Local=Frame.InverseTransformPosition(Hit.ImpactPoint);
            const FTransform Pose(R,Local-R.RotateVector(Heel),FVector::OneVector);
            auto* Batch=NewObject<Group>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
            Batch->SetupAttachment(&Terrain);Owner.AddInstanceComponent(Batch);Items.Add({Batch,Spec,Heel,Size,Repeat});
            Batch->SetMobility(EComponentMobility::Movable);Batch->SetStaticMesh(Mesh);
            for(int32 M=0;M<Mesh->GetStaticMaterials().Num();++M)Batch->SetMaterial(M,Material);
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);Batch->SetCanEverAffectNavigation(false);Batch->SetGenerateOverlapEvents(false);
            Batch->SetCastShadow(true);Batch->SetEvaluateWorldPositionOffset(Spec.Living);Batch->SetWorldPositionOffsetDisableDistance(0);
            Batch->ComponentTags.Add(TEXT("StudioCC0TrialOnly"));
            if(Spec.Living){
                Batch->SetBoundsScale(1.4f);Batch->SetCustomPrimitiveDataFloat(20,float(Heel.Z));
                Batch->SetCustomPrimitiveDataFloat(21,float(Size.Z));Batch->SetCustomPrimitiveDataFloat(22,float(Heel.X));Batch->SetCustomPrimitiveDataFloat(23,float(Heel.Y));
                Batch->ComponentTags.Add(TEXT("GroundContactRooted"));ContactGroups.Add(Batch);
            }
            Batch->AddInstance(Pose,false);Batch->RegisterComponent();
            FTransform Actual;if(!Batch->IsRegistered()||Batch->GetInstanceCount()!=1||!Batch->GetInstanceTransform(0,Actual,true)||FVector::Dist(Actual.TransformPosition(Heel),Hit.ImpactPoint)>.8)return Fail(TEXT("actual mesh heel/pose readback"),Spec);
            Occupied.Emplace(XY,Radius);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_CC0_TRIAL_ITEM id=%s node=%s repeat=%d mesh=%s material=%s native_scale=1 collision=0 wpo=%d seat_error_cm=%.6f parent=%016llx parent_source=%s"),Spec.Id,Spec.Node,Repeat,Spec.Mesh,Spec.Material,int32(Spec.Living),FVector::Dist(Actual.TransformPosition(Heel),Hit.ImpactPoint),static_cast<unsigned long long>(ParentId),ParentSource.IsEmpty()?TEXT("none"):*ParentSource);
            }
            // Only these actual private texture objects may be temporarily
            // requested full-res for the review. No global pool or CVar write.
            for(const TCHAR* Name:{TEXT("T_Diffuse"),TEXT("T_Normal"),TEXT("T_ARM"),TEXT("T_Alpha")}){
                if(!Spec.Living&&FCString::Strcmp(Name,TEXT("T_Alpha"))==0)continue;
                const FString Path=FString::Printf(TEXT("/Game/Foundry/StudioCC0/%s/Textures/%s.%s"),Spec.Id,Name,Name);
                if(Textures.Contains(Path))continue;
                auto* T=LoadObject<UTexture2D>(nullptr,*Path);
                if(!T||T->GetPathName()!=Path||T->GetImportedSize()!=FIntPoint(2048,2048))return Fail(TEXT("actual 2K source texture"),Spec);
                Textures.Add(Path,T);T->SetForceMipLevelsToBeResident(45.f);
            }
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_CC0_TRIAL_BEGIN transfer=%s actual=%d lod0_sources=28 alternate_lod_excluded=3 textures=%d"),CC0TrialTransferHash,Items.Num(),Textures.Num());
        return Items.Num()==40&&Textures.Num()==22;
    }
    bool TextureReady(const FString& Stage,bool Log)const
    {
        if(!Active)return true;
        TSet<FString> Bound;TSet<UMaterialInterface*> Seen;
        for(const auto& Item:Items)if(auto* Batch=Item.Batch.Get())if(auto* Material=Batch->GetMaterial(0);Material&&!Seen.Contains(Material)){
            Seen.Add(Material);TArray<UTexture*> Used;Material->GetUsedTextures(Used);
            for(auto* T:Used)if(T)Bound.Add(T->GetPathName());
        }
        int32 Ready=0;for(const auto& Row:Textures)if(auto* T=Row.Value.Get()){
            bool Default=false;
#if WITH_EDITOR
            Default=T->IsDefaultTexture();
#endif
            const bool Actual=Bound.Contains(Row.Key)&&!Default&&T->GetResource()&&!T->IsCurrentlyVirtualTextured()&&T->GetImportedSize()==FIntPoint(2048,2048)
                &&T->GetSizeX()==2048&&T->GetSizeY()==2048&&T->GetNumMips()>0&&T->GetNumResidentMips()==T->GetNumMips();
            Ready+=int32(Actual);
            if(Log)UE_LOG(LogTemp,Display,TEXT("STUDIO_CC0_TEXTURE stage=%s path=%s bound=%d default=%d platform=%dx%d resident=%d available=%d ready=%d"),*Stage,*Row.Key,int32(Bound.Contains(Row.Key)),int32(Default),T->GetSizeX(),T->GetSizeY(),T->GetNumResidentMips(),T->GetNumMips(),int32(Actual));
        }
        const bool All=Textures.Num()==22&&Seen.Num()==6&&Ready==Textures.Num();
        if(Log)UE_LOG(LogTemp,Display,TEXT("STUDIO_CC0_TEXTURES stage=%s materials=%d source=%d ready=%d full_2k=%d"),*Stage,Seen.Num(),Textures.Num(),Ready,int32(All));
        return All;
    }
    void Read(UPrimitiveComponent& Terrain,const FString& Stage)const
    {
        if(!Active)return;
        for(const auto& Item:Items)if(auto* Batch=Item.Batch.Get()){
            FTransform T;if(!Batch->GetInstanceTransform(0,T,true))continue;
            const FVector Heel=T.TransformPosition(Item.Heel);FHitResult Hit;
            const bool Trace=Terrain.LineTraceComponent(Hit,Heel+FVector(0,0,10),Heel-FVector(0,0,10),FCollisionQueryParams::DefaultQueryParam);
            const auto& Data=Batch->GetCustomPrimitiveData().Data;
            // Read the exact same live geometry used at assignment. The
            // source catalog remains a separate approved bounds check, not a
            // second rounded representation of the assigned float CPD value.
            const UStaticMesh* Mesh=Batch->GetStaticMesh().Get();
            const FBox Bounds=Mesh?Mesh->GetBoundingBox():FBox(ForceInit);
            const FVector Size=Bounds.IsValid?Bounds.GetSize():FVector::ZeroVector;
            const FVector GeometryHeel=Bounds.IsValid?FVector(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Min.Z):FVector::ZeroVector;
            const bool Live=Bounds.IsValid&&Size.Equals(Item.ActualSize,UE_SMALL_NUMBER)&&GeometryHeel.Equals(Item.Heel,UE_SMALL_NUMBER);
            const bool Has=Data.IsValidIndex(23);
            const float C0=Has?Data[20]:0.f,C1=Has?Data[21]:0.f,C2=Has?Data[22]:0.f,C3=Has?Data[23]:0.f;
            const float E0=float(Item.Heel.Z),E1=float(Item.ActualSize.Z),E2=float(Item.Heel.X),E3=float(Item.Heel.Y);
            const bool Root=Item.Source.Living&&Live&&Has&&FMath::IsNearlyEqual(C0,E0)&&FMath::IsNearlyEqual(C1,E1)&&FMath::IsNearlyEqual(C2,E2)&&FMath::IsNearlyEqual(C3,E3);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_CC0_TRIAL_CPD stage=%s node=%s repeat=%d live=%d has=%d actual=%.9g,%.9g,%.9g,%.9g expected=%.9g,%.9g,%.9g,%.9g catalog_z=%.9g live_z=%.9g root=%d"),
                *Stage,Item.Source.Node,Item.Repeat,int32(Live),int32(Has),C0,C1,C2,C3,E0,E1,E2,E3,Item.Source.Z,Size.Z,int32(Root));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_CC0_TRIAL_SEAT stage=%s node=%s repeat=%d physical=%d heel_error_cm=%.6f rooted_cpd=%d wpo=%d query_collision=%d"),*Stage,Item.Source.Node,Item.Repeat,int32(Trace),Trace?FVector::Dist(Heel,Hit.ImpactPoint):-1.,int32(Root),int32(Batch->bEvaluateWorldPositionOffset),int32(Batch->IsQueryCollisionEnabled()));
        }
    }
};
}
