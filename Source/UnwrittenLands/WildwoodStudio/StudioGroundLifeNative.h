#pragma once
#include "../Horizon.h"
#include "../CoastField.h"
#include "Engine/World.h"
#include "StudioGroundLife.h"
#include "StudioHanamiFloorAssembliesNative.h"
#include "StudioHanamiDenseLitterNative.h"
#include "StudioHanamiPetalGroundNative.h"
#include "StudioDuffBedsScope.h"
#include "StudioHanamiSpringFloorScope.h"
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
    DenseLitter::FOwner Dense;
    GroundLife::Assemblies::FNativeOwner Aprons;
    bool NextApronTurn=true;
    Verdant::Zephyr::HanamiGround::FInitialGroundOwner HanamiPetals;
    TMap<FIntPoint,TArray<TWeakObjectPtr<Group>>> LitterGroups;
    TMap<unsigned,TStrongObjectPtr<UStaticMesh>> Palette;
    TWeakObjectPtr<UExplorerMotion> Observer;
    TWeakObjectPtr<USpindrift> Dust;
    FVector LastPosition=FVector::ZeroVector;
    double LastTime=-1.,FallSpeed=0.;
    int32 LastSerial=0;
    bool Audit=false,Drifts=false,Duff=false,HanamiDuff=false;
    bool NextDenseTurn=true;
    unsigned SharedPeak=0,ApronPeak=0;
    static constexpr unsigned Codes[]={404,405,407,408,409};

    static void Destroy(UActorComponent* Component){if(Component){if(auto* Owner=Component->GetOwner())Owner->RemoveInstanceComponent(Component);Component->DestroyComponent();}}

    bool Begin(AIsland& Island,UMaterialInterface* Spray,USceneComponent& Surface)
    {
        if(!HanamiPetals.Begin())return false;
        if(HanamiPetals.Active){
            Contact.PetalCanMove=[this](Group* G,int32 Index){return HanamiPetals.CanDisturb(G,Index);};
            Contact.PetalSettled=[this](Group* G,int32 Index){HanamiPetals.RememberSettled(G,Index);};
        }
        const TCHAR* Line=FCommandLine::Get();
        Audit=FApp::IsUnattended()&&FParse::Param(Line,TEXT("StudioGroundLifeWitness"))&&FParse::Param(Line,TEXT("WildwoodStudioProject"))&&FParse::Param(Line,TEXT("WaymarkTest"))&&FParse::Param(Line,TEXT("SaveToUserDir"))&&FParse::Param(Line,TEXT("RenderOffscreen"));
        FString UserDir;
        Audit=Audit&&FParse::Value(Line,TEXT("UserDir="),UserDir)&&FPaths::IsSamePath(FPaths::GetPath(UserDir),TEXT("D:/UnwrittenLands/Tests"))&&FPaths::GetCleanFilename(UserDir).StartsWith(TEXT("WayfinderTest-Studio-"));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Drifts=Audit&&FParse::Param(Line,TEXT("StudioLitterDrifts"));
#else
        Drifts=false;
#endif
        // Explicit future separately admitted study. Central profile allowlist
        // is still required before this raw switch can reach the live owner.
        const bool ContactStudyRequested=FParse::Param(Line,TEXT("StudioHanamiGroundContactStudy"));
        if(ContactStudyRequested&&(!Audit||!HanamiPreview02GroupedScope()||!HanamiPreview02ArtOverhaul()||!FPaths::GetCleanFilename(UserDir).Contains(TEXT("-GroundContactStudy-"))))return false;
        Contact.RootRecoveryStudy=ContactStudyRequested&&Audit;
        Aprons.Enabled=HanamiPreview02FloorAssemblies();
        HanamiDuff=FParse::Param(Line,TEXT("StudioHanamiHabitatDuff"));
        int32 MappedArm=-1;if(HanamiDuff&&(!HanamiMappedPigmentScope(Line,MappedArm)||MappedArm!=1||!Audit))return false;
        Duff=FParse::Param(Line,TEXT("StudioDuffBedsGeometry"))||HanamiDuff;
        if(Duff&&!HanamiDuff&&!DuffBedsScope(Line))return false;
        TArray<unsigned> Required;
        for(unsigned Code:Codes)Required.Add(Code);
        if(Duff)for(unsigned Code:GroundLife::DuffCodes)Required.Add(Code);
        if(Aprons.Enabled)for(unsigned Code:{401u,402u,403u,410u})Required.AddUnique(Code);
        FString DenseArm;const bool DenseRequested=HanamiPreview02Has(HanamiPreview02::DenseDryLitter)||(FParse::Value(Line,TEXT("StudioHanamiDenseLitter="),DenseArm)&&(DenseArm==TEXT("candidate")||DenseArm==TEXT("oriented")));
        if(DenseRequested)for(const auto& Source:DenseLitter::Sources)Required.AddUnique(Source.Code);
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
            if(IsDuff&&Duff){UE_LOG(LogTemp,Display,TEXT("STUDIO_DUFF_SOURCE code=%u path=%s material=%s exact=1"),Code,*Path,*Mesh->GetMaterial(0)->GetPathName());}
            else if(!IsDuff){++OrdinarySources;if(Audit){UE_LOG(LogTemp,Display,TEXT("STUDIO_LIFE_SOURCE code=%u path=%s material=%s exact=1"),Code,*Path,*Mesh->GetMaterial(0)->GetPathName());}}
        }
        if(Spray){
            auto* Source=NewObject<USpindrift>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);
            Source->SetupAttachment(&Surface);Island.AddInstanceComponent(Source);Source->ConfigureStudioFootOnly();Source->SetMaterial(0,Spray);Source->RegisterComponent();
            if(Source->IsRegistered())Dust=Source;else Destroy(Source);
        }
        if(Audit)UE_LOG(LogTemp,Display,TEXT("STUDIO_LIFE_BEGIN exact_sources=%d dust_owner=%d"),int32(OrdinarySources),int32(Dust.IsValid()));
        if(Palette.Num()!=Required.Num()||!Dense.Begin(Palette))return false;
        if(Dense.Active)Contact.DenseSettled=[this](Group* G,int32 Index){Dense.RememberSettled(G,Index);};
        return true;
    }

    struct FPreparedLitter:GroundLife::PreparedLitter {std::vector<GroundLife::Litter> ApronChildren;std::vector<GroundLife::DriftShelter> ApronParents;};
    template<class Sample,class Clear,class DuffClear>
    static FPreparedLitter PrepareLitter(FIntPoint Key,uint64 Seed,bool InDrifts,bool InDuff,bool InHanamiDuff,const Sample& Query,const Clear& ClearFootprint,const std::vector<GroundLife::DriftShelter>& Shelters,const DuffClear& ClearDuff,bool Coherent=false)
    {
        FPreparedLitter Result;static_cast<GroundLife::PreparedLitter&>(Result)=GroundLife::PrepareLitter(Seed,Key.X,Key.Y,InDrifts,InDuff,InHanamiDuff,Query,ClearFootprint,Shelters,ClearDuff);
        if(Coherent){auto Combined=Result.Items;GroundLife::Assemblies::Append(Seed,Key.X,Key.Y,Query,ClearDuff,Shelters,Combined);Result.ApronChildren.assign(Combined.begin()+std::ptrdiff_t(Result.Items.size()),Combined.end());Result.ApronParents=Shelters;}
        return Result;
    }
    template<class Sample,class Clear,class DuffClear>
    void BuildTile(AIsland& Island,UPrimitiveComponent& Surface,FIntPoint Key,uint64 Seed,const Sample& Query,const Clear& ClearFootprint,const std::vector<GroundLife::DriftShelter>& Shelters,const DuffClear& ClearDuff,FPreparedLitter* Prepared=nullptr)
    {
        if(LitterGroups.Contains(Key))return;
        auto& Registered=LitterGroups.Add(Key);
        auto Result=Prepared?MoveTemp(*Prepared):PrepareLitter(Key,Seed,Drifts,Duff,HanamiDuff,Query,ClearFootprint,Shelters,ClearDuff,Aprons.Enabled);
        if(Aprons.Enabled&&!Aprons.Submit(Key,MoveTemp(Result.ApronChildren),MoveTemp(Result.ApronParents)))Aprons.Failed=true;
        const auto& Items=Result.Items;const auto Drift=Result.Drift;const auto OrdinaryPlanned=Result.OrdinaryPlanned;const unsigned DuffPlanned=Result.DuffPlanned;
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
        if(HanamiDuff)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_HABITAT_DUFF_TILE tile=%d,%d planned=%u actual=%u cap=%u dry_mapped=1 mixed_broadleaf_prior=1 cherry_leaf_claim=0 release=0"),Key.X,Key.Y,DuffPlanned,ActualDuff,GroundLife::DuffTileCap);
        if(Duff){UE_LOG(LogTemp,Display,TEXT("STUDIO_DUFF_TILE tile=%d,%d planned=%u actual=%u cap=%u"),Key.X,Key.Y,DuffPlanned,ActualDuff,GroundLife::DuffTileCap);}
    }

    static void RootedGroups(const ForestArt::FNativeTile& Tile,TArray<Group*>& Out)
    {
        for(const auto& Component:Tile.Components)if(auto* G=Cast<Group>(Component.Get());G&&G->ComponentHasTag(TEXT("GroundContactRooted")))Out.Add(G);
        if(Tile.TravelGrassSupplement)RootedGroups(*Tile.TravelGrassSupplement,Out);
    }
    void ReleaseArt(const ForestArt::FNativeTile& Art)
    {TArray<Group*> Groups;RootedGroups(Art,Groups);Contact.ReleaseGroups(Groups);}
    void RetireTile(FIntPoint Key,const ForestArt::FNativeTile& Art)
    {
        Aprons.Retire(Key,Contact,true);
        TArray<Group*> Groups;RootedGroups(Art,Groups);
        if(auto* Owned=LitterGroups.Find(Key))for(auto& Entry:*Owned)if(auto* G=Entry.Get())Groups.Add(G);
        HanamiPetals.AddContactGroups(Key,Groups);
        Contact.ReleaseGroups(Groups);
        if(auto* Owned=LitterGroups.Find(Key))for(auto& Entry:*Owned)if(auto* G=Entry.Get())Destroy(G);
        LitterGroups.Remove(Key);HanamiPetals.Retire(Key);
    }
    void End()
    {
        Aprons.End(Contact);Contact.Release();Contact.PetalCanMove=nullptr;Contact.PetalSettled=nullptr;Contact.DenseSettled=nullptr;Contact.RootRecoveryStudy=false;HanamiPetals.End();
        for(auto& Pair:LitterGroups)for(auto& Entry:Pair.Value)if(auto* G=Entry.Get())Destroy(G);
        LitterGroups.Reset();Palette.Reset();if(auto* P=Dust.Get())Destroy(P);Dust.Reset();Observer.Reset();
        if(Audit)UE_LOG(LogTemp,Display,TEXT("STUDIO_LIFE_END active=%d resting=%d tiles=%d dust_owner=%d"),Contact.Active.Num(),Contact.Resting.Num(),LitterGroups.Num(),int32(Dust.IsValid()));
    }

    // Check actual registered instance counts, including partially committed
    // batches, against both existing independent reserve limits and the shared
    // session ceiling. No extra stock, no second contact owner.
    bool VerifySharedFloorBudget(){
        using namespace Verdant::Zephyr::HanamiGround;
        if(!Dense.Active||!HanamiPetals.Active||!HanamiPetals.BloomCandidate||Dense.Failed||HanamiPetals.Failed||Aprons.Failed)return false;
        unsigned DenseCount=0,PetalCount=0,DenseTriangles=0;
        for(const auto& Entry:Dense.Tiles){DenseCount+=Entry.Value.Count;DenseTriangles+=Entry.Value.Triangles;}
        if(Dense.Work){DenseCount+=Dense.Work->Native.Count;DenseTriangles+=Dense.Work->Native.Triangles;}
        for(const auto& Entry:HanamiPetals.Counts)PetalCount+=Entry.Value;
        if(HanamiPetals.Pending)PetalCount+=HanamiPetals.Pending->Committed;
        const unsigned CarpetCount=HanamiPetals.CarpetActualCount();
        const unsigned Count=DenseCount+PetalCount+CarpetCount;
          if(HanamiPetals.Carpet.Active&&(CarpetCount>SpringCarpet::GroupCap*SpringCarpet::ResidentCap||HanamiPetals.CarpetTriangleUpper()>SpringCarpet::TriangleCap*SpringCarpet::ResidentCap||PetalCount>SpringCarpet::LooseCap*SpringCarpet::ResidentCap))return false;
        constexpr unsigned DenseMax=DenseLitter::TileCap*DenseLitter::ResidentCap,PetalMax=Bloom::TileCap*Bloom::ResidentCap;
        if(DenseCount>DenseMax||PetalCount>PetalMax||Count>DenseMax+PetalMax||DenseTriangles>DenseLitter::TriangleCap*DenseLitter::ResidentCap)return false;
        if(Aprons.Enabled){const unsigned A=Aprons.Count();if(A>GroundLife::Assemblies::TileCap*9u||Count+A>DenseMax+PetalMax)return false; if(A>ApronPeak){ApronPeak=A;UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_APRON_SHARED actual=%u original_floor=%u combined=%u shared_cap=%u one_construction_slice=1"),A,Count,Count+A,DenseMax+PetalMax);}}
        if(Count>SharedPeak){SharedPeak=Count;if(HanamiPetals.Carpet.Active)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SPRING_CARPET_SHARED actual_carpet_groups=%u source_triangle_upper=%u actual_loose=%u dense=%u combined=%u shared_cap=44064 native_visual_only=1 release=0"),CarpetCount,HanamiPetals.CarpetTriangleUpper(),PetalCount,DenseCount,Count);UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_SHARED_FLOOR dense=%u actual_petals=%u dense_source_triangles=%u combined=%u shared_cap=%u one_construction_slice=1 same_contact_owner=1 release=0"),DenseCount,PetalCount,DenseTriangles,Count,DenseMax+PetalMax);}
        return true;
    }
    template<class Sample>
    void Tick(AIsland& Island,UPrimitiveComponent& Surface,const TileMap& Near,ACharacter& Walker,const Sample& Query,float Delta,double Now,double Wet,double Rain,const TArray<Group*>* TrialGroups=nullptr,const TileMap* Structural=nullptr,bool AllowPetalWork=true)
    {
        HanamiPetals.Prune(Surface,Walker.GetActorLocation(),Contact);
        Contact.Tick(Delta,Walker.GetActorLocation());
        if(Structural&&AllowPetalWork){
            if(Aprons.Enabled&&NextApronTurn){
                const auto Local=Surface.GetComponentTransform().InverseTransformPosition(Walker.GetActorLocation());
                const FIntPoint Focus(FMath::FloorToInt(Local.X/1600.),FMath::FloorToInt(Local.Y/1600.));
                if(!Aprons.Tick(Island,Surface,Near,*Structural,Palette,Contact,Focus))Aprons.Failed=true;
            }else HanamiPetals.Tick(Island,Surface,Near,*Structural,Walker.GetActorLocation(),Query,Now,&Walker);
            if(Aprons.Enabled)NextApronTurn=!NextApronTurn;
        }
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
            Aprons.AddContactGroups(Key,Groups);HanamiPetals.AddContactGroups(Key,Groups);
        }
        Dense.AddContactGroups(Local,Groups);
        if(TrialGroups)Groups.Append(*TrialGroups);
        const int32 Before=Contact.Active.Num();
        const double RootDamp=FMath::Max(Wet,Site.Moisture*.35);
        Rain=Island.RainAt(Hit.ImpactPoint,Now);
        const double LooseDamp=GroundLife::LitterDamp(Site.Moisture,Wet,Rain);
        const Verdant::Zephyr::FGroundContact::PetalSeatQuery PetalSeat=[&](Group* G,int32 Index,const FVector& Target,FTransform& End){return HanamiPetals.ContactSeat(Surface,Query,G,Index,Target,End,&Walker);};
        const Verdant::Zephyr::FGroundContact::PetalSeatQuery DenseSeat=[&](Group* G,int32 Index,const FVector& Target,FTransform& End){return Dense.ContactSeat(Surface,Query,G,Index,Target,End);};
        const unsigned Snaps=Contact.Plant(Island,Hit.ImpactPoint,Heading,Speed,PreviousFall,RootDamp,Rain,0.,Now,&Groups,Audit,LooseDamp,HanamiPetals.Active?&PetalSeat:nullptr,Dense.Active?&DenseSeat:nullptr);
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
