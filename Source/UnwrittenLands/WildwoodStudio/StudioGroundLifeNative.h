#pragma once
#include "../Horizon.h"
#include "../CoastField.h"
#include "Engine/World.h"
#include "StudioGroundLife.h"
#include "StudioDuffBedsScope.h"
#include "ForestArtNative.h"
#include "../Verdant/Zephyr/GroundContactUE.h"
#include "../Character/ExplorerMotion.h"
#include "../Spindrift.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/StrongObjectPtr.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Misc/Paths.h"
#if WITH_EDITOR
#include "StaticMeshCompiler.h"
#endif

namespace WildwoodStudio
{
// A standalone transient owner, isolated from old Zephyr canopy and world
// authority, but sharing its actual proven ground response and fracture code.
struct FStudioGroundLife
{
    using Group=UHierarchicalInstancedStaticMeshComponent;
    using TileMap=TMap<FIntPoint,TUniquePtr<ForestArt::FNativeTile>>;
    Verdant::Zephyr::FGroundContact Contact;
    TMap<FIntPoint,TArray<TWeakObjectPtr<Group>>> LitterGroups;
    TMap<unsigned,TStrongObjectPtr<UStaticMesh>> Palette;
    TWeakObjectPtr<UExplorerMotion> Observer;
    TWeakObjectPtr<USpindrift> Dust;
    FVector LastPosition=FVector::ZeroVector;
    double LastTime=-1.,FallSpeed=0.;
    int32 LastSerial=0;
    bool Audit=false,Drifts=false,Duff=false,DuffFoot=false;
    struct FDuffFootTrace {TWeakObjectPtr<Group> Source;int32 Index=INDEX_NONE;uint64 Id=0,Bed=0;unsigned Code=0;FTransform Start,End;double PeakProxyCm=0.;};
    TMap<uint32,TArray<GroundLife::Litter>> DuffFootIds;
    TMap<uint64,FDuffFootTrace> DuffFootTraces;
    void ObserveDuffFootTick(){
        if(!DuffFoot)return;
        TArray<uint64> Complete;
        for(auto& Pair:DuffFootTraces){auto& Trace=Pair.Value;auto* G=Trace.Source.Get();
            if(!G||!G->IsRegistered()){Complete.Add(Pair.Key);continue;}
            const auto* E=Contact.Active.FindByPredicate([&](const auto& Row){return Row.Group.Get()==G&&Row.Index==Trace.Index;});
            if(E){if(auto* Proxy=E->Proxy.Get();Proxy&&Proxy->IsRegistered()&&Proxy->GetStaticMesh()==G->GetStaticMesh()&&Proxy->GetMaterial(0)==G->GetMaterial(0)&&!Proxy->IsQueryCollisionEnabled()){
                    Trace.PeakProxyCm=FMath::Max(Trace.PeakProxyCm,FVector::Dist(Proxy->GetComponentLocation(),Trace.Start.GetLocation()));}
                continue;
            }
            FTransform Actual;const double Moved=FVector::Dist(Trace.End.GetLocation(),Trace.Start.GetLocation());
            const bool Read=G->GetInstanceTransform(Trace.Index,Actual,true)&&Actual.Equals(Trace.End,.02)&&!Actual.GetScale3D().IsNearlyZero();
            const bool Qualified=Read&&Moved>.05&&Trace.PeakProxyCm>.05;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_DUFF_FOOT_SETTLE group=%u index=%d id=%016llx bed=%016llx code=%u actual_original=%d end_delta_cm=%.6f peak_actual_proxy_cm=%.6f qualified=%d"),G->GetUniqueID(),Trace.Index,Trace.Id,Trace.Bed,Trace.Code,int32(Read),Moved,Trace.PeakProxyCm,int32(Qualified));
            if(Qualified)G->ComponentTags.AddUnique(FName(*FString::Printf(TEXT("StudioDuffFootSettled_%d"),Trace.Index)));
            Complete.Add(Pair.Key);
        }
        for(uint64 Id:Complete)DuffFootTraces.Remove(Id);
    }
    void ObserveDuffFootPlant(int32 Before,int32 Serial,const FVector& Sole,double Speed){
        if(!DuffFoot)return;
        for(int32 I=Before;I<Contact.Active.Num();++I){const auto& E=Contact.Active[I];auto* G=E.Group.Get();if(!G||E.Rooted||E.Broken())continue;
            const auto* Rows=DuffFootIds.Find(G->GetUniqueID());if(!Rows||!Rows->IsValidIndex(E.Index))continue;
            const auto& Item=(*Rows)[E.Index];if(DuffFootTraces.Contains(Item.Id))continue;
            auto* Proxy=E.Proxy.Get();FTransform Hidden;const bool SourceHidden=G->GetInstanceTransform(E.Index,Hidden,true)&&Hidden.GetScale3D().IsNearlyZero();
            const double SoleDistance=FVector::Dist2D(Sole,E.Start.GetLocation());
            if(!Item.DuffBedId||!Item.Id||!SourceHidden||!Proxy||!Proxy->IsRegistered()||Proxy->GetStaticMesh()!=G->GetStaticMesh()||Proxy->GetMaterial(0)!=G->GetMaterial(0)||Proxy->IsQueryCollisionEnabled()||SoleDistance>27.0001)continue;
            FDuffFootTrace Trace;Trace.Source=G;Trace.Index=E.Index;Trace.Id=Item.Id;Trace.Bed=Item.DuffBedId;Trace.Code=Item.Code;Trace.Start=E.Start;Trace.End=E.End;
            DuffFootTraces.Add(Item.Id,Trace);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_DUFF_FOOT_MOVE group=%u index=%d id=%016llx bed=%016llx code=%u serial=%d actual_sole=1 sole_cm=%.6f,%.6f,%.6f distance_cm=%.6f speed=%.6f proxy_registered=1 source_hidden=1 exact_mesh_material=1 collision=0"),G->GetUniqueID(),E.Index,Item.Id,Item.DuffBedId,Item.Code,Serial,Sole.X,Sole.Y,Sole.Z,SoleDistance,Speed);
        }
    }
    static constexpr unsigned Codes[]={404,405,407,408,409};

