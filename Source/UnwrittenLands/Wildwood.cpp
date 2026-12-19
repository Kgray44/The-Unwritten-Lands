#include "Horizon.h"
#include "Verdant/Wildwood.h"
#include "Verdant/Biosphere/Woodland.h"
#include "Verdant/ForestAssets.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PhysicsEngine/BodySetup.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "StaticMeshCompiler.h"
#endif

UHierarchicalInstancedStaticMeshComponent* AIsland::WildwoodCarrier() const
{
    return IsWildwood() ? WildwoodTrunks.Get() : nullptr;
}

const Verdant::Biosphere::Woodland::Canopy* AIsland::ReadyCanopy() const
{
    const auto* SourceWorld=ReadyValley();
    if (!SourceWorld || !IsWildwood() || !WoodlandParents || !WoodlandParents->Current(*SourceWorld) ||
        !WildwoodTrunks.IsValid() || WildwoodTrunks->GetInstanceCount()!=StandingTrunks) return nullptr;
    return WoodlandParents.Get();
}

bool AIsland::PlantWildwood()
{
    namespace Art=Verdant::Arbor::Stand;
    namespace Forest=Verdant::Wildwood;
    using FBatch=UHierarchicalInstancedStaticMeshComponent;
    if (!IsWildwood() || !Spruce || !Spruce->GetBodySetup() || !Boulder ||
        Spruce->GetFName()!=TEXT("SM_FirNanite") || GetNetMode()!=NM_Standalone ||
        !Spruce->GetBodySetup()->AggGeom.GetElementCount() || ChannelPath.IsEmpty()) return false;
    const double Start=FPlatformTime::Seconds();
    // Only rocks and the fitted watercourse exist at this point. Keep the
    // whole root system clear of carved ground and the permanent shoreline.
    TMap<FIntPoint,TArray<FVector>> Masks;
    const auto Cell=[](double X,double Y){return FIntPoint(FMath::FloorToInt(X/16.),FMath::FloorToInt(Y/16.));};
    for (const auto& P:ChannelPath)
        Masks.FindOrAdd(Cell(P.X*.01,P.Y*.01)).Emplace(P.X*.01,P.Y*.01,13.);
    TArray<FBatch*> Stones;
    GetComponents(Stones);
    const FBox Bounds=Boulder->GetBoundingBox();
    for (auto* Group:Stones)
    {
        if (Group->GetStaticMesh()!=Boulder || !Group->HasAnyFlags(RF_Transient)) continue;
        for (int32 K=0;K<Group->GetInstanceCount();++K)
        {
            FTransform Pose;
            if (!Group->GetInstanceTransform(K,Pose)) return false;
            const auto Center=Pose.TransformPosition(Bounds.GetCenter())*.01;
            const double Radius=Bounds.GetExtent().Size()*Pose.GetMaximumAxisScale()*.01;
            if (!(Radius<14.)) return false;
            Masks.FindOrAdd(Cell(Center.X,Center.Y)).Emplace(Center.X,Center.Y,Radius);
        }
    }
    auto Clear=[&](double X,double Y,double R)
    {
        const FIntPoint Key=Cell(X,Y);
        for (int J=-1;J<=1;++J)
        for (int I=-1;I<=1;++I)
            if (const auto* Group=Masks.Find(Key+FIntPoint(I,J)))
                for (const auto& P:*Group)
                    if (FMath::Square(X-P.X)+FMath::Square(Y-P.Y)<FMath::Square(P.Z+R)) return false;
        return true;
    };
    struct FForm
    {
        unsigned Code=0;
        const Art::CrownMesh* Crown=nullptr;
        TArray<FTransform> Poses;
    };
    auto Parents=MakeShared<Verdant::Biosphere::Woodland::Canopy>();
    TMap<unsigned,FForm> Forms;
    TArray<FTransform> Physical;
    uint64 Identity=14695981039346656037ull;
    int32 Total=0,Outer=0;
    for (int J=-Forest::Limit;J<Forest::Limit;++J)
    for (int I=-Forest::Limit;I<Forest::Limit;++I)
    {
        const auto P=Forest::Grow(*ValleyWorld,I,J,TreeCover,Clear);
        if (!P) continue;
        if (!Parents->Add(*P)) return false;
        const auto* Crown=Art::CrownFor(P->Form,P->Id);
        const auto Key=P->Form*4+(Crown ? Crown->Slot : 0u);
        auto& F=Forms.FindOrAdd(Key);
        F.Code=P->Form;
        F.Crown=Crown;
        const FTransform Pose(FRotator(0.,P->Yaw,0.),FVector(P->X,P->Y,P->Z)*100.,FVector(P->Scale));
        F.Poses.Add(Pose);
        if (Art::Find(P->Form)->Intent==Art::Collision::ExistingProxy) Physical.Add(Pose);
        Identity=((Identity^P->Id)*1099511628211ull^Key)*1099511628211ull;
        ++Total;
        if (P->X<0. || P->X>=144. || FMath::Abs(P->Y)>=48.) ++Outer;
    }
    if (!Parents->Freeze(*ValleyWorld) || Parents->Count()!=size_t(Total)) return false;
    const double Placed=FPlatformTime::Seconds();
    if (Physical.IsEmpty() || Physical.Num()>32768) return false;
    // The shared trunk mesh carries queries only. Its transform is taken
    // from the new tree, never from a previously scattered stand.
    auto Make=[&](UStaticMesh* Mesh)
    {
        auto* Batch=NewObject<FBatch>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Generated.Add(Batch);
        Batch->SetupAttachment(Land);
        Batch->SetStaticMesh(Mesh);
        Batch->SetCanEverAffectNavigation(false);
        Batch->SetGenerateOverlapEvents(false);
        return Batch;
    };
    auto* Trunks=Make(Spruce);
    Trunks->SetHiddenInGame(true);
    Trunks->SetVisibleInRayTracing(false);
    Trunks->SetCastShadow(false);
    Trunks->SetCollisionProfileName(TEXT("BlockAll"));
    Trunks->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Trunks->AddInstances(Physical,false,false,false);
    Trunks->RegisterComponent();
    if (!Trunks->IsRegistered() || Trunks->GetInstanceCount()!=Physical.Num()) return false;
    for (int32 K=0;K<Physical.Num();++K)
        if (!Trunks->GetBodyInstance(NAME_None,false,K)) return false;
    const double Registered=FPlatformTime::Seconds();
    double AssetSeconds=0.;
    auto* Needles=LoadObject<UMaterialInterface>(nullptr,*Forest::ForestPath(TEXT("M_RedSpruceCove")));
    if (!Needles) return false;
    AssetSeconds+=FPlatformTime::Seconds()-Registered;
    for (const auto& Entry:Forms)
    {
        const auto& F=Entry.Value;
        FString MeshName=Forest::TreeMesh(F.Code,F.Crown);
        const double Loading=FPlatformTime::Seconds();
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Forest::ForestPath(MeshName));
        if (!Mesh || !Mesh->GetMaterial(0)) return false;
        auto* Base=Mesh->GetMaterial(0);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        FString Alternative;
        if (const auto* Expected=Forest::StudyMesh(F.Code,F.Crown,Alternative))
        {
            auto* Test=LoadObject<UStaticMesh>(nullptr,*Forest::ForestPath(Alternative));
            // Async editor mesh compilation can outlive package loading.
            // Finish only the requested comparison mesh, then verify its data.
            const bool Building=Test && Test->IsCompiling();
            if (Building)
                FStaticMeshCompilingManager::Get().FinishCompilation(MakeArrayView(&Test,1));
            if (!Test || Test->IsCompiling() || !Test->HasValidRenderData(true) ||
                Test->GetNumLODs()!=4 || Test->GetStaticMaterials().Num()!=1 ||
                Test->GetMaterial(0)!=Base)
            {
                UE_LOG(LogTemp,Warning,TEXT("WILDWOOD_ART rejected=%s exists=%d building=%d base=%s"),
                    *Alternative,int(Test!=nullptr),int(Building),*Base->GetName());
                return false;
            }
            for (int32 L=0;L<4;++L)
                if (Test->GetNumSections(L)!=1 || Test->GetNumTriangles(L)!=int32(Expected[L]))
                {
                    UE_LOG(LogTemp,Warning,TEXT("WILDWOOD_ART rejected=%s lod=%d tris=%d expected=%u"),
                        *Alternative,L,Test->GetNumTriangles(L),Expected[L]);
                    return false;
                }
            UE_LOG(LogTemp,Display,TEXT("WILDWOOD_ART approved=%s building=%d"),*Alternative,int(Building));
            Mesh=Test;
            MeshName=Alternative;
        }
#endif
        AssetSeconds+=FPlatformTime::Seconds()-Loading;
        auto* Mat=UMaterialInstanceDynamic::Create(F.Code<200 ? Needles : Base,this);
        if (!Mat) return false;
        if (F.Code<200) Mat->CopyMaterialUniformParameters(Base);
        Mat->SetScalarParameterValue(TEXT("Response"),1.f);
        WoodlandWind.Add(Mat);
        auto* Group=Make(Mesh);
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetMaterial(0,Mat);
        Group->SetCastShadow(true);
        Group->SetEvaluateWorldPositionOffset(true);
        Group->SetLODDistanceScale(.72f);
        Group->SetBoundsScale(1.08f);
        Group->SetCullDistances(28000,35000);
        Group->SetWorldPositionOffsetDisableDistance(FMath::RoundToInt(100.f*FMath::Clamp(CanopyMotionDistance,0.f,350.f)));
        Group->InstancingRandomSeed=int32(Coast::Scramble(uint32(Recipe.Seed)^Entry.Key)&0x7ffffffeu)+1;
        Group->AddInstances(F.Poses,false,false,false);
        Group->RegisterComponent();
        if (!Group->IsRegistered() || Group->GetInstanceCount()!=F.Poses.Num()) return false;
        UE_LOG(LogTemp,Display,TEXT("WILDWOOD_FORM code=%u mesh=%s count=%d"),F.Code,*MeshName,F.Poses.Num());
    }
    WoodlandParents=Parents;
    UE_LOG(LogTemp,Display,TEXT("WILDWOOD_CANOPY parents=%d snapshot=%016llx bytes=%llu"),Total,
        uint64(Parents->Snapshot()),uint64(Parents->Bytes()));
    WildwoodTrunks=Trunks;
    StandingTrunks=Physical.Num();
    UE_LOG(LogTemp,Display,TEXT("WILDWOOD_FOREST digest=%08x trees=%d bodies=%d outside=%d groups=%d ids=%016llx placement_ms=%.3f bodies_ms=%.3f assets_ms=%.3f groups_ms=%.3f"),
        Digest,Total,StandingTrunks,Outer,Forms.Num(),Identity,1000.*(Placed-Start),1000.*(Registered-Placed),
        1000.*AssetSeconds,1000.*(FPlatformTime::Seconds()-Registered-AssetSeconds));
    return true;
}
