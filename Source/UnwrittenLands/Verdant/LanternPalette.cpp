#include "LanternPalette.h"
#include <type_traits>
#include "LanternRules.h"
#include "Terra/Valley.h"
#include "../Horizon.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Engine/Texture.h"
#include "ProceduralMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Engine/World.h"
#include "Misc/PackageName.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Animation/TransformProviderData.h"
#include "DynamicWindSubsystem.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif
namespace Verdant::Lantern
{
namespace Paths {
inline constexpr TCHAR FoliageCollection[]=TEXT("/Game/MSPresets/MS_Foliage_Material/MaterialParameterCollection/MPC_GlobalFoliageActor");
#include "LanternAssets.inl"
inline constexpr const TCHAR* Aspen[]={TEXT("/Game/Megaplant_Library/Tree_European_Aspen/Tree_European_Aspen_01/Tree_European_Aspen_01_A"),TEXT("/Game/Megaplant_Library/Tree_European_Aspen/Tree_European_Aspen_01/Tree_European_Aspen_01_B"),TEXT("/Game/Megaplant_Library/Tree_European_Aspen/Tree_European_Aspen_01/Tree_European_Aspen_01_C")};
inline constexpr const TCHAR* AspenSapling[]={TEXT("/Game/Megaplant_Library/Tree_European_Aspen/Tree_European_Aspen_01/Tree_European_Aspen_01_D")};
inline constexpr TCHAR GroundVariant[]=TEXT("/Game/Foundry/RuntimeTerrain/MI_LanternWildwoodGround");
inline constexpr TCHAR Floor[]=TEXT("/Game/Foundry/Scans/Floor/wjvpaff_tier_1/Materials/MI_wjvpaff");
inline constexpr TCHAR Base[]=TEXT("/Game/Foundry/Scans/Floor/wjvpaff_tier_1/Textures/T_wjvpaff_4K_B");
inline constexpr TCHAR Normal[]=TEXT("/Game/Foundry/Scans/Floor/wjvpaff_tier_1/Textures/T_wjvpaff_4K_N");
inline constexpr TCHAR Pack[]=TEXT("/Game/Foundry/Scans/Floor/wjvpaff_tier_1/Textures/T_WildwoodLantern_ORH");
inline constexpr TCHAR CliffBase[]=TEXT("/Game/Foundry/Scans/Cliff/xibjbg3_tier_1/Textures/T_xibjbg3_4K_B");
inline constexpr TCHAR CliffNormal[]=TEXT("/Game/Foundry/Scans/Cliff/xibjbg3_tier_1/Textures/T_xibjbg3_4K_N");
inline constexpr TCHAR CliffPack[]=TEXT("/Game/Foundry/Scans/Cliff/xibjbg3_tier_1/Textures/T_WildwoodLantern_CliffORH");
}
TArrayView<const TCHAR* const> Palette(Kind Role)
{
    using namespace Paths;
    switch (Role) {
    case Kind::Alder:return MakeArrayView(Alder); case Kind::Spruce:return MakeArrayView(Spruce);
    case Kind::Sapling:return MakeArrayView(Sapling); case Kind::SpruceSapling:return MakeArrayView(SpruceSapling);
    case Kind::Grass:return MakeArrayView(Grass); case Kind::Fern:return MakeArrayView(Fern);
    case Kind::Flower:return MakeArrayView(Flower); case Kind::Moss:return MakeArrayView(Moss);
    case Kind::Roots:return MakeArrayView(Roots); case Kind::Stone:return MakeArrayView(Stone);
    case Kind::Cliff:return MakeArrayView(Cliff); case Kind::Stump:return MakeArrayView(Stump);
    case Kind::Log:return MakeArrayView(Log); case Kind::Twig:return MakeArrayView(Twig); case Kind::Litter:return MakeArrayView(Trail);
    case Kind::Aspen:return MakeArrayView(Aspen); case Kind::AspenSapling:return MakeArrayView(AspenSapling);
    case Kind::Unsupported:return {};
    }
    return {};
}
TCHAR const* Package(Kind Role,uint64 Key)
{
    const auto Options=Palette(Role);
    Key=Rules::Mix(Key);
    return Options.IsEmpty()?nullptr:Options[Key%uint64(Options.Num())];
}
template<class T> T* Asset(const TCHAR* PackagePath)
{
    if (!PackagePath) return nullptr;
    const FString P(PackagePath);
    const FString Object=P+TEXT(".")+FPackageName::GetShortName(P);
    static TMap<FString,TWeakObjectPtr<T>> Cache;
    if (const auto* Entry=Cache.Find(Object); Entry && Entry->IsValid()) return Entry->Get();
    auto* Loaded=LoadObject<T>(nullptr,*Object);
    if (Loaded) Cache.Add(Object,Loaded);
    return Loaded;
}
// Use the plugin's concrete reflected provider through UE's public provider
// abstraction. Its experimental concrete header exposes shader-private types
// that game modules need not depend upon.
UTransformProviderData* WindProvider(UObject* Outer)
{
    auto* Type=LoadClass<UTransformProviderData>(nullptr,TEXT("/Script/DynamicWind.DynamicWindData"));
    return Type ? NewObject<UTransformProviderData>(Outer,Type) : nullptr;
}
// The plugin exposes individually exported methods but its subsystem's
// generated class symbol is not part of the installed public ABI. Resolve
// that concrete class through the public world-subsystem registry instead.
UDynamicWindSubsystem* DynamicWind(UWorld* World)
{
    auto* Type=LoadClass<UWorldSubsystem>(nullptr,TEXT("/Script/DynamicWind.DynamicWindSubsystem"));
    return Type && World ? static_cast<UDynamicWindSubsystem*>(World->GetSubsystemBase(Type)) : nullptr;
}
UMaterialInterface* StaticSourceMaterial(UMaterialInterface* Original)
{
    if (!Original) return nullptr;
    // The independently authored source-only preview remains selectable
    // without a wind derivative; a private derived-master presence requires
    // all exact copied Alder slots, never a partially installed fallback.
    if (!Original->GetPathName().StartsWith(TEXT("/Game/BlackAlder/Materials/SimpleWind/")) ||
        !FPackageName::DoesPackageExist(TEXT("/Game/BlackAlder/RuntimeWind/MA_Foliage"))) return Original;
    const FString Package=FString(TEXT("/Game/BlackAlder/RuntimeWind/"))+Original->GetName();
    auto* Derived=Asset<UMaterialInterface>(*Package);
    return Derived && Derived->GetBlendMode()==Original->GetBlendMode() ? Derived : nullptr;
}
bool StaticSourceMaterialsMatch(const UStaticMeshComponent& Component)
{
    const auto* Mesh=Component.GetStaticMesh().Get();
    if (!Mesh) return false;
    for (int32 I=0;I<Mesh->GetStaticMaterials().Num();++I)
    {
        auto* Expected=StaticSourceMaterial(Mesh->GetMaterial(I));
        if (!Expected || Component.GetMaterial(I)!=Expected) return false;
    }
    return true;
}
bool BindStaticSourceMaterials(UStaticMeshComponent& Component)
{
    const auto* Mesh=Component.GetStaticMesh().Get();
    if (!Mesh) return false;
    for (int32 I=0;I<Mesh->GetStaticMaterials().Num();++I)
    {
        auto* Original=Mesh->GetMaterial(I);
        auto* Expected=StaticSourceMaterial(Original);
        if (!Expected) return false;
        if (Expected!=Original)
        {
            Component.SetMaterial(I,Expected);
            if (FParse::Param(FCommandLine::Get(),TEXT("LanternTwinSmoke")))
                UE_LOG(LogTemp,Display,TEXT("LANTERN_ALDER_WIND_SLOT mesh=%s slot=%d original=%s runtime=%s"),*Mesh->GetPathName(),I,*Original->GetPathName(),*Expected->GetPathName());
        }
    }
    return StaticSourceMaterialsMatch(Component);
}
void ConfigureStaticRendering(UStaticMeshComponent& Component,UStaticMesh* Mesh)
{
    if (!Mesh) return;
    // UE5.9 FNaniteResourcesHelper checks IsForceDisableNanite before its
    // Nanite material audit, and HISM delegates to the static mesh proxy.
    // Preserve the actual authored material (including translucent grass);
    // its regular authored fallback representation remains visible.
    bool bRegular=false;
    for (const FStaticMaterial& Slot:Mesh->GetStaticMaterials())
    {
        const UMaterialInterface* Mat=Slot.MaterialInterface;
        if (!Mat) continue;
        const EBlendMode Blend=Mat->GetBlendMode();
        if (Blend!=BLEND_Opaque && Blend!=BLEND_Masked)
        {
            bRegular=true;
            if (FParse::Param(FCommandLine::Get(),TEXT("LanternTwinSmoke")))
                UE_LOG(LogTemp,Display,TEXT("LANTERN_STATIC_BLEND mesh=%s material=%s blend=%u regular=1"),*Mesh->GetPathName(),*Mat->GetPathName(),unsigned(Blend));
        }
    }
    Component.SetForceDisableNanite(bRegular);
    check(Component.IsForceDisableNanite()==bRegular);
}
bool AspenTrialRequested()
{
    return FParse::Param(FCommandLine::Get(),TEXT("LanternAspenTrial"));
}
bool CanUseAspenYoung(double StockHeightCm)
{
    if (!AspenTrialRequested() || StockHeightCm<=0.) return false;
    const auto* Mesh=Asset<USkeletalMesh>(Paths::AspenSapling[0]);
    if (!Mesh || !Mesh->GetBounds().GetBox().IsValid) return false;
    const double Height=Mesh->GetBounds().GetBox().GetSize().Z;
    return Height>0. && Height<=StockHeightCm*2.4 && Height>=StockHeightCm*.6;
}
bool Available()
{
    // Private binary content stays absent from public/CI checkouts. All exact
    // palette dependencies must be present before admitting a comparison.
    for (unsigned I=unsigned(Kind::Alder);I<=unsigned(Kind::Litter);++I)
        for (const TCHAR* Path:Palette(Kind(I))) if (!FPackageName::DoesPackageExist(Path)) return false;
    if (AspenTrialRequested())
        for (const auto Role:{Kind::Aspen,Kind::AspenSapling})
            for (const TCHAR* Path:Palette(Role)) if (!FPackageName::DoesPackageExist(Path)) return false;
    return FPackageName::DoesPackageExist(Paths::GroundVariant) && FPackageName::DoesPackageExist(Paths::Floor) && FPackageName::DoesPackageExist(Paths::Base) &&
        FPackageName::DoesPackageExist(Paths::Normal) && FPackageName::DoesPackageExist(Paths::Pack) &&
        FPackageName::DoesPackageExist(Paths::CliffBase) && FPackageName::DoesPackageExist(Paths::CliffNormal) && FPackageName::DoesPackageExist(Paths::CliffPack) &&
        FPackageName::DoesPackageExist(Paths::FoliageCollection);
}
bool Validate()
{
    if (!Available()) return false;
    for (unsigned I=unsigned(Kind::Alder);I<=unsigned(Kind::Litter);++I)
    {
        const Kind Role=Kind(I);
        for (const TCHAR* Path:Palette(Role))
        {
            if (Role==Kind::Spruce || Role==Kind::SpruceSapling)
            {
                auto* Mesh=Asset<USkeletalMesh>(Path);
                if (!Mesh || !Mesh->GetBounds().GetBox().IsValid) return false;
            }
            else
            {
                auto* Mesh=Asset<UStaticMesh>(Path);
                if (!Mesh || !Mesh->GetBoundingBox().IsValid || !Mesh->GetMaterial(0)) return false;
                for (int32 Slot=0;Slot<Mesh->GetStaticMaterials().Num();++Slot)
                    if (!StaticSourceMaterial(Mesh->GetMaterial(Slot))) return false;
            }
        }
    }
    if (AspenTrialRequested())
        for (const auto Role:{Kind::Aspen,Kind::AspenSapling})
            for (const TCHAR* Path:Palette(Role)) if (!Asset<USkeletalMesh>(Path)) return false;
#if WITH_EDITOR
    // All required meshes must finish before replacing any stock artwork.
    FAssetCompilingManager::Get().FinishAllCompilation();
#endif
    if (AspenTrialRequested())
    {
        for (const auto Role:{Kind::Aspen,Kind::AspenSapling})
            for (const TCHAR* Path:Palette(Role))
            {
                const auto* Mesh=Asset<USkeletalMesh>(Path);
                if (!Mesh || Mesh->IsCompiling() || !Mesh->GetBounds().GetBox().IsValid ||
                    !Mesh->GetResourceForRendering() || !Mesh->GetResourceForRendering()->HasValidNaniteData() ||
                    Mesh->GetMaterials().IsEmpty()) return false;
                for (const auto& Mat:Mesh->GetMaterials()) if (!Mat.MaterialInterface) return false;
            }
        UE_LOG(LogTemp,Display,TEXT("LANTERN_ASPEN_TRIAL explicit=1 native_meshes=4"));
    }
    return Asset<UMaterialInterface>(Paths::GroundVariant) && Asset<UMaterialInterface>(Paths::Floor) && Asset<UTexture>(Paths::Base) &&
        Asset<UTexture>(Paths::Normal) && Asset<UTexture>(Paths::Pack) &&
        Asset<UTexture>(Paths::CliffBase) && Asset<UTexture>(Paths::CliffNormal) && Asset<UTexture>(Paths::CliffPack) &&
        Asset<UMaterialParameterCollection>(Paths::FoliageCollection);
}
Kind ForName(const FString& Raw)
{
    // Closed list of the existing landscape role keys. Unknown roles remain
    // visible and are counted as gaps (never silently rendered as grass).
    if (Raw==TEXT("Sapling")) return Kind::Sapling;
    if (Raw==TEXT("Snag")) return Kind::Stump;
    if (Raw==TEXT("Deadfall") || Raw==TEXT("Crook") || Raw==TEXT("Splitwood") || Raw==TEXT("Brushwood") || Raw==TEXT("Wrack")) return Kind::Log;
    if (Raw==TEXT("Scarp") || Raw==TEXT("Arch") || Raw==TEXT("Stack")) return Kind::Cliff;
    if (Raw==TEXT("Shale") || Raw==TEXT("SlateFans") || Raw==TEXT("Washstones") || Raw==TEXT("QuartzChips")) return Kind::Stone;
    if (Raw==TEXT("Moss")) return Kind::Moss;
    if (Raw==TEXT("Fern") || Raw==TEXT("Vale_SpringVase") || Raw==TEXT("Vale_HollowVase") ||
        Raw==TEXT("Vale_CopperCurl") || Raw==TEXT("Vale_ForkedFan")) return Kind::Fern;
    if (Raw==TEXT("Yarrow") || Raw==TEXT("Fireweed") || Raw==TEXT("Vale_HoneyRay") || Raw==TEXT("Vale_AmberRay") ||
        Raw==TEXT("Vale_MistBell") || Raw==TEXT("Vale_TideBell") || Raw==TEXT("Vale_VioletSpire") || Raw==TEXT("Vale_SnowStar")) return Kind::Flower;
    if (Raw==TEXT("Oat") || Raw==TEXT("Fescue") || Raw==TEXT("Sedge") || Raw==TEXT("Lyme") ||
        Raw==TEXT("Vale_SilverAir") || Raw==TEXT("Vale_AutumnAir") || Raw==TEXT("Vale_SeaComb") || Raw==TEXT("Vale_PaleComb") ||
        Raw==TEXT("Vale_BronzeDrop") || Raw==TEXT("Vale_GreenDrop") || Raw==TEXT("Vale_HillTuft") || Raw==TEXT("Vale_LowTuft")) return Kind::Grass;
    // No scanned individual leaves, fungus, bilberry, sorrel, reeds, or
    // woody shrub library is in the original preview: retain the real ecology.
    return Kind::Unsupported;
}
Kind ForUnderwood(unsigned Code)
{
    switch(Code)
    {
    case 408: return Kind::Twig;
    case 411: return Kind::Moss;
    case 412: case 413: return Kind::Sapling;
    case 414: case 441: case 442: case 443: case 444: return Kind::SpruceSapling;
    case 503: case 504: return Kind::Fern;
    case 518: case 433: case 434: return Kind::Grass;
    // Keep the actual split-qualified ForkedTwig (407) until its source
    // scan fracture can be qualified. Unmatched leaves and shrubs remain stock.
    default:return Kind::Unsupported;
    }
}
UStaticMesh* Static(Kind Role,uint64 Key)
{
    return Role==Kind::Unsupported || Role==Kind::Spruce || Role==Kind::SpruceSapling || Role==Kind::Aspen || Role==Kind::AspenSapling ? nullptr : Asset<UStaticMesh>(Package(Role,Key));
}
UStaticMesh* StaticYoung(double StockHeightCm,uint64 Key)
{
    TArray<UStaticMesh*> Options; UStaticMesh* Nearest=nullptr; double Error=1.e30;
    for (const TCHAR* Path:Palette(Kind::Sapling)) if (auto* M=Asset<UStaticMesh>(Path))
    {
        const double Height=M->GetBoundingBox().GetSize().Z;
        const double Ratio=StockHeightCm/FMath::Max(1.,Height);
        if (Ratio>=.42 && Ratio<=2.4) Options.Add(M);
        const double D=FMath::Abs(FMath::Loge(FMath::Max(.0001,Ratio)));
        if (D<Error) {Error=D;Nearest=M;}
    }
    return Options.IsEmpty()?Nearest:Options[Rules::Mix(Key)%uint64(Options.Num())];
}
UStaticMesh* StaticGroundTwig(double TargetLengthCm,uint64 Key)
{
    // Stock underwood slot owns one HISM; use closest authored size rather
    // than fitting a tiny twig into an implausibly thick branch. The slot
    // remains one canonical contact group with original variation poses.
    UStaticMesh* Nearest=nullptr; double Error=1.e30;
    TArray<UStaticMesh*> Compatible;
    for (const TCHAR* Path:Palette(Kind::Twig))
        if (auto* Candidate=Asset<UStaticMesh>(Path))
        {
            const double Length=Candidate->GetBoundingBox().GetSize().Z;
            if (Length<=.01) continue;
            const double Ratio=TargetLengthCm/Length;
            if (Ratio>=.82 && Ratio<=1.22) Compatible.Add(Candidate);
            const double Delta=FMath::Abs(FMath::Loge(FMath::Max(.0001,Ratio)));
            if (Delta<Error) { Error=Delta; Nearest=Candidate; }
        }
    return Compatible.IsEmpty()?Nearest:Compatible[Rules::Mix(Key)%uint64(Compatible.Num())];
}
FTransform Fit(const FTransform& Original,const FBox& Old,const FBox& Art,bool Tree)
{
    const FVector A=Art.GetSize(),B=Old.GetSize();
    if (!Old.IsValid || !Art.IsValid || A.GetMin()<=.01 || B.GetMin()<=.01) return Original;
    FTransform Result=Original;
    if (Tree)
    {
        // Author trees use the ground-root pivot. Preserve stem contact and
        // yaw, scale uniformly to the canonical display height (no stretching).
        Result.SetScale3D(Original.GetScale3D()*(B.Z/A.Z));
        return Result;
    }
    // Canonical placement's bottom-center is authoritative, not the source
    // scan's off-centre scene pivot. Preserve the old fitted envelope.
    const FVector Ratios=B/A;
    const FVector Scale=Original.GetScale3D()*Rules::UniformCover(Ratios.X,Ratios.Y,Ratios.Z);
    const FVector SourceHeel(Old.GetCenter().X,Old.GetCenter().Y,Old.Min.Z);
    const FVector ArtHeel(Art.GetCenter().X,Art.GetCenter().Y,Art.Min.Z);
    Result.SetScale3D(Scale);
    Result.SetLocation(Original.TransformPosition(SourceHeel)-Result.TransformVector(ArtHeel));
    return Result;
}
bool TryFitGroundTwig(const FTransform& Original,const FBox& Old,const FBox& Art,FTransform& Out)
{
    // Native source dead branch has a longitudinal local Z axis. Rotate
    // that exact geometry onto the stock StormStick longitudinal X axis,
    // preserve the canonical contact point and original placement yaw.
    if (!Old.IsValid || !Art.IsValid || !Original.IsValid() || Old.GetSize().X<=.01 || Art.GetSize().Z<=.01) return false;
    const double Factor=Rules::TwigFitScale(Old.GetSize().X,Original.GetScale3D().X,Art.GetSize().Z);
    if (!FMath::IsFinite(Factor) || Factor<=0.) return false;
    const FQuat Rotate=Original.GetRotation()*FQuat(FVector::RightVector,PI*.5);
    const FVector OldHeel(Old.GetCenter().X,Old.GetCenter().Y,Old.Min.Z);
    // +X of the vertical mesh becomes -Z after the quarter turn.
    const FVector ArtHeel(Art.Max.X,Art.GetCenter().Y,Art.GetCenter().Z);
    Out=FTransform(Rotate,Original.TransformPosition(OldHeel),FVector(Factor));
    Out.AddToTranslation(-Out.TransformVector(ArtHeel));
    return Out.IsValid();
}
double DynamicWindAmplitude(UWorld* World)
{
    if (auto* Dynamic=DynamicWind(World)) return Dynamic->GetBlendedWindAmplitude();
    return -1.;
}
void ApplyWind(UWorld* World,const FVector2D& Wind,double ReferenceSpeed)
{
    if (auto* Dynamic=DynamicWind(World))
    {
        FDynamicWindParameters Parameters;
        Parameters.WindDirection=FVector(Wind.X,Wind.Y,0).GetSafeNormal();
        if (Parameters.WindDirection.IsNearlyZero()) Parameters.WindDirection=FVector::ForwardVector;
        Parameters.WindSpeed=float(Wind.Size());
        Parameters.WindAmplitude=Wind.IsNearlyZero()?0.f:1.f;
        Dynamic->UpdateWindParameters(Parameters);
    }
    // The actual BlackAlder SimpleWind material reads this source collection.
    // Retain authored parameter defaults at nominal site wind speed; scale
    // only the wind controls, never health, season, light or coloration.
    auto* Collection=Asset<UMaterialParameterCollection>(Paths::FoliageCollection);
    auto* Runtime=World && Collection ? World->GetParameterCollectionInstance(Collection) : nullptr;
    if (!Runtime) return;
    const float Ratio=float(FMath::Clamp(Wind.Size()/FMath::Max(.1,ReferenceSpeed),0.,3.));
    bool Found=false;
    const float Speed=Collection->GetScalarParameterDefaultValue(TEXT("Wind Speed"),Found);
    if (Found) Runtime->SetScalarParameterValue(TEXT("Wind Speed"),Speed*Ratio);
    const float Strength=Collection->GetScalarParameterDefaultValue(TEXT("Wind Strength"),Found);
    if (Found) Runtime->SetScalarParameterValue(TEXT("Wind Strength"),Strength*Ratio);
    // The actual authored MF_SimpleWind scalar is periodic turns. Native
    // graph audit: its horizontal rotation axis is cos/sin(1-Direction+.85);
    // positive rotation about that axis deflects +Z toward axis cross +Z.
    // Invert this phase so the trunk bends toward the actual world wind.
    Collection->GetScalarParameterDefaultValue(TEXT("Wind Direction"),Found);
    if (Found && !Wind.IsNearlyZero())
    {
        const double Bearing=FMath::Atan2(Wind.Y,Wind.X)/(2.*PI);
        const float AuthorTurns=float(FMath::Frac(.60-Bearing+2.));
        Runtime->SetScalarParameterValue(TEXT("Wind Direction"),AuthorTurns);
    }
}
void Record(const FString& Role,const FString& Asset,const TArray<FTransform>& Poses)
{
    if (!FParse::Param(FCommandLine::Get(),TEXT("LanternTwinSmoke"))) return;
    TMap<FIntPoint,int32> Cells;
    for (const auto& Pose:Poses)
    {
        const auto P=Pose.GetLocation();
        ++Cells.FindOrAdd(FIntPoint(FMath::FloorToInt(P.X/12800.),FMath::FloorToInt(P.Y/12800.)));
    }
    for (const auto& Cell:Cells)
        UE_LOG(LogTemp,Display,TEXT("LANTERN_REGION role=%s asset=%s cell=%d,%d count=%d"),*Role,*Asset,Cell.Key.X,Cell.Key.Y,Cell.Value);
}
UMaterialInterface* ComparisonFloor(UMaterialInterface* Canonical)
{
    // The dedicated private material derives from exactly the canonical Mulch
    // source. A different physical/art edition is not silently substituted.
    if (!Canonical || Canonical->GetPathName()!=TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Mulch/MI_Mulch.MI_Mulch")) return nullptr;
    return Asset<UMaterialInterface>(Paths::GroundVariant);
}
bool ConfigureFloor(UMaterialInstanceDynamic* Ground)
{
    float Primary=0.f, Relief=0.f;
    if (!Ground || Ground->Parent.Get()!=Asset<UMaterialInterface>(Paths::GroundVariant) ||
        !Ground->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("LanternGroundMix")),Primary) || !FMath::IsNearlyEqual(Primary,1.f) ||
        !Ground->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("LanternReliefCm")),Relief) || !FMath::IsNearlyEqual(Relief,2.8f)) return false;
    UE_LOG(LogTemp,Display,TEXT("LANTERN_GROUND_POLICY source_primary=1 physical=unchanged microrelief_cm=2.8 parallax_steps=6"));
    UTexture *B=Asset<UTexture>(Paths::Base),*N=Asset<UTexture>(Paths::Normal),*P=Asset<UTexture>(Paths::Pack),*Old=nullptr;
    if (!B || !N || !P || !Ground->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VaBaseMap")),Old) ||
        !Ground->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VaNormalMap")),Old) ||
        !Ground->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VaORHMap")),Old)) return false;
    auto* CB=Asset<UTexture>(Paths::CliffBase); auto* CN=Asset<UTexture>(Paths::CliffNormal); auto* CP=Asset<UTexture>(Paths::CliffPack);
    if (!CB || !CN || !CP || !Ground->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VcBaseMap")),Old) ||
        !Ground->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VcNormalMap")),Old) ||
        !Ground->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VcORHMap")),Old)) return false;
    Ground->SetTextureParameterValue(TEXT("VcBaseMap"),CB);
    Ground->SetTextureParameterValue(TEXT("VcNormalMap"),CN);
    Ground->SetTextureParameterValue(TEXT("VcORHMap"),CP);
    Ground->SetTextureParameterValue(TEXT("VaBaseMap"),B);
    Ground->SetTextureParameterValue(TEXT("VaNormalMap"),N);
    Ground->SetTextureParameterValue(TEXT("VaORHMap"),P);
    Ground->SetScalarParameterValue(TEXT("TileCm"),200.f); // same two-metre tile as Foundry ground route
    Ground->SetScalarParameterValue(TEXT("CliffTileCm"),550.f); // native reference cliff height 546.8 cm
    UE_LOG(LogTemp,Display,TEXT("LANTERN_FLOOR scan=wjvpaff cliff=xibjbg3 base=%s normal=%s ORH=%s parent=%s"),*B->GetPathName(),*N->GetPathName(),*P->GetPathName(),*GetNameSafe(Ground->Parent));
    return true;
}
}