    static void Destroy(UActorComponent* Component){if(Component){if(auto* Owner=Component->GetOwner())Owner->RemoveInstanceComponent(Component);Component->DestroyComponent();}}

    bool Begin(AIsland& Island,UMaterialInterface* Spray,USceneComponent& Surface)
    {
        const TCHAR* Line=FCommandLine::Get();
        Audit=FApp::IsUnattended()&&FParse::Param(Line,TEXT("StudioGroundLifeWitness"))&&FParse::Param(Line,TEXT("WildwoodStudioProject"))&&FParse::Param(Line,TEXT("WaymarkTest"))&&FParse::Param(Line,TEXT("SaveToUserDir"))&&FParse::Param(Line,TEXT("RenderOffscreen"));
        FString UserDir;
        Audit=Audit&&FParse::Value(Line,TEXT("UserDir="),UserDir)&&FPaths::IsSamePath(FPaths::GetPath(UserDir),TEXT("D:/UnwrittenLands/Tests"))&&FPaths::GetCleanFilename(UserDir).StartsWith(TEXT("WayfinderTest-Studio-"));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Drifts=Audit&&FParse::Param(Line,TEXT("StudioLitterDrifts"));
#else
        Drifts=false;
#endif
        Duff=FParse::Param(Line,TEXT("StudioDuffBedsGeometry"));
        if(Duff&&!DuffBedsScope(Line))return false;
        DuffFoot=FParse::Param(Line,TEXT("StudioDuffFootWitness"));
        if(DuffFoot&&(!Audit||!DuffFootScope(Line)))return false;
        TArray<unsigned> Required;
        for(unsigned Code:Codes)Required.Add(Code);
        if(Duff)for(unsigned Code:GroundLife::DuffCodes)Required.Add(Code);
        unsigned OrdinarySources=0;
        for(unsigned Code:Required){
            const auto* Form=Verdant::Arbor::Litter::Find(Code);
            const FString Name=FString::Printf(TEXT("SM_Litter_%s"),UTF8_TO_TCHAR(Form->Name));
            const FString Path=TEXT("/Game/UnwrittenLands/Verdant/Arbor/")+Name+TEXT(".")+Name;
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
#if WITH_EDITOR
            if(Mesh&&Mesh->IsCompiling()){
                TStrongObjectPtr<UStaticMesh> Keep(Mesh);TArray<UStaticMesh*> Pending={Mesh};FStaticMeshCompilingManager::Get().FinishCompilation(Pending);
            }
#endif
            if(!Mesh||Mesh->GetPathName()!=Path||Mesh->IsCompiling()||!Mesh->HasValidRenderData(true)||!Mesh->GetMaterial(0)||!Mesh->GetBoundingBox().IsValid){
                UE_LOG(LogTemp,Warning,TEXT("STUDIO_LIFE_SOURCE unavailable code=%u path=%s"),Code,*Path);
                continue; // no invented substitute and no failure of the scanned forest
            }
            Palette.Add(Code,TStrongObjectPtr<UStaticMesh>(Mesh));
            const bool IsDuff=Code==401||Code==402||Code==403||Code==406||Code==410;
            if(IsDuff){UE_LOG(LogTemp,Display,TEXT("STUDIO_DUFF_SOURCE code=%u path=%s material=%s exact=1"),Code,*Path,*Mesh->GetMaterial(0)->GetPathName());}
            else {++OrdinarySources;if(Audit){UE_LOG(LogTemp,Display,TEXT("STUDIO_LIFE_SOURCE code=%u path=%s material=%s exact=1"),Code,*Path,*Mesh->GetMaterial(0)->GetPathName());}}
        }
        if(Spray){
            auto* Source=NewObject<USpindrift>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);
            Source->SetupAttachment(&Surface);Island.AddInstanceComponent(Source);Source->ConfigureStudioFootOnly();Source->SetMaterial(0,Spray);Source->RegisterComponent();
            if(Source->IsRegistered())Dust=Source;else Destroy(Source);
        }
        if(Audit)UE_LOG(LogTemp,Display,TEXT("STUDIO_LIFE_BEGIN exact_sources=%d dust_owner=%d"),int32(OrdinarySources),int32(Dust.IsValid()));
        return Palette.Num()==Required.Num();
    }

