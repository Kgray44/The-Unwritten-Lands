#pragma once
#include "HanamiForestFloorAssemblies.h"
#include "ForestArtNative.h"
#include "../Verdant/Zephyr/GroundContactUE.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "UObject/StrongObjectPtr.h"

namespace WildwoodStudio::GroundLife::Assemblies
{
// Same existing ground-contact owner. No new physics, assets or clock.
// Prepared proposals are immutable plain data; only game-thread reads UObjects.
class FNativeOwner
{
    using Group=UHierarchicalInstancedStaticMeshComponent;
    using TileMap=TMap<FIntPoint,TUniquePtr<ForestArt::FNativeTile>>;
    using PaletteMap=TMap<unsigned,TStrongObjectPtr<UStaticMesh>>;
    using FContact=Verdant::Zephyr::FGroundContact;
    struct FPlan {std::vector<Litter> Children;std::vector<DriftShelter> Parents;std::vector<std::uint64_t> Redirected;};
    struct FSeated {Litter Item;FTransform Pose;};
    struct FWork
    {
        FIntPoint Key;unsigned Next=0,RejectedParent=0,RejectedSeat=0;
        TSet<uint64> Approved;TMap<uint64,FBox> DirectionalBounds;
        std::vector<FSeated> Seated;
        TMap<unsigned,TArray<FTransform>> Poses;
        TArray<TWeakObjectPtr<Group>> Hidden;
        TArray<unsigned> Codes;
        unsigned CodeIndex=0,Actual=0,Clusters=0,Leaves=0,Wood=0,DirectionalActual=0;
        bool Qualified=false;
    };
    TMap<FIntPoint,FPlan> Plans;
    TMap<FIntPoint,TArray<TWeakObjectPtr<Group>>> Live;
    TSet<FIntPoint> Completed;
    TUniquePtr<FWork> Work;
    static constexpr int32 PlanCap=169,ResidentCap=9;
    static constexpr unsigned SeatsPerSlice=4;
    static void Destroy(Group* G){if(G){if(auto* A=G->GetOwner())A->RemoveInstanceComponent(G);G->DestroyComponent();}}
    static bool InRange(FIntPoint A,FIntPoint B){const auto D=A-B;return FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))<=1;}
    static unsigned ParentRole(ForestArt::Role R)
    {
        using namespace ForestArt;
        return Mature(R)||Young(R)||R==Role::Root||R==Role::ScanRoot||R==Role::Stump?1u:
            R==Role::Deadwood||R==Role::ScanDeadfall?2u:R==Role::Stone||R==Role::Cliff?3u:0u;
    }
    static bool VerifyParent(const DriftShelter& P,const ForestArt::FNativeTile& Near,const ForestArt::FNativeTile& Canopy,UPrimitiveComponent& Surface,FBox* PhysicalBounds=nullptr)
    {
        const ForestArt::FSeatedItem* Exact=nullptr;const ForestArt::FNativeTile* Holder=nullptr;unsigned Matches=0;
        for(const auto* T:{&Near,&Canopy})for(const auto& Item:T->SeatedItems)if(Item.Id==P.Id){Exact=&Item;Holder=T;++Matches;}
        if(Matches!=1||!Exact||!Holder||Exact->HorizonRoot||ParentRole(Exact->Kind)!=P.Kind||!Exact->Component.IsValid()||
           !Exact->Component->IsRegistered()||Exact->SourceHeel.ContainsNaN()||Exact->InitialHeelWorld.ContainsNaN())return false;
        // Existing native proof independently reads actual instance transform,
        // exact source asset, original source heel, surface/collider and seat.
        ForestArt::FSeatProof Actual;
        if(!ForestArt::ReadNearestSeat(*Holder,Surface,Exact->InitialHeelWorld,Exact->Kind,Actual,2.)||
            Actual.Id!=P.Id||Actual.Kind!=Exact->Kind||Actual.Variant!=Exact->Variant||!Actual.NativeInstance||!Actual.SurfaceReadback||
            !Actual.Seated||(!Actual.ProxyQueryCollision&&!Actual.MeshQueryCollision)||Actual.Source.IsEmpty())return false;
        const FVector Local=Surface.GetComponentTransform().InverseTransformPosition(Actual.ActualHeelWorld);
        if(Local.ContainsNaN()||FVector2D::DistSquared(FVector2D(Local.X,Local.Y),FVector2D(P.X*100.,P.Y*100.))>FMath::Square(1.5))return false;
        if(PhysicalBounds){
            // Reuse actual registered query bounds or the per-instance static
            // source bounds; never substitute planned radius for native extent.
            auto* Collider=Exact->PhysicalCollider.Get();
            if(Collider&&Collider->IsRegistered()&&Collider->IsQueryCollisionEnabled())*PhysicalBounds=Collider->Bounds.GetBox();
            else if(Actual.ActualStaticBounds.IsValid)*PhysicalBounds=Actual.ActualStaticBounds;
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_APRON_PARENT id=%016llx role=%u source=%s actual_heel_cm=%.4f,%.4f,%.4f terrain_seat_cm=%.4f physical=1 registered=1"),
            static_cast<unsigned long long>(P.Id),unsigned(Actual.Kind),*Actual.Source,Actual.ActualHeelWorld.X,Actual.ActualHeelWorld.Y,Actual.ActualHeelWorld.Z,Actual.SeatErrorCm);
        return true;
    }
    static bool Seat(const Litter& Item,UPrimitiveComponent& Surface,FTransform& Pose)
    {
        const auto* Form=Verdant::Arbor::Litter::Find(Item.Code);if(!Form||!Surface.IsRegistered())return false;
        const auto Frame=Surface.GetComponentTransform();const FVector Centre=Frame.TransformPosition(FVector(Item.X*100.,Item.Y*100.,Item.Z*100.));
        FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioApronSeat),true);
        if(!Surface.LineTraceComponent(Hit,Centre+FVector(0,0,12),Centre-FVector(0,0,12),Params)||
            FMath::Abs(Hit.ImpactPoint.Z-Centre.Z)>1.5)return false;
        const FVector Aim(FMath::Cos(Item.Yaw),FMath::Sin(Item.Yaw),0.);
        const auto Q=FRotationMatrix::MakeFromZX(FVector(Item.NX,Item.NY,Item.NZ),Aim).ToQuat();
        for(unsigned K=0;K<8;++K){
            const double A=K*.7853981633974483,R=Form->RadiusM*Item.Scale*100.;
            const FVector Corner=Hit.ImpactPoint+Frame.TransformVectorNoScale(Q.RotateVector(FVector(R*FMath::Cos(A),R*FMath::Sin(A),0.)));
            FHitResult Foot;if(!Surface.LineTraceComponent(Foot,Corner+FVector(0,0,5.),Corner-FVector(0,0,5.),Params)||
                FMath::Abs(Foot.ImpactPoint.Z-Corner.Z)>Form->ReliefM*Item.Scale*100.+.25)return false;
        }
        if(!Surface.GetWorld())return false;
        TArray<FOverlapResult> Obstructions;Surface.GetWorld()->OverlapMultiByChannel(Obstructions,Hit.ImpactPoint+FVector(0,0,Form->HeightM*Item.Scale*50.),
            FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(float(Form->RadiusM*Item.Scale*100.)),Params);
        for(const auto& O:Obstructions)if(auto* C=O.GetComponent();C&&C!=&Surface&&C->GetOwner()==Surface.GetOwner()&&C->IsRegistered()&&C->IsQueryCollisionEnabled()&&C->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block)return false;
        Pose=FTransform(Q,Frame.InverseTransformPosition(Hit.ImpactPoint),FVector(Item.Scale));return true;
    }
    void Cancel(){if(!Work)return;for(auto& E:Work->Hidden)Destroy(E.Get());Work.Reset();}
