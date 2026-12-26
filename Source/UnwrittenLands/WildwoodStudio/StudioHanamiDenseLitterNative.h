#pragma once
#include "HanamiDenseLitter.h"
#include "StudioHanamiPreview02Native.h"
#include "ForestArtNative.h"
#include "Async/Async.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "../Verdant/Zephyr/GroundContactUE.h"

namespace WildwoodStudio::DenseLitter {
struct FOwner {
    using Group=UHierarchicalInstancedStaticMeshComponent;
    using TileMap=TMap<FIntPoint,TUniquePtr<ForestArt::FNativeTile>>;
    using PaletteMap=TMap<unsigned,TStrongObjectPtr<UStaticMesh>>;
    using LitterMap=TMap<FIntPoint,TArray<TWeakObjectPtr<Group>>>;
    struct FResident{TArray<TWeakObjectPtr<Group>> Groups;unsigned Count=0,Triangles=0;double Area=0.;uint64 Digest=0;std::vector<Disc> Blocked;};
    struct FBatch{TArray<FTransform> Poses;TArray<uint64> IDs;unsigned Triangles=0;double Area=0.;};
    enum class ESeatFailure:unsigned {Form,Owner,CenterMiss,CenterOwner,CenterHeight,CenterNormal,RimMiss,RimOwner,RimNormal,RimResidual,Count};
    struct FSeatDiagnostics {
        unsigned Reasons[unsigned(ESeatFailure::Count)]={}; unsigned DirectBlocking=0,DirectHits=0;
        bool Reject(ESeatFailure reason){++Reasons[unsigned(reason)];return false;}
        void Hit(const FHitResult& hit){++DirectHits;DirectBlocking+=unsigned(hit.bBlockingHit);}
    };
    struct FWork{Plan Source;unsigned Seat=0,Rejected=0;TMap<unsigned,FBatch> Batches;FResident Native;FSeatDiagnostics Diagnostics;};
    TMap<FIntPoint,FResident> Tiles;
    TMap<Group*,TArray<uint64>> GroupIds;
    TMap<uint64,FTransform> Settled; // actual local settled poses, bounded research session
    std::vector<Disc> PendingBlocked;TFuture<Plan> Pending;TUniquePtr<FWork> Work;FIntPoint PendingKey=FIntPoint::ZeroValue;
    bool Active=false,Witness=false,Failed=false,Complete=false;
    unsigned ActualBuilds=0,Retired=0,Discarded=0,SettledOverflow=0;
    static constexpr unsigned SeatPerSlice=12,SettledCap=1024;
    ~FOwner(){FinishPlan();}
    void FinishPlan(){if(Pending.IsValid()){Pending.Wait();Pending.Reset();}}
    bool Begin(const PaletteMap& palette){
        FString arm;if(HanamiPreview02Scope())arm=HanamiPreview02Has(HanamiPreview02::DenseDryLitter)?TEXT("candidate"):TEXT("control");
        else if(!FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiDenseLitter="),arm))return !FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiDenseLitter"));
        Witness=true;Complete=arm==TEXT("control");Active=arm==TEXT("candidate");if(!Active)return Complete;
        for(const auto& source:Sources){
            const auto* ptr=palette.Find(source.Code);auto* mesh=ptr?ptr->Get():nullptr;const auto* form=Verdant::Arbor::Litter::Find(source.Code);
            if(!mesh||!form||mesh->GetNumLODs()!=4||unsigned(mesh->GetNumTriangles(0))!=source.Triangles||!mesh->GetMaterial(0)||!mesh->GetBoundingBox().IsValid)return false;
            const auto bounds=mesh->GetBoundingBox();
            if(bounds.Min.Z < -form->DepthM*100.-.1||bounds.Max.Z>form->HeightM*100.+.1||bounds.GetSize().X>form->RadiusM*200.+.1||bounds.GetSize().Y>form->RadiusM*200.+.1)return false;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DENSE_LITTER_SOURCE code=%u source=%s triangles=%u lods=%d source_projected_m2=%.6f actual_exact=1 cherry_claim=0"),source.Code,*mesh->GetPathName(),source.Triangles,mesh->GetNumLODs(),source.ProjectedM2);
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DENSE_LITTER admitted=1 actual_source_forms=%d tile_m=4 resident_cap=%u tile_cap=%u full_source_triangle_cap=%u seat_slice=%u shared_contact_owner=1 actual_mature_root_adjacency=1 release=0"),int32(UE_ARRAY_COUNT(Sources)),ResidentCap,TileCap,TriangleCap,SeatPerSlice);
        return true;
    }
    static FIntPoint NativeKey(Key k){return FIntPoint(k.X,k.Y);}
    static FIntPoint Parent(FIntPoint k){return FIntPoint(FMath::FloorToInt(double(k.X)/4.),FMath::FloorToInt(double(k.Y)/4.));}
    static bool Outside(FIntPoint a,FIntPoint b){return FMath::Abs(a.X-b.X)>2||FMath::Abs(a.Y-b.Y)>2;}
    static bool Snapshot(FIntPoint key,UPrimitiveComponent& surface,const TileMap& near,const TileMap& canopy,const LitterMap& ordinary,std::vector<Disc>& out){
        const auto parent=Parent(key);const auto frame=surface.GetComponentTransform();
        const double left=double(key.X)*TileMetres,bottom=double(key.Y)*TileMetres;
        const auto add=[&](FVector world,double radius,bool root=false){
            const auto local=frame.InverseTransformPosition(world)*.01;
            const double halo=root?8.:.70;
            if(!local.ContainsNaN()&&std::isfinite(radius)&&radius>=0.&&local.X>=left-radius-halo&&local.X<=left+TileMetres+radius+halo&&local.Y>=bottom-radius-halo&&local.Y<=bottom+TileMetres+radius+halo)out.push_back({local.X,local.Y,radius,root});
        };
        for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){
            const FIntPoint k=parent+FIntPoint(dx,dy);
            const auto* N=near.Find(k);const auto* C=canopy.Find(k);const auto* O=ordinary.Find(k);
            if(!N||!N->IsValid()||!C||!C->IsValid()||!O||unsigned((*N)->SeatedItems.Num())!=(*N)->Instances||unsigned((*C)->SeatedItems.Num())!=(*C)->Instances)return false; // actual complete canonical parent halo
            for(const auto* tile:{N->Get(),C->Get()})for(const auto& seat:tile->SeatedItems){
                if(!seat.Component.IsValid()||!seat.Component->IsRegistered())return false;
                if(const auto* collider=seat.PhysicalCollider.Get()){
                    if(collider->IsRegistered()&&collider->IsQueryCollisionEnabled()){
                        const auto box=collider->Bounds;const double radius=.01*FMath::Max(box.BoxExtent.X,box.BoxExtent.Y);
                        add(box.Origin,radius,ForestArt::Mature(seat.Kind));
                    }
                }
            }
            for(const auto& weak:*O){
                auto* g=weak.Get();if(!g||!g->IsRegistered())return false;
                unsigned code=0;for(const auto tag:g->ComponentTags){const FString name=tag.ToString();if(name.StartsWith(TEXT("GroundContactCode")))code=FCString::Atoi(*name.RightChop(17));}
                const auto* form=Verdant::Arbor::Litter::Find(code);if(!form)return false;
                for(int32 index=0;index<g->GetInstanceCount();++index){FTransform pos;if(!g->GetInstanceTransform(index,pos,true))return false;
                    if(!pos.GetScale3D().IsNearlyZero())add(pos.GetLocation(),form->RadiusM*pos.GetScale3D().GetAbsMax());
                }
            }
        }
        return true;
    }
    static bool TracePose(UPrimitiveComponent& surface,const Item& item,FTransform& result,FSeatDiagnostics* diag=nullptr){
        const auto reject=[diag](ESeatFailure reason){return diag?diag->Reject(reason):false;};
        const auto& q=item.L;const auto* form=Verdant::Arbor::Litter::Find(q.Code);if(!form)return reject(ESeatFailure::Form);
        // UE direct component rays are overlap-all geometry queries, not channel-blocking traces.
        // Require the exact registered physical surface to actually block the pawn independently.
        if(!surface.IsRegistered()||!surface.IsQueryCollisionEnabled()||surface.GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block)
            return reject(ESeatFailure::Owner);
        const auto frame=surface.GetComponentTransform();const FVector local(q.X*100.,q.Y*100.,q.Z*100.);
        const FVector world=frame.TransformPosition(local);
        const auto& params=FCollisionQueryParams::DefaultQueryParam; // installed UE5.9 complex face query
        FHitResult center;if(!surface.LineTraceComponent(center,world+FVector(0,0,12),world-FVector(0,0,12),params))return reject(ESeatFailure::CenterMiss);
        if(diag)diag->Hit(center);
        if(center.GetComponent()!=&surface)return reject(ESeatFailure::CenterOwner);
        if(FMath::Abs(center.ImpactPoint.Z-world.Z)>1.5)return reject(ESeatFailure::CenterHeight);
        if(center.ImpactNormal.Z<.90)return reject(ESeatFailure::CenterNormal);
        const auto rotation=FRotationMatrix::MakeFromZX(FVector(q.NX,q.NY,q.NZ),FVector(FMath::Cos(q.Yaw),FMath::Sin(q.Yaw),0)).ToQuat();
        const double radius=form->RadiusM*q.Scale*100.;
        for(unsigned k=0;k<8;++k){
            const double a=double(k)*.7853981633974483;
            const FVector probe=center.ImpactPoint+frame.TransformVectorNoScale(rotation.RotateVector(FVector(radius*FMath::Cos(a),radius*FMath::Sin(a),0)));
            FHitResult hit;if(!surface.LineTraceComponent(hit,probe+FVector(0,0,5),probe-FVector(0,0,5),params))return reject(ESeatFailure::RimMiss);
            if(diag)diag->Hit(hit);
            if(hit.GetComponent()!=&surface)return reject(ESeatFailure::RimOwner);
            if(hit.ImpactNormal.Z<.90)return reject(ESeatFailure::RimNormal);
            if(FMath::Abs(hit.ImpactPoint.Z-probe.Z)>(form->ReliefM*q.Scale+.002)*100.)return reject(ESeatFailure::RimResidual);
        }
        result=FTransform(rotation,frame.InverseTransformPosition(center.ImpactPoint),FVector(q.Scale));return true;
    }
    void Drop(AActor& actor,FResident& tile,Verdant::Zephyr::FGroundContact& contact){
        TArray<Group*> groups;for(auto& weak:tile.Groups)if(auto* group=weak.Get())groups.Add(group);
        contact.ReleaseGroups(groups);for(auto* group:groups){GroupIds.Remove(group);actor.RemoveInstanceComponent(group);group->DestroyComponent();}
    }
    bool RegisterBatch(AActor& actor,UPrimitiveComponent& surface,const PaletteMap& palette,unsigned bucket,FBatch& batch,FResident& resident){
        const unsigned code=bucket/2;const bool base=bucket%2!=0;
        const auto* source=palette.Find(code);if(!source||!source->Get()||batch.Poses.Num()!=batch.IDs.Num()||batch.Poses.IsEmpty())return false;
        auto* g=NewObject<Group>(&actor,NAME_None,RF_Transient|RF_DuplicateTransient);if(!g)return false;
        actor.AddInstanceComponent(g);g->SetupAttachment(&surface);g->SetMobility(EComponentMobility::Movable);
        g->SetStaticMesh(source->Get());g->SetCollisionEnabled(ECollisionEnabled::NoCollision);g->SetGenerateOverlapEvents(false);g->SetCanEverAffectNavigation(false);
        g->SetEvaluateWorldPositionOffset(false);g->SetCastShadow(true);g->SetCullDistances(base?1000:550,base?1450:850);g->SetVisibility(false);
        g->ComponentTags.Add(TEXT("GroundContactLitter"));g->ComponentTags.Add(TEXT("GroundContactDenseLitter"));
        g->ComponentTags.Add(FName(*FString::Printf(TEXT("GroundContactCode%u"),code)));
        g->AddInstances(batch.Poses,false,false,false);g->RegisterComponent();
        bool ok=g->IsRegistered()&&g->GetStaticMesh()==source->Get()&&g->GetMaterial(0)==source->Get()->GetMaterial(0)&&g->GetInstanceCount()==batch.Poses.Num()&&g->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&!g->CanEverAffectNavigation();
        for(int32 i=0;i<batch.Poses.Num()&&ok;++i){FTransform native;ok=g->GetInstanceTransform(i,native,false)&&native.Equals(batch.Poses[i],.02);}
        if(!ok){actor.RemoveInstanceComponent(g);g->DestroyComponent();return false;}
        resident.Groups.Add(g);resident.Count+=unsigned(batch.Poses.Num());resident.Triangles+=batch.Triangles;resident.Area+=batch.Area;
        for(uint64 id:batch.IDs)resident.Digest^=Mix64(id);GroupIds.Add(g,MoveTemp(batch.IDs));return true;
    }
    template<class Sample> bool Advance(AActor& actor,UPrimitiveComponent& surface,double x,double y,uint64 seed,const Sample& sample,const PaletteMap& palette,const TileMap& near,const TileMap& canopy,const LitterMap& ordinary,Verdant::Zephyr::FGroundContact& contact){
        if(!Active)return true;if(Failed)return false;Complete=false;
        const FIntPoint center=NativeKey(At(x,y));
        if(Work&&Outside(PendingKey,center)){Drop(actor,Work->Native,contact);Work.Reset();++Discarded;}
        if(Pending.IsValid()){
            if(!Pending.IsReady())return true;auto plan=Pending.Consume();
            if(NativeKey(plan.Tile)!=PendingKey||plan.Items.size()>TileCap||plan.Triangles>TriangleCap){Failed=true;return false;}
            if(Outside(PendingKey,center)){++Discarded;return true;}
            Work=MakeUnique<FWork>();Work->Source=MoveTemp(plan);Work->Native.Blocked=MoveTemp(PendingBlocked);
        }
        if(Work){
            auto& w=*Work;
            // Retain existing near stock; make room only for a new finished
            // tile, and retire at most one obsolete world tile per slice.
            if(Tiles.Num()>=int32(ResidentCap)){
                TOptional<FIntPoint> stale;
                for(const auto& t:Tiles)if(Outside(t.Key,center)&&(!stale.IsSet()||t.Key.X<stale.GetValue().X||(t.Key.X==stale.GetValue().X&&t.Key.Y<stale.GetValue().Y)))stale=t.Key;
                if(!stale.IsSet()){Failed=true;return false;}
                auto* old=Tiles.Find(stale.GetValue());if(!old){Failed=true;return false;}
                Drop(actor,*old,contact);Tiles.Remove(stale.GetValue());++Retired;return true;
            }
            if(w.Seat<w.Source.Items.size()){
                const unsigned stop=std::min<unsigned>(unsigned(w.Source.Items.size()),w.Seat+SeatPerSlice);
                for(;w.Seat<stop;++w.Seat){const auto& item=w.Source.Items[w.Seat];FTransform pos;
                    if(!TracePose(surface,item,pos,&w.Diagnostics)){++w.Rejected;continue;}
                    if(const auto* settled=Settled.Find(item.L.Id)){
                        const auto v=settled->GetLocation()*.01;const auto h=sample(v.X,v.Y);
                        if(GroundLife::DriftHabitat(h)&&Clear(v.X,v.Y,Verdant::Arbor::Litter::Find(item.L.Code)->RadiusM*item.L.Scale,w.Native.Blocked)){
                            Item moved=item;moved.L.X=v.X;moved.L.Y=v.Y;moved.L.Z=h.HeightM;moved.L.NX=h.NormalX;moved.L.NY=h.NormalY;moved.L.NZ=h.NormalZ;
                            const auto forward=settled->GetRotation().GetForwardVector();moved.L.Yaw=FMath::Atan2(forward.Y,forward.X);
                            FTransform confirmed;if(TracePose(surface,moved,confirmed)&&confirmed.Equals(*settled,.05))pos=*settled;
                        }
                    }
                    auto& batch=w.Batches.FindOrAdd(item.L.Code*2+unsigned(item.Base));
                    batch.Poses.Add(pos);batch.IDs.Add(item.L.Id);batch.Triangles+=item.Triangles;batch.Area+=item.ProjectedM2;
                }
                return true;
            }
            if(!w.Batches.IsEmpty()){
                unsigned selected=MAX_uint32;for(const auto& q:w.Batches)selected=FMath::Min(selected,q.Key);
                auto* batch=w.Batches.Find(selected);if(!batch||!RegisterBatch(actor,surface,palette,selected,*batch,w.Native)){Failed=true;return false;}
                w.Batches.Remove(selected);return true;
            }
            for(auto& ptr:w.Native.Groups)if(auto* group=ptr.Get())group->SetVisibility(true);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DENSE_LITTER_TILE tile=%d,%d eligible_cells=%u requested=%u planned=%d rejected=%u actual=%u source_projected_m2=%.6f full_source_triangles=%u ids=%016llx actual_seats=1 nonblocking=1 release=0"),PendingKey.X,PendingKey.Y,w.Source.EligibleCells,w.Source.Requested,int32(w.Source.Items.size()),w.Rejected,w.Native.Count,w.Native.Area,w.Native.Triangles,w.Native.Digest);
            const auto& reason=w.Diagnostics.Reasons;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DENSE_LITTER_SEAT_DIAGNOSTIC tile=%d,%d planned=%d rejected=%u form=%u owner=%u center_miss=%u center_owner=%u center_height=%u center_normal=%u rim_miss=%u rim_owner=%u rim_normal=%u rim_residual=%u direct_hits=%u direct_blocking=%u complex_query=%d pawn_block=%d"),PendingKey.X,PendingKey.Y,int32(w.Source.Items.size()),w.Rejected,reason[0],reason[1],reason[2],reason[3],reason[4],reason[5],reason[6],reason[7],reason[8],reason[9],w.Diagnostics.DirectHits,w.Diagnostics.DirectBlocking,int32(FCollisionQueryParams::DefaultQueryParam.bTraceComplex),int32(surface.IsQueryCollisionEnabled()&&surface.GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block));
            Tiles.Add(PendingKey,MoveTemp(w.Native));Work.Reset();++ActualBuilds;return true;
        }
        for(int ring=0;ring<=2;++ring)for(int dy=-ring;dy<=ring;++dy)for(int dx=-ring;dx<=ring;++dx){
            if(FMath::Max(FMath::Abs(dx),FMath::Abs(dy))!=ring)continue;
            const FIntPoint k=center+FIntPoint(dx,dy);if(Tiles.Contains(k))continue;
            std::vector<Disc> blocked;if(!Snapshot(k,surface,near,canopy,ordinary,blocked))return true;
            PendingKey=k;PendingBlocked=blocked;const Key tile{k.X,k.Y};
            Pending=Async(EAsyncExecution::ThreadPool,[seed,tile,sample,blocked=MoveTemp(blocked)](){return Build(seed,tile,sample,blocked);});return true;
        }
        Complete=Tiles.Num()==int32(ResidentCap);return true;
    }
    void AddContactGroups(FVector local_cm,TArray<Group*>& out)const{
        if(!Active)return;const FIntPoint focus=NativeKey(At(local_cm.X*.01,local_cm.Y*.01));
        for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x)if(const auto* tile=Tiles.Find(focus+FIntPoint(x,y)))for(const auto& weak:tile->Groups)if(auto* g=weak.Get())out.Add(g);
    }
    template<class Sample> bool ContactSeat(UPrimitiveComponent& surface,const Sample& sample,Group* group,int32 index,const FVector& target,FTransform& end)const{
        const auto* ids=GroupIds.Find(group);if(!ids||!ids->IsValidIndex(index))return false;
        unsigned code=0;for(const auto tag:group->ComponentTags){const FString name=tag.ToString();if(name.StartsWith(TEXT("GroundContactCode")))code=FCString::Atoi(*name.RightChop(17));}
        const auto* form=Verdant::Arbor::Litter::Find(code);if(!form)return false;
        const auto frame=surface.GetComponentTransform();const FVector local=frame.InverseTransformPosition(target)*.01;
        const auto h=sample(local.X,local.Y);if(!GroundLife::DriftHabitat(h)||h.Slope>form->MaxGrade)return false;
        const auto* tile=Tiles.Find(NativeKey(At(local.X,local.Y)));if(!tile)return false;
        const double scale=end.GetScale3D().X;if(!Clear(local.X,local.Y,form->RadiusM*scale,tile->Blocked))return false;
        const FVector aim=frame.InverseTransformVectorNoScale(end.GetRotation().GetForwardVector());const double yaw=FMath::Atan2(aim.Y,aim.X);
        Item moved;moved.L={(*ids)[index],code,local.X,local.Y,h.HeightM,h.NormalX,h.NormalY,h.NormalZ,yaw,scale};
        FTransform pose;if(!TracePose(surface,moved,pose))return false;
        end=pose*frame;return true;
    }
    void RememberSettled(Group* group,int32 index){
        const auto* ids=GroupIds.Find(group);if(!ids||!ids->IsValidIndex(index))return;FTransform local;
        if(!group->GetInstanceTransform(index,local,false)||local.GetScale3D().IsNearlyZero())return;
        if(Settled.Contains((*ids)[index])||Settled.Num()<int32(SettledCap))Settled.Add((*ids)[index],local);else ++SettledOverflow;
    }
    bool Ready(const TCHAR* stage,bool log)const{
        if(!Witness)return true;unsigned count=0,tris=0;double area=0;for(const auto& t:Tiles){count+=t.Value.Count;tris+=t.Value.Triangles;area+=t.Value.Area;}
        if(log)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_DENSE_LITTER_READY stage=%s candidate=%d complete=%d tiles=%d actual=%u source_projected_m2=%.6f full_source_triangles=%u builds=%u retired=%u discarded=%u settled_ids=%d settled_capacity_reject=%u release=0"),stage,int32(Active),int32(Complete),Tiles.Num(),count,area,tris,ActualBuilds,Retired,Discarded,Settled.Num(),SettledOverflow);
        return !Failed&&Complete;
    }
    void End(AActor& actor,Verdant::Zephyr::FGroundContact& contact){
        FinishPlan();if(Work){Drop(actor,Work->Native,contact);Work.Reset();}
        for(auto& t:Tiles)Drop(actor,t.Value,contact);Tiles.Reset();GroupIds.Reset();Settled.Reset();Active=Witness=Complete=false;
    }
};
}
