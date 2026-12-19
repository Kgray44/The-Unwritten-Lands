// Windward red spruce on the canonical physical firs. The original HISM owns every query.
#include "CoreMinimal.h"
#include "../Stand.h"
#include "RedSpruce.h"
#include "../../CoastField.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/AssetManager.h"
#include "../../Landscape/LivingLandscape.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MaterialShared.h"
#include "Misc/Crc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "SceneInterface.h"
#include "TimerManager.h"

namespace Verdant::Arbor
{
using FGroup=UHierarchicalInstancedStaticMeshComponent;
constexpr int32 FormCount=UE_ARRAY_COUNT(Forms);

// Match both Valley cameras. This is a static test volume on existing stock
// roots, never a placement rule, proximity query or camera-driven substitution.
static int32 SpruceGroup(const FVector& P)
{
    if (FMath::Square(P.X+100.)+FMath::Square(P.Y-6650.)>FMath::Square(2050.) &&
        FMath::Square(P.X-2350.)+FMath::Square(P.Y-57.)>FMath::Square(2050.))
        return FormCount;
    const uint32 X=uint32(FMath::RoundToInt(P.X)), Y=uint32(FMath::RoundToInt(P.Y));
    return int32(Coast::Scramble(X*0x8da6b343u ^ Y*0xd8163841u)%uint32(FormCount));
}

uint8 ForestForm(const AIsland& Island,const FTransform& Pose)
{
    const FVector P=Pose.GetLocation();
    // Keep the released 46 exactly where they were. Fresh terrain does not
    // inherit the reference volumes or their assumptions about local slope.
    if (Island.Recipe.Version==7)
    {
        const int32 Original=SpruceGroup(P);
        if (Original<FormCount) return uint8(Original);
    }
    if (!Pose.IsValid() || Pose.GetScale3D().GetMin()<=0.) return FormCount;
    // D terminal rims lie below a .5788 cone at rest. Bound their XY
    // extent after scale and tilt, including the deepest buried tips.
    const FVector S=Pose.GetScale3D();
    const double Radius=114.*FMath::Max(S.X,S.Y)+78.*S.Z*Pose.GetUnitAxis(EAxis::Z).Size2D();
    if (!Island.SupportsRootCone(Pose,Radius,.57)) return FormCount;
    // Wind-pruned crowns become more common higher up and toward the sea.
    // Blend variation over a stand with a stable draw per physical tree.
    const double X=P.X*.01,Y=P.Y*.01;
    const Coast::Field Field{uint32(Island.Recipe.Seed),Island.Recipe.Radius,Island.Recipe.Relief};
    const double Exposure=FMath::Clamp(.28+.36*Coast::Ramp(24.,85.,P.Z*.01)+
        .24*Coast::Ramp(0.,116.,X)+.34*Field.Noise(X,Y,29.,182),0.,1.);
    const double Draw=Coast::Unit(Field.Seed,FMath::RoundToInt(P.X),FMath::RoundToInt(P.Y),183);
    if (Draw<.08+.18*Exposure) return 2;
    return Draw<.32+.53*Exposure ? 1 : 0;
}

struct FSpruceStand
{
    TWeakObjectPtr<AIsland> Land;
    TWeakObjectPtr<FGroup> Stock;
    TWeakObjectPtr<FGroup> Groups[FormCount+1];
    TWeakObjectPtr<UMaterialInstanceDynamic> Leaves[FormCount];
    TSharedPtr<FStreamableHandle> Stream;
    FRegion Identity;
    TArray<uint8> Forest;
    FSoftObjectPath CrownTest;
    bool ShorterTiers=false;

    UMaterialInterface* ParentFor(UStaticMesh* Mesh) const
    {
        if (CrownTest.IsNull()) return Mesh->GetMaterial(0);
        return Cast<UMaterialInterface>(CrownTest.ResolveObject());
    }
    int32 Total=0, Updates=0;
    int32 Waiting=0;
    bool CloseStudy=false;

    FAsset DisplayAsset(const FForm& Form) const
    {
        FAsset A=Form.Asset(NewRoots);
        if (CloseStudy)
        {
            const FString Item=FString::Printf(TEXT("SM_RedSpruceF_%s"),Form.Name);
            A.Mesh=FSoftObjectPath(FString::Printf(TEXT("/Game/UnwrittenLands/Verdant/Arbor/%s.%s"),*Item,*Item));
            A.Revision=4;
        }
        return A;
    }
    bool Control=false, Visible=false, NewRoots=false;
    double Started=FPlatformTime::Seconds();