bool AIsland::ReplaceLanternBatch(UHierarchicalInstancedStaticMeshComponent& Stock,unsigned TreeForm,TArrayView<const double> HeightsCm,TArrayView<const uint64> StemIds)
{
    using namespace Verdant::Lantern;
    if (!LanternComparison || !Stock.GetStaticMesh() || !Stock.GetInstanceCount()) return true;
    const bool Tree=TreeForm!=0;
    if (!HeightsCm.IsEmpty() && (!Tree || HeightsCm.Num()!=Stock.GetInstanceCount())) return false;
    if (Tree ? StemIds.Num()!=Stock.GetInstanceCount() : !StemIds.IsEmpty()) return false;
    const Kind BaseRole=!Tree ? Kind::Stone : TreeForm<200 ? Kind::Spruce :
        TreeForm==201 || TreeForm==301 ? Kind::Sapling : Kind::Alder;
    const Kind ArtRole=AspenTrialRequested() && BaseRole==Kind::Alder ? Kind::Aspen :
        AspenTrialRequested() && BaseRole==Kind::Sapling ? Kind::AspenSapling : BaseRole;
    const bool YoungTree=BaseRole==Kind::Sapling;
    const auto Old=Stock.GetStaticMesh()->GetBoundingBox();
    // Stock shape is shared by every physical rock in a batch; evaluate
    // source palette compatibility once, not thousands of times per island.
    struct FCompatible { UStaticMesh* Mesh; FBox Bounds; FVector Ratio; };
    TArray<FCompatible> MossChoices;
    if (!Tree) for (const TCHAR* Path:Palette(Kind::Moss))
        if (auto* M=Asset<UStaticMesh>(Path))
        {
            const FBox Candidate=M->GetBoundingBox();
            if (!Candidate.IsValid || Candidate.GetSize().GetMin()<=.01) continue;
            const FVector R=Old.GetSize()/Candidate.GetSize();
            if (Rules::RockAspect(R.X,R.Y,R.Z)) MossChoices.Add(FCompatible{M,Candidate,R});
        }
    TMap<UObject*,TArray<FTransform>> Lists,CanonicalSites;
    TMap<UObject*,TArray<uint64>> ParentLists;
    TSet<UObject*> TallMeshes;
    int32 TallCount=0,NativeCount=0; double TallTotal=0.,TallMax=0.,NativeMin=1.e30,NativeMax=0.,NativeTotal=0.;
    TMap<UStaticMesh*,TArray<FTransform>> RootLists,FernLists,PebbleLists,BranchLists;
    for (int I=0;I<Stock.GetInstanceCount();++I)
    {
        FTransform Original;
        if (!Stock.GetInstanceTransform(I,Original,false)) return false;
        const FVector P=Original.GetLocation();
        const uint64 Key=Rules::Key(int32(FMath::RoundToInt(P.X)),int32(FMath::RoundToInt(P.Y)),TreeForm);
        UObject* Art=nullptr; FBox ArtBounds(ForceInit);
        const double Height=HeightsCm.IsEmpty()?0.:HeightsCm[I];
        // For the selected tall parents prefer the source library's naturally
        // large mature forms, not an enlarged juvenile. The same stable hash
        // still selects among equally suitable actual scanned/source meshes.
        const auto Suitable=[&](double NativeHeight){return Height<=0. || (NativeHeight>1. && Height/NativeHeight>=.72 && Height/NativeHeight<=1.65);};
        if (ArtRole==Kind::Spruce || ArtRole==Kind::SpruceSapling || ArtRole==Kind::Aspen || ArtRole==Kind::AspenSapling)
        {
            auto* Mesh=Asset<USkeletalMesh>(Package(ArtRole,Key));
            if (Height>0.)
            {
                TArray<USkeletalMesh*> Options;
                for (const TCHAR* Path:Palette(ArtRole)) if (auto* Candidate=Asset<USkeletalMesh>(Path); Candidate && Suitable(Candidate->GetBounds().GetBox().GetSize().Z)) Options.Add(Candidate);
                if (Options.IsEmpty()) return false;
                Mesh=Options[Rules::Mix(Key)%uint64(Options.Num())];
            }
            if (!Mesh || Mesh->IsCompiling() || (!Mesh->GetResourceForRendering() || !Mesh->GetResourceForRendering()->HasValidNaniteData()) || !DynamicWind(GetWorld())) return false;
            Art=Mesh; ArtBounds=Mesh->GetBounds().GetBox();
        }
        else
        {
            auto* Mesh=ArtRole==Kind::Sapling?StaticYoung(Old.GetSize().Z,Key):Static(ArtRole,Key);
            if (Height>0.)
            {
                TArray<UStaticMesh*> Options;
                for (const TCHAR* Path:Palette(ArtRole)) if (auto* Candidate=Asset<UStaticMesh>(Path); Candidate && Suitable(Candidate->GetBoundingBox().GetSize().Z)) Options.Add(Candidate);
                if (Options.IsEmpty()) return false;
                Mesh=Options[Rules::Mix(Key)%uint64(Options.Num())];
            }
            if (!Mesh || Mesh->IsCompiling() || !Mesh->HasValidRenderData(true)) return false;
            Art=Mesh; ArtBounds=Mesh->GetBoundingBox();
        }
        if (!ArtBounds.IsValid || ArtBounds.GetSize().GetMin()<=.01) return false;
        auto Pose=Fit(Original,Old,ArtBounds,Tree);
        if (Tree && Height<=0.)
        {
            Pose.SetScale3D(FVector::OneVector); // actual authored model height
            const double NativeHeight=ArtBounds.GetSize().Z;
            ++NativeCount; NativeMin=FMath::Min(NativeMin,NativeHeight); NativeMax=FMath::Max(NativeMax,NativeHeight); NativeTotal+=NativeHeight;
        }
        if (Height>0.)
        {
            // Preserve the authored root pivot and exact target height, with
            // uniform scale (no artificial trunk stretching). Base collider
            // and stable parent identity remain unchanged; the Highwood
            // upper stem extension provides the extra vertical contact.
            Pose.SetScale3D(FVector(Height/ArtBounds.GetSize().Z));
            TallMeshes.Add(Art); ++TallCount; TallTotal+=Height; TallMax=FMath::Max(TallMax,Height);
        }
        if (!Tree)
        {
            // Match canonical rock AABB independently per axis; reject major
            // aspect distortion instead of silently shrinking collision art.
            FVector Ratio=Old.GetSize()/ArtBounds.GetSize();
            // Match actual ecological moisture and exposed bedrock, without
            // altering canonical scenic/physical boulder distribution.
            double MossChance=.5;
            if (ValleyWorld)
                if (const auto Site=ValleyWorld->At(P.X*.01,P.Y*.01))
                    MossChance=FMath::Clamp(.10+.82*Site->Moisture-.25*Site->Bedrock,0.,1.);
            const bool MossSite=double(Rules::Mix(Key)%10000u)/10000.<MossChance;
            if (!MossChoices.IsEmpty() && (MossSite || !Rules::RockAspect(Ratio.X,Ratio.Y,Ratio.Z)))
            {
                const auto& Chosen=MossChoices[Rules::Mix(Key^0xa31e5eull)%uint64(MossChoices.Num())];
                Art=Chosen.Mesh; ArtBounds=Chosen.Bounds; Ratio=Chosen.Ratio;
            }
            if (!Rules::RockAspect(Ratio.X,Ratio.Y,Ratio.Z))
            {
                Lists.FindOrAdd(Stock.GetStaticMesh()).Add(Original);
                CanonicalSites.FindOrAdd(Stock.GetStaticMesh()).Add(Original);
                continue; // retained visible stock geometry, counted below
            }
            Pose.SetScale3D(Original.GetScale3D()*Ratio);
            const FVector Heel(ArtBounds.GetCenter().X,ArtBounds.GetCenter().Y,ArtBounds.Min.Z);
            const FVector OldHeel(Old.GetCenter().X,Old.GetCenter().Y,Old.Min.Z);
            Pose.SetLocation(Original.TransformPosition(OldHeel)-Pose.TransformVector(Heel));
        }
        if (Pose.ContainsNaN()) return false;
        Lists.FindOrAdd(Art).Add(Pose);
        CanonicalSites.FindOrAdd(Art).Add(Original);
        if (Tree) ParentLists.FindOrAdd(Art).Add(StemIds[I]);
        // Additional source fern clusters around sheltered mature parents. The
        // source ecosystem and grass/forage ledgers stay exactly unchanged.
        // One stable per-parent hash determines a naturally bounded patch; only
        // actual fitted dry surface samples receive visible fronds.
        if (Tree && !YoungTree && ValleyWorld)
        {
            const uint64 Seed=StemIds[I]^0x1f057aa25bb3ull;
            const auto Habitat=ValleyWorld->At(P.X*.01,P.Y*.01);
            if (Habitat && Rules::Unit(Seed)<Rules::FernChance(Habitat->Moisture,Habitat->Exposure,Habitat->Bedrock,Habitat->SlopeRad,Habitat->ChannelM,Habitat->WaterM))
            {
                const double Heading=6.283185307179586*Rules::Unit(Seed^0x38b8ull);
                const auto Frame=Land->GetComponentTransform();
                for (unsigned J=0;J<Rules::FernPatchSize(Seed^0xf0b1ull);++J)
                {
                    const uint64 Patch=Rules::Mix(Seed+J*0x9e3779b97f4a7c15ull);
                    const double Angle=Heading+(Rules::Unit(Patch)-.5)*1.5;
                    const double Radius=105.+135.*Rules::Unit(Patch^0xb3c7ull);
                    const FVector Candidate=P+FVector(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,0.);
                    const auto LocalHabitat=ValleyWorld->At(Candidate.X*.01,Candidate.Y*.01);
                    if (!LocalHabitat || Rules::FernChance(LocalHabitat->Moisture,LocalHabitat->Exposure,LocalHabitat->Bedrock,LocalHabitat->SlopeRad,LocalHabitat->ChannelM,LocalHabitat->WaterM)<=0.) continue;
                    const FVector World=Frame.TransformPosition(Candidate);
                    FHitResult Hit;
                    if (!Surface || !Surface->LineTraceComponent(Hit,World+FVector(0,0,450.),World-FVector(0,0,450.),FCollisionQueryParams::DefaultQueryParam)) continue;
                    if (!Hit.ImpactNormal.IsNormalized() || Hit.ImpactNormal.Z<.92) continue;
                    auto* Fern=Static(Kind::Fern,Patch^0x81baull);
                    if (!Fern || !Fern->GetBoundingBox().IsValid) return false;
                    const auto FB=Fern->GetBoundingBox();
                    const FVector N=Frame.InverseTransformVectorNoScale(Hit.ImpactNormal).GetSafeNormal();
                    const double Spin=6.283185307179586*Rules::Unit(Patch^0x2ad2ull);
                    const auto Rot=FRotationMatrix::MakeFromZX(N,FVector(FMath::Cos(Spin),FMath::Sin(Spin),0.)).ToQuat();
                    const double Scale=.78+.42*Rules::Unit(Patch^0xa00cull);
                    FTransform Frond(Rot,Frame.InverseTransformPosition(Hit.ImpactPoint-FVector(0,0,1.)),FVector(Scale));
                    Frond.AddToTranslation(-Frond.TransformVector(FVector(FB.GetCenter().X,FB.GetCenter().Y,FB.Min.Z)));
                    if (Frond.IsValid()) FernLists.FindOrAdd(Fern).Add(Frond);
                }
            }
        }
        // Embedded scanned chips around actual rock formations, not uniform
        // scatter. Visual-only: never introduce traversal/collision obstacles.
        if (!Tree && ValleyWorld && Surface)
        {
            const uint64 PebbleSeed=Key^0x6eae22aff944ull;
            const auto Habitat=ValleyWorld->At(P.X*.01,P.Y*.01);
            if (Habitat && Rules::Unit(PebbleSeed)<Rules::PebbleChance(Habitat->Bedrock,Habitat->SlopeRad,Habitat->ChannelM,Habitat->WaterM))
            {
                const auto Frame=Land->GetComponentTransform();
                const double BaseRadius=.5*FMath::Max(Old.GetSize().X*Original.GetScale3D().X,Old.GetSize().Y*Original.GetScale3D().Y);
                const double Heading=6.283185307179586*Rules::Unit(PebbleSeed^0x18ull);
                for (unsigned J=0;J<Rules::PebblePatchSize(PebbleSeed^0x19ull);++J)
                {
                    const uint64 Patch=Rules::Mix(PebbleSeed+J*0x9e3779b97f4a7c15ull);
                    const double Angle=Heading+(Rules::Unit(Patch)-.5)*1.2;
                    const double Radius=BaseRadius+18.+72.*Rules::Unit(Patch^0x20ull);
                    const FVector Candidate=P+FVector(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,0.);
                    const auto Local=ValleyWorld->At(Candidate.X*.01,Candidate.Y*.01);
                    if (!Local || Rules::PebbleChance(Local->Bedrock,Local->SlopeRad,Local->ChannelM,Local->WaterM)<=0.) continue;
                    const FVector World=Frame.TransformPosition(Candidate);
                    FHitResult Hit;
                    if (!Surface->LineTraceComponent(Hit,World+FVector(0,0,450.),World-FVector(0,0,450.),FCollisionQueryParams::DefaultQueryParam) || Hit.ImpactNormal.Z<.88) continue;
                    const auto ChipKind=(Local->Moisture>.55 && Rules::Unit(Patch^0x24ull)<.4)?Kind::Moss:Kind::Stone;
                    auto* Chip=Static(ChipKind,Patch^0x21ull);
                    if (!Chip || !Chip->GetBoundingBox().IsValid) return false;
                    const auto Bounds=Chip->GetBoundingBox();
                    const double Diameter=Rules::PebbleDiameterCm(Patch^0x22ull);
                    const double Scale=Diameter/FMath::Max(Bounds.GetSize().X,Bounds.GetSize().Y);
                    const FVector N=Frame.InverseTransformVectorNoScale(Hit.ImpactNormal).GetSafeNormal();
                    const double Turn=6.283185307179586*Rules::Unit(Patch^0x23ull);
                    const auto Q=FRotationMatrix::MakeFromZX(N,FVector(FMath::Cos(Turn),FMath::Sin(Turn),0.)).ToQuat();
                    const FVector Heel(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Min.Z+.30*Bounds.GetSize().Z);
                    FTransform ChipPose(Q,Frame.InverseTransformPosition(Hit.ImpactPoint),FVector(Scale));
                    ChipPose.AddToTranslation(-ChipPose.TransformVector(Heel));
                    if (ChipPose.IsValid()) PebbleLists.FindOrAdd(Chip).Add(ChipPose);
                }
            }
        }
        // Actual fallen dead branches cluster under sheltered tree crowns.
        // Their authored library geometry is intact and laid across the
        // tangent plane at a physically traced station. Extra dÃƒÆ’Ã†â€™Ãƒâ€ Ã¢â‚¬â„¢ÃƒÆ’Ã¢â‚¬Â ÃƒÂ¢Ã¢â€šÂ¬Ã¢â€žÂ¢ÃƒÆ’Ã†â€™ÃƒÂ¢Ã¢â€šÂ¬Ã‚Â ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â‚¬Å¡Ã‚Â¬ÃƒÂ¢Ã¢â‚¬Å¾Ã‚Â¢ÃƒÆ’Ã†â€™Ãƒâ€ Ã¢â‚¬â„¢ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â‚¬Å¡Ã‚Â¬Ãƒâ€šÃ‚Â ÃƒÆ’Ã†â€™Ãƒâ€šÃ‚Â¢ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â€šÂ¬Ã…Â¡Ãƒâ€šÃ‚Â¬ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â€šÂ¬Ã…Â¾Ãƒâ€šÃ‚Â¢ÃƒÆ’Ã†â€™Ãƒâ€ Ã¢â‚¬â„¢ÃƒÆ’Ã¢â‚¬Â ÃƒÂ¢Ã¢â€šÂ¬Ã¢â€žÂ¢ÃƒÆ’Ã†â€™Ãƒâ€šÃ‚Â¢ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â€šÂ¬Ã…Â¡Ãƒâ€šÃ‚Â¬ÃƒÆ’Ã¢â‚¬Â¦Ãƒâ€šÃ‚Â¡ÃƒÆ’Ã†â€™Ãƒâ€ Ã¢â‚¬â„¢ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â‚¬Å¡Ã‚Â¬Ãƒâ€¦Ã‚Â¡ÃƒÆ’Ã†â€™ÃƒÂ¢Ã¢â€šÂ¬Ã…Â¡ÃƒÆ’Ã¢â‚¬Å¡Ãƒâ€šÃ‚Â©cor never
        // consumes the canonical litter placement or gameplay RNG.
        if (Tree && !YoungTree && ValleyWorld && Surface)
        {
            const uint64 BranchSeed=StemIds[I]^0xf5db733872e5ull;
            const auto Habitat=ValleyWorld->At(P.X*.01,P.Y*.01);
            if (Habitat && Rules::Unit(BranchSeed)<Rules::BranchChance(Habitat->Moisture,Habitat->Exposure,Habitat->SlopeRad,Habitat->ChannelM,Habitat->WaterM))
            {
                const auto Frame=Land->GetComponentTransform();
                const double Heading=6.283185307179586*Rules::Unit(BranchSeed^0x52ull);
                for (unsigned J=0;J<Rules::BranchPatchSize(BranchSeed^0x53ull);++J)
                {
                    const uint64 Patch=Rules::Mix(BranchSeed+J*0x9e3779b97f4a7c15ull);
                    const double Angle=Heading+(Rules::Unit(Patch)-.5)*1.1;
                    const double Radius=85.+190.*Rules::Unit(Patch^0x54ull);
                    const FVector Candidate=P+FVector(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,0.);
                    const auto Local=ValleyWorld->At(Candidate.X*.01,Candidate.Y*.01);
                    if (!Local || Rules::BranchChance(Local->Moisture,Local->Exposure,Local->SlopeRad,Local->ChannelM,Local->WaterM)<=0.) continue;
                    const FVector World=Frame.TransformPosition(Candidate);
                    FHitResult Hit;
                    if (!Surface->LineTraceComponent(Hit,World+FVector(0,0,450.),World-FVector(0,0,450.),FCollisionQueryParams::DefaultQueryParam) || Hit.ImpactNormal.Z<.92) continue;
                    auto* Branch=Static(Kind::Twig,Patch^0x55ull);
                    if (!Branch || !Branch->GetBoundingBox().IsValid) return false;
                    const auto Bounds=Branch->GetBoundingBox();
                    const FVector N=Frame.InverseTransformVectorNoScale(Hit.ImpactNormal).GetSafeNormal();
                    const double Spin=6.283185307179586*Rules::Unit(Patch^0x56ull);
                    const auto GroundQuat=FRotationMatrix::MakeFromZX(N,FVector(FMath::Cos(Spin),FMath::Sin(Spin),0.)).ToQuat();
                    const auto BranchQuat=GroundQuat*FQuat(FVector::RightVector,PI*.5);
                    const double Scale=.82+.36*Rules::Unit(Patch^0x57ull);
                    const FVector Heel(Bounds.Max.X,Bounds.GetCenter().Y,Bounds.GetCenter().Z);
                    FTransform BranchPose(BranchQuat,Frame.InverseTransformPosition(Hit.ImpactPoint),FVector(Scale));
                    BranchPose.AddToTranslation(-BranchPose.TransformVector(Heel));
                    if (BranchPose.IsValid()) BranchLists.FindOrAdd(Branch).Add(BranchPose);
                }
            }
        }
        // Actual scanned exposed roots, sampled throughout the entire admitted
        // stand only where the fitted earth is sufficiently level. Decorative
        // additions never enter the physical masks, ecology or gameplay RNG.
        if (Tree && !YoungTree && Rules::Mix(Key)%9==0)
        {
            auto* Root=Static(Kind::Roots,Key);
            if (!Root) return false;
            const FBox RB=Root->GetBoundingBox();
            const auto Frame=Land->GetComponentTransform();
            const FVector World=Frame.TransformPosition(P);
            double H=0.,HX0=0.,HX1=0.,HY0=0.,HY1=0.;
            // Build has not published Ready yet; query the actual registered
            // terrain component, not the Ready-gated gameplay floor API.
            const auto Floor=[&](const FVector& P0,double& Z){
                FHitResult Hit;
                if (!Surface || !Surface->LineTraceComponent(Hit,P0+FVector(0,0,1000),P0-FVector(0,0,1000),FCollisionQueryParams::DefaultQueryParam)) return false;
                Z=Hit.ImpactPoint.Z; return FMath::IsFinite(Z);
            };
            if (Floor(World,H) && Floor(World+FVector(60,0,0),HX1) && Floor(World-FVector(60,0,0),HX0) &&
                Floor(World+FVector(0,60,0),HY1) && Floor(World-FVector(0,60,0),HY0) &&
                FMath::Abs(HX1-HX0)<24. && FMath::Abs(HY1-HY0)<24.)
            {
                const FVector Normal=Frame.InverseTransformVectorNoScale(FVector(HX0-HX1,HY0-HY1,120.)).GetSafeNormal();
                const auto Q=FRotationMatrix::MakeFromZX(Normal,Original.GetRotation().GetForwardVector()).ToQuat();
                const double S=FMath::Min(1.2,178.*Original.GetScale3D().X/FMath::Max(RB.GetSize().X,RB.GetSize().Y));
                const FVector Heel(RB.GetCenter().X,RB.GetCenter().Y,RB.Min.Z);
                FTransform RootPose(Q,Frame.InverseTransformPosition(FVector(World.X,World.Y,H-8.)),FVector(S));
                RootPose.AddToTranslation(-RootPose.TransformVector(Heel));
                if (!RootPose.ContainsNaN()) RootLists.FindOrAdd(Root).Add(RootPose);
            }
        }
    }
    int StartCull=0,EndCull=0; Stock.GetCullDistances(StartCull,EndCull);
    int Count=0;
    const auto Bind=[&](UPrimitiveComponent* Component,UObject* Source,bool Skinned,const auto& Ids,const TArray<FTransform>& Poses)
    {
        if (!Tree) return true;
        const auto& Parents=ParentLists.FindChecked(Source);
        const auto& Canonical=CanonicalSites.FindChecked(Source);
        if (Ids.Num()!=Parents.Num() || Ids.Num()!=Canonical.Num() || Ids.Num()!=Poses.Num()) return false;
        for (int I=0;I<Ids.Num();++I)
        {
            if (!Parents[I] || LanternStemVisuals.Contains(Parents[I])) return false;
            FPrimitiveInstanceId Slot;
            if constexpr (std::is_same_v<typename std::decay_t<decltype(Ids)>::ElementType,FPrimitiveInstanceId>) Slot=Ids[I];
            else Slot.Id=Ids[I];
            if (!Slot.IsValid()) return false;
            FTransform Readback;
            if constexpr (std::is_same_v<typename std::decay_t<decltype(Ids)>::ElementType,FPrimitiveInstanceId>)
            {
                const auto* Skin=Cast<UInstancedSkinnedMeshComponent>(Component);
                if (!Skin || !Skin->GetInstanceTransform(Slot,Readback,false)) return false;
            }
            else
            {
                const auto* StaticMesh=Cast<UHierarchicalInstancedStaticMeshComponent>(Component);
                if (!StaticMesh || !StaticMesh->GetInstanceTransform(Slot.GetAsIndex(),Readback,false)) return false;
            }
            if (!Readback.IsValid() || !Readback.Equals(Poses[I],.005) ||
                !Readback.GetLocation().Equals(Canonical[I].GetLocation(),.005)) return false;
            FLanternStemVisual Evidence{Component,Source,Slot,Canonical[I],Poses[I],WorldId,TreeForm,Skinned};
            LanternStemVisuals.Add(Parents[I],Evidence);
        }
        return true;
    };
    for (auto& Entry:Lists)
    {
        if (auto* Mesh=Cast<UStaticMesh>(Entry.Key))
        {
            auto* Batch=NewObject<UHierarchicalInstancedStaticMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
            Generated.Add(Batch); Batch->ComponentTags.Add(TEXT("LanternVisual")); Batch->SetupAttachment(Land); Verdant::Lantern::ConfigureStaticRendering(*Batch,Mesh); Batch->SetStaticMesh(Mesh);
            if (Mesh!=Stock.GetStaticMesh() && !Verdant::Lantern::BindStaticSourceMaterials(*Batch)) return false;
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision); Batch->SetCanEverAffectNavigation(false);
            Batch->SetGenerateOverlapEvents(false); Batch->SetCastShadow(true); Batch->SetEvaluateWorldPositionOffset(Tree);
            Batch->SetCullDistances(TallMeshes.Contains(Entry.Key)?FMath::Max(StartCull,33000):StartCull,TallMeshes.Contains(Entry.Key)?FMath::Max(EndCull,41000):EndCull);
            if (Tree) Batch->SetWorldPositionOffsetDisableDistance(FMath::RoundToInt(100.f*FMath::Clamp(CanopyMotionDistance,0.f,350.f)));
            if (Mesh==Stock.GetStaticMesh())
            {
                for (int32 I=0;I<Stock.GetNumMaterials();++I) Batch->SetMaterial(I,Stock.GetMaterial(I));
                UE_LOG(LogTemp,Warning,TEXT("LANTERN_GAP physical rock aspect count=%d"),Entry.Value.Num());
            }
            const auto Ids=Batch->AddInstances(Entry.Value,Tree,false,false); Batch->RegisterComponent();
            if (!Batch->IsRegistered() || Batch->GetInstanceCount()!=Entry.Value.Num() || !Bind(Batch,Mesh,false,Ids,Entry.Value)) return false;
            Count+=Batch->GetInstanceCount();
        }
        else if (auto* SkinMesh=Cast<USkeletalMesh>(Entry.Key))
        {
            auto* Batch=NewObject<UInstancedSkinnedMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
            Generated.Add(Batch); Batch->ComponentTags.Add(TEXT("LanternVisual")); Batch->SetupAttachment(Land); Batch->SetSkinnedAssetAndUpdate(SkinMesh);
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision); Batch->SetCanEverAffectNavigation(false);
            Batch->SetGenerateOverlapEvents(false); Batch->SetCastShadow(true); Batch->SetEvaluateWorldPositionOffset(true);
            Batch->SetCullDistances(TallMeshes.Contains(Entry.Key)?FMath::Max(StartCull,33000):StartCull,TallMeshes.Contains(Entry.Key)?FMath::Max(EndCull,41000):EndCull);
            auto* Provider=WindProvider(Batch);
            if (!Provider) return false;
            Batch->SetTransformProvider(Provider);
            TArray<int32> Anim; Anim.Init(0,Entry.Value.Num());
            const auto Ids=Batch->AddInstances(Entry.Value,Anim,Tree,false); Batch->RegisterComponent();
            if (!Batch->IsRegistered() || Batch->GetInstanceCount()!=Entry.Value.Num() || !Bind(Batch,SkinMesh,true,Ids,Entry.Value)) return false;
            Count+=Batch->GetInstanceCount();
        }
        UE_LOG(LogTemp,Display,TEXT("LANTERN_DRAW form=%u mesh=%s count=%d"),TreeForm,*Entry.Key->GetPathName(),Entry.Value.Num());
        Record(FString::Printf(TEXT("form%u"),TreeForm),Entry.Key->GetPathName(),CanonicalSites.FindChecked(Entry.Key));
    }
    if (Count!=Stock.GetInstanceCount()) return false;
    if (NativeCount) { UE_LOG(LogTemp,Display,TEXT("LANTERN_NATIVE_HEIGHT form=%u count=%d scale=1 min_m=%.4f mean_m=%.4f max_m=%.4f"),TreeForm,NativeCount,NativeMin*.01,NativeTotal*.01/NativeCount,NativeMax*.01); }
    if (TallCount) { UE_LOG(LogTemp,Display,TEXT("LANTERN_HEIGHT form=%u count=%d mean_m=%.4f max_m=%.4f"),TreeForm,TallCount,TallTotal*.01/TallCount,TallMax*.01); }
    for (auto& Entry:RootLists)
    {
        auto* Batch=NewObject<UHierarchicalInstancedStaticMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Generated.Add(Batch); Batch->ComponentTags.Add(TEXT("LanternVisual")); Batch->SetupAttachment(Land); Verdant::Lantern::ConfigureStaticRendering(*Batch,Entry.Key); Batch->SetStaticMesh(Entry.Key);
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision); Batch->SetCanEverAffectNavigation(false);
        Batch->SetGenerateOverlapEvents(false); Batch->SetCastShadow(true); Batch->SetCullDistances(3000,4000);
        Batch->AddInstances(Entry.Value,false,false,false); Batch->RegisterComponent();
        if (!Batch->IsRegistered() || Batch->GetInstanceCount()!=Entry.Value.Num()) return false;
        UE_LOG(LogTemp,Display,TEXT("LANTERN_ROOT mesh=%s count=%d"),*Entry.Key->GetPathName(),Entry.Value.Num());
        Record(TEXT("roots"),Entry.Key->GetPathName(),Entry.Value);
    }
    for (const auto& Entry:FernLists)
    {
        auto* Batch=NewObject<UHierarchicalInstancedStaticMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Generated.Add(Batch); Batch->ComponentTags.Add(TEXT("LanternVisual")); Batch->SetupAttachment(Land); Verdant::Lantern::ConfigureStaticRendering(*Batch,Entry.Key); Batch->SetStaticMesh(Entry.Key);
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision); Batch->SetCanEverAffectNavigation(false);
        Batch->SetGenerateOverlapEvents(false); Batch->SetCastShadow(true); Batch->SetEvaluateWorldPositionOffset(true);
        Batch->SetCullDistances(2200,3400); Batch->SetWorldPositionOffsetDisableDistance(3400);
        Batch->AddInstances(Entry.Value,false,false,false); Batch->RegisterComponent();
        if (!Batch->IsRegistered() || Batch->GetInstanceCount()!=Entry.Value.Num()) return false;
        Batch->ComponentTags.Add(TEXT("GroundContactRooted"));
        UE_LOG(LogTemp,Display,TEXT("LANTERN_FERN_PATCH mesh=%s count=%d"),*Entry.Key->GetPathName(),Entry.Value.Num());
        Record(TEXT("forest_fern_patch"),Entry.Key->GetPathName(),Entry.Value);
    }
    for (const auto& Entry:PebbleLists)
    {
        auto* Batch=NewObject<UHierarchicalInstancedStaticMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Generated.Add(Batch); Batch->ComponentTags.Add(TEXT("LanternVisual")); Batch->SetupAttachment(Land); Verdant::Lantern::ConfigureStaticRendering(*Batch,Entry.Key); Batch->SetStaticMesh(Entry.Key);
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision); Batch->SetCanEverAffectNavigation(false);
        Batch->SetGenerateOverlapEvents(false); Batch->SetCastShadow(true); Batch->SetCullDistances(1800,2600);
        Batch->AddInstances(Entry.Value,false,false,false); Batch->RegisterComponent();
        if (!Batch->IsRegistered() || Batch->GetInstanceCount()!=Entry.Value.Num()) return false;
        UE_LOG(LogTemp,Display,TEXT("LANTERN_PEBBLE_PATCH mesh=%s count=%d"),*Entry.Key->GetPathName(),Entry.Value.Num());
        Record(TEXT("rock_pebble_patch"),Entry.Key->GetPathName(),Entry.Value);
    }
    for (const auto& Entry:BranchLists)
    {
        auto* Batch=NewObject<UHierarchicalInstancedStaticMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Generated.Add(Batch); Batch->ComponentTags.Add(TEXT("LanternVisual")); Batch->SetupAttachment(Land); Verdant::Lantern::ConfigureStaticRendering(*Batch,Entry.Key); Batch->SetStaticMesh(Entry.Key);
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision); Batch->SetCanEverAffectNavigation(false);
        Batch->SetGenerateOverlapEvents(false); Batch->SetCastShadow(true); Batch->SetEvaluateWorldPositionOffset(false);
        Batch->SetCullDistances(1700,2600);
        Batch->AddInstances(Entry.Value,false,false,false); Batch->RegisterComponent();
        if (!Batch->IsRegistered() || Batch->GetInstanceCount()!=Entry.Value.Num()) return false;
        Batch->ComponentTags.Add(TEXT("GroundContactLitter")); Batch->ComponentTags.Add(TEXT("GroundContactCode408"));
        UE_LOG(LogTemp,Display,TEXT("LANTERN_BRANCH_PATCH mesh=%s count=%d"),*Entry.Key->GetPathName(),Entry.Value.Num());
        Record(TEXT("forest_branch_patch"),Entry.Key->GetPathName(),Entry.Value);
    }
    Stock.SetHiddenInGame(true); Stock.SetVisibleInRayTracing(false); Stock.SetCastShadow(false);
    return true;
}

