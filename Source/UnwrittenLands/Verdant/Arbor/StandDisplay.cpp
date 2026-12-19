// Additive v8 pilot. No stock renderer, physical body or placement is changed.
#include "StandDisplay.h"
#include "Broadleaf.h"
#include "UplandInputs.h"
#include <type_traits>
#include "ValleyStand.h"
#include "../Biosphere/RegionalUE.h"
#include "../CoveSelection.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/AssetManager.h"
#include "../../Landscape/LivingLandscape.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MaterialShared.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/Parse.h"
#include "SceneInterface.h"

namespace Verdant::Arbor::Pilot
{
using FCanopy=UHierarchicalInstancedStaticMeshComponent;

struct FFamily
{
    uint32 Code=0,Hash=0;
    FAsset Art;
    const Stand::CrownMesh* Crown=nullptr;
    FSoftObjectPath ShootMask;
    TArray<FTransform> Poses;
    TWeakObjectPtr<FCanopy> Component;
    TWeakObjectPtr<UMaterialInstanceDynamic> Surface;
    int32 Count=0;
    bool RequestedShaders=false;

    UMaterialInterface* ResolveSurface(UStaticMesh& Mesh) const
    {
        auto* Base=Mesh.GetMaterial(0);
        if (!Base || Base!=Art.Material.ResolveObject()) return nullptr;
        return ShootMask.IsNull() ? Base : Cast<UMaterialInterface>(ShootMask.ResolveObject());
    }
};

static bool Current(AIsland& Island,const FRegion& Key,const Regional::Ticket& Input,bool Connected)
{
    if (!Island.Ready || !Island.GetRootComponent() || !Island.GetWorld() ||
        !Island.GetWorld()->Scene || Island.GetNetMode()!=NM_Standalone ||
        Key.RecipeVersion!=8 || !Key.World.IsValid() || Region(Island)!=Key) return false;
    const auto* Source=Island.ReadyValley();
    const auto& Id=Key.World;
    return Source && Source->Digest==Key.TerrainDigest &&
        (Connected ? UplandGrant(Input,*Source,{Id.A,Id.B,Id.C,Id.D},uint64(Key.AuthoredRevision)) :
            CurrentGrant(Input,*Source,{Id.A,Id.B,Id.C,Id.D},uint64(Key.AuthoredRevision))) &&
        Input.Tile.Field.Seed==uint32(Key.Seed) && Input.Tile.Field.Radius==Key.RadiusM &&
        Input.Tile.Field.Relief==Key.ReliefM;
}

enum class EReadiness { Pending, Ready, Failed };

static EReadiness CheckArt(FFamily& F,UWorld& W)
{
    auto* Mesh=Cast<UStaticMesh>(F.Art.Mesh.ResolveObject());
    if (!Mesh) return EReadiness::Failed;
    if (Mesh->IsCompiling()) return EReadiness::Pending;
    auto* Mat=F.ResolveSurface(*Mesh);
    const auto* Expected=Stand::MeshFor(F.Code);
    if (!Expected || !Mat ||
        !Mesh->HasValidRenderData(true) || Mesh->GetNumLODs()!=4) return EReadiness::Failed;
    const auto* Triangles=Expected->Triangles;
    if (F.Crown)
    {
        if (F.Crown->Code!=F.Code) return EReadiness::Failed;
        Triangles=F.Crown->Triangles;
    }
    for (int32 L=0;L<4;++L)
        if (Mesh->GetNumSections(L)!=1 || Mesh->GetNumTriangles(L)!=int32(Triangles[L]))
            return EReadiness::Failed;
    auto* Resource=Mat->GetMaterialResource(W.Scene->GetShaderPlatform());
    if (!Resource) return EReadiness::Pending;
#if WITH_EDITOR
    if (!Resource->GetCompileErrors().IsEmpty()) return EReadiness::Failed;
    if (!Resource->IsGameThreadShaderMapComplete() && !F.RequestedShaders)
    {
        F.RequestedShaders=true;
        Resource->SubmitCompileJobs_GameThread(EShaderCompileJobPriority::Normal);
    }
    if (Mat->IsCompiling()) return EReadiness::Pending;
#endif
    const auto* Map=Resource->GetGameThreadShaderMap();
    if (!Resource->IsGameThreadShaderMapComplete() || !Map || !Map->IsValidForRendering())
        return EReadiness::Pending;
    return EReadiness::Ready;
}

struct FDisplay
{
    TWeakObjectPtr<AIsland> Land;
    FTransform Origin=FTransform::Identity;
    FRegion Key;
    Regional::Ticket Input{};
    TSharedPtr<FStreamableHandle> Load;
    TArray<FFamily> Families;
    double StartTime=FPlatformTime::Seconds();
    int32 Built=0,Total=0,Skipped=0,Samples=0;
    bool Shown=false,Released=false;
    const EStandArea Area;
    bool Connected=false;