    void Finish(const TCHAR* Why)
    {
        if (Stock.IsValid())
        {
            Stock->ComponentTags.RemoveSingle(TEXT("ArborV02"));
            if (Visible) Stock->SetVisibility(true);
        }
        for (auto& G:Groups) if (G.IsValid()) G->DestroyComponent();
        UE_LOG(LogTemp,Display,TEXT("ARBOR V02 end=%s visible=%d samples=%d stock=%d"),
            Why,Visible,Updates,Stock.IsValid() && Stock->IsVisible());
    }

    bool Assemble()
    {
        const double Begin=FPlatformTime::Seconds();
        TArray<FTransform> Sets[FormCount+1];
        for (int32 I=0;I<Total;++I)
        {
            FTransform T;
            if (!Stock->GetInstanceTransform(I,T) || !T.IsValid()) return false;
            const int32 K=Forest.IsEmpty() ? SpruceGroup(T.GetLocation()) : Forest[I];
            if (K>FormCount) return false;
            Sets[K].Add(T);
        }
        int32 Selected=Total-Sets[FormCount].Num();
        if (Selected<=0 || (Forest.IsEmpty() && Selected>512)) return false;
        Forest.Empty();
        for (int32 K=0;K<=FormCount;++K)
        {
            if (Sets[K].IsEmpty()) return false;
            UStaticMesh* Mesh=Stock->GetStaticMesh();
            UMaterialInterface* Surface=Stock->GetMaterial(0);
            if (!Control && K<FormCount)
            {
                const auto A=DisplayAsset(Forms[K]);
                Mesh=Cast<UStaticMesh>(A.Mesh.ResolveObject());
                if (!Mesh || !Mesh->GetMaterial(0) || Mesh->GetMaterial(0)!=A.Material.ResolveObject())
                    return false;
                auto* Parent=ParentFor(Mesh);
                if (!Parent) return false;
                auto* Mid=UMaterialInstanceDynamic::Create(Parent,Land.Get());
                if (!Mid) return false;
                if (!CrownTest.IsNull())
                {
                    // Copy the approved per-form compliance and height. Weather
                    // continues through the same three existing MID updates.
                    Mid->CopyMaterialUniformParameters(Mesh->GetMaterial(0));
                    UE_LOG(LogTemp,Display,TEXT("ARBOR forest crown slot=%d base=%s trial=%s shorter=%d"),
                        K,*Mesh->GetMaterial(0)->GetName(),*Parent->GetName(),ShorterTiers);
                }
                Leaves[K]=Mid;
                Surface=Mid;
            }
            if (!Mesh || !Surface) return false;
            auto* G=NewObject<FGroup>(Land.Get(),NAME_None,RF_Transient|RF_DuplicateTransient);
            Groups[K]=G;
            G->SetupAttachment(Stock->GetAttachParent());
            G->SetVisibility(false);
            G->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            G->SetCanEverAffectNavigation(false);
            G->SetStaticMesh(Mesh);
            G->SetMaterial(0,Surface);
            G->SetCastShadow(true);
            G->SetEvaluateWorldPositionOffset(true);
            G->SetLODDistanceScale(ShorterTiers && K<FormCount ? .60f : .72f);
            G->SetBoundsScale(Mesh==Stock->GetStaticMesh() ? 1.55f : 1.08f);
            G->SetCullDistances(28000,35000);
            G->SetWorldPositionOffsetDisableDistance(FMath::RoundToInt(
                100.f*FMath::Clamp(Land->CanopyMotionDistance,0.f,350.f)));
            G->InstancingRandomSeed=Stock->InstancingRandomSeed;
            G->RegisterComponent();
            G->AddInstances(Sets[K],false,false,false);
            if (!G->IsRegistered() || G->GetInstanceCount()!=Sets[K].Num() ||
                G->GetCollisionEnabled()!=ECollisionEnabled::NoCollision) return false;
            uint32 PoseHash=0;
            for (int32 J=0;J<Sets[K].Num();++J)
            {
                FTransform Actual;
                if (!G->GetInstanceTransform(J,Actual) || !Actual.Equals(Sets[K][J],.05)) return false;
                const FMatrix Matrix=Actual.ToMatrixWithScale();
                PoseHash=FCrc::MemCrc32(Matrix.M,sizeof(Matrix.M),PoseHash);
            }
            UE_LOG(LogTemp,Display,TEXT("ARBOR V02 split=%d mesh=%s instances=%d poses=%08x"),
                K,*Mesh->GetName(),G->GetInstanceCount(),PoseHash);
        }
        UE_LOG(LogTemp,Display,TEXT("ARBOR V02 selected=%d assemble_ms=%.3f"),
            Selected,1000.*(FPlatformTime::Seconds()-Begin));
        return true;
    }