bool AIsland::ReadLanternStemVisual(uint64 StemId,unsigned Form,const FTransform& Canonical,FLanternStemVisual& Out) const
{
    if (!IsInGameThread() || !Ready || !LanternComparison || !WorldId.IsValid()) return false;
    const auto* P=LanternStemVisuals.Find(StemId);
    if (!P || P->World!=WorldId || P->Form!=Form || !P->Canonical.Equals(Canonical,.005)) return false;
    auto* Component=P->Component.Get(); auto* Source=P->Asset.Get();
    if (!IsValid(Component) || !IsValid(Source) || Component->GetOwner()!=this || !Component->IsRegistered() ||
        !Component->IsVisible() || Component->bHiddenInGame || !Component->ComponentHasTag(TEXT("LanternVisual")) ||
        Component->GetCollisionEnabled()!=ECollisionEnabled::NoCollision) return false;
    FTransform Actual;
    if (P->Skinned)
    {
        const auto* Skin=Cast<UInstancedSkinnedMeshComponent>(Component);
        if (!Skin || Skin->GetSkinnedAsset()!=Source || !Skin->GetInstanceTransform(P->Slot,Actual,false)) return false;
    }
    else
    {
        const auto* StaticMesh=Cast<UHierarchicalInstancedStaticMeshComponent>(Component);
        if (!StaticMesh || StaticMesh->GetStaticMesh()!=Source || !StaticMesh->GetInstanceTransform(P->Slot.GetAsIndex(),Actual,false)) return false;
    }
    if (!Actual.IsValid() || !Actual.Equals(P->Shown,.005) ||
        !Actual.GetLocation().Equals(Canonical.GetLocation(),.005) || !Actual.GetRotation().Equals(Canonical.GetRotation(),.00001)) return false;
    Out=*P;
    return true;
}