    explicit FDisplay(EStandArea InArea) : Area(InArea) {}
    const TCHAR* Label() const
    {
        if (Connected) return TEXT("V8_UPLAND");
        return Area==EStandArea::Extension ? TEXT("V8_EXT") : TEXT("V8");
    }

    template<class TBatch>
    bool Copy(AIsland& Island,const TBatch& Batch,const TMap<uint64,FTransform>& Proxies)
    {
        Land=&Island;
        Origin=Island.GetActorTransform();
        Key=Region(Island);
        Input=Batch.Input;
        if constexpr (std::is_same_v<TBatch,Regional::RegionalBatch>)
        {
            Connected=true;
            if (Area!=EStandArea::Extension || !ValidUpland(Batch,Proxies.Num())) return false;
        }
        else if (!ValidBatch(Batch,Area)) return false;
        if (!Current(Island,Key,Input,Connected)) return false;
        TSet<uint64> Seen;
        TArray<FSoftObjectPath> Paths;
        const bool Upland=Island.IsVerdantUplands() && Area==EStandArea::Opening &&
            Input.TerrainRevision==Regional::UplandProducer && Input.Rules==Regional::Revision;
        bool Crowns=(Island.IsVerdantCove() || Upland) && GetDefault<ULivingLandscape>()->bCoveCrowns;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (FApp::IsUnattended() && FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest")) &&
            FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
        {
            Crowns|=FParse::Param(FCommandLine::Get(),TEXT("ArborCoveCrowns"));
            if (FParse::Param(FCommandLine::Get(),TEXT("CoveCrownControl"))) Crowns=false;
        }
#endif
        Crowns=Crowns && (Upland || Input.TerrainRevision==Regional::EastCove) &&
            CoveSelection::Matches(int32(Input.Tile.Field.Seed),uint32(Input.Terrain));
        bool Variety=GetDefault<ULivingLandscape>()->bCoveVariety;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        const TCHAR* Cmd=FCommandLine::Get();
        if (FApp::IsUnattended() && FParse::Param(Cmd,TEXT("WaymarkTest")) &&
            FParse::Param(Cmd,TEXT("RenderOffscreen")) && FParse::Param(Cmd,TEXT("BookRoute")) &&
            FParse::Param(Cmd,TEXT("SaveToUserDir")))
        {
            if (FParse::Param(Cmd,TEXT("ArborVariety"))) Variety=true;
            if (FParse::Param(Cmd,TEXT("ArborParentControl"))) Variety=false;
        }
#endif
        Variety=Variety && Crowns && Area==EStandArea::Opening &&
            (Upland || Key.TerrainDigest==CoveSelection::Birch.Digest || Key.TerrainDigest==CoveSelection::Bluff.Digest);
        for (const auto& Group : Batch.Groups())
        {
            const Stand::FStandGroup Binding(Group.Form);
            const auto* Art=Binding.Descriptor();
            if (!Art) return false;
            FFamily F;
            F.Code=Group.Form;
            F.Art=*Art;
            F.Poses.Reserve(Group.Count);
            TArray<uint64> Granted;
            for (const auto& Tree : Batch.Trees().subspan(Group.First,Group.Count))
            {
                if (Seen.Contains(Tree.Id)) return false;
                Seen.Add(Tree.Id);
                const FTransform* Proxy=Proxies.Find(Tree.Id);
                if (!Proxy && Art->Intent==EIntent::ExistingProxy)
                {
                    if (Area==EStandArea::Extension) return false;
                    ++Skipped;
                    continue;
                }
                // The pilot owns live mask/contact admission. Check the centre,
                // family and full authorized pose again before copying.
                const auto Candidate=Connected ? Regional::TrunkCandidate(Key,Tree,*Art,Input) :
                    Regional::TrunkCandidate(Key,Tree,*Art);
                const auto Site=Sample(Island,FVector2D(Tree.X,Tree.Y));
                if (!Candidate || !Site || !Binding.Matches(*Candidate,*Site,Proxy)) return false;
                F.Poses.Add(Candidate->IslandCm);
                if (Variety) Granted.Add(Tree.Id);
                F.Hash=FCrc::MemCrc32(&Tree.Id,sizeof(Tree.Id),F.Hash);
                const FMatrix Matrix=Candidate->IslandCm.ToMatrixWithScale();
                F.Hash=FCrc::MemCrc32(Matrix.M,sizeof(Matrix.M),F.Hash);
            }
            if (F.Poses.IsEmpty()) continue;
            if (Crowns && F.Code==101)
            {
                F.ShootMask=FSoftObjectPath(TEXT("/Game/UnwrittenLands/Verdant/Arbor/M_RedSpruceCove.M_RedSpruceCove"));
                Paths.AddUnique(F.ShootMask);
            }
            if (Crowns && F.Code==202)
            {
                F.Art.Mesh=FSoftObjectPath(TEXT("/Game/UnwrittenLands/Verdant/Arbor/SM_SugarMapleCove_Vault.SM_SugarMapleCove_Vault"));
            }
            // Split only the accepted poses. Slot zero keeps the actual
            // parent mesh, including the existing Cove Vault override.
            if (Variety)
            {
                if (Granted.Num()!=F.Poses.Num()) return false;
                UE_LOG(LogTemp,Display,TEXT("ARBOR A4 original=%u poses=%08x"),F.Code,F.Hash);
                if (F.Code==202 || F.Code==203 || F.Code==302)
                {
                    FFamily Slots[3];
                    for (int32 I=0;I<Granted.Num();++I)
                    {
                        const auto* Crown=Stand::CrownFor(F.Code,Granted[I]);
                        const uint32 Slot=Crown ? Crown->Slot : 0u;
                        if (Slot>=3u) return false;
                        auto& S=Slots[Slot];
                        S.Crown=Crown;
                        S.Poses.Add(F.Poses[I]);
                        S.Hash=FCrc::MemCrc32(&Granted[I],sizeof(uint64),S.Hash);
                        const FMatrix Matrix=F.Poses[I].ToMatrixWithScale();
                        S.Hash=FCrc::MemCrc32(Matrix.M,sizeof(Matrix.M),S.Hash);
                    }
                    for (auto& S : Slots)
                    {
                        if (S.Poses.IsEmpty()) continue;
                        S.Code=F.Code;
                        S.Art=F.Art;
                        if (S.Crown)
                        {
                            const FString Item=FString::Printf(TEXT("SM_Broadleaf_%s"),UTF8_TO_TCHAR(S.Crown->Name));
                            S.Art.Mesh=FSoftObjectPath(FString::Printf(TEXT("/Game/UnwrittenLands/Verdant/Arbor/%s.%s"),*Item,*Item));
                        }
                        S.Count=S.Poses.Num();
                        Total+=S.Count;
                        Paths.AddUnique(S.Art.Mesh);
                        Paths.AddUnique(S.Art.Material);
                        Families.Add(MoveTemp(S));
                    }
                    continue;
                }
            }
            F.Count=F.Poses.Num();
            Total+=F.Count;
            Paths.AddUnique(F.Art.Mesh);
            Paths.AddUnique(F.Art.Material);
            Families.Add(MoveTemp(F));
        }
        if (Paths.IsEmpty() || (Connected && (Skipped || Total!=17 || Families.Num()!=5))) return false;
        Load=UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
        return Load.IsValid();
    }

    bool Build(AIsland& Island,FFamily& F)
    {
        const double Begin=FPlatformTime::Seconds();
        auto* Mesh=Cast<UStaticMesh>(F.Art.Mesh.ResolveObject());
        auto* Parent=Mesh ? F.ResolveSurface(*Mesh) : nullptr;
        if (!Parent) return false;
        auto* Mat=UMaterialInstanceDynamic::Create(Parent,&Island);
        if (!Mat) return false;
        if (!F.ShootMask.IsNull()) Mat->CopyMaterialUniformParameters(Mesh->GetMaterial(0));
        F.Surface=Mat;
        auto* Group=NewObject<FCanopy>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);
        F.Component=Group;
        Group->SetupAttachment(Island.GetRootComponent());
        Group->SetVisibility(false);
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetCanEverAffectNavigation(false);
        Group->SetStaticMesh(Mesh);
        Group->SetMaterial(0,Mat);
        Group->SetCastShadow(true);
        Group->SetEvaluateWorldPositionOffset(true);
        Group->SetLODDistanceScale(.72f);
        Group->SetBoundsScale(1.08f);
        Group->SetCullDistances(28000,35000);
        Group->SetWorldPositionOffsetDisableDistance(FMath::RoundToInt(
            100.f*FMath::Clamp(Island.CanopyMotionDistance,0.f,350.f)));
        Group->InstancingRandomSeed=int32(Coast::Scramble(uint32(Key.Seed)^F.Code)&0x7ffffffeu)+1;
        Group->RegisterComponent();
        if (!Group->IsRegistered() || Group->GetAttachParent()!=Island.GetRootComponent() ||
            !Group->GetRelativeTransform().Equals(FTransform::Identity)) return false;
        Group->AddInstances(F.Poses,false,false,false);
        if (Group->GetInstanceCount()!=F.Count) return false;
        for (int32 I=0;I<F.Count;++I)
        {
            FTransform Actual;
            if (!Group->GetInstanceTransform(I,Actual) || !Actual.Equals(F.Poses[I],.001)) return false;
        }
        F.Poses.Empty();
        if (!F.ShootMask.IsNull())
            UE_LOG(LogTemp,Display,TEXT("ARBOR %s shoots=%s form=%u"),Label(),*Parent->GetName(),F.Code);
        UE_LOG(LogTemp,Display,TEXT("ARBOR %s group=%u mesh=%s count=%d poses=%08x build_ms=%.3f"),
            Label(),F.Code,*Mesh->GetName(),F.Count,F.Hash,1000.*(FPlatformTime::Seconds()-Begin));
        return true;
    }

