// Disposable Valley PIE comparison only. No population, map or body writes.
#include "CoreMinimal.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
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
static int32 ReviewGroup(const FVector& P)
{
    if (FMath::Square(P.X+100.)+FMath::Square(P.Y-6650.)>FMath::Square(2050.) &&
        FMath::Square(P.X-2350.)+FMath::Square(P.Y-57.)>FMath::Square(2050.))
        return FormCount;
    const uint32 X=uint32(FMath::RoundToInt(P.X)), Y=uint32(FMath::RoundToInt(P.Y));
    return int32(Coast::Scramble(X*0x8da6b343u ^ Y*0xd8163841u)%uint32(FormCount));
}

struct FReview
{
    TWeakObjectPtr<AIsland> Land;
    TWeakObjectPtr<FGroup> Stock;
    TWeakObjectPtr<FGroup> Groups[FormCount+1];
    TWeakObjectPtr<UMaterialInstanceDynamic> Leaves[FormCount];
    TSharedPtr<FStreamableHandle> Stream;
    FRegion Identity;
    FTimerHandle Timer;
    FDelegateHandle TearDown;
    int32 Total=0, Updates=0;
    bool Control=false, Visible=false;
    double Started=FPlatformTime::Seconds();

    void Finish(UWorld* World,const TCHAR* Why)
    {
        if (Stock.IsValid())
        {
            Stock->ComponentTags.RemoveSingle(TEXT("ArborV02"));
            if (Visible) Stock->SetVisibility(true);
        }
        for (auto& G:Groups) if (G.IsValid()) G->DestroyComponent();
        World->GetTimerManager().ClearTimer(Timer);
        FWorldDelegates::OnWorldBeginTearDown.Remove(TearDown);
        UE_LOG(LogTemp,Display,TEXT("ARBOR V02 end=%s visible=%d samples=%d stock=%d"),
            Why,Visible,Updates,Stock.IsValid() && Stock->IsVisible());
    }

    bool Assemble()
    {
        TArray<FTransform> Sets[FormCount+1];
        for (int32 I=0;I<Total;++I)
        {
            FTransform T;
            if (!Stock->GetInstanceTransform(I,T) || !T.IsValid()) return false;
            Sets[ReviewGroup(T.GetLocation())].Add(T);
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
                const auto A=Forms[K].Asset();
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
        return true;
    }

    bool Advance(UWorld* W)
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
                    auto* Mesh=Cast<UStaticMesh>(Form.Asset().Mesh.ResolveObject());
                    if (!Mesh) return false;
                    if (Mesh->IsCompiling()) return true;
                    auto* Mat=Mesh->GetMaterial(0);
                    if (!Mesh->HasValidRenderData(true) || Mesh->GetNumLODs()!=4 || !Mat) return false;
                    auto* Resource=Mat->GetMaterialResource(W->Scene->GetShaderPlatform());
                    if (!Resource) return false;
                    if (!Resource->IsGameThreadShaderMapComplete())
                        Resource->SubmitCompileJobs_GameThread(EShaderCompileJobPriority::Normal);
                    if (Mat->IsCompiling()) return true;
                    if (!Resource->GetCompileErrors().IsEmpty()) return false;
                    const auto* Map=Resource->GetGameThreadShaderMap();
                    if (!Map || !Map->IsValidForRendering()) return true;
                }
            }
            if (!Groups[0].IsValid() && !Assemble()) return false;
            for (const auto& G:Groups)
            {
                if (!G.IsValid() || !G->IsRegistered()) return false;
                if (G->IsAsyncBuilding() || !G->IsTreeFullyBuilt()) return true;
            }
        }
        for (const auto& G:Groups) if (!G.IsValid() || !G->IsRegistered()) return false;
        const auto S=Land->SampleEnvironment(Land->GetActorLocation());
        if (!S.bValid) return false;
        if (!Control) for (auto& Mid:Leaves)
        {
            if (!Mid.IsValid()) return false;
            Mid->SetVectorParameterValue(TEXT("Wind"),FLinearColor(S.Wind.X,S.Wind.Y,
                Land->HasFace() ? S.Climate.Gust : 1.f,1.f));
            Mid->SetScalarParameterValue(TEXT("Response"),1.f);
            Mid->SetScalarParameterValue(TEXT("Epoch"),float(S.ServerSeconds-W->GetTimeSeconds()));
            Mid->SetScalarParameterValue(TEXT("Wetness"),S.Wetness);
        }
        ++Updates;
        if (!Visible)
        {
            for (auto& G:Groups) G->SetVisibility(true);
            Stock->SetVisibility(false,false);
            Visible=true;
            UE_LOG(LogTemp,Display,TEXT("ARBOR V02 READY control=%d total=%d digest=%08x wind=%.3f,%.3f wet=%.3f"),
                Control,Total,Identity.TerrainDigest,S.Wind.X,S.Wind.Y,S.Wetness);
        }
        return true;
    }
};