UPrimitiveComponent* AIsland::LanternYoungBatch(UHierarchicalInstancedStaticMeshComponent& Stock,uint64 Key,bool Conifer)
{
    using namespace Verdant::Lantern;
    if (!LanternComparison || !Stock.GetStaticMesh() || !Stock.GetInstanceCount()) return nullptr;
    auto* NativeConifer=Asset<USkeletalMesh>(Package(Kind::SpruceSapling,Key));
    const double StockHeight=Stock.GetStaticMesh()->GetBoundingBox().GetSize().Z;
    if (Conifer && NativeConifer && NativeConifer->GetBounds().GetBox().GetSize().Z>StockHeight*2.4) Conifer=false;
    const bool NativeAspen=!Conifer && CanUseAspenYoung(StockHeight);
    if (!Conifer && !NativeAspen)
    {
        // Select actual authored young art compatible with the stock cohort;
        // keep model scale exactly one, even for very small seedlings.
        auto* Art=StaticYoung(StockHeight,Key);
        if (!Art) return nullptr;
        auto* Batch=NewObject<UHierarchicalInstancedStaticMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Generated.Add(Batch); Batch->ComponentTags.Add(TEXT("LanternVisual")); Batch->SetupAttachment(GetRootComponent()); Verdant::Lantern::ConfigureStaticRendering(*Batch,Art); Batch->SetStaticMesh(Art);
        if (!Verdant::Lantern::BindStaticSourceMaterials(*Batch)) return nullptr;
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision); Batch->SetCanEverAffectNavigation(false);
        Batch->SetGenerateOverlapEvents(false); Batch->SetCastShadow(true); Batch->SetEvaluateWorldPositionOffset(true);
        int Start=0,End=0; Stock.GetCullDistances(Start,End); Batch->SetCullDistances(Start,End);
        TArray<FTransform> Poses; Poses.Reserve(Stock.GetInstanceCount());
        for (int I=0;I<Stock.GetInstanceCount();++I)
        {
            FTransform Pose; if (!Stock.GetInstanceTransform(I,Pose,false)) {Batch->DestroyComponent(); return nullptr;}
            Pose.SetScale3D(FVector::OneVector); Poses.Add(Pose);
        }
        Batch->SetVisibility(false); Batch->AddInstances(Poses,false,false,false); Batch->RegisterComponent();
        if (!Batch->IsRegistered() || Batch->GetInstanceCount()!=Poses.Num()) {Batch->DestroyComponent(); return nullptr;}
        Stock.SetHiddenInGame(true); Stock.SetVisibleInRayTracing(false); Stock.SetCastShadow(false);
        UE_LOG(LogTemp,Display,TEXT("LANTERN_UNDERWOOD role=alder_young mesh=%s count=%d scale=1"),*Art->GetPathName(),Poses.Num());
        Record(TEXT("alder_young"),Art->GetPathName(),Poses);
        return Batch;
    }
    auto* Art=NativeAspen?Asset<USkeletalMesh>(Paths::AspenSapling[0]):NativeConifer;
    if (!Art || Art->IsCompiling() || (!Art->GetResourceForRendering() || !Art->GetResourceForRendering()->HasValidNaniteData()) || !DynamicWind(GetWorld())) return nullptr;
    TArray<FTransform> Poses; Poses.Reserve(Stock.GetInstanceCount());
    for (int I=0;I<Stock.GetInstanceCount();++I)
    {
        FTransform Pose;
        if (!Stock.GetInstanceTransform(I,Pose,false)) return nullptr;
        Pose.SetScale3D(FVector::OneVector); Poses.Add(Pose);
    }
    auto* Batch=NewObject<UInstancedSkinnedMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
    Generated.Add(Batch); Batch->ComponentTags.Add(TEXT("LanternVisual")); Batch->SetupAttachment(GetRootComponent()); Batch->SetSkinnedAssetAndUpdate(Art);
    Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision); Batch->SetCanEverAffectNavigation(false);
    Batch->SetGenerateOverlapEvents(false); Batch->SetCastShadow(true); Batch->SetEvaluateWorldPositionOffset(true);
    int Start=0,End=0; Stock.GetCullDistances(Start,End); Batch->SetCullDistances(Start,End);
    auto* Provider=WindProvider(Batch);
    if (!Provider) { Batch->DestroyComponent(); return nullptr; }
    Batch->SetTransformProvider(Provider);
    Batch->SetVisibility(false);
    TArray<int32> Anim; Anim.Init(0,Poses.Num()); Batch->AddInstances(Poses,Anim,false,false);
    Batch->RegisterComponent();
    if (!Batch->IsRegistered() || Batch->GetInstanceCount()!=Poses.Num()) { Batch->DestroyComponent(); return nullptr; }
    Stock.SetHiddenInGame(true); Stock.SetVisibleInRayTracing(false); Stock.SetCastShadow(false);
    const TCHAR* NativeRole=NativeAspen?TEXT("aspen_sapling"):TEXT("spruce_sapling");
    UE_LOG(LogTemp,Display,TEXT("LANTERN_UNDERWOOD role=%s mesh=%s count=%d scale=1"),NativeRole,*Art->GetPathName(),Poses.Num());
    Record(NativeRole,Art->GetPathName(),Poses);
    return Batch;
}
