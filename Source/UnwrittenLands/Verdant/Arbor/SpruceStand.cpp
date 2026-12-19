// Windward red spruce on the canonical physical firs. The original HISM owns every query.
#include "CoreMinimal.h"
#include "../Stand.h"
#include "RedSpruce.h"
#include "../../CoastField.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MaterialShared.h"
#include "Misc/Crc.h"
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

struct FSpruceStand
{
    TWeakObjectPtr<AIsland> Land;
    TWeakObjectPtr<FGroup> Stock;
    TWeakObjectPtr<FGroup> Groups[FormCount+1];
    TWeakObjectPtr<UMaterialInstanceDynamic> Leaves[FormCount];
    TSharedPtr<FStreamableHandle> Stream;
    FRegion Identity;
    int32 Total=0, Updates=0;
    int32 Waiting=0;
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
            Sets[SpruceGroup(T.GetLocation())].Add(T);
        }
        int32 Selected=Total-Sets[FormCount].Num();
        if (Selected<=0 || Selected>512) return false;
        for (int32 K=0;K<=FormCount;++K)
        {
            if (Sets[K].IsEmpty()) return false;
            UStaticMesh* Mesh=Stock->GetStaticMesh();
            UMaterialInterface* Surface=Stock->GetMaterial(0);
            if (!Control && K<FormCount)
            {
                const auto A=Forms[K].Asset(NewRoots);
                Mesh=Cast<UStaticMesh>(A.Mesh.ResolveObject());
                if (!Mesh || !Mesh->GetMaterial(0) || Mesh->GetMaterial(0)!=A.Material.ResolveObject())
                    return false;
                auto* Mid=UMaterialInstanceDynamic::Create(Mesh->GetMaterial(0),Land.Get());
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
            G->SetLODDistanceScale(.72f);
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
                for (const auto& Form:Forms)
                {
                    auto* Mesh=Cast<UStaticMesh>(Form.Asset(NewRoots).Mesh.ResolveObject());
                    if (!Mesh) return false;
                    if (Mesh->IsCompiling()) return true;
                    auto* Mat=Mesh->GetMaterial(0);
                    if (!Mesh->HasValidRenderData(true) || Mesh->GetNumLODs()!=4 || !Mat) return false;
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
TSharedPtr<FSpruceStand> Start(AIsland& Island,FGroup* Stock,bool Control,bool NewRoots)
{
    if (!Stock || !Stock->IsRegistered() || !Stock->IsQueryCollisionEnabled() || !Stock->IsVisible() ||
        !Stock->GetAttachParent() || !Stock->HasAnyFlags(RF_Transient) ||
        !Stock->GetRelativeTransform().Equals(FTransform::Identity) ||
        Stock->ComponentHasTag(TEXT("ArborV02")) || !Island.Spruce ||
        Island.Spruce->GetPathName()!=Forms[0].Asset().Fallback.ToString() ||
        Stock->GetStaticMesh()!=Island.Spruce || Island.Digest!=0x84a44bd3 ||
        !Island.Ready || Island.GetNetMode()!=NM_Standalone || Island.AuthoredRevision!=1) return {};
    auto Stand=MakeShared<FSpruceStand>();
    Stand->Land=&Island;
    Stand->Identity=Region(Island);
    Stand->Stock=Stock;
    Stand->Total=Stock->GetInstanceCount();
    if (Stand->Total<=0 || Stand->Total>32768) return {};
    Stand->Control=Control;
    Stand->NewRoots=NewRoots;
    if (!Control)
    {
        TArray<FSoftObjectPath> Paths;
        for (const auto& Form:Forms) Paths.Add(Form.Asset(NewRoots).Mesh);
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