static void BeginReview(const TArray<FString>& Args,UWorld* W)
{
    if (!W || W->WorldType!=EWorldType::PIE || W->GetNetMode()!=NM_Standalone || !Args.IsEmpty() ||
        FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty()) return;
    for (const TCHAR* Flag:{TEXT("VerdantReview"),TEXT("ArborReview"),TEXT("unattended"),
                            TEXT("FaceControls"),TEXT("WaymarkTest"),TEXT("RenderOffscreen")})
        if (!FParse::Param(FCommandLine::Get(),Flag)) return;

    auto Trial=MakeShared<FReview>();
    for (TActorIterator<AIsland> It(W);It;++It)
    {
        if (Trial->Land.IsValid() || !It->Ready || !It->WorldId.IsValid() || It->Recipe.Version!=7 ||
            !It->Spruce || It->Spruce->GetFName()!=TEXT("SM_FirNanite")) return;
        Trial->Land=*It;
        Trial->Identity=Region(**It);
        TArray<FGroup*> Groups;
        It->GetComponents(Groups);
        for (auto* G:Groups)
        {
            if (G->ComponentHasTag(TEXT("ArborV02"))) return;
            if (G->GetStaticMesh()!=It->Spruce || !G->IsQueryCollisionEnabled()) continue;
            if (Trial->Stock.IsValid() || !G->IsVisible() || !G->GetAttachParent() || !G->HasAnyFlags(RF_Transient) ||
                !G->GetRelativeTransform().Equals(FTransform::Identity)) return;
            Trial->Stock=G;
            Trial->Total=G->GetInstanceCount();
        }
    }
    if (!Trial->Stock.IsValid() || Trial->Total<=0 || Trial->Total>32768) return;
    Trial->Control=FParse::Param(FCommandLine::Get(),TEXT("ArborControl"));
    if (!Trial->Control)
    {
        TArray<FSoftObjectPath> Paths;
        for (const auto& Form:Forms) Paths.Add(Form.Asset().Mesh);
        Trial->Stream=UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
        if (!Trial->Stream) return;
    }
    Trial->Stock->ComponentTags.Add(TEXT("ArborV02"));
    Trial->TearDown=FWorldDelegates::OnWorldBeginTearDown.AddLambda([Trial,W](UWorld* Closing)
    {
        const auto Keep=Trial;
        if (Closing==W) Keep->Finish(W,TEXT("travel"));
    });
    W->GetTimerManager().SetTimer(Trial->Timer,FTimerDelegate::CreateLambda([Trial,W]()
    {
        const auto Keep=Trial;
        if (!Keep->Advance(W)) Keep->Finish(W,TEXT("fallback"));
    }),.12f,true);
}
static FAutoConsoleCommandWithWorldAndArgs ReviewCommand(TEXT("Arbor.V02"),TEXT("Private Valley spruce comparison"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&BeginReview),ECVF_Cheat);
}
#endif