    template<class Sample,class Clear,class DuffClear>
    void BuildTile(AIsland& Island,UPrimitiveComponent& Surface,FIntPoint Key,uint64 Seed,const Sample& Query,const Clear& ClearFootprint,const std::vector<GroundLife::DriftShelter>& Shelters,const DuffClear& ClearDuff)
    {
        if(LitterGroups.Contains(Key))return;
        auto& Registered=LitterGroups.Add(Key);
        auto Items=GroundLife::Plan(Seed,Key.X,Key.Y,Query,ClearFootprint);
        const auto Drift=Drifts?GroundLife::AppendDrifts(Seed,Key.X,Key.Y,Query,ClearFootprint,Shelters,Items):GroundLife::DriftPlan{};
        const auto OrdinaryPlanned=Items.size();
        const unsigned DuffPlanned=Duff?GroundLife::AppendDuffBeds(Seed,Key.X,Key.Y,Query,ClearDuff,Items):0;
        TMap<unsigned,TArray<FTransform>> ByCode;
        TMap<unsigned,TArray<GroundLife::Litter>> ByCodeItems;
        const auto Frame=Surface.GetComponentTransform();
        for(const auto& Item:Items){
            const auto* Source=Palette.Find(Item.Code);if(!Source||!Source->Get())continue;
            const FVector Point(Item.X*100.,Item.Y*100.,Item.Z*100.);
            const FVector World=Frame.TransformPosition(Point);
            FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioLitterSeat),false);
            if(!Surface.LineTraceComponent(Hit,World+FVector(0,0,12),World-FVector(0,0,12),Params)||FMath::Abs(Hit.ImpactPoint.Z-World.Z)>1.5)continue;
            const FVector Aim(FMath::Cos(Item.Yaw),FMath::Sin(Item.Yaw),0);
            const auto Q=FRotationMatrix::MakeFromZX(FVector(Item.NX,Item.NY,Item.NZ),Aim).ToQuat();
            if(Item.DriftParent||Item.DuffBedId)
            {
                const auto* Form=Verdant::Arbor::Litter::Find(Item.Code);bool Supported=Form!=nullptr;
                if(Form)for(unsigned K=0;K<4;++K){
                    const double Angle=double(K)*1.5707963267948966,Radius=Form->RadiusM*Item.Scale*100.;
                    const FVector Corner=Hit.ImpactPoint+Frame.TransformVectorNoScale(Q.RotateVector(FVector(Radius*FMath::Cos(Angle),Radius*FMath::Sin(Angle),0.)));
                    FHitResult Footprint;
                    if(!Surface.LineTraceComponent(Footprint,Corner+FVector(0,0,5.),Corner-FVector(0,0,5.),Params)||
                        FMath::Abs(Footprint.ImpactPoint.Z-Corner.Z)>Form->ReliefM*Item.Scale*100.+.25){Supported=false;break;}
                }
                if(!Supported)continue;
            }
            ByCode.FindOrAdd(Item.Code).Emplace(Q,Frame.InverseTransformPosition(Hit.ImpactPoint),FVector(Item.Scale));
            if(Drifts||Duff)ByCodeItems.FindOrAdd(Item.Code).Add(Item);
        }
        unsigned Total=0,ActualDrift=0,ActualDuff=0;
        for(auto& Pair:ByCode){
            const auto* Entry=Palette.Find(Pair.Key);if(!Entry||!Entry->Get())continue;
            auto* Mesh=Entry->Get();auto* Batch=NewObject<Group>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);
            Batch->SetupAttachment(&Surface);Island.AddInstanceComponent(Batch);Batch->SetMobility(EComponentMobility::Movable);Batch->SetStaticMesh(Mesh);
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);Batch->SetGenerateOverlapEvents(false);Batch->SetCanEverAffectNavigation(false);
            const bool IsDuff=Pair.Key==401||Pair.Key==402||Pair.Key==403||Pair.Key==406||Pair.Key==410;
            Batch->SetEvaluateWorldPositionOffset(false);Batch->SetCastShadow(IsDuff);Batch->SetCullDistances(IsDuff?1200:1800,IsDuff?1800:2200);
            Batch->ComponentTags.Add(TEXT("GroundContactLitter"));Batch->ComponentTags.Add(TEXT("StudioGroundLife"));
            Batch->ComponentTags.Add(FName(*FString::Printf(TEXT("GroundContactCode%u"),Pair.Key)));
            Batch->AddInstances(Pair.Value,false,false,false);Batch->RegisterComponent();
            if(!Batch->IsRegistered()||Batch->GetInstanceCount()!=Pair.Value.Num()){Destroy(Batch);continue;}
            bool Matches=true;for(int32 I=0;I<Pair.Value.Num();++I){FTransform Actual;if(!Batch->GetInstanceTransform(I,Actual,false)||!Actual.Equals(Pair.Value[I],.02)){Matches=false;break;}}
            if(!Matches){Destroy(Batch);continue;}
            Registered.Add(Batch);
            if(IsDuff){
                ActualDuff+=unsigned(Pair.Value.Num());
                const auto* Proof=ByCodeItems.Find(Pair.Key);
                if(DuffFoot&&Proof&&Proof->Num()==Pair.Value.Num()){
                    DuffFootIds.Add(Batch->GetUniqueID(),*Proof);Batch->ComponentTags.Add(TEXT("StudioDuffFootEligible"));
                    for(int32 I=0;I<Proof->Num();++I){const auto& D=(*Proof)[I];
                        UE_LOG(LogTemp,Display,TEXT("STUDIO_DUFF_FOOT_REGISTER group=%u index=%d id=%016llx bed=%016llx code=%u exact_ordered_pose=1"),Batch->GetUniqueID(),I,D.Id,D.DuffBedId,D.Code);}
                }
                if(Proof)for(const auto& Item:*Proof){
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_DUFF_INSTANCE tile=%d,%d id=%016llx bed=%016llx code=%u x_m=%.6f y_m=%.6f scale=%.6f actual_pose=1 native_support=1 nonblocking=1 loose_owner=1"),Key.X,Key.Y,static_cast<unsigned long long>(Item.Id),static_cast<unsigned long long>(Item.DuffBedId),Item.Code,Item.X,Item.Y,Item.Scale);
                }
                continue;
            }
            Total+=unsigned(Pair.Value.Num());
            if(Drifts){
                const auto* ProofItems=ByCodeItems.Find(Pair.Key);
                if(ProofItems&&ProofItems->Num()==Pair.Value.Num())for(int32 I=0;I<ProofItems->Num();++I){
                    const auto& Item=(*ProofItems)[I];if(!Item.DriftParent)continue;
                    ++ActualDrift;
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_LITTER_DRIFT_INSTANCE tile=%d,%d id=%016llx parent=%016llx cluster=%016llx niche=%u code=%u source=%s x_m=%.6f y_m=%.6f scale=%.6f actual_pose=1 native_terrain_support=1 nonblocking=1 loose_owner=1"),
                        Key.X,Key.Y,static_cast<unsigned long long>(Item.Id),static_cast<unsigned long long>(Item.DriftParent),static_cast<unsigned long long>(Item.DriftCluster),Item.DriftKind,Item.Code,*Mesh->GetPathName(),Item.X,Item.Y,Item.Scale);
                }
            }
            if(Audit)UE_LOG(LogTemp,Display,TEXT("STUDIO_LIFE_LITTER tile=%d,%d code=%u count=%d source=%s actual_pose=1"),Key.X,Key.Y,Pair.Key,Pair.Value.Num(),*Mesh->GetPathName());
        }
        if(Drifts)UE_LOG(LogTemp,Display,TEXT("STUDIO_LITTER_DRIFT_TILE tile=%d,%d requested=%u planned=%u rejected=%u actual=%u original_planned=%llu actual_total=%u cap=96"),Key.X,Key.Y,Drift.Requested,Drift.Accepted,Drift.Rejected,ActualDrift,uint64(OrdinaryPlanned-Drift.Accepted),Total);
        if(Audit)UE_LOG(LogTemp,Display,TEXT("STUDIO_LIFE_TILE tile=%d,%d count=%u planned=%llu"),Key.X,Key.Y,Total,uint64(OrdinaryPlanned));
        if(Duff){UE_LOG(LogTemp,Display,TEXT("STUDIO_DUFF_TILE tile=%d,%d planned=%u actual=%u cap=%u"),Key.X,Key.Y,DuffPlanned,ActualDuff,GroundLife::DuffTileCap);}
    }

    static void RootedGroups(const ForestArt::FNativeTile& Tile,TArray<Group*>& Out)
    {
        for(const auto& Component:Tile.Components)if(auto* G=Cast<Group>(Component.Get());G&&G->ComponentHasTag(TEXT("GroundContactRooted")))Out.Add(G);
    }
    void ReleaseArt(const ForestArt::FNativeTile& Art)
    {TArray<Group*> Groups;RootedGroups(Art,Groups);Contact.ReleaseGroups(Groups);}
    void RetireTile(FIntPoint Key,const ForestArt::FNativeTile& Art)
    {
        TArray<Group*> Groups;RootedGroups(Art,Groups);
        if(auto* Owned=LitterGroups.Find(Key))for(auto& Entry:*Owned)if(auto* G=Entry.Get())Groups.Add(G);
        Contact.ReleaseGroups(Groups);
        if(DuffFoot)for(auto* G:Groups)if(G)DuffFootIds.Remove(G->GetUniqueID());
        if(auto* Owned=LitterGroups.Find(Key))for(auto& Entry:*Owned)if(auto* G=Entry.Get())Destroy(G);
        LitterGroups.Remove(Key);
    }
    void End()
    {
        Contact.Release();
        for(auto& Pair:LitterGroups)for(auto& Entry:Pair.Value)if(auto* G=Entry.Get())Destroy(G);
        LitterGroups.Reset();DuffFootIds.Reset();DuffFootTraces.Reset();Palette.Reset();if(auto* P=Dust.Get())Destroy(P);Dust.Reset();Observer.Reset();
        if(Audit)UE_LOG(LogTemp,Display,TEXT("STUDIO_LIFE_END active=%d resting=%d tiles=%d dust_owner=%d"),Contact.Active.Num(),Contact.Resting.Num(),LitterGroups.Num(),int32(Dust.IsValid()));
    }

    template<class Sample>
    void Tick(AIsland& Island,UPrimitiveComponent& Surface,const TileMap& Near,ACharacter& Walker,const Sample& Query,float Delta,double Now,double Wet,double Rain,const TArray<Group*>* TrialGroups=nullptr,const TileMap* Structural=nullptr)
    {
        Contact.Tick(Delta,Walker.GetActorLocation());
        ObserveDuffFootTick();
        UExplorerMotion* Motion=Walker.FindComponentByClass<UExplorerMotion>();
        auto* Movement=Walker.GetCharacterMovement();
        if(!Motion||!Movement||!Walker.IsLocallyControlled()||Island.GetNetMode()!=NM_Standalone)return;
        const FVector P=Walker.GetActorLocation();
        const double Speed=Walker.GetVelocity().Size2D(),PreviousFall=FallSpeed;
        FallSpeed=Movement->IsMovingOnGround()?0.:FMath::Max(0.,-Walker.GetVelocity().Z);
        const bool Continuous=Observer.Get()==Motion&&LastTime>=0.&&Now-LastTime>0.&&Now-LastTime<.25&&FVector::DistSquared(P,LastPosition)<FMath::Square(150.);
        const bool NewPlant=Continuous&&Motion->Contacts>LastSerial;
        Observer=Motion;LastSerial=Motion->Contacts;LastPosition=P;LastTime=Now;
        if(!NewPlant||!Movement->IsMovingOnGround()||Movement->CurrentFloor.HitResult.GetComponent()!=&Surface||Walker.GetAttachParentActor()!=nullptr)return;
        if(Motion->LastSupport.ContainsNaN()||FVector::DistSquared2D(Motion->LastSupport,P)>FMath::Square(85.))return;
        const FVector Heading=Walker.GetVelocity().GetSafeNormal2D().IsNearlyZero()?Walker.GetActorForwardVector().GetSafeNormal2D():Walker.GetVelocity().GetSafeNormal2D();
        const FVector Sole=Motion->LastSupport-Heading*7.;
        FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(StudioLifeSupport),false,&Walker);
        if(!Surface.LineTraceComponent(Hit,Sole+FVector(0,0,22),Sole-FVector(0,0,22),Params)||Hit.ImpactNormal.Z<.4)return;
        const FVector Local=Surface.GetComponentTransform().InverseTransformPosition(Hit.ImpactPoint);
        const auto Site=Query(Local.X*.01,Local.Y*.01);
        if(!Site.Valid||Site.Wet||Site.Channel||Site.WaterDepthM>.001)return;
        const FIntPoint Focus(FMath::FloorToInt(Local.X/1600.),FMath::FloorToInt(Local.Y/1600.));
        TArray<Group*> Groups;
        for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X){
            const FIntPoint Key=Focus+FIntPoint(X,Y);
            if(const auto* Art=Near.Find(Key);Art&&Art->IsValid())RootedGroups(**Art,Groups);
            if(Structural)if(const auto* Art=Structural->Find(Key);Art&&Art->IsValid())RootedGroups(**Art,Groups);
            if(const auto* Loose=LitterGroups.Find(Key))for(const auto& E:*Loose)if(auto* G=E.Get())Groups.Add(G);
        }
        if(TrialGroups)Groups.Append(*TrialGroups);
        const int32 Before=Contact.Active.Num();
        const double RootDamp=FMath::Max(Wet,Site.Moisture*.35);
        Rain=Island.RainAt(Hit.ImpactPoint,Now);
        const double LooseDamp=GroundLife::LitterDamp(Site.Moisture,Wet,Rain);
        const unsigned Snaps=Contact.Plant(Island,Hit.ImpactPoint,Heading,Speed,PreviousFall,RootDamp,Rain,0.,Now,&Groups,Audit,LooseDamp);
        ObserveDuffFootPlant(Before,Motion->Contacts,Hit.ImpactPoint,Speed);
        bool SnapSound=false;
        if(Snaps&&Island.WoodlandSteps.IsValidIndex(3)&&Island.WoodlandSteps[3]&&Island.GetWorld()->AllowAudioPlayback()&&Island.Ambience>0.f){
            UGameplayStatics::PlaySoundAtLocation(&Island,Island.WoodlandSteps[3],Hit.ImpactPoint,Island.Ambience*.45f,.95f);
            SnapSound=true;
        }
        int32 DustCount=0;
        if(auto* Spray=Dust.Get())DustCount=Spray->StudioDust(Hit.ImpactPoint,Heading,GroundLife::Dust(Speed,PreviousFall,Site.Moisture,Wet,Rain,0.,Site.Exposure));
        if(Audit)UE_LOG(LogTemp,Display,TEXT("STUDIO_LIFE_SOLE serial=%d side=%d physical=1 speed=%.3f landing=%.3f wet=%.3f rain=%.3f groups=%d moved=%d snaps=%u snap_sound=%d dust=%d active=%d rooted_wet=%.3f soil_moisture=%.3f weather_wet=%.3f"),Motion->Contacts,int32(Motion->LastPlantLeft),Speed,PreviousFall,LooseDamp,Rain,Groups.Num(),Contact.Active.Num()-Before,Snaps,int32(SnapSound),DustCount,Contact.Active.Num(),RootDamp,Site.Moisture,Wet);
    }
};
}