    bool Advance(const FLinearColor& Wind,float Epoch,float Response,float Wetness)
    {
        auto* Island=Land.Get();
        if (Released || !Island || !Current(*Island,Key,Input,Connected) || !Island->GetActorTransform().Equals(Origin) ||
            !Load || Load->WasCanceled() ||
            !FMath::IsFinite(Wind.R) || !FMath::IsFinite(Wind.G) || !FMath::IsFinite(Wind.B) ||
            !FMath::IsFinite(Epoch) || !FMath::IsFinite(Response) || !FMath::IsFinite(Wetness)) return false;
        if (!Shown)
        {
            if (FPlatformTime::Seconds()-StartTime>60.) return false;
            if (!Load->HasLoadCompleted()) return true;
            // Submit at most one group at a time. Never expose a partial set.
            if (Built<Families.Num())
            {
                auto& F=Families[Built];
                const EReadiness State=CheckArt(F,*Island->GetWorld());
                if (State==EReadiness::Failed) return false;
                if (State==EReadiness::Pending) return true;
                if (!Build(*Island,F)) return false;
                ++Built;
            }
        }
        bool Pending=Built<Families.Num();
        for (int32 I=0;I<Built;++I)
        {
            auto& F=Families[I];
            auto* G=F.Component.Get();
            auto* M=F.Surface.Get();
            if (!G || !M || !G->IsRegistered() || G->GetCollisionEnabled()!=ECollisionEnabled::NoCollision ||
                G->GetInstanceCount()!=F.Count || G->IsVisible()!=Shown || G->GetMaterial(0)!=M ||
                G->GetAttachParent()!=Island->GetRootComponent()) return false;
            if (!Shown)
            {
                if (G->IsAsyncBuilding() || !G->IsTreeFullyBuilt()) Pending=true;
                if (G->IsPSOPrecaching() && G->CheckPSOPrecachingAndBoostPriority()) Pending=true;
            }
            M->SetVectorParameterValue(TEXT("Wind"),Wind);
            M->SetScalarParameterValue(TEXT("Epoch"),Epoch);
            M->SetScalarParameterValue(TEXT("Response"),Response);
            M->SetScalarParameterValue(TEXT("Wetness"),Wetness);
        }
        if (Pending) return true;
        if (!Shown)
        {
            // A previously staged family may have lost its shader map or
            // been rebound while another family streamed. Verify as a unit.
            for (auto& F:Families)
            {
                const EReadiness State=CheckArt(F,*Island->GetWorld());
                if (State==EReadiness::Failed || F.Component->GetStaticMesh()!=F.Art.Mesh.ResolveObject())
                    return false;
                if (State==EReadiness::Pending) return true;
            }
            for (auto& F:Families) F.Component->SetVisibility(true);
            Shown=true;
            UE_LOG(LogTemp,Display,TEXT("ARBOR %s READY total=%d groups=%d skipped=%d digest=%08x producer=%08x elapsed=%.3f"),
                Label(),Total,Families.Num(),Skipped,Key.TerrainDigest,Input.TerrainRevision,FPlatformTime::Seconds()-StartTime);
        }
        ++Samples;
        return true;
    }