public:
    bool Enabled=false,Failed=false;
    bool DirectionalShelter=false; // explicit future compact owner admission only, no raw flag or default activation
    unsigned Count()const{unsigned N=Work?Work->Actual:0;for(const auto& Pair:Live)for(const auto& E:Pair.Value)if(const auto* G=E.Get())N+=unsigned(G->GetInstanceCount());return N;}
    bool Submit(FIntPoint Key,std::vector<Litter> Children,std::vector<DriftShelter> Parents,std::vector<std::uint64_t> Redirected={})
    {
        if(!Enabled)return true;
        if(Plans.Contains(Key)||Plans.Num()>=PlanCap||Children.size()>TileCap||
            Redirected.size()>Children.size()/4||(!DirectionalShelter&&!Redirected.empty()))return false;
        std::sort(Redirected.begin(),Redirected.end());
        if(std::adjacent_find(Redirected.begin(),Redirected.end())!=Redirected.end())return false;
        for(auto Id:Redirected)if(std::none_of(Children.begin(),Children.end(),[&](const Litter& L){return L.Id==Id&&L.Code>=401&&L.Code<=404;}))return false;
        Plans.Add(Key,FPlan{std::move(Children),std::move(Parents),std::move(Redirected)});return true;
    }
    void Retire(FIntPoint Key,FContact& Contact,bool removePlan)
    {
        if(Work&&Work->Key==Key)Cancel();
        if(auto* Own=Live.Find(Key)){TArray<Group*> Groups;for(auto& E:*Own)if(auto* G=E.Get())Groups.Add(G);Contact.ReleaseGroups(Groups);for(auto* G:Groups)Destroy(G);}
        Live.Remove(Key);Completed.Remove(Key);if(removePlan)Plans.Remove(Key);
    }
    void End(FContact& Contact)
    {
        Cancel();TArray<FIntPoint> Keys;Live.GetKeys(Keys);for(auto K:Keys)Retire(K,Contact,true);Plans.Reset();Completed.Reset();Enabled=false;Failed=false;DirectionalShelter=false;
    }
    void AddContactGroups(FIntPoint Key,TArray<Group*>& Groups)const
    {if(const auto* Entry=Live.Find(Key))for(const auto& E:*Entry)if(auto* G=E.Get())Groups.Add(G);}
    // Called only on a slice allocated by existing shared floor scheduler.
    // Up to four physical children or one hidden HISM group per call.
    bool Tick(AActor& Island,UPrimitiveComponent& Surface,const TileMap& Near,const TileMap& Canopy,const PaletteMap& Palette,FContact& Contact,FIntPoint Focus)
    {
        if(!Enabled)return true;if(Failed||!IsInGameThread())return false;
        const auto HasBoth=[&](FIntPoint K){const auto* N=Near.Find(K);const auto* C=Canopy.Find(K);return N&&N->IsValid()&&C&&C->IsValid();};
        TArray<FIntPoint> Keys;Live.GetKeys(Keys);for(const auto K:Keys)if(!InRange(K,Focus)||!HasBoth(K))Retire(K,Contact,false);
        for(auto It=Completed.CreateIterator();It;++It)if(!InRange(*It,Focus)||!HasBoth(*It))It.RemoveCurrent();
        if(Work&&(!InRange(Work->Key,Focus)||!HasBoth(Work->Key)))Cancel();
        if(!Work){
            if(Live.Num()>=ResidentCap)return true;
            TArray<FIntPoint> Candidates;Plans.GetKeys(Candidates);
            Candidates.Sort([&](FIntPoint A,FIntPoint B){const auto DA=A-Focus,DB=B-Focus;const int32 XA=FMath::Abs(DA.X)+FMath::Abs(DA.Y),XB=FMath::Abs(DB.X)+FMath::Abs(DB.Y);return XA!=XB?XA<XB:A.X!=B.X?A.X<B.X:A.Y<B.Y;});
            for(const auto K:Candidates){
                if(!InRange(K,Focus)||Completed.Contains(K)||Live.Contains(K)||!HasBoth(K))continue;
                auto* Plan=Plans.Find(K);if(!Plan)continue;
                Work=MakeUnique<FWork>();Work->Key=K;
                // Only parent IDs actually requested by the coherent plan
                // are inspected, at most eight. The full proposal list is
                // never repeatedly scanned per child.
                TSet<uint64> Need;for(const auto& Item:Plan->Children)Need.Add(Item.DriftParent);
                if(Need.Num()>int32(ClusterCap)){Failed=true;Cancel();return false;}
                for(const auto& P:Plan->Parents)if(Need.Contains(P.Id)&&!Work->Approved.Contains(P.Id)){
                    FBox Bounds(ForceInit);
                    if(VerifyParent(P,**Near.Find(K),**Canopy.Find(K),Surface,DirectionalShelter?&Bounds:nullptr)){
                        Work->Approved.Add(P.Id);if(Bounds.IsValid)Work->DirectionalBounds.Add(P.Id,Bounds);
                    }
                }
                break;
            }
            if(!Work)return true;
        }
        auto& W=*Work;const auto* Plan=Plans.Find(W.Key);if(!Plan){Failed=true;Cancel();return false;}
        if(W.Next<Plan->Children.size()){
            for(unsigned N=0;N<SeatsPerSlice&&W.Next<Plan->Children.size();++N){
                const auto& Item=Plan->Children[W.Next++];FTransform Pose;
                if(!W.Approved.Contains(Item.DriftParent)){++W.RejectedParent;continue;}
                if(std::binary_search(Plan->Redirected.begin(),Plan->Redirected.end(),Item.Id)){
                    const auto* B=W.DirectionalBounds.Find(Item.DriftParent);
                    const auto* Form=Verdant::Arbor::Litter::Find(Item.Code);
                    const FVector Centre=Surface.GetComponentTransform().TransformPosition(FVector(Item.X*100.,Item.Y*100.,Item.Z*100.));
                    if(!B||!Form||Centre.ContainsNaN()){++W.RejectedParent;continue;}
                    const double DX=FMath::Max(0.,FMath::Max(B->Min.X-Centre.X,Centre.X-B->Max.X));
                    const double DY=FMath::Max(0.,FMath::Max(B->Min.Y-Centre.Y,Centre.Y-B->Max.Y));
                    // Independent real authored parent extent, plus unchanged
                    // physical support and overlap seat below. Bounding proximity
                    // is not an invented root contact or native collision.
                    if(FMath::Sqrt(DX*DX+DY*DY)+Form->RadiusM*Item.Scale*100.>MaxApronM*100.){++W.RejectedParent;continue;}
                }
                if(!Seat(Item,Surface,Pose)){++W.RejectedSeat;continue;}
                W.Seated.push_back({Item,Pose});
            }
            return true;
        }
        if(!W.Qualified){
            struct FCounts{unsigned Leaf=0,Wood=0;};TMap<uint64,FCounts> Cohorts;
            const auto Wood=[](unsigned C){return C==407||C==408||C==409||C==410;};
            for(const auto& Row:W.Seated){auto& C=Cohorts.FindOrAdd(Row.Item.DriftCluster);if(Wood(Row.Item.Code))++C.Wood;else ++C.Leaf;}
            for(const auto& Entry:Cohorts)if(Entry.Value.Leaf>=4&&Entry.Value.Wood>=1){++W.Clusters;W.Leaves+=Entry.Value.Leaf;W.Wood+=Entry.Value.Wood;}
            for(const auto& Row:W.Seated){const auto& C=Cohorts.FindChecked(Row.Item.DriftCluster);if(C.Leaf>=4&&C.Wood>=1){W.Poses.FindOrAdd(Row.Item.Code).Add(Row.Pose);if(std::binary_search(Plan->Redirected.begin(),Plan->Redirected.end(),Row.Item.Id))++W.DirectionalActual;}}
            W.Poses.GetKeys(W.Codes);W.Codes.Sort();W.Qualified=true;return true;
        }
        if(W.CodeIndex<unsigned(W.Codes.Num())){
            const auto Code=W.Codes[W.CodeIndex++];const auto* Source=Palette.Find(Code);const auto* Poses=W.Poses.Find(Code);
            if(!Source||!Source->Get()||!Poses||Source->Get()->IsCompiling()||!Source->Get()->HasValidRenderData(true)){Failed=true;Cancel();return false;}
            auto* Batch=NewObject<Group>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);Batch->SetupAttachment(&Surface);Island.AddInstanceComponent(Batch);
            Batch->SetMobility(EComponentMobility::Movable);Batch->SetStaticMesh(Source->Get());Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Batch->SetGenerateOverlapEvents(false);Batch->SetCanEverAffectNavigation(false);Batch->SetEvaluateWorldPositionOffset(false);Batch->SetCastShadow(true);
            Batch->SetCullDistances(1200,1800);Batch->SetVisibility(false);Batch->ComponentTags.Add(TEXT("GroundContactLitter"));Batch->ComponentTags.Add(TEXT("StudioGroundLife"));
            Batch->ComponentTags.Add(TEXT("StudioHanamiFloorAssembly"));Batch->ComponentTags.Add(FName(*FString::Printf(TEXT("GroundContactCode%u"),Code)));
            Batch->AddInstances(*Poses,false,false,false);Batch->RegisterComponent();
            bool Valid=Batch->IsRegistered()&&Batch->GetInstanceCount()==Poses->Num()&&!Batch->IsQueryCollisionEnabled()&&!Batch->CanEverAffectNavigation();
            for(int32 I=0;Valid&&I<Poses->Num();++I){FTransform Actual;Valid=Batch->GetInstanceTransform(I,Actual,false)&&Actual.Equals((*Poses)[I],.02);}
            if(!Valid){Destroy(Batch);Failed=true;Cancel();return false;}
            W.Actual+=unsigned(Poses->Num());W.Hidden.Add(Batch);return true;
        }
        if(W.Actual!=W.Leaves+W.Wood||W.Actual>TileCap||W.Clusters>ClusterCap){Failed=true;Cancel();return false;}
        // All native groups exist and were verified before any visibility or
        // contact admission. Existing same owner releases them on retirement.
        for(auto& E:W.Hidden)if(!E.IsValid()||!E->IsRegistered()){Failed=true;Cancel();return false;}
        for(auto& E:W.Hidden)E->SetVisibility(true);
        if(W.Actual){Live.Add(W.Key,MoveTemp(W.Hidden));}
        Completed.Add(W.Key);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_APRON_TILE tile=%d,%d planned=%llu actual=%u clusters=%u leaf=%u wood=%u rejected_parent=%u rejected_seat=%u actual_pose=1 shared_contact_owner=1 no_query=1 release=0"),
            W.Key.X,W.Key.Y,uint64(Plan->Children.size()),W.Actual,W.Clusters,W.Leaves,W.Wood,W.RejectedParent,W.RejectedSeat);
        if(DirectionalShelter)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_S02_APRON tile=%d,%d planned_redirect=%llu actual_redirect=%u original_source_id_retained=1 actual_parent_extent_gate=1 child_seat_and_clearance=1 added_slots=0 no_collision=1 optical=0 release=0"),
            W.Key.X,W.Key.Y,uint64(Plan->Redirected.size()),W.DirectionalActual);
        Work.Reset();return true;
    }
};
}