    bool Advance(UWorld* W,const FLinearColor& Wind,float Epoch,float Response,float Wetness)
    {
        if (!Land.IsValid() || !Stock.IsValid() || !Land->Ready || !(Region(*Land.Get())==Identity) ||
            Stock->GetInstanceCount()!=Total || !Stock->IsQueryCollisionEnabled() ||
            !Stock->IsRegistered() || Stock->IsVisible()==Visible || !W->Scene) return false;
        if (!Visible)
        {
            if (FPlatformTime::Seconds()-Started>60.) return false;
            if (!Control && !Groups[0].IsValid())
            {
                if (!Stream || Stream->WasCanceled()) return false;
                if (!Stream->HasLoadCompleted()) return true;
                for (int32 K=0;K<FormCount;++K)
                {
                    auto* Mesh=Cast<UStaticMesh>(DisplayAsset(Forms[K]).Mesh.ResolveObject());
                    if (!Mesh) return false;
                    if (Mesh->IsCompiling()) return true;
                    auto* Mat=ParentFor(Mesh);
                    if (!Mesh->HasValidRenderData(true) || Mesh->GetNumLODs()!=(CloseStudy ? 5 : 4) || !Mat) return false;
                    if (CloseStudy)
                    {
                        static constexpr int32 Triangles[FormCount][5]={
                            {56143,21296,6797,2599,460},
                            {56800,21545,6969,2614,428},
                            {39309,15812,5224,1882,286}};
                        for (int32 L=0;L<5;++L)
                            if (Mesh->GetNumSections(L)!=1 || Mesh->GetNumTriangles(L)!=Triangles[K][L])
                                return false;
                    }
#if WITH_EDITOR
                    auto* Resource=Mat->GetMaterialResource(W->Scene->GetShaderPlatform());
                    if (!Resource) return false;
                    if (!Resource->IsGameThreadShaderMapComplete())
                        Resource->SubmitCompileJobs_GameThread(EShaderCompileJobPriority::Normal);
                    if (Mat->IsCompiling()) return true;
                    if (!Resource->GetCompileErrors().IsEmpty()) return false;
                    const auto* Map=Resource->GetGameThreadShaderMap();
                    if (!Map || !Map->IsValidForRendering()) return true;
#else
                    if (!Mat->IsComplete()) return true;
#endif
                }
            }
            if (!Groups[0].IsValid() && !Assemble()) return false;
            // Hidden components don't get the visible proxy's priority boost.
            // Request it for all four batches together, even while another
            // batch builds its tree. Keep the physical firs visible meanwhile.
            int32 Trees=0, Pipelines=0;
            for (int32 K=0;K<=FormCount;++K)
            {
                const auto& G=Groups[K];
                if (!G.IsValid() || !G->IsRegistered()) return false;
                if (G->IsAsyncBuilding() || !G->IsTreeFullyBuilt()) Trees|=1<<K;
                if (G->IsPSOPrecaching() && G->CheckPSOPrecachingAndBoostPriority()) Pipelines|=1<<K;
            }
            if (Trees || Pipelines)
            {
                ++Waiting;
                if (Waiting==1 || Waiting==8 || Waiting==32 || Waiting==128)
                    UE_LOG(LogTemp,Display,TEXT("ARBOR V02 pending=%d trees=%x pipelines=%x elapsed=%.3f"),
                        Waiting,uint32(Trees),uint32(Pipelines),FPlatformTime::Seconds()-Started);
                return true;
            }
        }
        for (const auto& G:Groups) if (!G.IsValid() || !G->IsRegistered()) return false;
        if (!Control) for (auto& Mid:Leaves)
        {
            if (!Mid.IsValid()) return false;
            Mid->SetVectorParameterValue(TEXT("Wind"),Wind);
            Mid->SetScalarParameterValue(TEXT("Response"),Response);
            Mid->SetScalarParameterValue(TEXT("Epoch"),Epoch);
            Mid->SetScalarParameterValue(TEXT("Wetness"),Wetness);
        }
        ++Updates;
        if (!Visible)
        {
            for (auto& G:Groups) G->SetVisibility(true);
            Stock->SetVisibility(false,false);
            Visible=true;
            UE_LOG(LogTemp,Display,TEXT("ARBOR V02 READY control=%d total=%d digest=%08x wind=%.3f,%.3f wet=%.3f elapsed=%.3f"),
                Control,Total,Identity.TerrainDigest,Wind.R,Wind.G,Wetness,FPlatformTime::Seconds()-Started);
        }
        return true;
    }
};

// Owned by the existing stand. One stream, one weather cadence, one teardown.
TSharedPtr<FSpruceStand> Start(AIsland& Island,FGroup* Stock,bool Control,bool NewRoots,TArray<uint8>&& Forest)
{
    bool Reference=(Island.Recipe.Version==7 && Island.Digest==0x84a44bd3) || (!Forest.IsEmpty() && Island.IsVerdantJourney());
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (!Forest.IsEmpty() && Island.ReadyValley()) Reference=true;
#endif
    if (!Stock || !Stock->IsRegistered() || !Stock->IsQueryCollisionEnabled() || !Stock->IsVisible() ||
        !Stock->GetAttachParent() || !Stock->HasAnyFlags(RF_Transient) ||
        !Stock->GetRelativeTransform().Equals(FTransform::Identity) ||
        Stock->ComponentHasTag(TEXT("ArborV02")) || !Island.Spruce ||
        Island.Spruce->GetPathName()!=Forms[0].Asset().Fallback.ToString() ||
        Stock->GetStaticMesh()!=Island.Spruce || !Reference ||
        !Island.Ready || Island.GetNetMode()!=NM_Standalone || Island.AuthoredRevision!=1) return {};
    auto Stand=MakeShared<FSpruceStand>();
    Stand->Land=&Island;
    Stand->Identity=Region(Island);
    Stand->Stock=Stock;
    Stand->Total=Stock->GetInstanceCount();
    if (Stand->Total<=0 || Stand->Total>32768) return {};
    if (!Forest.IsEmpty() && (!NewRoots || Forest.Num()!=Stand->Total)) return {};
    Stand->Forest=MoveTemp(Forest);
    Stand->Control=Control;
    Stand->NewRoots=NewRoots;
    if (!Control)
    {
        TArray<FSoftObjectPath> Paths;
        bool Crowns=NewRoots && !Stand->Forest.IsEmpty() && Island.IsVerdantCove() &&
            GetDefault<ULivingLandscape>()->bCoveCrowns;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        const TCHAR* Args=FCommandLine::Get();
        const bool Review=NewRoots && !Stand->Forest.IsEmpty() && FApp::IsUnattended() &&
            FParse::Param(Args,TEXT("WaymarkTest")) && FParse::Param(Args,TEXT("RenderOffscreen"));
        Stand->CloseStudy=Review && Island.Recipe.Version==7 && Island.Digest==0x84a44bd3 &&
            FParse::Param(Args,TEXT("ArborForestClose")) && !FParse::Param(Args,TEXT("ArborForestCrowns")) &&
            !FParse::Param(Args,TEXT("ArborForestShort")) && !FParse::Param(Args,TEXT("ArborCoveCrowns"));
        Crowns|=Review && FParse::Param(Args,TEXT("ArborForestCrowns")) &&
            (!FParse::Param(Args,TEXT("CoveMenuReview")) || Island.IsVerdantCove());
        if (Review && FParse::Param(Args,TEXT("CoveCrownControl"))) Crowns=false;
        Stand->ShorterTiers=Crowns && Review && FParse::Param(Args,TEXT("ArborForestShort"));
#endif
        if (Crowns)
        {
            Stand->CrownTest=FSoftObjectPath(TEXT("/Game/UnwrittenLands/Verdant/Arbor/M_RedSpruceCove.M_RedSpruceCove"));
            Paths.Add(Stand->CrownTest);
        }
        for (const auto& Form:Forms) Paths.Add(Stand->DisplayAsset(Form).Mesh);
        Stand->Stream=UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
        if (!Stand->Stream) return {};
    }
    Stock->ComponentTags.Add(TEXT("ArborV02"));
    return Stand;
}

void Refresh(TSharedPtr<FSpruceStand>& Stand,const FLinearColor& Wind,float Epoch,float Response,float Wetness)
{
    if (!Stand) return;
    auto* Land=Stand->Land.Get();
    if (!Land || !Land->GetWorld() || !Stand->Advance(Land->GetWorld(),Wind,Epoch,Response,Wetness))
    {
        Stand->Finish(TEXT("fallback"));
        Stand.Reset();
    }
}

void Retire(TSharedPtr<FSpruceStand>& Stand)
{
    if (Stand) Stand->Finish(TEXT("travel"));
    Stand.Reset();
}
}