    void Release(const TCHAR* Why)
    {
        if (Released) return;
        Released=true;
        for (auto& F:Families) if (F.Component.IsValid()) F.Component->DestroyComponent();
        if (Load && !Load->HasLoadCompleted()) Load->CancelHandle();
        Load.Reset();
        UE_LOG(LogTemp,Display,TEXT("ARBOR %s end=%s visible=%d total=%d samples=%d built=%d"),
            Label(),Why,Shown,Total,Samples,Built);
        Shown=false;
    }

    ~FDisplay() { if (!Released && IsInGameThread()) Release(TEXT("owner")); }
};

template<class TBatch>
static TSharedPtr<FDisplay> StageArea(AIsland& Island,const TBatch& Batch,
    const TMap<uint64,FTransform>& ProxyIslandCm,EStandArea Area)
{
    check(IsInGameThread());
    auto D=MakeShared<FDisplay>(Area);
    if (!D->Copy(Island,Batch,ProxyIslandCm))
    {
        D->Release(TEXT("rejected"));
        return {};
    }
    UE_LOG(LogTemp,Display,TEXT("ARBOR %s stage=%d skipped=%d groups=%d copy_ms=%.3f"),
        D->Label(),D->Total,D->Skipped,D->Families.Num(),1000.*(FPlatformTime::Seconds()-D->StartTime));
    return D;
}

TSharedPtr<FDisplay> Stage(AIsland& Island,const Regional::PilotBatch& Batch,
    const TMap<uint64,FTransform>& ProxyIslandCm)
{
    return StageArea(Island,Batch,ProxyIslandCm,EStandArea::Opening);
}

TSharedPtr<FDisplay> StageExtension(AIsland& Island,const Regional::PilotBatch& Batch,
    const TMap<uint64,FTransform>& ProxyIslandCm)
{
    return StageArea(Island,Batch,ProxyIslandCm,EStandArea::Extension);
}

TSharedPtr<FDisplay> StageUpland(AIsland& Island,const Regional::RegionalBatch& Batch,
    const TMap<uint64,FTransform>& ProxyIslandCm)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    check(IsInGameThread());
    const TCHAR* Cmd=FCommandLine::Get();
    int32 WorldSeed=0;
    if (FParse::Value(Cmd,TEXT("ValleySeed="),WorldSeed) && WorldSeed==205 &&
        FParse::Param(Cmd,TEXT("ValleyForest")) && FApp::IsUnattended() && FParse::Param(Cmd,TEXT("WaymarkTest")) &&
        FParse::Param(Cmd,TEXT("RenderOffscreen")) && FParse::Param(Cmd,TEXT("SaveToUserDir")) &&
        FParse::Param(Cmd,TEXT("VerdantGenesis")) && FParse::Param(Cmd,TEXT("ValleyUplands")) &&
        FParse::Param(Cmd,TEXT("ValleyPilot")) && FParse::Param(Cmd,TEXT("UplandStand")) &&
        !FParse::Param(Cmd,TEXT("LoadWaymark")) && !FParse::Param(Cmd,TEXT("ValleyCove")))
        return StageArea(Island,Batch,ProxyIslandCm,EStandArea::Extension);
#endif
    return {};
}

bool Refresh(TSharedPtr<FDisplay>& Display,const FLinearColor& Wind,float Epoch,float Response,float Wetness)
{
    check(IsInGameThread());
    if (!Display) return false;
    if (Display->Advance(Wind,Epoch,Response,Wetness)) return true;
    Display->Release(TEXT("fallback"));
    Display.Reset();
    return false;
}

bool Visible(const TSharedPtr<FDisplay>& Display)
{
    check(IsInGameThread());
    return Display && Display->Shown;
}

void Retire(TSharedPtr<FDisplay>& Display)
{
    check(IsInGameThread());
    if (Display) Display->Release(TEXT("travel"));
    Display.Reset();
}
}
