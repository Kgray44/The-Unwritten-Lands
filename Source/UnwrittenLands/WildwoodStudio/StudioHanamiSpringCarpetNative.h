#pragma once
#include "HanamiSpringCarpetPlan.h"
#include "HanamiPetalSupportFit.h"
#include "StudioHanamiThe8FloorSources.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "UObject/StrongObjectPtr.h"
#if WITH_EDITOR
#include "StaticMeshCompiler.h"
#endif
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("StudioHanamiThe8FloorPrivate.h")
#include "StudioHanamiThe8FloorPrivate.h"
#define STUDIO_HANAMI_CARPET_PIN 1
#else
#define STUDIO_HANAMI_CARPET_PIN 0
#endif
namespace Verdant::Zephyr::HanamiGround::SpringCarpet {
struct FNative {
    using Group=UHierarchicalInstancedStaticMeshComponent;
    TStrongObjectPtr<UStaticMesh> Meshes[3];
    struct Work{
        Plan Source;std::vector<GroupToken> Accepted;unsigned Index=0,BackupIndex=0,CommitIndex=0,Actual=0,Triangles=0,Components=0,Rejected=0,Supports=0,SeatCount=0,SeatTriangles=0,BudgetSkipped=0,BackupSeated=0,FitProposed=0,FitSeated=0;
        double MaxGap=0.,MaxBury=0.;uint64 Digest=0;TArray<FTransform> Poses[3];TArray<TWeakObjectPtr<Group>> Groups;
    };
    struct Resident{TArray<TWeakObjectPtr<Group>> Groups;unsigned Actual=0,Triangles=0;};
    TMap<FIntPoint,Resident> Tiles;
    bool Active=false,CaptureDepositSeats=false,SupportPlaneFit=false;
    static void Destroy(Group* G){if(G){if(auto* Owner=G->GetOwner())Owner->RemoveInstanceComponent(G);G->DestroyComponent();}}
    void Drop(Work& W){for(const auto& P:W.Groups)Destroy(P.Get());W.Groups.Reset();}
    void Retire(FIntPoint Key){if(auto* R=Tiles.Find(Key))for(const auto& G:R->Groups)Destroy(G.Get());Tiles.Remove(Key);}
    void End(){for(auto& R:Tiles)for(const auto& G:R.Value.Groups)Destroy(G.Get());Tiles.Reset();for(auto& M:Meshes)M.Reset();Active=false;CaptureDepositSeats=false;SupportPlaneFit=false;}
    bool Begin(bool Requested){
        if(!Requested)return true;
#if STUDIO_HANAMI_CARPET_PIN
        FString Dir;if(!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir)||UE_ARRAY_COUNT(HanamiThe8FloorPrivate::Paths)!=42||UE_ARRAY_COUNT(HanamiThe8FloorPrivate::SHA1)!=42)return false;
        const auto Match=[](const FString& Filename,const TCHAR* Expected){TArray<uint8> Bytes;if(!Expected||FCString::Strlen(Expected)!=40||!FFileHelper::LoadFileToArray(Bytes,*Filename)||Bytes.IsEmpty())return false;uint8 Hash[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Hash);return BytesToHex(Hash,20).Equals(Expected,ESearchCase::IgnoreCase);};
        if(!Match(Dir/TEXT("StudioHanamiThe8FloorReceipt.json"),HanamiThe8FloorPrivate::ReceiptSHA1))return false;
        TSet<FString> Seen;for(int32 i=0;i<42;++i){const FString File=HanamiThe8FloorPrivate::Paths[i];if(!File.StartsWith(TEXT("Content/CherryBlossom/"))||File.Contains(TEXT(".."))||Seen.Contains(File)||!Match(FPaths::ProjectDir()/File,HanamiThe8FloorPrivate::SHA1[i]))return false;Seen.Add(File);}
        for(unsigned i=0;i<3;++i){const auto* S=WildwoodStudio::HanamiThe8FloorNative::Source(int32(i+5));if(!S)return false;auto* M=LoadObject<UStaticMesh>(nullptr,S->Mesh);
            if(M&&M->IsCompiling()){TStrongObjectPtr<UStaticMesh> Keep(M);TArray<UStaticMesh*> Pending{M};FStaticMeshCompilingManager::Get().FinishCompilation(Pending);}
            const auto* Mat=M?M->GetMaterial(0):nullptr;if(!M||!Mat||M->IsCompiling()||!M->HasValidRenderData(true)||M->GetPathName()!=S->Mesh||M->GetStaticMaterials().Num()!=1||Mat->GetPathName()!=S->Material||!Mat->IsTwoSided()||
                !M->GetBoundingBox().Min.Equals(S->Min,.25)||!M->GetBoundingBox().Max.Equals(S->Max,.25)||unsigned(M->GetNumTriangles(0))!=NativeTriangles[i]||unsigned(S->SupportCount)!=SourcePetals[i]||S->Scale!=.48)return false;
            Meshes[i].Reset(M);UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SPRING_CARPET_SOURCE variant=%u mesh=%s material=%s triangles=%u supports=%u natural_scale=.48 original_source=1 visual_cohort_only=1"),i,*M->GetPathName(),*Mat->GetPathName(),NativeTriangles[i],SourcePetals[i]);}
        Active=true;return true;
#else
        return false;
#endif
    }
    template<class Sample> bool Seat(UPrimitiveComponent& S,const Sample& Query,const GroupToken& G,FTransform& Out,double& Gap,double& Bury,const AActor* Walker,bool& Tilted)const{
        const auto* Src=WildwoodStudio::HanamiThe8FloorNative::Source(int32(G.Variant+5));if(!Src||!S.IsRegistered()||!S.IsQueryCollisionEnabled()||S.GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block)return false;
        const auto Frame=S.GetComponentTransform();if(!Frame.GetScale3D().Equals(FVector(1.),.0001)||!Frame.GetRotation().GetAxisZ().Equals(FVector::UpVector,.0001))return false;
        const auto H=Query(G.X,G.Y);if(!Bloom::Dry(H))return false;const FVector Expected=Frame.TransformPosition(FVector(G.X*100.,G.Y*100.,H.HeightM*100.));FHitResult Hit;
        if(!S.LineTraceComponent(Hit,Expected+FVector(0,0,12),Expected-FVector(0,0,12),FCollisionQueryParams::DefaultQueryParam)||Hit.GetComponent()!=&S||FVector::Dist(Expected,Hit.ImpactPoint)>1.5||Hit.ImpactNormal.Z<.90)return false;
        const auto Normal=Frame.InverseTransformVectorNoScale(Hit.ImpactNormal).GetSafeNormal();const FVector Aim(FMath::Cos(G.Yaw),FMath::Sin(G.Yaw),0.);
        auto Q=FRotationMatrix::MakeFromZX(Normal,Aim).ToQuat();
        Tilted=false;
        if(SupportPlaneFit){
            const FVector Center=Frame.InverseTransformPosition(Hit.ImpactPoint);
            const FTransform Initial(Q,Center-Q.RotateVector(FVector(0,0,Src->RootPlaneCm*Src->Scale)),FVector(Src->Scale));
            std::array<SupportFitSample,64> Samples{};bool Valid=Src->SupportCount>0&&Src->SupportCount<=int32(Samples.size());
            for(int32 i=0;i<Src->SupportCount&&Valid;++i){
                const FVector P=Initial.TransformPosition(Src->Support[i]);const auto H0=Query(P.X*.01,P.Y*.01);
                if(!Bloom::Dry(H0)){Valid=false;break;}
                Samples[i]={P.X-Center.X,P.Y-Center.Y,H0.HeightM*100.-P.Z};
            }
            if(Valid){
                const auto Fit=FitPetalSupportPlane({Samples.data(),std::size_t(Src->SupportCount)});
                if(Fit.Valid&&Fit.UseTilt){
                    const FVector Tilt=(Normal-FVector(Normal.Z*Fit.GradientX,Normal.Z*Fit.GradientY,0.)).GetSafeNormal();
                    // Never substitute a tilted normal that itself breaks the original dry normal gate.
                    if(Tilt.Z>=.90){Q=FRotationMatrix::MakeFromZX(Tilt,Aim).ToQuat();Tilted=true;}
                }
            }
        }
        FCollisionQueryParams Obstacles(SCENE_QUERY_STAT(HanamiCarpetClearance),false);Obstacles.AddIgnoredComponent(&S);if(Walker)Obstacles.AddIgnoredActor(Walker);
        const FVector E=Src->Max-Src->Min;const float Radius=float(.5*FMath::Sqrt(E.X*E.X+E.Y*E.Y)*Src->Scale);
        if(!S.GetWorld()||S.GetWorld()->OverlapBlockingTestByChannel(Hit.ImpactPoint+Hit.ImpactNormal*2.,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(Radius),Obstacles))return false;
        Out=FTransform(Q,Frame.InverseTransformPosition(Hit.ImpactPoint)-Q.RotateVector(FVector(0,0,Src->RootPlaneCm*Src->Scale)),FVector(Src->Scale));
        double Lo=1.e9,Hi=-1.e9;
        for(int32 i=0;i<Src->SupportCount;++i){const FVector Local=Out.TransformPosition(Src->Support[i]),P=Frame.TransformPosition(Local);if(!Bloom::Dry(Query(Local.X*.01,Local.Y*.01)))return false;FHitResult R;
            if(!S.LineTraceComponent(R,P+FVector(0,0,3),P-FVector(0,0,3),FCollisionQueryParams::DefaultQueryParam)||R.GetComponent()!=&S||R.ImpactNormal.Z<.90)return false;
            const double D=R.ImpactPoint.Z-P.Z;Lo=FMath::Min(Lo,D);Hi=FMath::Max(Hi,D);}
        // One real rigid correction for the whole source cluster. Actual rays
        // retain their XY; no new geometry or elevated decal/billboard.
        const double Shift=(Lo+Hi)*.5;if(FMath::Abs(Shift)>.20)return false;
        Gap=Shift-Lo;Bury=Hi-Shift;if(Gap>Src->GapCm||Bury>Src->BuryCm)return false;
        Out.AddToTranslation(FVector(0,0,Shift));return !Out.ContainsNaN();
    }
    template<class Sample> bool Advance(AActor& Owner,UPrimitiveComponent& Surface,const Sample& Query,Work& W,const AActor* Walker,FIntPoint Key,bool& Complete){
        Complete=!Active;if(!Active)return true;
        if(W.Index<W.Source.Groups.size()||W.BackupIndex<W.Source.Backup.size()){
            if(W.Source.Backup.size()>BackfillAttemptCap)return false;
            // Same maximum four native support/clearance probes each slice.
            // Rejected primary seats may be backfilled by pre-screened genuine
            // geometry in the same ranked patch; never exceed old actual caps.
            for(unsigned Turn=0;Turn<4&&(W.Index<W.Source.Groups.size()||W.BackupIndex<W.Source.Backup.size());++Turn){
                const bool Backup=W.Index>=W.Source.Groups.size();
                const auto& G=Backup?W.Source.Backup[W.BackupIndex++]:W.Source.Groups[W.Index++];
                if(G.Variant>=3){++W.Rejected;continue;}
                if(!CanAdmitSeat(W.SeatCount,W.SeatTriangles,G.Variant)){++W.BudgetSkipped;continue;}
                FTransform P;double Gap=0.,Bury=0.;bool Tilted=false;
                if(!Seat(Surface,Query,G,P,Gap,Bury,Walker,Tilted)){W.FitProposed+=Tilted;++W.Rejected;continue;}W.FitProposed+=Tilted;W.FitSeated+=Tilted;
                ++W.SeatCount;W.SeatTriangles+=NativeTriangles[G.Variant];if(Backup)++W.BackupSeated;
                W.Poses[G.Variant].Add(P);if(CaptureDepositSeats)W.Accepted.push_back(G);W.Digest=WildwoodStudio::Mix64(W.Digest^G.Id);W.MaxGap=FMath::Max(W.MaxGap,Gap);W.MaxBury=FMath::Max(W.MaxBury,Bury);W.Supports+=SourcePetals[G.Variant];
            }
            return true;
        }
        for(;W.CommitIndex<3;){const unsigned i=W.CommitIndex++;if(W.Poses[i].IsEmpty())continue;auto* M=Meshes[i].Get();auto* Batch=NewObject<Group>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);if(!M||!Batch)return false;
            Batch->SetupAttachment(&Surface);Owner.AddInstanceComponent(Batch);Batch->SetMobility(EComponentMobility::Movable);Batch->SetStaticMesh(M);
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);Batch->SetCollisionResponseToAllChannels(ECR_Ignore);Batch->SetGenerateOverlapEvents(false);Batch->SetCanEverAffectNavigation(false);Batch->SetEvaluateWorldPositionOffset(false);Batch->SetCastShadow(true);Batch->SetCullDistances(1800,3200);Batch->SetVisibility(false);
            Batch->ComponentTags.Add(TEXT("StudioHanamiSpringCarpetVisual"));Batch->AddInstances(W.Poses[i],false,false,false);Batch->RegisterComponent();
            bool Exact=Batch->IsRegistered()&&Batch->GetStaticMesh()==M&&Batch->GetMaterial(0)==M->GetMaterial(0)&&Batch->GetInstanceCount()==W.Poses[i].Num()&&Batch->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&!Batch->GetGenerateOverlapEvents()&&!Batch->CanEverAffectNavigation()&&!Batch->bEvaluateWorldPositionOffset;
            for(int32 j=0;j<Batch->GetInstanceCount()&&Exact;++j){FTransform Actual;Exact=Batch->GetInstanceTransform(j,Actual,false)&&Actual.Equals(W.Poses[i][j],.02)&&Actual.GetScale3D().Equals(FVector(.48),.0001);}
            if(!Exact){Destroy(Batch);return false;}W.Groups.Add(Batch);W.Actual+=unsigned(Batch->GetInstanceCount());W.Triangles+=unsigned(Batch->GetInstanceCount())*NativeTriangles[i];W.Components+=unsigned(Batch->GetInstanceCount())*SourcePetals[i];return true;}
        if((CaptureDepositSeats&&W.Accepted.size()!=W.Actual)||W.Actual+W.Rejected+W.BudgetSkipped!=W.Source.Groups.size()+W.Source.Backup.size()||
            W.Actual!=W.SeatCount||W.Triangles!=W.SeatTriangles||W.Actual>GroupCap||W.Triangles>TriangleCap||W.Supports!=W.Components||Tiles.Contains(Key)||Tiles.Num()>=int32(ResidentCap))return false;
        if(!W.Source.Backup.empty())UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SPRING_CARPET_BACKFILL tile=%d,%d primary=%u backup=%u attempted=%u budget_skipped=%u backup_seated=%u actual=%u actual_supports=%u actual_triangles=%u same_group_cap=1 same_triangle_cap=1 probes_per_slice=4 release=0"),
            Key.X,Key.Y,unsigned(W.Source.Groups.size()),unsigned(W.Source.Backup.size()),unsigned(W.Source.Groups.size()+W.Source.Backup.size())-W.BudgetSkipped,W.BudgetSkipped,W.BackupSeated,W.Actual,W.Supports,W.Triangles);
        if(SupportPlaneFit)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PETAL_SUPPORT_FIT tile=%d,%d proposed=%u native_seated=%u total_seated=%u actual_support_rays=%u max_gap_cm=%.6f max_bury_cm=%.6f same_caps=1 same_physical_gate=1 release=0"),
            Key.X,Key.Y,W.FitProposed,W.FitSeated,W.Actual,W.Supports,W.MaxGap,W.MaxBury);
        for(const auto& G:W.Groups)if(auto* Batch=G.Get())Batch->SetVisibility(true);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SPRING_CARPET_TILE tile=%d,%d planned_drift=%u planned_groups=%llu actual_groups=%u rejected=%u actual_source_components=%u actual_source_triangles=%u actual_supports=%u max_gap_cm=%.6f max_bury_cm=%.6f ids=%016llx group_cap=%u triangle_cap=%u visual_cohort_only=1 biological_stock=0 harvestable=0 optical_pending=1 release=0"),
            Key.X,Key.Y,W.Source.Drifts,static_cast<unsigned long long>(W.Source.Groups.size()+W.Source.Backup.size()-W.BudgetSkipped),W.Actual,W.Rejected,W.Components,W.Triangles,W.Supports,W.MaxGap,W.MaxBury,static_cast<unsigned long long>(W.Digest),GroupCap,TriangleCap);
        Tiles.Add(Key,Resident{MoveTemp(W.Groups),W.Actual,W.Triangles});Complete=true;return true;
    }
    unsigned Count()const{unsigned N=0;for(const auto& R:Tiles)N+=R.Value.Actual;return N;}
    unsigned Triangles()const{unsigned N=0;for(const auto& R:Tiles)N+=R.Value.Triangles;return N;}
};
}
