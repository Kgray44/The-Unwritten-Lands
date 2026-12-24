#include "LivingLandscape.h"
#include "../Hydrology/WaterQuery.h"
#include "../Verdant/Wildwood.h"
#include "../Verdant/Biosphere/Vale.h"
#include "../Verdant/LanternMaterialAdmission.h"
#include "../Verdant/Lupine.h"
#include "ReefSites.h"
#include "Riffle.h"
#include "Valley.h"
#include "Scarp.h"
#include "../Verdant/Biosphere/WalkUE.h"
#include "../Verdant/Aesthetica/RidgeSurface.h"
#include "../Verdant/Aesthetica/ScarpPlan.h"
#include "../Verdant/Terra/WindwardOutcrop.h"
#include "../Verdant/Stand.h"
#include "../Verdant/StandTrial.h"
#include "FloorRelief.h"
#include "../Verdant/Ecoregions/Regional.h"
#include "../Verdant/Ecoregions/Neighbourhood.h"
static_assert(Verdant::Ecoregions::Regional::Revision==1);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CanopyFloor.h"
#include "../Verdant/ValleyAudit.h"
#include "../Verdant/Terra/WindwardCrest.h"
#include "../Verdant/Terra/WindwardNorth.h"
#include "Misc/App.h"
#endif
#include "Strand.h"
#include "Glade.h"
#include "ArrivalGrid.h"
#include "LandscapeWalk.h"
#include "../Hydrology/WaterQuery.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "Animation/TransformProviderData.h"
#include "Engine/SkeletalMesh.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#if WITH_EDITOR
#include "MaterialShared.h"
#include "SceneInterface.h"
#endif
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/Parse.h"
#include "Misc/PackageName.h"
#include "../Verdant/Underwood.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../Verdant/Zephyr/TrunkBodyUE.h"
#include "StormPlants.inl"
#include "PinePreview.inl"
#endif
#include "Underbrush.h"
#include "../Verdant/LanternPalette.h"
#include "../Verdant/LanternReady.h"
#include "WoodlandWalk.h"
#include "BranchFloor.h"

namespace Living
{
using Batch=UHierarchicalInstancedStaticMeshComponent;
constexpr int Trees=5, Floor=Trees, Arch=Floor+int(Mosaic::Herb::Count);
constexpr int Stack=Arch+1, Wrack=Stack+1, Scarp=Wrack+1, Beach=Scarp+1, Total=Beach+6;
// These are submitted early, then extended in the same component. The
// remaining species wait for the single ordinary island submission.
constexpr Mosaic::Herb FirstHerbs[]={Mosaic::Herb::Fescue,Mosaic::Herb::Sorrel,
    Mosaic::Herb::Yarrow,Mosaic::Herb::Fireweed,Mosaic::Herb::Oat,
    Mosaic::Herb::Fern,Mosaic::Herb::Litter,Mosaic::Herb::Bilberry};
constexpr const TCHAR* Names[]={TEXT("Fir"), TEXT("Pine"), TEXT("Birch"), TEXT("Alder"), TEXT("Snag"),
    TEXT("Fern"),TEXT("Sorrel"),TEXT("Fungi"),TEXT("Moss"),TEXT("Litter"),TEXT("Deadfall"),
    TEXT("Bilberry"),TEXT("Sapling"),TEXT("Yarrow"),TEXT("Fireweed"),TEXT("Oat"),TEXT("Fescue"),
    TEXT("Sedge"),TEXT("Reed"),TEXT("Lyme"),TEXT("Shale"),TEXT("Arch"),TEXT("Stack"),TEXT("Wrack"),TEXT("Scarp"),
    TEXT("Crook"),TEXT("Splitwood"),TEXT("Brushwood"),TEXT("SlateFans"),TEXT("Washstones"),TEXT("QuartzChips")};
static_assert(UE_ARRAY_COUNT(Names)==Total);
// Presentation audit keys only. Total and all stock planting arrays stay fixed.
constexpr const TCHAR* FaceNames[]={TEXT("ScarpSpall"),TEXT("ScarpSlipBed"),TEXT("ScarpSplinters")};
constexpr int FaceCount=UE_ARRAY_COUNT(FaceNames);
static_assert(FaceCount==int(Verdant::Aesthetica::Scarps::Face::Splinters));
namespace Vale=Verdant::Biosphere::Vale;
constexpr int ValeCount=UE_ARRAY_COUNT(Vale::Forms), DisplayCount=Total+ValeCount;
FString BatchName(int K)
{
    if (K<Total) return Names[K];
    if (K>=DisplayCount+FaceCount) return Verdant::Underwood::Name(K-DisplayCount-FaceCount);
    if (K>=DisplayCount) return FaceNames[K-DisplayCount];
    return FString::Printf(TEXT("Vale_%s"),UTF8_TO_TCHAR(Vale::Forms[K-Total].Name));
}
int StemClass(int K)
{
    if (K<Floor || K>=Arch) return 0;
    using H=Mosaic::Herb;
    switch (H(K-Floor))
    {
    case H::Fireweed: case H::Yarrow: case H::Reed: case H::Sapling: case H::Bilberry: return 1;
    case H::Oat: case H::Fescue: case H::Sedge: case H::Lyme: return 2;
    case H::Fern: case H::Sorrel: return 3;
    default: return 0;
    }
}

FSoftObjectPath PalettePath()
{
    return FSoftObjectPath(TEXT("/Game/UnwrittenLands/Landscape/DA_WindwardPlanting.DA_WindwardPlanting"));
}
}

struct FWindwardStand
{
    const double Began=FPlatformTime::Seconds();
    TWeakObjectPtr<AIsland> Owner;
    FGuid World;
    uint32 Digest;
    int32 Revision;
    uint64 ArchKey=0;
    FVector ArchCenter=FVector::ZeroVector;
    Coast::Field Field;
    FTransform Origin;
    TSharedPtr<FStreamableHandle> Load;
    FSoftObjectPath ArtPath,HerbPath;
    TWeakObjectPtr<UMaterialInterface> HerbBase;
    Living::FUnderbrush Brush;
    TWeakObjectPtr<UMaterialInstanceDynamic> Stems[3];
    int Motion[Living::DisplayCount]={};
    // Visual variants stay outside the original survey and occupancy slots.
    TArray<FSoftObjectPath> ValePaths;
    TArray<FTransform> ValePlants[Living::ValeCount];
    bool ValeReady=false;
    int32 ValeByHerb[int(Mosaic::Herb::Count)]={};
    TWeakObjectPtr<UStaticMesh> BeachArt[6];
    TArray<FSoftObjectPath> BeachPaths;
    TArray<FSoftObjectPath> FacePaths;
    TUniquePtr<Verdant::Aesthetica::Scarps::Display<>> FaceSites;
    int FaceCursor=0;
    TUniquePtr<Verdant::Underwood::FLayer> Regrowth;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    Verdant::Relics::Bodies::FTrial WoodTrial;
    StormPlants::FSurvey RecoverySurvey;
    FPinePreview Pine;
#endif
    TWeakObjectPtr<UMaterialInstanceDynamic> DryMatter;
    static constexpr int Berry=Living::Floor+int(Mosaic::Herb::Bilberry);
    static constexpr int Cushion=Living::Floor+int(Mosaic::Herb::Moss);
    TArray<FSoftObjectPath> Lowbush;
    bool BerryTrial=false,FullBerry=false;
    bool LowbushReady=false;
    bool UseLowbush(int K) const { return LowbushReady && (K==Cushion || (BerryTrial && K==Berry)); }
    bool VariedBeach=false;
    TWeakObjectPtr<UWindwardPlanting> Palette;
    float ClumpCover=1.f, RiverMist=1.f, LeafResponse=1.f, RainDarkening=1.f;

    UStaticMesh* ArtFor(int K) const
    {
        if (!K) return Owner->Spruce.Get();
        if (K>=Living::Total) return Cast<UStaticMesh>(ValePaths[K-Living::Total].ResolveObject());
        if (K>=Living::Beach) return BeachArt[K-Living::Beach].Get();
        if (!Palette.IsValid()) return nullptr;
        const auto* Asset=Palette->Species.Find(FName(Living::Names[K]));
        return Asset ? Asset->Get() : nullptr;
    }

    TWeakObjectPtr<Living::Batch> Stock;
    TArray<TWeakObjectPtr<Living::Batch>> Batches;
    struct FLanternYoungAdoption
    {
        TWeakObjectPtr<Living::Batch> Carrier;
        TWeakObjectPtr<UPrimitiveComponent> Source;
        uint32 Code=0;
        int32 Count=0;
        uint64 RootIdentity=0;
        FName Role;
    };
    TArray<FLanternYoungAdoption> LanternYoungAdopted;
    TArray<TWeakObjectPtr<Living::Batch>> YoungBatches;
    TUniquePtr<Verdant::Underwood::FLayer> YoungPending;
    double YoungMs=0.,YoungPeak=0.;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    Living::WoodlandWalk::Record Witness;
    Living::FBranchFloor Clearance;
    TArray<int> BatchKeys;
    TArray<FIntPoint> TrialTree;
    bool CheckTreePose=false;
    int ReviewTicks=0,ScarpProbes=0,TurfCount=0;
    double ScarpMs=0.,TurfMs=0.;
    bool Reported=false;
    bool ArtInspected[Living::Total]={};
#endif
    TArray<TWeakObjectPtr<ULocalFogVolumeComponent>> Mists;
    TArray<double> ShelterByMist;
    TWeakObjectPtr<UMaterialInstanceDynamic> Leaves, Rock;
    TArray<FVector> Course;
    struct FReachSite
    {
        FVector Location;
        Mosaic::Reach Section;
        double Shelter;
        double Merit() const { return .52*Section.Score+.36*Shelter+.12*Section.Pool; }
    };
    TArray<FReachSite> WaterSites;
    TMap<FIntPoint,FVector2D> Roots;
    TMap<FIntPoint,FVector> Groves;
    TArray<TWeakObjectPtr<Living::Batch>> Boulders;
    TMap<FIntPoint,TArray<FVector>> RockCells;
    int RockGroup=0,RockItem=0,RockWait=0;
    TArray<FTransform> Plants[Living::Total];
    struct FFirstPatch
    {
        TWeakObjectPtr<Living::Batch> Group;
        int Prefix=0;
    };
    FFirstPatch First[Living::DisplayCount];
    TUniquePtr<Mosaic::ReefSearch> Reefs;
    bool ReplaceCanopy=false, Shingle=false;
    bool Wild=false;
    int32 Flowers=0, Beyond=0;
    int32 Spikes=0,FlowerFaces=0;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    Living::CanopyFloor::Study LocalFloor;
#endif
    bool ReliefEnabled=false;
    bool RegionalTrial=false,StandTrial=false;
    int32 ReliefReads=0,ReliefMissing=0,ReliefLower=0,ReliefLift=0,ReliefKept=0;
    TMap<FIntPoint,Verdant::Wildwood::FLupines> Blooms;
    TArray<TWeakObjectPtr<UProceduralMeshComponent>> Petals;
    TMultiMap<FIntPoint,FVector2D> WoodlandRoots;
    int OriginalTrees=0;
    enum Stage { Failed=-1, RootsPass, SpeciesPass, CanopyPass, ArrivalPass, FirstPass, FloorPass, RiverPass, StrandPass, DetailPass, Complete };
    Stage Phase=RootsPass;
    int Cursor=0,Count=0;
    bool ValleyReview=false,TouchScarp=false,UseRock=false,UsePlants=false,UseSpruce=false;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    bool RiverAudited=false;
#endif
    TSharedPtr<Verdant::Arbor::FSpruceStand> Spruces;
    bool UseForest=false;
    TArray<uint8> Forest;
    Verdant::Aesthetica::FRidgeSurface Ridge;
    TUniquePtr<Verdant::Biosphere::FWalk> Planting;
    bool UseWalk=false,UseLedge=false,UseOutcrop=false;
    bool UseBanks=false,UseMeadow=false,UseNewRoots=false;
    int ValleyShale=0,FordShale=0;
    TWeakObjectPtr<UProceduralMeshComponent> Outcrop;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    TWeakObjectPtr<UProceduralMeshComponent> CrestComponent;
    TWeakObjectPtr<UProceduralMeshComponent> NorthComponent;
    Terra::North::Masks NorthScarps;
    bool NorthStaged=false;
    Terra::Crest::Masks CrestScarps;
#endif
    Verdant::FStandTrial ValleyStand;
    bool NorthTrial=false,CrestTrial=false;
    static bool Touches(double X,double Y,double Radius)
    {
        return std::hypot(X-std::clamp(X,48.,64.),Y-std::clamp(Y,-92.,-80.))<=Radius;
    }
    bool ReviewCleared() const
    {
        return (ValleyReview || UsePlants || UseRock || UseSpruce) && Revision==1 && !ReplaceCanopy && ArtPath==Living::PalettePath() &&
            !FParse::Param(FCommandLine::Get(),TEXT("HomesteadTrial")) &&
            !FParse::Param(FCommandLine::Get(),TEXT("IngenuityField"));
    }
    void PreviewGrove()
    {
        if (!UsePlants) return;
        const auto B=Verdant::Biosphere::Preview(*this,Living::Floor,Verdant::Biosphere::Window::Grove,ReviewCleared());
        UE_LOG(LogTemp,Display,TEXT("VERDANT_GROVE state=%d proposed=%d offered=%d accepted=%d ms=%.4f"),
            int(B.State),B.Proposed,B.Offered,int(B.Accepted.Revision),B.ElapsedMs);
    }
    void ReviewValley()
    {
        if (!ValleyReview && !UseRock) return;
        UE_LOG(LogTemp,Display,TEXT("VERDANT_BANK trial=%d groups=%d ford=%d"),int(Shingle),ValleyShale,FordShale);
        TArray<FVector> Masks;
        for (const auto& Entry:Roots)
            if (Touches(Entry.Value.X,Entry.Value.Y,1.74)) Masks.Emplace(Entry.Value,1.);
        const int Trunks=Masks.Num();
        for (const auto& Cell:RockCells)
            for (const auto& P:Cell.Value)
                if (Touches(P.X,P.Y,P.Z+.94)) Masks.Emplace(P.X,P.Y,P.Z+.20);
        const int Stones=Masks.Num()-Trunks;
        UE_LOG(LogTemp,Display,TEXT("VERDANT_SITE trees=%d stones=%d scarp=%d revision=%d"),Trunks,Stones,int(TouchScarp),Revision);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (CrestTrial)
        {
            auto* Ribs=Ridge.ForOutcrop(Rock.Get(),Owner.Get(),ReviewCleared());
            CrestComponent=Terra::InstallCrest(*Owner.Get(),Ribs,ReviewCleared(),Roots,RockCells,CrestScarps);
        }
#endif
        if (!UseRock) return;
        const bool ClearSite=ReviewCleared() && !TouchScarp && Masks.Num()<=64;
        auto* Stone=Ridge.ForOutcrop(Rock.Get(),Owner.Get(),ClearSite);
        // The exposed edge must share its shading with the actual ground.
        // A missing paired material leaves the original terrain visible.
        if (UseOutcrop && (!Stone || Stone==Rock.Get())) return;
        Outcrop=Terra::InstallOutcrop(*Owner.Get(),Stone,ClearSite,Masks);
        if (Outcrop.IsValid() && Stone && Stone!=Rock.Get())
            UE_LOG(LogTemp,Display,TEXT("VERDANT_LEDGE material=%s"),*GetNameSafe(Stone->Parent.Get()));
    }
    bool Swapped=false, Validated=false, ReviewReefs=false, WithScarp=true;
    int WaitFrames=0, LanternReadyFrames=0;
    double LanternReadySince=0.;
    TMap<FIntPoint,TArray<int>> Reaches;
    double NextWeather=0.,WorkMs=0.,PeakMs=0.,SubmitMs=0.;

    FWindwardStand(AIsland* A,const FSoftObjectPath& Art,bool Mixed): Owner(A),World(A->WorldId),Digest(A->Digest),Revision(A->AuthoredRevision),
        Field{uint32(A->Recipe.Seed),A->Recipe.Radius,A->Recipe.Relief},Origin(A->GetActorTransform())
    {
        Wild=A->IsWildwood();
        ReplaceCanopy=Mixed && !Wild;
        ReliefEnabled=Wild && A->Recipe.Version==8 && A->Recipe.ForestVersion==2 && Revision==1 &&
            A->GetNetMode()==NM_Standalone &&
            (Digest==Verdant::CoveSelection::Wildwood.Digest ||
             Verdant::Wildwood::ReviewLayer(TEXT("WoodlandRelief"))) &&
            !Verdant::Wildwood::ReviewLayer(TEXT("WoodlandReliefControl"));
        RegionalTrial=ReliefEnabled && Verdant::Wildwood::ReviewLayer(TEXT("WoodlandRegional"));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        LocalFloor.Requested=ReliefEnabled && !RegionalTrial && Digest==Verdant::CoveSelection::Wildwood.Digest &&
            Verdant::Wildwood::ReviewLayer(TEXT("LivingCanopyRegions")) &&
            Verdant::Wildwood::ReviewLayer(TEXT("LivingCanopyFloor"));
        LocalFloor.Apply=LocalFloor.Requested &&
            !Verdant::Wildwood::ReviewLayer(TEXT("LivingCanopyFloorControl"));
#endif
        StandTrial=RegionalTrial && Verdant::Wildwood::ReviewLayer(TEXT("V15Stand"));
        if (!Wild && (A->IsVerdantJourney() || (A->ReadyValley() && A->GetNetMode()==NM_Standalone &&
            FParse::Param(FCommandLine::Get(),TEXT("ValleyPilot")))))
            ValleyStand.Job=MakeUnique<Verdant::Biosphere::Regional::FPilot>();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (LandscapeWalk::Requested(A->GetWorld()))
            ReplaceCanopy=(Mixed || FParse::Param(FCommandLine::Get(),TEXT("LandscapeMixed"))) &&
                !FParse::Param(FCommandLine::Get(),TEXT("LandscapeGround"));
        ValleyReview=FParse::Param(FCommandLine::Get(),TEXT("VerdantReview")) &&
            FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest")) && FApp::IsUnattended() &&
            A->GetNetMode()==NM_Standalone && Digest==0x84a44bd3;
        CrestTrial=ValleyReview && FParse::Param(FCommandLine::Get(),TEXT("RibsReview")) &&
            FParse::Param(FCommandLine::Get(),TEXT("TerraCrest"));
        CheckTreePose=ReplaceCanopy && LandscapeWalk::Requested(A->GetWorld());
        WithScarp=!(LandscapeWalk::Requested(A->GetWorld()) &&
            FParse::Param(FCommandLine::Get(),TEXT("LandscapeOmitScarp")));
        ReviewReefs=CheckTreePose &&
            !FParse::Param(FCommandLine::Get(),TEXT("Driftwood"));
        if (ReviewReefs) Reefs=MakeUnique<Mosaic::ReefSearch>();
#endif
        TArray<Living::Batch*> Groups;
        A->GetComponents(Groups);
        for (auto* B:Groups)
        {
            if (B->GetStaticMesh()==A->Boulder && B->HasAnyFlags(RF_Transient) &&
                !B->ComponentHasTag(TEXT("LanternVisual")) && B->GetInstanceCount()>0) Boulders.Add(B);
            if (B->GetStaticMesh()==A->Spruce && B->HasAnyFlags(RF_Transient) &&
                (Wild ? B==A->WildwoodCarrier() && !B->IsVisible() : B->IsVisible()) &&
                B->IsQueryCollisionEnabled() && B->GetInstanceCount()>0 && B->GetInstanceCount()<=32768)
                Stock=B;
        }
        if (!Stock.IsValid() || !Stock->IsRegistered() ||
            Stock->GetCollisionEnabled()==ECollisionEnabled::NoCollision)
        {
            UE_LOG(LogTemp,Warning,TEXT("LANDSCAPE stock fallback, no physical grove"));
            Phase=Failed;
            return;
        }
        OriginalTrees=Stock->GetInstanceCount();
        Course=A->TraceCreekCourse();
        for (int I=1;I<Course.Num();++I)
        {
            const FVector P=Origin.InverseTransformPosition(Course[I-1])*.01;
            const FVector Q=Origin.InverseTransformPosition(Course[I])*.01;
            for (int Y=FMath::FloorToInt((FMath::Min(P.Y,Q.Y)-6.)/12.);Y<=FMath::FloorToInt((FMath::Max(P.Y,Q.Y)+6.)/12.);++Y)
            for (int X=FMath::FloorToInt((FMath::Min(P.X,Q.X)-6.)/12.);X<=FMath::FloorToInt((FMath::Max(P.X,Q.X)+6.)/12.);++X)
                Reaches.FindOrAdd(FIntPoint(X,Y)).Add(I);
        }
        ArtPath=Art.IsNull() ? Living::PalettePath() : Art;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (LandscapeWalk::Requested(A->GetWorld()) && FParse::Param(FCommandLine::Get(),TEXT("LandscapeFlowers")))
            ArtPath=FSoftObjectPath(TEXT("/Game/UnwrittenLands/Landscape/DA_MeadowBloom.DA_MeadowBloom"));
#endif
        const bool Reference=A->GetNetMode()==NM_Standalone && Digest==0x84a44bd3 && Revision==1 &&
            A->Recipe.Seed==1166 && !ReplaceCanopy && ArtPath==Living::PalettePath() &&
            !FParse::Param(FCommandLine::Get(),TEXT("HomesteadTrial")) && !FParse::Param(FCommandLine::Get(),TEXT("IngenuityField"));
        bool DistantRock=false;
        if (Reference)
        {
            const auto* Cfg=GetDefault<ULivingLandscape>();
            UseRock=ValleyReview ? FParse::Param(FCommandLine::Get(),TEXT("TerraTrial")) : Cfg->bValleyRock;
            UsePlants=ValleyReview ? FParse::Param(FCommandLine::Get(),TEXT("GroveTrial")) : Cfg->bValleyPlants;
            UseSpruce=ValleyReview ? FParse::Param(FCommandLine::Get(),TEXT("ArborReview")) : Cfg->bValleySpruce;
            UseWalk=UsePlants && (ValleyReview ? FParse::Param(FCommandLine::Get(),TEXT("GroveWalk")) : Cfg->bValleyWalk);
            UseBanks=UseWalk && (ValleyReview ? FParse::Param(FCommandLine::Get(),TEXT("FordBanks")) : Cfg->bValleyBanks);
            UseMeadow=UseWalk && (ValleyReview ? FParse::Param(FCommandLine::Get(),TEXT("MeadowDrifts")) : Cfg->bValleyMeadow);
            UseNewRoots=UseSpruce && (ValleyReview ? FParse::Param(FCommandLine::Get(),TEXT("ArborRoots")) : Cfg->bValleyRoots);
            UseLedge=UseRock && (ValleyReview ? FParse::Param(FCommandLine::Get(),TEXT("ValleyLedge")) : Cfg->bValleyLedge);
            NorthTrial=ValleyReview && FParse::Param(FCommandLine::Get(),TEXT("TerraNorth"));
            const bool PairShelf=UseRock && (ValleyReview ? FParse::Param(FCommandLine::Get(),TEXT("ValleyOutcrop")) : Cfg->bValleyOutcrop);
            if (NorthTrial || PairShelf)
            {
                auto* Terrain=A->FindComponentByClass<UGenesisTerrain>();
                const auto* GroundMID=Terrain ? Cast<UMaterialInstanceDynamic>(Terrain->GetMaterial(0)) : nullptr;
                const bool Bound=GroundMID && IsValid(GroundMID->Parent.Get());
                DistantRock=Bound && GroundMID->Parent->GetPathName()==TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/F4B/MI_Bedrock.MI_Bedrock");
                UseOutcrop=!CrestTrial && !UseLedge && Bound && (DistantRock ||
                    GroundMID->Parent->GetPathName()==TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/F4/MI_Bedrock.MI_Bedrock"));
                UseRock=PairShelf && UseOutcrop;
            }
        }
        const auto* WindMID=Cast<UMaterialInstanceDynamic>(Stock->GetMaterial(0));
        const bool StockArt=A->SpruceOverride && A->SpruceOverride->GetPathName()==
            TEXT("/Game/UnwrittenLands/Environment/MI_NaniteNeedles.MI_NaniteNeedles") &&
            WindMID && WindMID->Parent==A->SpruceOverride && A->TreeCover==.64f;
        UseForest=StockArt && UseNewRoots && (ValleyReview ?
            FParse::Param(FCommandLine::Get(),TEXT("ValleyForest")) : GetDefault<ULivingLandscape>()->bValleyForest);
        if (StockArt && ValleyStand.Job && !ReplaceCanopy && ArtPath==Living::PalettePath() &&
            (A->IsVerdantJourney() || FParse::Param(FCommandLine::Get(),TEXT("ValleyForest"))))
            UseForest=UseNewRoots=UseSpruce=true;
        if (UseForest) Forest.Reserve(OriginalTrees);
        TArray<FSoftObjectPath> Assets{ArtPath};
        bool Original=ArtPath==Living::PalettePath();
#if UE_BUILD_DEVELOPMENT
        if (FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest")) &&
            FParse::Param(FCommandLine::Get(),TEXT("unattended")) &&
            FParse::Param(FCommandLine::Get(),TEXT("HerbControl"))) Original=false;
#endif
        if (Original && FPackageName::DoesPackageExist(TEXT("/Game/UnwrittenLands/Landscape/M_HerbWind")))
        {
            HerbPath=FSoftObjectPath(TEXT("/Game/UnwrittenLands/Landscape/M_HerbWind.M_HerbWind"));
            Assets.Add(HerbPath);
            if (Wild && A->Recipe.Version==8 && A->Recipe.ForestVersion==2 && Revision==1 && A->GetNetMode()==NM_Standalone &&
                !Verdant::Wildwood::ReviewLayer(TEXT("UnderbrushControl")) &&
                (GetDefault<ULivingLandscape>()->bWoodlandBrush || Verdant::Wildwood::ReviewLayer(TEXT("Underbrush"))))
                Brush.Request(Assets,!Verdant::Wildwood::ReviewLayer(TEXT("WoodlandSwayControl")));
            bool RequestVale=Wild;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (FApp::IsUnattended() && FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest")) &&
                FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) &&
                FParse::Param(FCommandLine::Get(),TEXT("WildwoodHerbControl"))) RequestVale=false;
#endif
            if (RequestVale)
            {
                for (const auto& Form:Living::Vale::Forms)
                {
                    const FString Name=FString::Printf(TEXT("SM_Vale_%s"),UTF8_TO_TCHAR(Form.Name));
                    const FString Package=TEXT("/Game/UnwrittenLands/Verdant/Biosphere/")+Name;
                    if (!FPackageName::DoesPackageExist(Package)) { ValePaths.Reset(); break; }
                    ValePaths.Emplace(Package+TEXT(".")+Name);
                }
                Assets.Append(ValePaths);
                BerryTrial=Verdant::Wildwood::DisplayLayer(TEXT("WildwoodLowbush"));
                const bool Moss=Verdant::Wildwood::DisplayLayer(TEXT("WildwoodMoss")) &&
                    (!Verdant::Wildwood::ReviewLayer(TEXT("WildwoodStudy")) ||
                     Verdant::Wildwood::ReviewLayer(TEXT("WildwoodMoss")));
                if (Revision==1 && A->GetNetMode()==NM_Standalone && (BerryTrial || Moss))
                {
                    FullBerry=BerryTrial && Verdant::Wildwood::DisplayLayer(TEXT("WildwoodWhortleFull"));
                    Lowbush.SetNum(2);
                    for (int I=BerryTrial ? 0 : 1;I<2;++I)
                    {
                        const TCHAR* Name=I ? TEXT("SM_Lowbush_FeatherMat") :
                            FullBerry ? TEXT("SM_Lowbush_WhortleFull") : TEXT("SM_Lowbush_Whortle");
                        const FString Package=FString(TEXT("/Game/UnwrittenLands/Verdant/Biosphere/"))+Name;
                        if (!FPackageName::DoesPackageExist(Package))
                        {
                            if (!I) { BerryTrial=false; continue; }
                            Lowbush.Reset();
                            break;
                        }
                        Lowbush[I]=FSoftObjectPath(Package+TEXT(".")+Name);
                    }
                    for (const auto& Path:Lowbush) if (Path.IsValid()) Assets.Add(Path);
                }
                if (Revision==1 && A->GetNetMode()==NM_Standalone && !ValePaths.IsEmpty() &&
                    Verdant::Wildwood::DisplayLayer(TEXT("WildwoodRegrowth")))
                {
                    auto Layer=MakeUnique<Verdant::Underwood::FLayer>();
                    if (Layer->Request(Assets,A->Recipe.ForestVersion==2))
                    {
                        Layer->Nursery.Extend=Wild && !UseWalk && !ReplaceCanopy && A->Recipe.Version==8 &&
                            A->Recipe.ForestVersion==2 && Layer->BankTrees.Paths.Num()==2 &&
                            (Digest==Verdant::CoveSelection::Wildwood.Digest || Digest==Verdant::CoveSelection::Corrie.Digest ||
                             Digest==Verdant::CoveSelection::Ridge.Digest) &&
                            !Verdant::Wildwood::ReviewLayer(TEXT("WoodlandFringeControl"));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                        if (Wild && Digest==0x845b1ddbu && A->Recipe.ForestVersion==2 && A->Recipe.Version==8)
                            WoodTrial.Request(Assets);
#endif
                        Regrowth=MoveTemp(Layer);
                    }
                    else UE_LOG(LogTemp,Warning,TEXT("WILDWOOD_REGROWTH fallback=inputs"));
                }
            }
        }
        if (Original)
        {
            for (int K=Living::Beach;K<Living::Total;++K)
            {
                const FString Package=FString::Printf(TEXT("/Game/UnwrittenLands/Landscape/SM_%s"),Living::Names[K]);
                if (!FPackageName::DoesPackageExist(Package)) { BeachPaths.Reset(); break; }
                BeachPaths.Emplace(Package+TEXT(".SM_")+Living::Names[K]);
            }
            Assets.Append(BeachPaths);
            if (Wild && WithScarp && Revision==1 && Field.Radius==512. && A->GetNetMode()==NM_Standalone &&
                Verdant::Wildwood::DisplayLayer(TEXT("WildwoodScarps")))
            {
                FacePaths.Emplace(TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Cove/SM_Spall.SM_Spall"));
                FacePaths.Emplace(TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Scarps/SM_SlipBed.SM_SlipBed"));
                FacePaths.Emplace(TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Scarps/SM_Splinters.SM_Splinters"));
                if (FacePaths.ContainsByPredicate([](const FSoftObjectPath& P)
                    {return !FPackageName::DoesPackageExist(P.GetLongPackageName());}))
                {
                    FacePaths.Reset();
                    UE_LOG(LogTemp,Display,TEXT("WILDWOOD_SCARPS fallback=packages"));
                }
                else Assets.Append(FacePaths);
            }
        }
        if (Wild)
        {
            auto Margin=FWoodlandBank::Claim(*A);
            if (Regrowth && (Regrowth->Wetland.Meshes.Num() || Regrowth->BankTrees.Paths.Num()))
                Regrowth->River=MoveTemp(Margin);
        }
        Ridge.Append(Assets,UseLedge || UseOutcrop,UseOutcrop,DistantRock && UseOutcrop);
        Load=UAssetManager::GetStreamableManager().RequestAsyncLoad(Assets);
        if (!Load) Phase=Failed;
        WorkMs=PeakMs=1000.*(FPlatformTime::Seconds()-Began);
    }

    void Clear()
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Pine.Clear();
        WoodTrial.Clear();
#endif
        if (Regrowth) Regrowth->Retire();
        Regrowth.Reset();
        DryMatter.Reset();
        ValleyStand.Clear();
        Verdant::Arbor::Retire(Spruces);
        if (Outcrop.IsValid()) Outcrop->DestroyComponent();
        Outcrop.Reset();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (CrestComponent.IsValid()) CrestComponent->DestroyComponent();
        CrestComponent.Reset();
        if (NorthComponent.IsValid()) NorthComponent->DestroyComponent();
        NorthComponent.Reset();
#endif
        Planting.Reset();
        Ridge.Reset();
        if (Swapped && Stock.IsValid()) Stock->SetVisibility(true);
        Swapped=false;
        if (YoungPending)
        {
            if (!YoungPending->LeadersShown) YoungPending->YoungTrial->Retire();
            YoungPending->Nursery.Retire();
            YoungPending->BankTrees.Retire();
        }
        YoungPending.Reset();
        for (auto& B:YoungBatches) if (B.IsValid()) B->DestroyComponent();
        YoungBatches.Reset();
        // Source replacements are distinct owner-generated primitives, not
        // members of Batches. Retire their exact admitted counterpart so a
        // failed/rebuilt layer cannot leave visible orphan vegetation behind.
        for (const auto& Pair:LanternYoungAdopted)
            if (auto* Actual=Pair.Source.Get()) Actual->DestroyComponent();
        LanternYoungAdopted.Reset();
        for (auto& B:Batches) if (B.IsValid()) B->DestroyComponent();
        for (auto& M:Mists) if (M.IsValid()) M->DestroyComponent();
        Batches.Reset();
        for (auto& Mesh:Petals) if (Mesh.IsValid()) Mesh->DestroyComponent();
        Petals.Reset();
        Blooms.Empty();
        Mists.Reset();
        ShelterByMist.Reset();
        Boulders.Empty();
        Groves.Empty();
        WaterSites.Empty();
        RockCells.Empty();
        for (auto& Group:Plants) Group.Empty();
        for (auto& Group:ValePlants) Group.Empty();
        Course.Empty();
        Reaches.Empty();
        Reefs.Reset();
        Roots.Empty();
        Load.Reset();
    }

    double Ground(double X,double Y) const
    {
        double H=0.;
        return Owner->FloorAt(Origin.TransformPosition(FVector(X*100,Y*100,0)),H) ? H*.01 : -100.;
    }

    Mosaic::Patch Site(double X,double Y,double Z,double Wet,double Shade) const
    {
        const double E=Ground(X+1,Y),W=Ground(X-1,Y),N=Ground(X,Y+1),S=Ground(X,Y-1);
        return Mosaic::Survey(Field,X,Y,Z,(E-W)*.5,(N-S)*.5,E+W+N+S-4*Z,Wet,Shade);
    }

    bool IndexRocks()
    {
        int Budget=640;
        while (RockGroup<Boulders.Num() && Budget>0)
        {
            auto* B=Boulders[RockGroup].Get();
            if (!B || !B->GetStaticMesh()) return false;
            // These are the original rocks, outside our palette. Their
            // extended bounds can still be locked after the foliage loads.
            if (B->GetStaticMesh()->IsCompiling()) return ++RockWait<600;
            RockWait=0;
            const FBox Box=B->GetStaticMesh()->GetBoundingBox();
            while (RockItem<B->GetInstanceCount() && Budget>0)
            {
                FTransform T;
                if (!B->GetInstanceTransform(RockItem++,T,false)) return false;
                const FVector P=T.TransformPosition(Box.GetCenter())*.01;
                const double Radius=Box.GetExtent().Size()*T.GetMaximumAxisScale()*.01;
                if (Radius>12.) return false;
                RockCells.FindOrAdd(FIntPoint(FMath::FloorToInt(P.X/8.),FMath::FloorToInt(P.Y/8.)))
                    .Emplace(P.X,P.Y,Radius);
                --Budget;
            }
            if (RockItem>=B->GetInstanceCount()) { ++RockGroup; RockItem=0; }
        }
        return true;
    }

    bool OnStone(double X,double Y,double Radius) const
    {
        return Verdant::Underwood::StoneAt(RockCells,X,Y,Radius);
    }

    double Cover(double X,double Y,double& Near) const
    {
        double Shade=0.;
        Near=1000.;
        const FIntPoint Cell(FMath::FloorToInt(X/3.65),FMath::FloorToInt(Y/3.65));
        for (int J=-2;J<=2;++J)
        for (int I=-2;I<=2;++I)
            if (Wild)
            {
                for (auto It=WoodlandRoots.CreateConstKeyIterator(Cell+FIntPoint(I,J));It;++It)
                {
                    const double D=FVector2D::Distance(It.Value(),FVector2D(X,Y));
                    Near=FMath::Min(D,Near);
                    Shade+=.68*(1.-Coast::Ramp(.9,5.9,D));
                }
            }
            else if (const auto* R=Roots.Find(Cell+FIntPoint(I,J)))
            {
                const double D=FVector2D::Distance(*R,FVector2D(X,Y));
                Near=FMath::Min(D,Near);
                Shade+=.56*(1.-Coast::Ramp(1.,6.6,D));
            }
        return FMath::Min(1.,Shade);
    }

    bool Tree(int K,bool Index)
    {
        FTransform T;
        if (!Stock->GetInstanceTransform(K,T,false)) return false;
        const FVector P=T.GetLocation()*.01;
        const int I=FMath::FloorToInt(P.X/3.65),J=FMath::FloorToInt(P.Y/3.65);
        if (Index)
        {
            if (Wild) WoodlandRoots.Add(FIntPoint(I,J),FVector2D(P.X,P.Y));
            else Roots.Add(FIntPoint(I,J),FVector2D(P.X,P.Y));
            if (UseForest) Forest.Add(Verdant::Arbor::ForestForm(*Owner.Get(),T));
        }
        else
        {
            double Near;
            const double Shade=Cover(P.X,P.Y,Near);
            const auto S=Site(P.X,P.Y,Ground(P.X,P.Y),Reaches.Contains(
                FIntPoint(FMath::FloorToInt(P.X/12.),FMath::FloorToInt(P.Y/12.))) ? .35 : 0.,Shade);
            if (S.Wood>.38 && Shade>.82 && T.GetScale3D().Z>.8)
                Groves.Add(FIntPoint(I,J),T.TransformPosition(FVector(4.,-2.,145.)));
            const int Kind=int(Mosaic::Succession(Field,I,J,P.X,P.Y,S));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (CheckTreePose) TrialTree.Emplace(Kind,Plants[Kind].Num());
#endif
            Plants[Kind].Add(T);
        }
        return true;
    }

    // Neither changing runoff nor the tide may decide which stems exist.
    bool Floodplain(double X,double Y,double Z) const
    {
        const auto* Indices=Reaches.Find(FIntPoint(FMath::FloorToInt(X/12.),FMath::FloorToInt(Y/12.)));
        if (!Indices) return false;
        const FVector P=Origin.TransformPosition(FVector(X*100,Y*100,Z*100));
        for (int K:*Indices)
        {
            const FVector A=Course[K-1],D=Course[K]-A;
            const double T=FMath::Clamp(((P.X-A.X)*D.X+(P.Y-A.Y)*D.Y)/FMath::Max(1.,D.SizeSquared2D()),0.,1.);
            const FVector Q=A+D*T;
            if (FVector::DistSquared2D(P,Q)<FMath::Square(435.) && P.Z<Q.Z+7.) return true;
        }
        return false;
    }

    void Colony(double X,double Y,int I,int J,double Bank,double Yaw,Mosaic::Reach Reach={})
    {
        if (Owner->GrassCover<=0. || ClumpCover<=0.) return;
        const double Z=Ground(X,Y);
        if (Z<=.32 || (Bank==0. && Z<1.05)) return;
        double Near;
        const double Shade=Cover(X,Y,Near);
        auto R=[&](int L){return Coast::Unit(Field.Seed,I,J,911+L);};
        const auto S=Site(X,Y,Z,Bank,Shade);
        const double Density=.17+.72*S.Wood+.51*S.Meadow+.73*S.Dune+.42*S.Bog+.28*S.Glade;
        if (S.Grade>.76 || R(2)>(Bank==0. ? Density : 1.)*ClumpCover*FMath::Min(1.f,Owner->GrassCover)) return;
        const auto Pick=Mosaic::Understory(S,1.-Shade,Bank,R(3));
        const auto Kind=Mosaic::BankSpecies(Reach,J>0 ? 1 : -1,R(6),Pick);
        const int N=Kind==Mosaic::Herb::Deadfall ? 1 : 3+int(R(4)*6.);
        const double Radius=Bank>0. ? .64 : 2.6;
        const bool Gravel=Shingle && Bank>0. && Reach.Valid && Kind==Mosaic::Herb::Shale;
        const int Side=J>0 ? 1 : -1;
        const FVector Flow=Gravel ? FRotator(0.,Yaw,0.).Vector() : FVector::ZeroVector;
        const auto Bed=[this](double X0,double Y0){return Ground(X0,Y0);};
        const double Shoulder=Gravel ? Mosaic::DryShoulder(X,Y,Z,-Side*Flow.Y,Side*Flow.X,Bed,
            [this](double A,double B,double C){return Floodplain(A,B,C);}) : 0.;
        for (int K=0;K<N;++K)
        {
            const int L=8+K*5;
            const double D=Radius*std::sqrt(R(L)),Angle=R(L+1)*6.283185307;
            const auto Bar=Gravel ? Mosaic::GravelTongue(Reach,Side,K,N,R(L),R(L+1),R(L+2),R(L+3)) :
                Mosaic::Gravel{};
            const double U=Gravel ? X+Flow.X*Bar.Along-Side*Flow.Y*(Bar.Out+Shoulder) : X+D*std::cos(Angle);
            const double V=Gravel ? Y+Flow.Y*Bar.Along+Side*Flow.X*(Bar.Out+Shoulder) : Y+D*std::sin(Angle);
            if (U*U+V*V<25. || (U>0. && FMath::Abs(V)<1.45)) continue;
            const double H=Ground(U,V);
            if (H<(Bank>0. ? .25 : 1.03)) continue;
            if (Gravel && (H<Z-.08 || H>Z+.48)) continue;
            if (Floodplain(U,V,H)) continue;
            double Gap;
            const double ShadeHere=Cover(U,V,Gap);
            if (Gap<.48) continue;
            const auto Plant=(K==N-1 && N>=4 && Bank==0. && D>1.52)
                ? Mosaic::Margin(Kind,S,ShadeHere,R(56)) : Kind;
            const bool Flat=Plant==Mosaic::Herb::Litter || Plant==Mosaic::Herb::Shale;
            const double Scale=Gravel ? Bar.Scale : .69+.59*R(L+2);
            const double Height=Scale*(.88+.28*R(L+4));
            const double Bearing=Yaw+(Gravel ? Bar.Yaw : (R(L+3)-.5)*(Bank>0. ? 82. : 360.));
            const double Pad=Scale*(Plant==Mosaic::Herb::Deadfall ? 1.06 :
                Plant==Mosaic::Herb::Shale ? .38 : .30);
            if (Gap<Pad+.25 || OnStone(U,V,Pad)) continue;
            const auto Seat=Gravel ? Mosaic::ShingleSeat(U,V,H,Scale,Height,Bed) :
                Mosaic::Seat(U,V,H,Pad,.61,(Flat ? .009 : .056)*Height,Flat,Bed);
            if (!Seat) continue;
            const FVector Up=FVector(-Seat.East,-Seat.North,1.).GetSafeNormal();
            const FQuat Q=FRotationMatrix::MakeFromZX(Up,FRotator(0.,Bearing,0.).Vector()).ToQuat();
            auto& Group=Plants[Living::Floor+int(Plant)];
            if (Group.Num()>=8192) continue;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (ValleyReview && Bank>0. && Plant==Mosaic::Herb::Shale)
            {
                ++ValleyShale;
                if (std::hypot(U+5.84,V+16.98)<12.) ++FordShale;
            }
#endif
            Group.Emplace(Q,FVector(U*100.,V*100.,100.*(H-Seat.Down)),FVector(Scale,Scale,Height));
        }
    }

    void FacesOfRock(int X,int Y,double Pitch)
    {
        auto& Group=Plants[Living::Scarp];
        if (!WithScarp || Group.Num()>=1200) return;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        ++ScarpProbes;
#endif
        const double U=(X+Coast::Unit(Field.Seed,X,Y,985))*Pitch;
        const double V=(Y+Coast::Unit(Field.Seed,X,Y,986))*Pitch;
        const auto B=Mosaic::Bedding(Field,X,Y,U,V,[this](double A,double D){return Ground(A,D);});
        if (!B.Width) return;
        const double Reach=std::hypot(1.61*B.Width,.96*B.Height)+.17;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (const auto* W=Owner->ReadyValley(); W && W->TrialFloor &&
            !W->TrialFloor->Preserved(U,V,std::max(1.80,Reach))) return;
#endif
        if (OnStone(U,V,Reach)) return;
        double Gap;
        Cover(U,V,Gap);
        const double Z=Ground(U,V);
        if (Gap<Reach+.25 || Floodplain(U,V,Z)) return;
        const FVector Up=FVector(-B.RiseX,-B.RiseY,1.).GetSafeNormal();
        const FVector Axis=FVector(B.RiseY,-B.RiseX,0.).GetSafeNormal();
        const FVector Across=Up^Axis;
        for (int I=-1;I<=1;++I)
        for (int J=-1;J<=1;++J)
        {
            if (!I && !J) continue;
            const FVector Edge=FVector(U,V,Z)+Axis*(I*1.61*B.Width)+Across*(J*.96*B.Height);
            if (Floodplain(Edge.X,Edge.Y,Edge.Z-.20)) return;
        }
        if ((ValleyReview || UseRock) && Touches(U,V,Reach)) TouchScarp=true;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (CrestTrial) CrestScarps.Add(U,V,Reach);
        if (NorthTrial) NorthScarps.Add(U,V,Reach);
#endif
        Group.Emplace(FRotationMatrix::MakeFromZX(Up,Axis).ToQuat(),
            FVector(U*100.,V*100.,100.*Z)-Up*1.2,FVector(B.Width,B.Height,.9));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        // Record the accepted slots before changing the four visible ribs.
        if (((Y==5 && (X==26 || X==28 || X==29)) || (Y==4 && X==29)) &&
            Owner.IsValid() && Owner->Digest==0x13780f7cu && Owner->ReadyValley() &&
            FParse::Param(FCommandLine::Get(),TEXT("ValleyScarpAudit")))
        {
            UE_LOG(LogTemp,Display,TEXT("VALLEY_SCARP cell=%d,%d slot=%d local=%.7f,%.7f,%.7f rise=%.7f,%.7f size=%.7f,%.7f"),
                X,Y,Group.Num()-1,U,V,Z,B.RiseX,B.RiseY,B.Width,B.Height);
        }
#endif
    }

    // Broken groups follow the local contour, with seedlings and flowers
    // spreading into openings. Read light from the actual new trunk map.
    // Related plants share a colony. Moist hollows, shaded slopes, the
    // high tide fringe and open meadows select distinct growth habits.
    static unsigned ValeForm(Mosaic::Herb Kind,double Water,double Shade,double Exposure,double Patch)
    {
        using H=Mosaic::Herb;
        switch (Kind)
        {
        case H::Fern:
            if (Shade>.31 && Water>.46) return Patch<.55 ? 501 : 502;
            return Water>.55 || Patch<.37 ? 503 : 504;
        case H::Yarrow: return Patch<.48 ? 505 : 506;
        case H::Sorrel: return Water>.52 ? 507 : 510;
        case H::Fireweed: return Water>.51 ? 508 : 509;
        case H::Oat: return Patch<.58 ? 511 : 512;
        case H::Lyme: return Patch<.62 ? 513 : 514;
        case H::Sedge: return Water>.70 || Patch<.35 ? 516 : 515;
        case H::Fescue: return Exposure>.56 || Patch<.43 ? 517 : 518;
        default: return 0;
        }
    }

    void WoodlandFloor(int I,int J,double Pitch)
    {
        using H=Mosaic::Herb;
        const auto* WorldData=Owner->ReadyValley();
        if (!WorldData || Owner->GrassCover<=0. || ClumpCover<=0.) return;
        auto R=[&](int K){return Coast::Unit(Field.Seed,I,J,14300+K);};
        const double X=(I+.09+.82*R(0))*Pitch,Y=(J+.09+.82*R(1))*Pitch;
        const auto S=WorldData->At(X,Y);
        if (!S || S->ElevationM<1.1 || S->NormalZ<.84 || S->ElevationM>94.) return;
        const double Z=Ground(X,Y);
        if (Z<1.22) return;
        const double Ribbon=Field.Noise(X,Y,9.,14402);
        const bool Riparian=S->ChannelM<8.;
        if (R(2)>ClumpCover*(.72+.31*Ribbon+.25*S->Moisture)*(1.-S->Bedrock*.86)) return;
        const double Angle=S->AspectRad.value_or(6.28*R(3))+1.571+.56*Ribbon;
        const double Dx=std::cos(Angle),Dy=std::sin(Angle);
        const int StemsHere=3+int(6.*R(4));
        const double Vigor=.75+.49*R(5);
        Living::FloorRelief::Reading Relief;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Living::FloorRelief::Reading BeforeFloor;
#endif
        bool ReadColony=false;
        for (int K=0;K<StemsHere;++K)
        {
            const int N=8+8*K;
            const double Along=5.8*((K+.16+.68*R(N))/StemsHere-.5);
            const double Across=1.92*(R(N+1)-.5)+.18*Along*Ribbon;
            const double U=X+Along*Dx-Across*Dy,V=Y+Along*Dy+Across*Dx;
            const double Height=Ground(U,V);
            if (Height<1.23 || Floodplain(U,V,Height) || OnStone(U,V,.44)) continue;
            double Gap;
            const double Shade=Cover(U,V,Gap);
            if (Gap<.65) continue;
            const double Pick=R(N+2)<.72 ? R(6) : R(N+3);
            const bool Trail=U*U+V*V<10. || (U>0. && U<65. && std::abs(V)<1.06);
            H Kind;
            if (Trail)
            {
                if (R(N+4)>.24) continue;
                Kind=Pick<.56 ? H::Moss : H::Litter;
            }
            else if (Height<3.15 && S->CoastM<16.) Kind=Pick<.68 ? H::Lyme : H::Fescue;
            else if (Riparian || S->Moisture>.67)
                Kind=Pick<.38 ? H::Sedge : Pick<.59 ? H::Reed : Pick<.86 ? H::Moss : H::Fern;
            else if (Shade>.31)
                Kind=Pick<.34 ? H::Fern : Pick<.48 ? H::Fungi : Pick<.67 ? H::Sorrel :
                     Pick<.83 ? H::Litter : Pick<.93 ? H::Moss : H::Bilberry;
            else if (Ribbon>.18)
                Kind=Pick<.32 ? H::Fireweed : Pick<.55 ? H::Yarrow : Pick<.77 ? H::Oat : H::Sorrel;
            else Kind=Pick<.29 ? H::Fescue : Pick<.57 ? H::Oat : Pick<.79 ? H::Bilberry :
                      Pick<.92 ? H::Yarrow : H::Fern;
            auto& Group=Plants[Living::Floor+int(Kind)];
            if (Group.Num()+ValeByHerb[int(Kind)]>=8192) continue;
            const double Size=Vigor*(.72+.44*R(N+5)),Tall=Size*(.84+.35*R(N+6));
            const bool Flat=Kind==H::Litter;
            const auto Seat=Mosaic::Seat(U,V,Height,.30*Size,.61,(Flat ? .009 : .056)*Tall,Flat,
                [this](double A,double B){return Ground(A,B);});
            if (!Seat) continue;
            const FVector Up=FVector(-Seat.East,-Seat.North,1.).GetSafeNormal();
            const auto Turn=FRotationMatrix::MakeFromZX(Up,FRotator(0.,360.*R(N+7),0.).Vector()).ToQuat();
            if (K<3 && !Trail && !Riparian && Shade<.4 && Height>3. &&
                (Kind==H::Yarrow || Kind==H::Fireweed) && R(97)<.36)
            {
                auto& Patch=Blooms.FindOrAdd(FIntPoint(FMath::FloorToInt(U/64.),FMath::FloorToInt(V/64.)));
                Patch.Grow(Field.Seed,I*8+K,J,FVector(U,V,Height)*100.,Size);
                if (Regrowth) Regrowth->Flowers.Emplace(U,V,.62*Size+.36);
                ++Spikes;
            }
            else
            {
                auto* Target=&Group;
                unsigned ReliefCode=0;
                if (ValeReady)
                {
                    const auto Code=ValeForm(Kind,S->Moisture,Shade,S->Exposure,R(98));
                    if (const auto* Form=Living::Vale::Find(Code))
                    {
                        const double Reach=Form->TiltedRadiusM*Size;
                        // Keep the original rooted clump where a larger crown
                        // would touch rock or wood. No second placement roll.
                        if (Gap>Reach+.18 && (Reach<=.44 || !OnStone(U,V,Reach)))
                        {
                            Target=&ValePlants[Code-501];
                            ++ValeByHerb[int(Kind)];
                            ReliefCode=Code;
                        }
                    }
                }
                Target->Emplace(Turn,FVector(U*100.,V*100.,100.*(Height-Seat.Down)),FVector(Size,Size,Tall));
                if (ReliefEnabled && Living::FloorRelief::Eligible(ReliefCode))
                {
                    if (!ReadColony)
                    {
                        ReadColony=true;
                        ++ReliefReads;
                        const auto* Sources=Owner->ReadyCanopy();
                        const auto Mat=Sources && Digest==WorldData->Digest ?
                            Sources->At(*WorldData,X,Y) : std::nullopt;
                        const auto Region=!Mat ? std::nullopt : StandTrial ?
                            Verdant::Ecoregions::Neighbourhood(*WorldData,X,Y,*S,std::nullopt,Owner->RegionalProfiles()) :
                            Verdant::Ecoregions::Sample(*WorldData,X,Y,*S,std::nullopt,Owner->RegionalProfiles());
                        if (Region && RegionalTrial)
                        {
                            // Only the post-placement response. Keep the signed
                            // stand, original deposit map and every prior claim.
                            const auto Bias=Verdant::Ecoregions::Regional::Plants(*Region,*Mat);
                            Relief={Bias.Fronds,Bias.Short,Bias.Bank};
                        }
                        else if (Region)
                            Relief=Living::FloorRelief::Read(*Region,Mat->Shade,Mat->Duff,Mat->Moss);
                        else ++ReliefMissing;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                        BeforeFloor=Relief;
                        if (LocalFloor.Requested && Region && Sources && Mat)
                            Relief=LocalFloor.At(Owner->CanopyRegions.Get(),*WorldData,*Sources,
                                X,Y,*Mat,*Region,*S,Relief);
#endif
                    }
                    const auto Fits=[&](double Depth)
                    {
                        const auto Check=Mosaic::Seat(U,V,Height,.30*Size,.61,Depth,false,
                            [this](double A,double B){return Ground(A,B);});
                        if (Check && Check.Down<=Seat.Down) return true;
                        ++ReliefKept;
                        return false;
                    };
                    double Show=Living::FloorRelief::Height(Relief,ReliefCode,Size,Tall,Shade,Fits);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    // A shorter trial plant can fail a support the original
                    // plant passed. Keep that original seated height on refusal.
                    if (LocalFloor.Apply && Show==Tall && BeforeFloor.Short!=Relief.Short &&
                        ReliefCode>504 && ReliefCode!=515 && ReliefCode!=516)
                        Show=Living::FloorRelief::Height(BeforeFloor,ReliefCode,Size,Tall,Shade,Fits);
#endif
                    if (Show!=Tall)
                    {
                        Target->Last().SetScale3D(FVector(Size,Size,Show));
                        if (Show>Tall) ++ReliefLift;
                        else ++ReliefLower;
                    }
                }
            }
            ++Flowers;
            if (U<0. || U>=144. || std::abs(V)>=48.) ++Beyond;
        }
    }

    bool SubmitFlowers()
    {
        if (!Leaves.IsValid()) return false;
        auto It=Blooms.CreateIterator();
        auto& P=It.Value();
        auto* Mesh=NewObject<UProceduralMeshComponent>(Owner.Get(),NAME_None,RF_Transient|RF_DuplicateTransient);
        Petals.Add(Mesh);
        Mesh->SetupAttachment(Owner->GetRootComponent());
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCastShadow(false);
        Mesh->SetMaterial(0,Leaves.Get());
        Mesh->SetCullDistance(9600.f);
        Mesh->SetBoundsScale(1.15f);
        Mesh->CreateMeshSection_LinearColor(0,P.Points,P.Indices,P.Normals,P.UV,{},{},{},P.Colors,P.Tangents,false,false);
        Mesh->RegisterComponent();
        if (!Mesh->IsRegistered()) return false;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && defined(VERDANT_ZEPHYR_BLOOM) && VERDANT_ZEPHYR_BLOOM
        if (Wild && P.TrialBlooms() && Owner.IsValid() && Mesh->GetOwner()==Owner.Get() && Mesh->IsVisible())
        {
            for (int32 Edge:P.PetalEdges)
            {
                if (!P.Points.IsValidIndex(Edge) || !P.Points.IsValidIndex(Edge+1)) continue;
                const FVector Bud=(P.Points[Edge]+P.Points[Edge+1])*.5;
                Verdant::Zephyr::Bloom(*Owner.Get(),Mesh,Bud);
            }
        }
#endif
        FlowerFaces+=P.Indices.Num()/3;
        It.RemoveCurrent();
        return true;
    }

    void ShortTurf(int Cell)
    {
        // Scattered low rosettes on the edges of the same worn ground as
        // the original grass. Preserve short footing and an irregular gap.
        if (Owner->GrassCover<=0. || ClumpCover<=0.) return;
        const auto R=[&](int N){return Coast::Unit(Field.Seed,Cell,0,990+N);};
        const auto SiteCenter=Mosaic::TurfSite(Field.Seed,Cell,
            [this](double X0,double Y0){return Ground(X0,Y0);});
        const double X=SiteCenter.X,Y=SiteCenter.Y,H=SiteCenter.H;
        if (H<1.25 || Coast::LandformAt(Field,X,Y,H).Sand>.35) return;
        const double Open=Coast::PathCover(X,Y);
        const double Pocket=Coast::Ramp(-.52,.31,Field.Noise(X,Y,2.75,990));
        if (R(2)>Owner->GrassCover*ClumpCover*(.25+.67*Pocket)*(.65+.52*Open)) return;
        for (int K=0;K<4;++K)
        {
            const int N=3+K*5;
            const double U=X+(R(N)-.5)*1.45,V=Y+(R(N+1)-.5)*.93;
            if (!Mosaic::TurfClear(SiteCenter,U,V) || OnStone(U,V,.46)) continue;
            const double Z=Ground(U,V);
            if (Z<1.11 || Floodplain(U,V,Z)) continue;
            double Gap;
            const double Canopy=Cover(U,V,Gap);
            if (Gap<.68) continue;
            const auto Fringe=Mosaic::GladeEdge(Field,U,V,Z,Canopy,K,R(N+2),R(24+K));
            const auto Herb=Fringe.Kind;
            auto& Group=Plants[Living::Floor+int(Herb)];
            if (Group.Num()>=8192) continue;
            const double Scale=.58+.45*R(N+4);
            const bool Flat=Herb==Mosaic::Herb::Litter;
            const double Height=Scale*Fringe.Height;
            const auto Seat=Mosaic::Seat(U,V,Z,.30*Scale,.34,(Fringe.Tall ? .056 : .078)*Height,
                Flat,[this](double X0,double Y0){return Ground(X0,Y0);});
            if (!Seat) continue;
            const FVector Up=FVector(-Seat.East,-Seat.North,1.).GetSafeNormal();
            const auto Q=FRotationMatrix::MakeFromZX(Up,FRotator(0.,360.*R(N+3),0.).Vector()).ToQuat();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            ++TurfCount;
#endif
            Group.Emplace(Q,FVector(U*100.,V*100.,100.*(Z-Seat.Down)),FVector(Scale,Scale,Height));
        }
    }

    void Strand(int Ray)
    {
        const auto Sites=Mosaic::Drift(Field,Ray,[this](double U,double V){return Ground(U,V);});
        for (int Slot=0;Slot<int(Sites.size());++Slot)
        {
            const auto& S=Sites[Slot];
            if (!S.Scale) continue;
            const auto Form=VariedBeach ? Mosaic::Form(Field.Seed,Ray,Slot) : Mosaic::BeachForm{0,1.,1.,false};
            const int Original=S.Wood ? Living::Wrack : Living::Floor+int(Mosaic::Herb::Shale);
            const int Kind=Form.Variant ? Living::Beach+(S.Wood ? 0 : 3)+Form.Variant-1 : Original;
            auto& Group=Plants[Kind];
            if (Group.Num()>=(S.Wood ? 384 : 8192)) continue;
            const double Radius=(S.Wood ? .93 : .5)*S.Scale;
            if (OnStone(S.X,S.Y,Radius) || Floodplain(S.X,S.Y,S.Z)) continue;
            double Gap;
            Cover(S.X,S.Y,Gap);
            if (Gap<Radius+.25) continue;
            const FVector Up=FVector(-S.RiseX,-S.RiseY,1.).GetSafeNormal();
            const double A=std::cos(S.Yaw),B=std::sin(S.Yaw);
            const FVector Axis(A,B,A*S.RiseX+B*S.RiseY);
            const FVector P(S.X*100.,S.Y*100.,S.Z*100.);
            Group.Emplace(FRotationMatrix::MakeFromZX(Up,Form.Reverse ? -Axis : Axis).ToQuat(),
                P+Up*(S.Scale*(S.Wood ? .30 : -.45)),S.Scale*FVector(Form.LongScale,Form.WideScale,1.));
        }
    }

    void DressReach(int K)
    {
        const FVector P=Course[K],T=(Course[K+1]-Course[K-1]).GetSafeNormal2D();
        if (P.Z<Origin.GetLocation().Z+69. || T.IsNearlyZero()) return;
        const FVector Side(-T.Y,T.X,0.);
        Mosaic::Reach R;
        if (K>=3 && K+3<Course.Num())
        {
            auto Station=[&](int J)
            {
                const FVector L=Origin.InverseTransformPosition(Course[J])*.01;
                const double Bed=Ground(L.X,L.Y);
                return Mosaic::Station{L.X,L.Y,L.Z,Bed<=-99. ? L.Z : Bed};
            };
            R=Mosaic::Profile(Station(K-3),Station(K),Station(K+3));
            if (R.Valid)
            {
                const FVector L=Origin.InverseTransformPosition(P)*.01;
                const FVector Left=L-Side*9.,Right=L+Side*9.;
                double Near;
                const double Shelter=Mosaic::Shelter(L.Z,Ground(Left.X,Left.Y),
                    Ground(Right.X,Right.Y),Cover(L.X,L.Y,Near));
                if (R.Score>.065 || Shelter>.38) WaterSites.Add({P,R,Shelter});
            }
        }
        if (Wild) return;
        // Use the fitted centreline for repeatable bank position, not the
        // transient wet edge. Flooding and spray never seed new vegetation.
        for (int Sign:{-1,1})
        {
            for (double D=.65;D<=5.5;D+=.32)
            {
                const FVector B=Origin.InverseTransformPosition(P+Side*(100.*D*Sign))*.01;
                const double H=Ground(B.X,B.Y);
                if (H<B.Z+.07) continue;
                Colony(B.X,B.Y,K,Sign*6000,1.,T.Rotation().Yaw,R);
                // A second patch on the high side of an incised reach,
                // separated from the wet toe by a strip of exposed sediment.
                if (R.Cascade>.42 && Sign*R.Bend<0.)
                    Colony(B.X+Side.X*Sign*1.65,B.Y+Side.Y*Sign*1.65,K,Sign*6001,
                           .66,T.Rotation().Yaw,R);
                break;
            }
        }
    }

    void Mist(FVector P,double Radius,double Shelter)
    {
        auto* M=NewObject<ULocalFogVolumeComponent>(Owner.Get(),NAME_None,RF_Transient);
        M->SetMobility(EComponentMobility::Movable);
        M->SetWorldLocation(P);
        M->SetWorldScale3D(FVector(Radius/ULocalFogVolumeComponent::GetBaseVolumeSize()));
        M->SetRadialFogExtinction(.05f);
        M->SetHeightFogExtinction(.15f);
        M->SetHeightFogFalloff(float(Mosaic::Falloff(Radius,Shelter)));
        M->SetFogPhaseG(.58f);
        M->SetFogStartDistance(0.f);
        M->RegisterComponent();
        Mists.Add(M);
        ShelterByMist.Add(Shelter);
    }

    void Landmarks()
    {
        const Mosaic::ReefSet Accepted=Reefs->Finish();
        for (int I=0;I<Accepted.Count;++I)
        {
            const auto& R=Accepted.Sites[I];
            const FVector P(R.Xcm,R.Ycm,0.);
            const double Scale=R.ScaleThousandths*.001;
            const int Kind=R.Arch ? Living::Arch : Living::Stack;
            if (Kind==Living::Arch)
            {
                ArchCenter=Origin.TransformPosition(P+FVector(0.,0.,600.*Scale));
                ArchKey=R.Key;
            }
            Plants[Kind].Emplace(FRotator(0.,R.YawMilliDegrees*.001,0.),P,FVector(Scale));
            UE_LOG(LogTemp,Display,TEXT("LANDSCAPE reef=%s xy_cm=%d,%d yaw_mdeg=%d permille=%d key=%016llx digest=%08x"),
                Living::Names[Kind],R.Xcm,R.Ycm,R.YawMilliDegrees,R.ScaleThousandths,uint64(R.Key),Digest);
            if (Plants[Living::Stack].Num()>=3) break;
        }
    }

    Living::Batch* CreateBatch(int K,UStaticMesh* Variant=nullptr,[[maybe_unused]] int FaceIndex=-1)
    {
        using namespace Living;
        // Use the same batch and key for the early prefix and the final append.
        const bool Low=!Variant && UseLowbush(K);
        const bool RigidMat=Low && K==Cushion;
        UStaticMesh* Art=Variant ? Variant : Low ?
            Cast<UStaticMesh>(Lowbush[int(RigidMat)].ResolveObject()) : ArtFor(K);
        if (!Art || !Art->GetMaterial(0)) return nullptr;
        auto* B=NewObject<Batch>(Owner.Get(),NAME_None,RF_Transient|RF_DuplicateTransient);
        Batches.Add(B);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        BatchKeys.Add(Variant ? DisplayCount+FaceIndex : K);
#endif
        B->SetupAttachment(Owner->GetRootComponent());
        const auto LanternRole=Verdant::Lantern::ForName(BatchName(K));
        UStaticMesh* LanternArt=Owner->LanternComparison && K>=Floor ?
            (LanternRole==Verdant::Lantern::Kind::Sapling ? Verdant::Lantern::StaticYoung(Art->GetBoundingBox().GetSize().Z,uint64(Field.Seed)^uint64(K)*0x9e3779b9u) : Verdant::Lantern::Static(LanternRole,uint64(Field.Seed)^uint64(K)*0x9e3779b9u)) : nullptr;
        if (Owner->LanternComparison && K>=Floor && LanternRole!=Verdant::Lantern::Kind::Unsupported) B->ComponentTags.Add(TEXT("LanternRequired"));
        if (LanternArt) Verdant::Lantern::ConfigureStaticRendering(*B,LanternArt);
        B->SetStaticMesh(LanternArt ? LanternArt : Art);
        if (LanternArt && !Verdant::Lantern::BindStaticSourceMaterials(*B)) return nullptr;
        if (LanternArt) B->ComponentTags.Add(TEXT("LanternArt"));
        if (LanternArt && LanternRole==Verdant::Lantern::Kind::Fern)
            B->ComponentTags.Add(TEXT("GroundContactRooted"));

        if (!LanternArt && !K)
        {
            B->SetMaterial(0,Stock->GetMaterial(0));
            B->SetLODDistanceScale(.72f);
        }
        else if (!LanternArt)
        {
            const int Stem=Motion[K];
            auto* Parent=Stem ? HerbBase.Get() : Art->GetMaterial(0);
            if (Stem && Brush.Active.IsValid()) Parent=Brush.Active.Get();
            const bool Stone=(K>=Arch-1 && K<=Stack) || K==Scarp || (K>=Beach+3 && K<Total);
            auto& Surface=RigidMat ? DryMatter : Stem ? Stems[Stem-1] : (Stone ? Rock : Leaves);
            if (!Surface.IsValid())
            {
                Surface=UMaterialInstanceDynamic::Create(Parent,Owner.Get());
                if (Stem && Surface.IsValid())
                    Surface->SetScalarParameterValue(TEXT("StemClass"),float(Stem));
                if (RigidMat && Surface.IsValid())
                {
                    Surface->SetScalarParameterValue(TEXT("StemClass"),0.f);
                    Surface->SetScalarParameterValue(TEXT("Response"),0.f);
                    if (Regrowth) Regrowth->Rigid=Surface;
                }
                // Seed new foliage and stone before their first visible frame.
                Weather(true);
            }
            if (Low && (!Surface.IsValid() || Surface->Parent!=Parent)) return nullptr;
            // Custom palette materials retain their own authored parameters.
            if (Surface.IsValid() && Surface->Parent==Parent)
                B->SetMaterial(0,Surface.Get());
        }
        B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        B->SetCanEverAffectNavigation(false);
        B->SetCastShadow(K<Floor || K==Arch || K==Stack || (LanternArt && LanternRole!=Verdant::Lantern::Kind::Grass && LanternRole!=Verdant::Lantern::Kind::Flower));
        B->SetEvaluateWorldPositionOffset(Verdant::Lantern::LivingGroundWind(*B) || (!RigidMat && (K<Arch-1 || K>=Total)));
        // M_HerbWind supplies the per-instance 36 cm displacement bound.
        if (Motion[K])
        {
            Brush.Shape(*B);
            B->SetWorldPositionOffsetDisableDistance(0);
            UE_LOG(LogTemp,Display,TEXT("LANDSCAPE herb=%s class=%d material=%s"),
                *BatchName(K),Motion[K],*GetNameSafe(B->GetMaterial(0)));
        }
        B->SetBoundsScale(!K ? 1.55f : 1.08f);
        B->InstancingRandomSeed=int32(Coast::Scramble(Field.Seed^(311u+K))&0x7ffffffeu)+1;
        if (K<Floor)
        {
            B->SetCullDistances(28000,35000);
            B->SetWorldPositionOffsetDisableDistance(FMath::RoundToInt(100.f*FMath::Clamp(Owner->CanopyMotionDistance,0.f,350.f)));
            B->SetVisibility(false);
        }
        else if (K<Arch || K==Wrack || K>=Beach) B->SetCullDistances(4400,6000);
        else if (K==Scarp) B->SetCullDistances(17200,21500);
        B->RegisterComponent();
        return B;
    }

    // Run only in the final detail pass, after the survey and exclusions.
    // Recover the unsunk local pivot and grade from the unchanged double pose.
    // Yield with Cursor still on Scarp so no submission is partially visible.
    bool PreparingScarps(double HalfPitch,double Start)
    {
        using namespace Living;
        using namespace Verdant::Aesthetica::Scarps;
        const auto& Group=Plants[Scarp];
        if (FacePaths.Num()!=FaceCount || Group.IsEmpty() || First[Scarp].Prefix) return false;
        const auto* Terrain=Owner->ReadyValley();
        if (!Terrain || Terrain->Digest!=Digest || Group.Num()>1200)
        {
            FaceSites.Reset();
            return false;
        }
        if (!FaceSites) FaceSites=MakeUnique<Verdant::Aesthetica::Scarps::Display<>>();
        const int Initial=FaceCursor,End=FMath::Min(Group.Num(),Initial+128);
        for (;FaceCursor<End;++FaceCursor)
        {
            if (FaceCursor!=Initial && (FaceCursor-Initial)%16==0 && FPlatformTime::Seconds()-Start>.00085) return true;
            const auto& Pose=Group[FaceCursor];
            const FVector Up=Pose.GetRotation().GetAxisZ(),S=Pose.GetScale3D();
            if (!Pose.IsValid() || Up.Z<=0. || S.Z!=.9)
            {
                FaceSites.Reset();
                return false;
            }
            const FVector Centre=Pose.GetLocation()+Up*1.2;
            const FVector P=Centre*.01;
            const Mosaic::Parting Bed{-Up.X/Up.Z,-Up.Y/Up.Z,S.X,S.Y};
            const int X=FMath::FloorToInt(P.X/HalfPitch+1.e-10),Y=FMath::FloorToInt(P.Y/HalfPitch+1.e-10);
            const auto Site=Terrain->At(P.X,P.Y);
            // The existing support test rejects any refined cell in the full
            // 1.80 m box. A unit pose allows grades up to 10, including scarps.
            const bool Dry=Site && Site->ChannelM>26. && Owner->SupportsRootCone(
                FTransform(Centre-FVector(0.,0.,1.)),180.,10.);
            const auto Choice=Verdant::Aesthetica::Scarps::Select(Field.Seed,X,Y,P.X,P.Y,P.Z,Bed,Dry,
                [this](double A,double D){return Ground(A,D);});
            FaceSites->Record(FaceCursor,P.X,P.Y,P.Z,Bed,Choice);
        }
        return FaceCursor<Group.Num();
    }

    bool SubmitScarps(double Start)
    {
        using namespace Living;
        using namespace Verdant::Aesthetica::Scarps;
        auto& Group=Plants[Scarp];
        auto Sites=MoveTemp(FaceSites);
        auto* Original=ArtFor(Scarp);
        if (!Sites || FaceCursor!=Group.Num() || FacePaths.Num()!=FaceCount || Motion[Scarp] ||
            !Original || Original->GetPathName()!=TEXT("/Game/UnwrittenLands/Landscape/SM_Scarp.SM_Scarp"))
            return false;
        auto* Parent=Original->GetMaterial(0);
        if (!Parent || Parent->GetPathName()!=TEXT("/Game/UnwrittenLands/Landscape/M_LittoralBeds.M_LittoralBeds") ||
            (Rock.IsValid() && Rock->Parent!=Parent)) return false;
        UStaticMesh* Art[FaceCount]={};
        for (int I=0;I<FaceCount;++I)
        {
            auto* Mesh=Cast<UStaticMesh>(FacePaths[I].ResolveObject());
            if (!IsValid(Mesh) || Mesh->IsCompiling() || Mesh->GetPathName()!=FacePaths[I].ToString() ||
                !Mesh->HasValidRenderData(true) || Mesh->GetStaticMaterials().Num()!=1 ||
                Mesh->GetMaterial(0)!=Parent) return false;
            Art[I]=Mesh;
        }
        const auto Split=Plan::Build(*Sites,Group.Num(),true);
        if (!Split) return false;
        const int Omitted=int(Split->Group(Face::Stock).size());
        const int Prior=Batches.Num();
        auto Undo=[&]()
        {
            for (int I=Prior;I<Batches.Num();++I)
                if (auto* B=Batches[I].Get()) B->DestroyComponent();
            Batches.SetNum(Prior,EAllowShrinking::No);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            BatchKeys.SetNum(Prior,EAllowShrinking::No);
#endif
            return false;
        };
        Batch* Added[FaceCount]={};
        double Cost[FaceCount]={};
        int Visible=0;
        for (int I=0;I<FaceCount;++I)
        {
            const auto Slots=Split->Group(Face(I+1));
            if (Slots.empty()) continue;
            const double Begin=FPlatformTime::Seconds();
            TArray<FTransform> Instances;
            Instances.Reserve(int(Slots.size()));
            for (const auto Index:Slots) Instances.Add(Group[Index]);
            auto* B=CreateBatch(Scarp,Art[I],I);
            if (!B || !B->IsRegistered() || B->GetStaticMesh()!=Art[I] ||
                !Rock.IsValid() || B->GetMaterial(0)!=Rock.Get()) return Undo();
            B->AddInstances(Instances,false,false,false);
            if (B->GetInstanceCount()!=Instances.Num()) return Undo();
            Visible+=B->GetInstanceCount();
            Added[I]=B;
            Cost[I]=1000.*(FPlatformTime::Seconds()-Begin);
        }
        if (Visible+Omitted!=Group.Num()) return Undo();
        for (int I=0;I<FaceCount;++I)
            if (const auto* B=Added[I])
                UE_LOG(LogTemp,Display,TEXT("LANDSCAPE batch=%s instances=%d bytes=%llu register_ms=%.4f"),
                    FaceNames[I],B->GetInstanceCount(),uint64(B->PerInstanceSMData.GetAllocatedSize()),Cost[I]);
        UE_LOG(LogTemp,Display,TEXT("WILDWOOD_SCARPS accepted=%d visible=%d omitted=%d groups=%d submit_ms=%.4f"),
            Group.Num(),Visible,Omitted,Batches.Num()-Prior,1000.*(FPlatformTime::Seconds()-Start));
        Count+=Visible;
        Group.Empty();
        return true;
    }

    bool Submit(int K,bool Early=false)
    {
        using namespace Living;
        auto& Group=K<Total ? Plants[K] : ValePlants[K-Total];
        if (Group.IsEmpty()) return true;
        if ((!ReplaceCanopy && K<Trees) || (!ReviewReefs && (K==Arch || K==Stack))) return false;
        const double BeforeSubmit=FPlatformTime::Seconds();
        auto& Patch=First[K];
        const int N=Group.Num();
        if (!Owner->LanternComparison && !Early && !Patch.Prefix && K==Scarp && !FacePaths.IsEmpty())
        {
            if (SubmitScarps(BeforeSubmit)) return true;
            UE_LOG(LogTemp,Display,TEXT("WILDWOOD_SCARPS fallback=stock accepted=%d"),N);
        }
        auto* B=Patch.Prefix ? Patch.Group.Get() : CreateBatch(K);
        if (!B || !B->IsRegistered() || B->GetInstanceCount()!=Patch.Prefix || N<Patch.Prefix) return false;
        // Keep the prefix in Plants for the ordinary per-species limit.
        // Remove it only when appending, never clear live instances.
        if (Patch.Prefix) Group.RemoveAt(0,Patch.Prefix,EAllowShrinking::No);
        // Flatten the rigid cushions underfoot only at final display. All root
        // tests and neighbouring plants keep their original clearance.
        if (Wild && !Early && K==Floor+int(Mosaic::Herb::Moss) && Revision==1 &&
            Verdant::Wildwood::DisplayLayer(TEXT("WildwoodSward")))
        {
            int Worn=0;
            for (auto& Pose:Group)
            {
                const FVector P=Pose.GetLocation()*.01;
                const double End=FMath::Max(-P.X,P.X-65.);
                const double D=FMath::Sqrt(FMath::Square(FMath::Max(0.,End))+P.Y*P.Y);
                if (D>=1.06) continue;
                auto Scale=Pose.GetScale3D();
                Scale.Z*=.28+.72*FMath::SmoothStep(.24,1.06,D);
                Pose.SetScale3D(Scale);
                ++Worn;
            }
            UE_LOG(LogTemp,Display,TEXT("WILDWOOD_TREAD cushions=%d"),Worn);
        }
        if (!Group.IsEmpty())
        {
            if (B->ComponentHasTag(TEXT("LanternArt")))
            {
                UStaticMesh* Old=ArtFor(K); UStaticMesh* New=B->GetStaticMesh();
                if (!Old || !New) return false;
                TArray<FTransform> ArtPoses; ArtPoses.Reserve(Group.Num());
                for (const auto& Pose:Group)
                {
                    if (Verdant::Lantern::ForName(BatchName(K))==Verdant::Lantern::Kind::Sapling) { auto Native=Pose; Native.SetScale3D(FVector::OneVector); ArtPoses.Add(Native); }
                    else ArtPoses.Add(Verdant::Lantern::Fit(Pose,Old->GetBoundingBox(),New->GetBoundingBox(),false));
                }
                B->AddInstances(ArtPoses,false,false,false);
                UE_LOG(LogTemp,Display,TEXT("LANTERN_LANDSCAPE role=%s mesh=%s added=%d"),*BatchName(K),*New->GetPathName(),ArtPoses.Num());
                Verdant::Lantern::Record(BatchName(K),New->GetPathName(),ArtPoses);
            }
            else
            {
                B->AddInstances(Group,false,false,false);
                if (Owner->LanternComparison && K>=Floor)
                {
                    if (B->ComponentHasTag(TEXT("LanternRequired"))) { UE_LOG(LogTemp,Warning,TEXT("LANTERN_GAP landscape=%s count=%d"),*BatchName(K),Group.Num()); }
                    else { UE_LOG(LogTemp,Display,TEXT("LANTERN_LEGACY landscape=%s count=%d"),*BatchName(K),Group.Num()); }
                }
            }
        }
        if (N!=B->GetInstanceCount()) return false;
        if (!Owner->LanternComparison && !Early && UseLowbush(K))
        {
            if (B->GetStaticMesh()!=Lowbush[int(K==Cushion)].ResolveObject() ||
                B->GetMaterial(0)!=(K==Cushion ? DryMatter.Get() : Stems[0].Get())) return false;
            UE_LOG(LogTemp,Display,TEXT("WILDWOOD_LOWBUSH mesh=%s count=%d prefix=%d class=%d"),
                *B->GetStaticMesh()->GetName(),N,Patch.Prefix,Motion[K]);
        }
        if (Early)
        {
            Patch.Group=B;
            Patch.Prefix=N;
            UE_LOG(LogTemp,Display,TEXT("LANDSCAPE early kind=%s count=%d register_ms=%.4f elapsed_ms=%.3f"),
                *BatchName(K),N,1000.*(FPlatformTime::Seconds()-BeforeSubmit),1000.*(FPlatformTime::Seconds()-Began));
            return true;
        }
        Count+=N;
        if (K>=Total)
        {
            const auto& Form=Vale::Forms[K-Total];
            const bool Scan=B->ComponentHasTag(TEXT("LanternArt"));
            if (!Verdant::Lantern::MaterialAdmission::Accept(Scan,B->GetMaterial(0)!=nullptr,
                Verdant::Lantern::StaticSourceMaterialsMatch(*B),B->GetMaterial(0)==Stems[Form.StemClass-1].Get()))
            {
                if (Owner->LanternComparison) UE_LOG(LogTemp,Warning,TEXT("LANTERN_VALE_REJECT code=%u mesh=%s source=%d reason=bound_material_contract"),Form.Code,*B->GetStaticMesh()->GetPathName(),int(Scan));
                return false;
            }
            if (Owner->LanternComparison) UE_LOG(LogTemp,Display,TEXT("LANTERN_VALE_LIVE code=%u mesh=%s count=%d material=%s"),Form.Code,*B->GetStaticMesh()->GetPathName(),N,Scan?TEXT("source"):TEXT("stock"));
            UE_LOG(LogTemp,Display,TEXT("WILDWOOD_HERB code=%u form=%s stems=%d class=%d lod=%d"),
                Form.Code,UTF8_TO_TCHAR(Form.Name),N,Form.StemClass,B->GetStaticMesh()->GetNumLODs());
        }
        UE_LOG(LogTemp,Display,TEXT("LANDSCAPE batch=%s instances=%d bytes=%llu register_ms=%.4f"),
               *BatchName(K),N,uint64(B->PerInstanceSMData.GetAllocatedSize()),1000.*(FPlatformTime::Seconds()-BeforeSubmit));
        Group.Empty();
        return true;
    }

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "BrushWitness.inl"
#endif

    void Weather(bool Initialize=false)
    {
        const double Now=Owner->GetWorld()->GetTimeSeconds();
        if (!Initialize && Now<NextWeather) return;
        const auto Sample=Owner->SampleEnvironment(Origin.GetLocation());
        if (!Sample.bValid) return;
        NextWeather=Now+.12;
        const auto& C=Sample.Climate;
        const FLinearColor Wind(Sample.Wind.X,Sample.Wind.Y,Owner->HasFace() ? C.Gust : 1.f,1.f);
        const float Epoch=float(Sample.ServerSeconds-Now);
        const float Wetness=Sample.Wetness*RainDarkening;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (WoodTrial.Host.Generation && (Owner->WorldId!=WoodTrial.OwnerId || Owner->Digest!=Digest ||
            !WoodTrial.CurrentBed(*Owner.Get()) || !WoodTrial.Host.Wetness(Wetness))) WoodTrial.Clear();
#endif
        if (Regrowth && Regrowth->Rigid.IsValid()) DryMatter=Regrowth->Rigid;
        if (DryMatter.IsValid()) DryMatter->SetScalarParameterValue(TEXT("Wetness"),Wetness);
        Brush.Refresh(*Owner.Get(),Stems,Now,float(Sample.Wetness),Initialize);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (!Initialize && TraceBrush) WitnessBrush(float(Sample.Wetness));
#endif
        Ridge.Weather(Wetness);
        ValleyStand.Weather(Wind,Epoch,LeafResponse,Wetness);
        if (Spruces) Verdant::Arbor::Refresh(Spruces,Wind,Epoch,LeafResponse,Wetness);
        for (auto* Mat:{Leaves.Get(),Rock.Get(),Stems[0].Get(),Stems[1].Get(),Stems[2].Get()})
        {
            if (!Mat) continue;
            Mat->SetScalarParameterValue(TEXT("Wetness"),Wetness);
            if (Mat!=Rock.Get())
            {
                Mat->SetVectorParameterValue(TEXT("Wind"),Wind);
                Mat->SetScalarParameterValue(TEXT("Response"),LeafResponse);
                Mat->SetScalarParameterValue(TEXT("Epoch"),Epoch);
            }
        }
        for (int I=0;I<Mists.Num();++I)
        {
            auto* M=Mists[I].Get();
            if (!M) continue;
            const FVector P=M->GetComponentLocation();
            const auto Density=Mosaic::Valley(ShelterByMist[I],C.Elevation,C.Light,C.Fog,Sample.Wind.Size(),
                Owner->GustAt(P,Sample.ServerSeconds),Owner->RainAt(P,Sample.ServerSeconds),Sample.Wetness);
            M->SetHeightFogExtinction(float(RiverMist*Density.Height));
            M->SetRadialFogExtinction(float(RiverMist*Density.Radial));
        }
    }

    const FLanternYoungAdoption* LanternYoungPair(const Living::Batch* Carrier) const
    {
        return LanternYoungAdopted.FindByPredicate([Carrier](const FLanternYoungAdoption& Row){return Row.Carrier.Get()==Carrier;});
    }

    static bool LanternYoungSourceIdentity(const UPrimitiveComponent& Source,int32 Count,FString& Mesh)
    {
        if (const auto* Static=Cast<UHierarchicalInstancedStaticMeshComponent>(&Source))
        {
            const auto* Art=Static->GetStaticMesh().Get();
            if (!Art || !Art->GetPathName().StartsWith(TEXT("/Game/BlackAlder/")) || Static->GetInstanceCount()!=Count ||
                !Verdant::Lantern::StaticSourceMaterialsMatch(*Static)) return false;
            Mesh=Art->GetPathName(); return true;
        }
        if (const auto* Skin=Cast<UInstancedSkinnedMeshComponent>(&Source))
        {
            const auto* Art=Skin->GetSkinnedAsset();const auto* Provider=Skin->GetTransformProvider();
            const FString NativePath=Art?Art->GetPathName():FString();
            const bool NativeSpruce=NativePath.Contains(TEXT("/Game/Megaplant_Library/Tree_Norway_Spruce/Tree_Norway_Spruce_01/Tree_Norway_Spruce_01_D."));
            const bool NativeAspen=Verdant::Lantern::AspenTrialRequested() && NativePath.Contains(TEXT("/Game/Megaplant_Library/Tree_European_Aspen/Tree_European_Aspen_01/Tree_European_Aspen_01_D."));
            if (!Art || !(NativeSpruce || NativeAspen) ||
                Skin->GetInstanceCount()!=Count || !Provider || !Provider->IsGpuOnly() ||
                Provider->GetClass()->GetPathName()!=TEXT("/Script/DynamicWind.DynamicWindData") || !Skin->GetMaterial(0)) return false;
            Mesh=Art->GetPathName(); return true;
        }
        return false;
    }

    bool LanternYoungLive(const FLanternYoungAdoption& Pair) const
    {
        auto* Carrier=Pair.Carrier.Get();auto* Actual=Pair.Source.Get();FString ActualMesh;
        return Owner.IsValid() && Owner->LanternComparison && Carrier && Actual &&
            Carrier->GetOwner()==Owner.Get() && Actual->GetOwner()==Owner.Get() &&
            Carrier->IsRegistered() && Carrier->bHiddenInGame && Carrier->GetInstanceCount()==Pair.Count &&
            Carrier->ComponentHasTag(Pair.Role) && Actual->ComponentHasTag(Pair.Role) &&
            Actual->ComponentHasTag(TEXT("LanternVisual")) && Actual->IsRegistered() &&
            Actual->IsVisible() && !Actual->bHiddenInGame && Pair.Count>0 && Pair.RootIdentity &&
            Actual->GetCollisionEnabled()==ECollisionEnabled::NoCollision &&
            LanternYoungSourceIdentity(*Actual,Pair.Count,ActualMesh);
    }

    bool AdmitLanternYoung(Living::Batch& Carrier,UPrimitiveComponent& Actual,uint32 Code)
    {
        const int32 AdoptedCount=Carrier.GetInstanceCount();FString ActualMesh;
        if (!Owner.IsValid() || !Owner->LanternComparison || AdoptedCount<=0 || !Carrier.bHiddenInGame ||
            !Actual.ComponentHasTag(TEXT("LanternVisual")) || LanternYoungPair(&Carrier) ||
            !LanternYoungSourceIdentity(Actual,AdoptedCount,ActualMesh)) return false;
        // Compare every actual native instance with the canonical ordered
        // underwood record. Only visual fit scale may differ; roots and
        // orientation must coincide, and authored young art uses unit scale.
        uint64 Identity=14695981039346656037ull;
        auto Mix=[&](uint64 V){Identity=(Identity^V)*1099511628211ull;};
        Mix(Code);Mix(AdoptedCount);
        for (int32 Index=0;Index<AdoptedCount;++Index)
        {
            FTransform Before,After;
            if (!Carrier.GetInstanceTransform(Index,Before,false)) return false;
            if (const auto* Static=Cast<UHierarchicalInstancedStaticMeshComponent>(&Actual))
            {
                if (!Static->GetInstanceTransform(Index,After,false)) return false;
            }
            else if (const auto* Skin=Cast<UInstancedSkinnedMeshComponent>(&Actual))
            {
                if (!Skin->GetInstanceTransform(Skin->GetInstanceId(Index),After,false)) return false;
            }
            else return false;
            if (!Before.GetLocation().Equals(After.GetLocation(),.05) ||
                !Before.GetRotation().Equals(After.GetRotation(),.0001) ||
                !After.GetScale3D().Equals(FVector::OneVector,.0001)) return false;
            Mix(Index); const FVector P=Before.GetLocation();
            Mix(uint64(FMath::RoundToInt64(P.X*100.)));Mix(uint64(FMath::RoundToInt64(P.Y*100.)));Mix(uint64(FMath::RoundToInt64(P.Z*100.)));
            const auto Q=Before.GetRotation();
            Mix(uint64(FMath::RoundToInt64(Q.X*100000.)));Mix(uint64(FMath::RoundToInt64(Q.Y*100000.)));Mix(uint64(FMath::RoundToInt64(Q.Z*100000.)));Mix(uint64(FMath::RoundToInt64(Q.W*100000.)));
        }
        const FName Role(*FString::Printf(TEXT("LanternYoungRole%u"),Code));
        Carrier.ComponentTags.AddUnique(Role);Actual.ComponentTags.AddUnique(Role);
        FLanternYoungAdoption Pair;Pair.Carrier=&Carrier;Pair.Source=&Actual;Pair.Code=Code;Pair.Count=AdoptedCount;Pair.RootIdentity=Identity;Pair.Role=Role;
        if (!LanternYoungLive(Pair)) return false;
        LanternYoungAdopted.Add(Pair);
        UE_LOG(LogTemp,Display,TEXT("LANTERN_YOUNG_ADOPT code=%u carrier=%s source=%s count=%d roots=%016llx visible=1 registered=1"),
            Code,*Carrier.GetStaticMesh()->GetPathName(),*ActualMesh,AdoptedCount,static_cast<unsigned long long>(Identity));
        return true;
    }

    bool LanternYoungSourceReady(const FLanternYoungAdoption& Pair) const
    {
        if (!LanternYoungLive(Pair)) return false;
        if (const auto* Static=Cast<UHierarchicalInstancedStaticMeshComponent>(Pair.Source.Get()))
            return !Static->IsAsyncBuilding() && Static->IsTreeFullyBuilt() && !Static->IsPSOPrecaching();
        return true; // Native skinned registration/provider checked separately.
    }

    bool Realized(bool RequireVisible) const
    {
        if (Batches.IsEmpty()) return false;
        for (const auto& Ref:Batches)
        {
            const auto* B=Ref.Get();
            if (!B || !B->IsRegistered() || B->IsAsyncBuilding() || !B->IsTreeFullyBuilt() || B->IsPSOPrecaching()) return false;
            if (RequireVisible)
            {
                const auto* Pair=LanternYoungPair(B);
                if (Pair ? !LanternYoungSourceReady(*Pair) : !B->IsVisible() || (Owner->LanternComparison && B->bHiddenInGame)) return false;
            }
        }
        return true;
    }

    bool Step()
    {
        using namespace Living;
        // Bounded whole-island pass. No view input, eviction or per-turn work.
        const int Cells=FMath::Min(72,FMath::CeilToInt(Field.Radius/7.));
        const double Pitch=Field.Radius/Cells;
        const int N=Stock->GetInstanceCount();
        if (N!=OriginalTrees || !Stock->IsQueryCollisionEnabled() ||
            (Wild ? Stock.Get()!=Owner->WildwoodCarrier() || Stock->IsVisible() :
                    (!ReplaceCanopy && !Stock->IsVisible()))) return false;
        const Mosaic::ArrivalGrid Grid{Cells};
        const int End[]={N,N,Trees,Grid.Nearby()+(Wild ? 0 : Grid.Turf()),int(UE_ARRAY_COUNT(FirstHerbs))+(ValeReady ? ValeCount : 0),
            Grid.All(),FMath::Max(0,Course.Num()-2),Mosaic::ReefSearch::Rays,ValeReady ? DisplayCount : VariedBeach ? Total : Beach};
        // Small prefix and detail batches can finish within the same slice.
        // Keep the order, the scarp preparation boundary and all HISM/PSO checks.
        static const bool SerialFloor=Verdant::Wildwood::ReviewLayer(TEXT("WoodlandSerialFloor"));
        const bool Combine=Wild && Revision==1 && Owner.IsValid() && Owner->Recipe.ForestVersion==2 &&
            Owner->GetNetMode()==NM_Standalone && !SerialFloor;
        const int MaxGroups=Combine ? 4 : 1;
        const int Budget[]={1024,384,1,144,MaxGroups,360,48,6,MaxGroups};
        static_assert(UE_ARRAY_COUNT(End)==Complete && UE_ARRAY_COUNT(Budget)==Complete);
        const double Start=FPlatformTime::Seconds();
        const bool Submitting=Phase==CanopyPass || Phase==FirstPass || Phase==DetailPass;
        if (RockGroup<Boulders.Num() && !IndexRocks()) return false;
        // At this boundary the original transforms and early prefixes still
        // exist. Finish or discard the optional layer before consuming them.
        if (Regrowth && Phase==DetailPass && Cursor==Trees)
        {
            namespace U=Verdant::Underwood;
            const auto Status=Regrowth->Advance(*this,Trees,Total,DisplayCount,Start);
            const double PriorWork=Regrowth->WorkMs,PriorPeak=Regrowth->PeakMs;
            const int Proposed=Regrowth->Check,Added=Regrowth->Total;
            const uint64 GrantHash=Regrowth->Hash;
            if (Status==U::FLayer::Result::Done)
            {
                if (Owner->LanternComparison)
                {
                    for (int K=0;K<U::Slots;++K)
                    {
                        auto* B=Regrowth->Pending[K].Get();auto* Actual=Regrowth->PendingSkin[K].Get();
                        if (B && B->bHiddenInGame)
                        {
                            if (!Actual || !AdmitLanternYoung(*B,*Actual,U::Code(K)))
                            {
                                UE_LOG(LogTemp,Warning,TEXT("LANTERN_YOUNG_REJECT code=%u reason=missing_or_mismatched_native_counterpart"),U::Code(K));
                                return false;
                            }
                        }
                        else if (Actual)
                        {
                            UE_LOG(LogTemp,Warning,TEXT("LANTERN_YOUNG_REJECT code=%u reason=double_visible_or_missing_carrier"),U::Code(K));
                            return false;
                        }
                    }
                }
                for (int K=0;K<U::Slots;++K)
                    if (auto* B=Regrowth->Pending[K].Get())
                    {
                        B->SetVisibility(true);
                        Batches.Add(B);
                        if (Owner->LanternComparison && B->IsRegistered() && B->IsVisible() && !B->bHiddenInGame)
                            UE_LOG(LogTemp,Display,TEXT("LANTERN_UNDERWOOD_LIVE code=%u mesh=%s count=%d visible=1 registered=1"),U::Code(K),*B->GetStaticMesh()->GetPathName(),B->GetInstanceCount());
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                        BatchKeys.Add(DisplayCount+FaceCount+K);
#endif
                        if (K>=U::ShadeEnd)
                        {
                            UE_LOG(LogTemp,Display,TEXT("WILDWOOD_COLONY code=%u form=%s total=%d class=%d"),
                                U::Code(K),*U::Name(K),B->GetInstanceCount(),U::Class(K));
                            continue;
                        }
                        if (K>=U::BankEnd)
                        {
                            UE_LOG(LogTemp,Display,TEXT("WILDWOOD_SHADE code=%u form=%s total=%d class=%d"),
                                U::Code(K),*(K==U::BankEnd ? B->GetStaticMesh()->GetName().RightChop(3) : U::Name(K)),B->GetInstanceCount(),U::Class(K));
                            continue;
                        }
                        UE_LOG(LogTemp,Display,TEXT("WILDWOOD_YOUNG code=%u form=%s total=%d class=%d"),
                            U::Code(K),*U::Name(K),B->GetInstanceCount(),U::Class(K));
                    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                if (Regrowth->Survivors) RecoverySurvey.Reveal(*Regrowth,WoodTrial);
#endif
                Count+=Regrowth->Total+Regrowth->BrushCount+Regrowth->ExtraCount;
                if (Regrowth->YoungTrial && Regrowth->Colonies && Regrowth->Ferns.Finished)
                    YoungPending=MoveTemp(Regrowth);
                Regrowth.Reset();
            }
            else if (Status==U::FLayer::Result::Failed)
            {
                UE_LOG(LogTemp,Warning,TEXT("WILDWOOD_REGROWTH fallback=prior"));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                WoodTrial.Clear();
#endif
                Regrowth->Retire();
                Regrowth.Reset();
                if (!LowbushReady) DryMatter.Reset();
            }
            const double Cost=1000.*(FPlatformTime::Seconds()-Start);
            if (Regrowth)
            {
                Regrowth->WorkMs=PriorWork+Cost;
                Regrowth->PeakMs=FMath::Max(PriorPeak,Cost);
            }
            else if (Status==U::FLayer::Result::Done)
            {
                UE_LOG(LogTemp,Display,TEXT("WILDWOOD_REGROWTH proposed=%d added=%d ids=%016llx work_ms=%.3f peak_ms=%.3f reveal_ms=%.3f"),
                    Proposed,Added,GrantHash,PriorWork+Cost,FMath::Max(PriorPeak,Cost),Cost);
            }
            WorkMs+=Cost;
            PeakMs=FMath::Max(PeakMs,Cost);
            return true;
        }
        const bool Waiting=Phase==ArrivalPass && RockGroup<Boulders.Num();
        const auto PlantCell=[&](Mosaic::ArrivalGrid::Cell Cell)
        {
            const int X=Cell.X,Y=Cell.Y;
            if (Wild) { WoodlandFloor(X,Y,Pitch); return; }
            Colony((X+Coast::Unit(Field.Seed,X,Y,911))*Pitch,
                   (Y+Coast::Unit(Field.Seed,X,Y,912))*Pitch,X,Y,0.,0.);
        };
        for (int I=0;!Waiting && I<Budget[Phase] && Cursor<End[Phase];++I,++Cursor)
        {
            if (I && (Phase==FirstPass || Phase==DetailPass) && FPlatformTime::Seconds()-Start>=.00055) break;
            if (Phase<CanopyPass)
            {
                if (!Tree(Cursor,Phase==RootsPass)) return false;
            }
            else if (Phase==ArrivalPass)
            {
                if (Cursor<Grid.Nearby()) PlantCell(Grid.Early(Cursor));
                else
                {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    const double BeforeTurf=FPlatformTime::Seconds();
#endif
                    ShortTurf(Cursor-Grid.Nearby());
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    TurfMs+=1000.*(FPlatformTime::Seconds()-BeforeTurf);
#endif
                }
            }
            else if (Phase==FirstPass)
            {
                constexpr int EarlyCount=int(UE_ARRAY_COUNT(FirstHerbs));
                const int Key=Cursor<EarlyCount ? Floor+int(FirstHerbs[Cursor]) : Total+Cursor-EarlyCount;
                const int Num=Key<Total ? Plants[Key].Num() : ValePlants[Key-Total].Num();
                if (I && Num>1024) break;
                if (!Submit(Key,true)) return false;
                if (Num>1024) {++Cursor; break;}
            }
            else if (Phase==FloorPass)
            {
                const auto Cell=Grid.Island(Cursor);
                const int X=Cell.X,Y=Cell.Y;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                const double ProbeStart=FPlatformTime::Seconds();
#endif
                for (int Pass=0;Pass<4;++Pass)
                    FacesOfRock(2*X+Pass%2,2*Y+Pass/2,.5*Pitch);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                ScarpMs+=1000.*(FPlatformTime::Seconds()-ProbeStart);
#endif
                if (!Grid.IsEarly(Cell)) PlantCell(Cell);
            }
            else if (Phase==RiverPass) DressReach(Cursor+1);
            else if (Phase==StrandPass)
            {
                for (int J=0;J<4;++J) Strand(Cursor*4+J);
                if (ReviewReefs) Reefs->Advance(Field,Owner->Recipe.Version,[this](double U,double V){return Ground(U,V);},1);
            }
            else if (Phase==DetailPass)
            {
                const int Num=Cursor<Total ? Plants[Cursor].Num() : ValePlants[Cursor-Total].Num();
                const bool Separate=Cursor==Scarp || Num>1024;
                if (I && Separate) break;
                if (Cursor==Scarp && PreparingScarps(.5*Pitch,Start)) break;
                if (!Submit(Cursor)) return false;
                if (Separate) {++Cursor; break;}
            }
            else if (!Submit(Cursor)) return false;
            if ((Phase==StrandPass || (Shingle && Phase==RiverPass) || I%16==15) && FPlatformTime::Seconds()-Start>.0012) {++Cursor; break;}
        }
        if (Cursor==End[Phase])
        {
            if ((Phase==DetailPass || (Phase==FirstPass && Leaves.IsValid())) && Blooms.Num())
            {
                do { if (!SubmitFlowers()) return false; }
                while (Blooms.Num() && FPlatformTime::Seconds()-Start<.00085);
                const double Slice=1000.*(FPlatformTime::Seconds()-Start);
                WorkMs+=Slice;
                SubmitMs+=Slice;
                PeakMs=FMath::Max(PeakMs,Slice);
                return true;
            }
            // Submit immediately after classifying all stems. Ground cover,
            // riverbanks and offshore tests never delay the change of crowns.
            // Both submissions still wait on the actual native HISM and PSOs.
            if (Phase==CanopyPass && Count!=N) return false;
            if (Submitting && Phase!=FirstPass && !Realized(Phase==DetailPass))
            {
                const double PendingMs=1000.*(FPlatformTime::Seconds()-Start);
                WorkMs+=PendingMs;
                SubmitMs+=PendingMs;
                PeakMs=FMath::Max(PeakMs,PendingMs);
                if(Owner->LanternComparison && Phase==DetailPass)
                {
                    const double Now=FPlatformTime::Seconds();
                    if(!LanternReadyFrames)LanternReadySince=Now;
                    ++LanternReadyFrames;
                    int32 Invalid=0,Hidden=0,Async=0,Tree=0,PSO=0;
                    const Batch* FirstPending=nullptr;
                    for(const auto& Ref:Batches)
                    {
                        const auto* B=Ref.Get();
                        if(!B || !B->IsRegistered()){++Invalid;continue;}
                        const auto* Pair=LanternYoungPair(B);
                        const bool IsHidden=Pair ? !LanternYoungLive(*Pair) : !B->IsVisible() || B->bHiddenInGame;
                        const auto* SourceStatic=Pair?Cast<UHierarchicalInstancedStaticMeshComponent>(Pair->Source.Get()):nullptr;
                        const bool IsAsync=B->IsAsyncBuilding() || (SourceStatic && SourceStatic->IsAsyncBuilding());
                        const bool TreePending=!B->IsTreeFullyBuilt() || (SourceStatic && !SourceStatic->IsTreeFullyBuilt());
                        const bool PSOPending=B->IsPSOPrecaching() || (SourceStatic && SourceStatic->IsPSOPrecaching());
                        Hidden+=int32(IsHidden);Async+=int32(IsAsync);Tree+=int32(TreePending);PSO+=int32(PSOPending);
                        if(!FirstPending && (IsHidden||IsAsync||TreePending||PSOPending))FirstPending=B;
                    }
                    const double Elapsed=Now-LanternReadySince;
                    const bool Wait=Verdant::Lantern::FinalReadiness::Continue(!Batches.IsEmpty() && Invalid==0 && Hidden==0,LanternReadyFrames,Elapsed);
                    if(LanternReadyFrames==1 || LanternReadyFrames%120==0 || !Wait)
                        UE_LOG(LogTemp,Display,TEXT("LANTERN_FINAL_READINESS frames=%d wall=%.3f invalid=%d hidden=%d async=%d tree=%d pso=%d first=%s wait=%d"),LanternReadyFrames,Elapsed,Invalid,Hidden,Async,Tree,PSO,*GetNameSafe(FirstPending?FirstPending->GetStaticMesh().Get():nullptr),int32(Wait));
                    return Wait;
                }
                return ++WaitFrames<300;
            }
            if(Owner->LanternComparison && Phase==DetailPass)
            {
                int32 SourceCount=0;for(const auto& Pair:LanternYoungAdopted) SourceCount+=Pair.Count;
                UE_LOG(LogTemp,Display,TEXT("LANTERN_FINAL_READINESS PASS frames=%d wall=%.3f young_pairs=%d young_count=%d"),LanternReadyFrames,LanternReadyFrames?FPlatformTime::Seconds()-LanternReadySince:0.,LanternYoungAdopted.Num(),SourceCount);
            }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            // The northern face and southern shelf each create a mesh section.
            // Retain the same exclusion indices but never register both in one
            // step. Re-enter DetailPass at its end, without submitting again.
            if (Phase==DetailPass && NorthTrial && UseOutcrop && !NorthStaged)
            {
                NorthStaged=true;
                const double Before=FPlatformTime::Seconds();
                SubmitMs+=1000.*(Before-Start);
                auto* Face=Ridge.ForOutcrop(Rock.Get(),Owner.Get(),ReviewCleared());
                if (Face && Face!=Rock.Get())
                    NorthComponent=Terra::InstallNorth(*Owner.Get(),Face,ReviewCleared(),Roots,RockCells,NorthScarps);
                const double Elapsed=1000.*(FPlatformTime::Seconds()-Start);
                WorkMs+=Elapsed;
                PeakMs=FMath::Max(PeakMs,Elapsed);
                UE_LOG(LogTemp,Display,TEXT("VERDANT_NORTH registered=%d step_ms=%.3f"),int(NorthComponent.IsValid()),Elapsed);
                return true;
            }
            if (Phase==FloorPass && LandscapeWalk::Requested(Owner->GetWorld()))
            {
                const int Accepted=Plants[Scarp].Num();
                UE_LOG(LogTemp,Display,TEXT("LANDSCAPE scarp_probes=%d accepted=%d rejected=%d placement_ms=%.4f turf=%d turf_ms=%.4f"),
                    ScarpProbes,Accepted,ScarpProbes-Accepted,ScarpMs,TurfCount,TurfMs);
            }
#endif
            if (Phase==StrandPass)
            {
                if (ValleyStand.Job && ValleyStand.Advance(*this,
                    !UseWalk && !ReplaceCanopy && Revision==1 && ArtPath==Living::PalettePath() &&
                    Owner.IsValid() && Owner->ReadyValley() && (Owner->IsVerdantJourney() || !FParse::Param(FCommandLine::Get(),TEXT("LoadWaymark"))),
                    Start,Living::Floor))
                {
                    const double Cost=1000.*(FPlatformTime::Seconds()-Start);
                    WorkMs+=Cost;
                    PeakMs=FMath::Max(PeakMs,Cost);
                    return true;
                }
                if (!UseWalk) PreviewGrove();
                else if (Verdant::Biosphere::ContinueWalk(*this,Planting,ReviewCleared(),Start))
                {
                    const double Cost=1000.*(FPlatformTime::Seconds()-Start);
                    WorkMs+=Cost;
                    PeakMs=FMath::Max(PeakMs,Cost);
                    return true;
                }
            }
            if (Phase==StrandPass && ReviewReefs) Landmarks();
            if (Phase==CanopyPass)
            {
                WaitFrames=0;
                for (auto& B:Batches) if (B.IsValid()) B->SetVisibility(true);
                Stock->SetVisibility(false);
                Swapped=true;
            }
            // The ground-only path reads each original transform for shade
            // and clearance once. It never allocates, classifies, submits
            // or toggles a tree. Keep the original renderer and its shadows.
            if (Phase==RootsPass && !ReplaceCanopy) Phase=ArrivalPass;
            // Both forests enumerate identical ground sites in the same
            // order, including PerInstanceRandom and each species cap.
            else if (Phase==ArrivalPass && ReplaceCanopy) Phase=FloorPass;
            else Phase=Stage(int(Phase)+1);
            Cursor=Phase==DetailPass ? Trees : 0;
        }
        const double FinalStartMs=1000.*(FPlatformTime::Seconds()-Start);
        if (Submitting) SubmitMs+=FinalStartMs;
        if (Phase==Complete)
        {
            for (const auto& Ref:Batches)
                if (!Ref.IsValid() || Ref->GetCollisionEnabled()!=ECollisionEnabled::NoCollision) return false;
            WaterSites.Sort([](const FReachSite& A,const FReachSite& B)
            {
                if (A.Merit()!=B.Merit()) return A.Merit()>B.Merit();
                return A.Location.X!=B.Location.X ? A.Location.X<B.Location.X : A.Location.Y<B.Location.Y;
            });
            int Queries=0;
            for (const auto& Site:WaterSites)
            {
                if (RiverMist<=0.f || Mists.Num()>=6 || Queries>=18) break;
                const FVector P=Site.Location;
                if (Mists.ContainsByPredicate([P](const auto& Ref)
                    {return Ref.IsValid() && FVector::Dist2D(Ref->GetComponentLocation(),P)<3100.;})) continue;
                ++Queries;
                const auto Sample=Confluence::At(*Owner.Get(),P);
                if (Sample.Body!=Confluence::EBody::Channel || Sample.DepthM<.045) continue;
                const auto& Reach=Site.Section;
                Mist(P,1100.+900.*Reach.Pool,Site.Shelter);
                UE_LOG(LogTemp,Display,TEXT("LANDSCAPE reach drop_m=%.3f grade=%.3f nominal_cut=%.3f sampled_depth=%.3f shelter=%.3f"),
                    Reach.Drop,Reach.Grade,Reach.Cut,Sample.DepthM,Site.Shelter);
            }
            if (!Mists.IsEmpty()) Weather(true);
            ReviewValley();
            if (UseSpruce && ReviewCleared())
                Spruces=Verdant::Arbor::Start(*Owner.Get(),Stock.Get(),
                    ValleyReview && FParse::Param(FCommandLine::Get(),TEXT("ArborControl")),
                    UseNewRoots,MoveTemp(Forest));
            WaterSites.Empty();
            if (!YoungPending)
            {
                Reaches.Empty();
                Course.Empty();
                RockCells.Empty();
                Load.Reset();
            }
            Boulders.Empty();
            Roots.Empty();
            WoodlandRoots.Empty();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (LocalFloor.Requested)
                UE_LOG(LogTemp,Display,TEXT("LL_CANOPY_FLOOR apply=%d tried=%u read=%u invalid=%u candidate=%u fern_bias=%.6f short_bias=%.6f"),
                    int(LocalFloor.Apply),LocalFloor.Tried,LocalFloor.Read,LocalFloor.Invalid,
                    LocalFloor.Changed,LocalFloor.FernShift,LocalFloor.ShortShift);
#endif
            if (ReliefEnabled)
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_RELIEF reads=%d missing=%d lower=%d lift=%d seat_kept=%d regional=%d"),
                    ReliefReads,ReliefMissing,ReliefLower,ReliefLift,ReliefKept,int(RegionalTrial));
            if (Wild) UE_LOG(LogTemp,Display,TEXT("WILDWOOD_FLOOR roots=%d outside=%d trunks=%d lupines=%d faces=%d patches=%d"),Flowers,Beyond,N,Spikes,FlowerFaces,Petals.Num());
            Reefs.Reset();
        }
        const double Ms=1000.*(FPlatformTime::Seconds()-Start);
        WorkMs+=Ms;
        PeakMs=FMath::Max(PeakMs,Ms);
        if (Phase==Complete)
        {
            UE_LOG(LogTemp,Display,TEXT("LANDSCAPE layer mixed=%d stock_visible=%d physical=%d trunks=%d reef=%d bodies=0"),
                ReplaceCanopy,Stock->IsVisible(),Stock->IsQueryCollisionEnabled(),OriginalTrees,ReviewReefs);
            UE_LOG(LogTemp,Display,TEXT("LANDSCAPE ready trees=%d total=%d groups=%d fog=%d work_ms=%.3f submit_ms=%.3f peak_ms=%.3f finalize_ms=%.3f elapsed_ms=%.3f"),
                N,Count,Batches.Num(),Mists.Num(),WorkMs,SubmitMs,PeakMs,Ms-FinalStartMs,1000.*(FPlatformTime::Seconds()-Began));
        }
        return true;
    }

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    void Audit()
    {
        if (Reported || ++ReviewTicks<12) return;
        if (!LandscapeWalk::Requested(Owner->GetWorld())) { Reported=true; return; }
        for (auto& Ref:Batches)
            if (Ref.IsValid() && (Ref->IsAsyncBuilding() || !Ref->IsTreeFullyBuilt()) && ReviewTicks<120) return;
        Reported=true;
        if (CheckTreePose)
        {
            // Compare every submitted world-space stem against the source
            // HISM. Include the trunk axis, crown, and two transverse points
            // so translation, scale and rotation errors cannot cancel.
            const double Start=FPlatformTime::Seconds();
            Living::Batch* TreesByKind[Living::Trees]={};
            int Submitted=0,Supported=0;
            for (int I=0;I<BatchKeys.Num();++I)
            {
                if (BatchKeys[I]>=Living::Trees || !Batches[I].IsValid()) continue;
                TreesByKind[BatchKeys[I]]=Batches[I].Get();
                Submitted+=Batches[I]->GetInstanceCount();
            }
            double Error=0.;
            const FVector Markers[]={FVector(4.,-2.,0.),FVector(4.,-2.,100.),
                                     FVector(4.,-2.,400.),FVector(24.,-2.,100.),FVector(4.,18.,100.)};
            for (int I=0;I<TrialTree.Num();++I)
            {
                const FIntPoint Entry=TrialTree[I];
                auto* Group=TreesByKind[Entry.X];
                FTransform A,B;
                if (!Group || !Group->IsVisible() || !Stock->GetInstanceTransform(I,A,true) ||
                    !Group->GetInstanceTransform(Entry.Y,B,true)) continue;
                double Mismatch=0.;
                for (const FVector& Mark:Markers)
                    Mismatch=FMath::Max(Mismatch,FVector::Distance(A.TransformPosition(Mark),B.TransformPosition(Mark)));
                Error=FMath::Max(Error,Mismatch);
                if (Mismatch<=.01) ++Supported;
            }
            TrialTree.Empty();
            UE_LOG(LogTemp,Display,TEXT("LANDSCAPE alignment source=%d submitted=%d aligned=%d max_cm=%.6f ms=%.4f"),
                Stock->GetInstanceCount(),Submitted,Supported,Error,1000.*(FPlatformTime::Seconds()-Start));
        }
        // A hidden stock renderer must still answer physical contact queries.
        // Sample the same narrow body as the island's GroveTest, across the
        // entire source array. No test collider or player movement override.
        int Contacts=0,UnexpectedBodies=0;
        for (int I=0;I<16;++I)
        {
            FTransform T;
            const int Target=I*Stock->GetInstanceCount()/16;
            if (!Stock->GetInstanceTransform(Target,T,true)) continue;
            const FVector P=T.TransformPosition(FVector(4.,-2.,100.));
            const FVector Across=T.TransformVector(FVector(32.,0.,0.));
            FHitResult Hit;
            if (Owner->GetWorld()->LineTraceSingleByChannel(Hit,P-Across,P+Across,ECC_Visibility) &&
                Hit.GetComponent()==Stock.Get() && Hit.Item==Target)
                ++Contacts;
        }
        for (const auto& Ref:Batches)
            if (!Ref.IsValid() || Ref->GetCollisionEnabled()!=ECollisionEnabled::NoCollision) ++UnexpectedBodies;
        UE_LOG(LogTemp,Display,TEXT("LANDSCAPE trunk_hits=%d/16 visual_bodies=%d stock_visible=%d"),
            Contacts,UnexpectedBodies,Stock->IsVisible());
        // Test-only fingerprint of the actual transforms after HISM build.
        // No camera input, feature identity, map coordinates or save data.
        // The engine bulk-serializes this array as packed matrices.
        const double FingerprintStart=FPlatformTime::Seconds();
        static_assert(sizeof(FInstancedStaticMeshInstanceData)==sizeof(FMatrix));
        uint32 ByKind[Living::DisplayCount+Living::FaceCount+Verdant::Underwood::Slots]={};
        for (int J=0;J<Batches.Num();++J)
        {
            if (const auto* B=Batches[J].Get())
            {
                const auto& Data=B->PerInstanceSMData;
                ByKind[BatchKeys[J]]=FCrc::MemCrc32(Data.GetData(),
                    int32(Data.Num()*sizeof(FInstancedStaticMeshInstanceData)));
            }
        }
        UE_LOG(LogTemp,Display,TEXT("LANDSCAPE fingerprint_ms=%.4f"),
               1000.*(FPlatformTime::Seconds()-FingerprintStart));
        int Groups=0,Instances=0;
        auto Emit=[&](uint64 Key,const TCHAR* Family,int N,int64 Bytes,const FVector& C,
                      const FVector& E,int Pad,int Ready,int Shadow)
        {
            UE_LOG(LogTemp,Display,TEXT("LENS_BATCH_V1 epoch=1 key=%llu family=%s n=%d bytes=%lld center=%.3f,%.3f,%.3f extent=%.3f,%.3f,%.3f pad=%d ready=%d shadow=%d"),
                Key,Family,N,Bytes,C.X,C.Y,C.Z,E.X,E.Y,E.Z,Pad,Ready,Shadow);
            ++Groups;
            Instances+=N;
        };
        for (int J=0;J<Batches.Num();++J)
        {
            const auto* B=Batches[J].Get();
            if (!B) continue;
            const int K=BatchKeys[J];
            const FVector C=B->Bounds.Origin,E=B->Bounds.BoxExtent;
            const bool Built=B->IsRegistered() && !B->IsAsyncBuilding() && B->IsTreeFullyBuilt();
            UE_LOG(LogTemp,Display,TEXT("LANDSCAPE transforms=%s count=%d crc=%08x pso=%d"),
                   *Living::BatchName(K),B->GetInstanceCount(),ByKind[K],B->IsPSOPrecaching());
            Emit(K+1,*Living::BatchName(K),B->GetInstanceCount(),int64(B->PerInstanceSMData.GetAllocatedSize()),C,E,
                 K>=Living::DisplayCount+Living::FaceCount ?
                    (Verdant::Underwood::Class(K-Living::DisplayCount-Living::FaceCount) ? 36 : 0) :
                    !K ? -1 : K>=Living::DisplayCount ? 0 : Motion[K] ? 36 : K<Living::Arch-1 ? 11 : 0,Built,B->CastShadow);
        }
        for (const auto& Ref:Mists)
        {
            const auto* M=Ref.Get();
            if (!M) continue;
            const FVector P=M->GetComponentLocation(),L=Origin.InverseTransformPosition(P);
            const uint64 Key=0x4c4c020000000000ull | (uint64(FMath::RoundToInt(L.X)&0xffffff)<<24) |
                uint64(FMath::RoundToInt(L.Y)&0xffffff);
            Emit(Key,TEXT("Mist"),1,-1,P,FVector(M->GetComponentScale().X*ULocalFogVolumeComponent::GetBaseVolumeSize()),
                0,M->IsRegistered(),0);
        }
        UE_LOG(LogTemp,Display,TEXT("LENS_END_V1 epoch=1 groups=%d instances=%d"),Groups,Instances);
    }
#endif

    // A loaded editor material can have a valid render map and additional
    // permutations still deferred until first use. Request outstanding jobs
    // on the active shader platform before the batch has a scene proxy.
    // Keep the stock canopy while the mesh, shaders or component PSOs build.
    bool PrepareArt()
    {
        using namespace Living;
        bool Waiting=false;
        TArray<UMaterialInterface*,TInlineAllocator<4>> Seen;
        for (int K=ReplaceCanopy ? 1 : Floor;K<Total;++K)
        {
            if (!ReviewReefs && (K==Arch || K==Stack)) continue;
            if (K>=Beach && !VariedBeach) break;
            auto* Mesh=ArtFor(K);
            if (!Mesh)
            {
                UE_LOG(LogTemp,Warning,TEXT("LANDSCAPE missing mesh=%s"),Names[K]);
                return false;
            }
            if (Mesh->IsCompiling())
            {
                if (WaitFrames==0 || WaitFrames==599)
                {
                    UE_LOG(LogTemp,Display,TEXT("LANDSCAPE pending mesh=%s tick=%d"),Names[K],WaitFrames);
                }
                Waiting=true;
                continue;
            }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (K==Floor+int(Mosaic::Herb::Shale))
                Shingle=ReviewCleared() && FParse::Param(FCommandLine::Get(),TEXT("ShingleTrial")) &&
                    Mesh->GetPathName()==TEXT("/Game/UnwrittenLands/Landscape/SM_Shale.SM_Shale");
#endif
            UMaterialInterface* Material=Mesh->GetMaterial(0);
            const bool Valid=Mesh->HasValidRenderData(true);
            if (!Valid || !Material)
            {
                UE_LOG(LogTemp,Warning,TEXT("LANDSCAPE missing render_data=%d material=%d mesh=%s"),Valid,Material!=nullptr,Names[K]);
                return false;
            }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (!ArtInspected[K] && LandscapeWalk::Requested(Owner->GetWorld()))
            {
                ArtInspected[K]=true;
                UE_LOG(LogTemp,Display,TEXT("LANDSCAPE mesh=%s levels=%d minimum=%d nanite=%d cpu=%d vertices=%d"),
                    Names[K],Mesh->GetNumLODs(),Mesh->GetMinLODIdx(),Mesh->HasValidNaniteData(),
                    int(Mesh->bAllowCPUAccess),Mesh->GetNumVertices(Mesh->GetMinLODIdx()));
            }
#endif
            // A shared root plane and contact envelope are guaranteed only
            // for the original herb meshes. Leave all artist overrides alone.
            const int Stem=StemClass(K);
            if (Stem && HerbBase.IsValid() && Mesh->GetStaticMaterials().Num()==1 &&
                Material->GetPathName()==TEXT("/Game/UnwrittenLands/Landscape/M_Woodland.M_Woodland") &&
                Mesh->GetPathName()==FString::Printf(TEXT("/Game/UnwrittenLands/Landscape/SM_%s.SM_%s"),Names[K],Names[K]))
            {
                Motion[K]=Stem;
                Material=HerbBase.Get();
            }
            if (Seen.Contains(Material)) continue;
            Seen.Add(Material);
#if WITH_EDITOR
            const auto* Scene=Owner->GetWorld()->Scene;
            auto* Resource=Scene ? Material->GetMaterialResource(Scene->GetShaderPlatform()) : nullptr;
            if (Resource && !Resource->IsGameThreadShaderMapComplete())
            {
                // The engine deduplicates requests of equal or lower priority.
                Resource->SubmitCompileJobs_GameThread(EShaderCompileJobPriority::Normal);
            }
            const bool Compiling=Material->IsCompiling();
            const auto* Map=Resource ? Resource->GetGameThreadShaderMap() : nullptr;
            const bool Drawable=Map && Map->IsValidForRendering();
            const int Errors=Resource ? Resource->GetCompileErrors().Num() : 0;
            if (WaitFrames==0 || WaitFrames==599 || (!Compiling && Errors))
            {
                UE_LOG(LogTemp,Display,TEXT("LANDSCAPE shader=%s tick=%d compiling=%d all=%d drawable=%d errors=%d"),
                       *Material->GetName(),WaitFrames,Compiling,Material->IsComplete(),Drawable,Errors);
            }
            if (!Compiling && Errors)
            {
                if (Material!=HerbBase.Get()) return false;
                HerbBase.Reset();
                for (int& Mode:Motion) Mode=0;
                return ++WaitFrames<600;
            }
            Waiting|=Compiling || !Drawable;
#else
            Waiting|=!Material->IsComplete();
#endif
        }
        if (Waiting) return ++WaitFrames<600;
        ValeReady=Wild && ValePaths.Num()==ValeCount && HerbBase.IsValid();
        for (int I=0;ValeReady && I<ValeCount;++I)
        {
            auto* Mesh=ArtFor(Total+I);
            if (Mesh && Mesh->IsCompiling()) return ++WaitFrames<600;
            const auto& Form=Vale::Forms[I];
            ValeReady=Mesh && Mesh->HasValidRenderData(true) && Mesh->GetNumLODs()==4 &&
                Mesh->GetStaticMaterials().Num()==1 && Mesh->GetMaterial(0)==HerbBase.Get() &&
                FSoftObjectPath(Mesh)==ValePaths[I];
            if (ValeReady) Motion[Total+I]=Form.StemClass;
        }
        // Both replacements depend on the original palette and exact motion
        // contract. Resolve before the first bilberry becomes visible.
        LowbushReady=ValeReady && Lowbush.Num()==2 && Motion[Cushion]==0;
        BerryTrial=BerryTrial && Motion[Berry]==1;
        constexpr int FullTriangles[4]={6594,4194,1285,600};
        constexpr int Triangles[2][4]={{3774,2274,700,420},{5998,1610,288,126}};
        for (int I=BerryTrial ? 0 : 1;LowbushReady && I<2;++I)
        {
            auto* Mesh=Cast<UStaticMesh>(Lowbush[I].ResolveObject());
            if (Mesh && Mesh->IsCompiling() && WaitFrames<599) { ++WaitFrames; return true; }
            const int Key=I ? Cushion : Berry;
            auto* Original=ArtFor(Key);
            bool FormReady=Original && Original->GetMaterial(0) &&
                Original->GetPathName()==FString::Printf(TEXT("/Game/UnwrittenLands/Landscape/SM_%s.SM_%s"),Names[Key],Names[Key]) &&
                Original->GetMaterial(0)->GetPathName()==TEXT("/Game/UnwrittenLands/Landscape/M_Woodland.M_Woodland") &&
                Mesh && !Mesh->IsCompiling() && Mesh->HasValidRenderData(true) && Mesh->GetNumLODs()==4 &&
                Mesh->GetStaticMaterials().Num()==1 && Mesh->GetMaterial(0)==HerbBase.Get() && FSoftObjectPath(Mesh)==Lowbush[I];
            const int* Expected=FullBerry && !I ? FullTriangles : Triangles[I];
            for (int L=0;FormReady && L<4;++L)
                FormReady=Mesh->GetNumSections(L)==1 && Mesh->GetNumTriangles(L)==Expected[L];
            if (I) LowbushReady=FormReady;
            else BerryTrial=FormReady;
        }
        if (Wild) UE_LOG(LogTemp,Display,TEXT("WILDWOOD_VALE forms=%d moss=%d berries=%d"),
            ValeReady ? ValeCount : 0,int(LowbushReady),int(LowbushReady && BerryTrial));
        if (ValeReady) Brush.Choose(*Owner.Get());
        WaitFrames=0;
        Validated=true;
        return true;
    }

    // Run after the normal floor slice, with only its unused budget.
    // Keep the complete rights and real rock and water indices until
    // all three groups have built their trees or the trial is retired.
    void UpdateYoung(double Start)
    {
        using Result=Verdant::Underwood::FLayer::Result;
        auto Left=[Start]{return FPlatformTime::Seconds()-Start<.0024;};
        if (!YoungPending || !Left()) return;
        auto& Trial=*YoungPending->YoungTrial;
        if (YoungPending->LeadersShown)
        {
            auto& Layer=YoungPending->Nursery;
            if (Layer.Published && YoungPending->BankTrees.Paths.Num())
            {
                auto& Bank=YoungPending->BankTrees;
                const double BeginBank=FPlatformTime::Seconds();
                const auto BankStep=Bank.Advance(*this,*YoungPending,Left);
                const double TimeMs=(FPlatformTime::Seconds()-BeginBank)*1000.;
                Bank.Peak=FMath::Max(Bank.Peak,TimeMs);
                Bank.Cost+=TimeMs;
                if (BankStep==Result::Pending) return;
                Bank.Retire();
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_BANK complete=%d stations=%d candidates=%d alder=%d willow=%d left=%d right=%d vetoes=%d ids=%016llx frames=%d work_ms=%.3f peak_ms=%.3f"),
                    int(BankStep==Result::Done),Bank.Station,Bank.Candidates.Num(),Bank.Poses[0].Num(),Bank.Poses[1].Num(),
                    Bank.Sides[0],Bank.Sides[1],Bank.Vetoes,Bank.Stamp,Bank.Frames,Bank.Cost,Bank.Peak);
                if (BankStep==Result::Done && Layer.BeginFringe()) return;
            }
            else
            {
                const double NurseryStart=FPlatformTime::Seconds();
                const auto Step=Layer.Advance(*this,*YoungPending,Left);
                const double Ms=(FPlatformTime::Seconds()-NurseryStart)*1000.;
                Layer.WorkMs+=Ms;
                Layer.PeakMs=FMath::Max(Layer.PeakMs,Ms);
                if (Step==Result::Pending) return;
                Layer.Retire();
                if (Layer.Late)
                {
                    UE_LOG(LogTemp,Display,TEXT("WOODLAND_FRINGE_READY complete=%d frames=%d work_ms=%.3f peak_ms=%.3f"),
                        int(Step==Result::Done),Layer.Frames,Layer.WorkMs,Layer.PeakMs);
                }
                else
                {
                    UE_LOG(LogTemp,Display,TEXT("WOODLAND_NURSERY_READY complete=%d frames=%d work_ms=%.3f peak_ms=%.3f"),
                        int(Step==Result::Done),Layer.Frames,Layer.WorkMs,Layer.PeakMs);
                    if (Step==Result::Done && YoungPending->BankTrees.Paths.Num()) return;
                }
            }
            YoungPending.Reset();
            if (Phase==Complete)
            {
                Reaches.Empty();
                Course.Empty();
                RockCells.Empty();
                Load.Reset();
            }
            return;
        }
        auto* TreesNow=Owner->ReadyCanopy();
        auto* TerrainNow=Owner->ReadyValley();
        const double BeganYoung=FPlatformTime::Seconds();
        const auto Status=TreesNow && TerrainNow ?
            Trial.Advance(*this,*YoungPending,*TreesNow,*TerrainNow,Left) : Result::Failed;
        if (Status==Result::Done)
        {
            Trial.Show(YoungBatches);
        }
        if (Status==Result::Failed)
        {
            UE_LOG(LogTemp,Warning,TEXT("WOODLAND_MIDSTORY ready=0 ticks=%d groups=%d"),Trial.Ticks,Trial.Next);
            Trial.Retire();
        }
        if (Status!=Result::Pending)
        {
            if (Status==Result::Done && YoungPending->Nursery.Task.IsValid())
                YoungPending->LeadersShown=true;
            else
            {
                YoungPending.Reset();
                if (Phase==Complete)
                {
                    Reaches.Empty();
                    Course.Empty();
                    RockCells.Empty();
                    Load.Reset();
                }
            }
        }
        const double Cost=(FPlatformTime::Seconds()-BeganYoung)*1000.;
        YoungMs+=Cost;
        YoungPeak=FMath::Max(YoungPeak,Cost);
        if (Status!=Result::Pending)
        {
            int32 Added=0;
            for (const auto& Ref:YoungBatches) if (Ref.IsValid()) Added+=Ref->GetInstanceCount();
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_YOUNG_READY extra=%d groups=%d work_ms=%.3f peak_ms=%.3f floor_ready=%d"),
                Added,YoungBatches.Num(),YoungMs,YoungPeak,int(Phase==Complete));
        }
    }

    void Update()
    {
        if (Phase==Failed || !Stock.IsValid()) return;
        const double YoungStart=FPlatformTime::Seconds();
        if (Phase<Complete)
        {
            if (!Load->HasLoadCompleted())
            {
                // Index the already physical firs and boulders in the
                // normal bounded slices while the palette streams in.
                // No planting decision or presentation until validation.
                if (ReplaceCanopy || Phase!=RootsPass) return;
            }
            else if (!Validated)
            {
                if (!HerbPath.IsNull())
                {
                    auto* Mat=Cast<UMaterialInterface>(HerbPath.ResolveObject());
                    HerbPath.Reset();
                    float Value=0.f;
                    if (Mat && Mat->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("StemClass")),Value) &&
                        Mat->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("GrassLegCount")),Value) &&
                        Mat->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("GrassPrintCount")),Value))
                        HerbBase=Mat;
                    else UE_LOG(LogTemp,Warning,TEXT("LANDSCAPE herb material unavailable, retaining authored slots"));
                }
                Palette=Cast<UWindwardPlanting>(ArtPath.ResolveObject());
                if (Palette.IsValid())
                {
                    ClumpCover=FMath::Clamp(Palette->ClumpCover,0.f,1.5f);
                    RiverMist=FMath::Clamp(Palette->RiverMist,0.f,1.5f);
                    LeafResponse=FMath::Clamp(Palette->LeafResponse,0.f,1.f);
                    RainDarkening=FMath::Clamp(Palette->RainDarkening,0.f,1.f);
                }
                if (BeachPaths.Num()==6)
                {
                    // All or none. Never substitute over an edited mesh or slot.
                    VariedBeach=true;
                    for (int I=0;I<6;++I)
                    {
                        const int Key=I<3 ? Living::Wrack : Living::Arch-1;
                        auto* Base=ArtFor(Key);
                        auto* Alt=Cast<UStaticMesh>(BeachPaths[I].ResolveObject());
                        if (!Base || !Alt) { VariedBeach=false; break; }
                        if (Base->IsCompiling() || Alt->IsCompiling())
                        {
                            if (++WaitFrames<600) return;
                            VariedBeach=false;
                            break;
                        }
                        if (Base->GetPathName()!=FString::Printf(TEXT("/Game/UnwrittenLands/Landscape/SM_%s.SM_%s"),
                            Living::Names[Key],Living::Names[Key]) || Alt->GetMaterial(0)!=Base->GetMaterial(0) ||
                            !Alt->HasValidRenderData(true)) { VariedBeach=false; break; }
                        BeachArt[I]=Alt;
                    }
                    BeachPaths.Reset();
                    UE_LOG(LogTemp,Display,TEXT("LANDSCAPE beach variants=%d"),VariedBeach ? 6 : 0);
                }
                const double BeginCheck=FPlatformTime::Seconds();
                const bool Success=PrepareArt();
                const double Ms=1000.*(FPlatformTime::Seconds()-BeginCheck);
                WorkMs+=Ms;
                PeakMs=FMath::Max(PeakMs,Ms);
                if (!Success)
                {
                    UE_LOG(LogTemp,Warning,TEXT("LANDSCAPE stock fallback during art readiness tick=%d"),WaitFrames);
                    Clear();
                    Phase=Failed;
                    return;
                }
                if (!Validated) return;
            }
            if (!Step())
            {
                UE_LOG(LogTemp,Warning,TEXT("LANDSCAPE stock fallback phase=%d item=%d"),int(Phase),Cursor);
                Clear();
                Phase=Failed;
                return;
            }
        }
        if (YoungPending) UpdateYoung(YoungStart);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        // Tide can change whether the last creek station belongs to the sea.
        // Compare the same simulation instant, independent of mesh completion.
        if (ValleyReview && !RiverAudited && Owner->GetWorld()->GetTimeSeconds()>=12.)
        {
            RiverAudited=true;
            Verdant::AuditRiver(*Owner.Get(),Owner->TraceCreekCourse());
        }
        if (Phase==Complete) Audit();
#endif
        if (Leaves.IsValid() || Rock.IsValid() || !Mists.IsEmpty() || !Batches.IsEmpty()) Weather();
    }
};

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
// A pending arch has reserved space but grants neither cover nor entry.
// Stop consulting it immediately on rollback or transfer to live physics.
bool ULivingLandscape::PendingArch(const AIsland& Island,uint64 Event,uint64 Parent,uint32 Resident) const
{
    if (!Stand || Stand->Owner.Get()!=&Island || Stand->Phase==FWindwardStand::Failed ||
        Stand->World!=Island.WorldId || Stand->Digest!=Island.Digest ||
        Stand->Revision!=Island.AuthoredRevision) return false;
    const auto& Trial=Stand->WoodTrial;
    if (!Trial.Requested || Trial.Host.Generation || Trial.OwnerId!=Island.WorldId ||
        !Trial.Sites || Trial.Ticket<=Trial.Sites->Token) return false;
    for (const auto& Arch:Trial.Sites->Arches)
        if (Arch.Id==Event && Arch.TreeId==Parent && Arch.Key==Resident) return true;
    return false;
}

void ULivingLandscape::ObserveFallenHit(const AIsland& Island,const FHitResult& Hit,FGuid Craft) const
{
    if (!IsInGameThread() || !Stand || Stand->Owner.Get()!=&Island ||
        Stand->Phase!=FWindwardStand::Complete || Stand->World!=Island.WorldId ||
        Stand->Digest!=Island.Digest || Stand->Revision!=Island.AuthoredRevision ||
        !Hit.IsValidBlockingHit() || Hit.Item<0 || Hit.ImpactPoint.ContainsNaN() ||
        !Verdant::Wildwood::ReviewLayer(TEXT("WoodlandTimberContact"))) return;
    const auto& Trial=Stand->WoodTrial;
    if (!Trial.Sites || !Trial.Requested || Trial.OwnerId!=Island.WorldId ||
        Trial.Host.HostIsland.Get()!=&Island || Trial.Host.Receipt!=Trial.Sites->Frame.Expected ||
        Trial.Ticket<=Trial.Sites->Token || Trial.Host.Generation!=Trial.Ticket) return;
    for (const auto& Group:Trial.Host.Groups)
    {
        if (!Group.Component.IsValid() || Group.Component.Get()!=Hit.GetComponent()) continue;
        if (Hit.Item>=int32(Group.Items.size()) || !Trial.CurrentBed(Island) ||
            !Trial.Host.Current(Trial.Ticket)) return;
        const auto& Item=Group.Items[Hit.Item];
        if (Item.Shelter) return;
        for (const auto& Log:Trial.Sites->Logs)
        {
            if (Log.Id!=Item.Event || Log.Code!=Item.Form || Log.Token!=Trial.Sites->Token) continue;
            // A wet column beneath timber does not imply immersed contact.
            // Keep the hit height separate and never invent a dry surface.
            const auto Q=Confluence::At(Island,Hit.ImpactPoint);
            if (Q.World!=Trial.OwnerId || Q.Body==Confluence::EBody::Outside) return;
            const TCHAR* Medium=Q.Body==Confluence::EBody::Dry ? TEXT("dry") :
                (Q.Body==Confluence::EBody::Channel ? TEXT("channel") : TEXT("coast"));
            const FString Surface=Q.SurfaceM ? FString::Printf(TEXT("%.6f"),*Q.SurfaceM) : TEXT("none");
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_CONTACT world=%s generation=%llu stamp=%016llx event=%llu form=%u item=%d source=%s craft=%s water=%s t=%.6f bed=%.6f surface=%s z=%.6f"),
                *Q.World.ToString(),uint64(Trial.Ticket),uint64(Trial.Host.Receipt),uint64(Item.Event),
                unsigned(Item.Form),Hit.Item,Craft.IsValid() ? TEXT("hull") : TEXT("eye"),
                *Craft.ToString(),Medium,Q.ServerSeconds,Q.BedM,*Surface,Hit.ImpactPoint.Z*.01);
            return;
        }
        return;
    }
}

// Two fixed, opposing survey eyes. A blocked side stays unavailable.
// Use the same installation, terrain and surviving tree as airborne litter.
bool ULivingLandscape::PineFoot(AIsland& Island,APlayerController& PC) const
{
    if (!Stand || !Stand->Pine.Choice || !Stand->Pine.Ticket ||
        !Stand->RecoverySurvey.Complete || !Stand->RecoverySurvey.Current(*Stand,Island) ||
        !FPinePreview::Requested(Island) || !Verdant::Wildwood::ReviewLayer(TEXT("PineApproach")) ||
        PC.GetWorld()!=Island.GetWorld() || !PC.IsLocalController()) return false;
    auto* Walker=PC.GetCharacter();
    if (!Walker || !Walker->GetCharacterMovement() || !Walker->GetCapsuleComponent()) return false;
    const auto Root=Island.GetActorTransform();
    const auto Log=Verdant::Relics::Bodies::Local(Stand->WoodTrial.Storm->Fallen.Bed.Pose)*Root;
    const auto Start=Log.TransformPosition(FVector(248.5,-82.,0.));
    const auto* Capsule=Walker->GetCapsuleComponent();
    const double Half=Capsule->GetScaledCapsuleHalfHeight();
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(Walker);
    const auto Shape=FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),Half);
    // This test sets the walker down once. All subsequent travel is player
    // input. The detached camera remains stationary throughout the encounter.
    for (double Offset:{0.,-60.,60.,-120.,120.})
    {
        auto Spot=Log.TransformPosition(FVector(248.5+Offset,-416.,0.));
        double Height;
        if (!Island.FloorAt(Spot,Height)) continue;
        auto Local=Root.InverseTransformPosition(Spot);
        Local.Z=Height;
        Spot=Root.TransformPosition(Local);
        const auto Position=Spot+FVector(0.,0.,Half+4.);
        FHitResult Hit;
        if (!Island.GetWorld()->LineTraceSingleByChannel(Hit,Position,Spot-FVector(0.,0.,10.),ECC_Visibility,Query) ||
            Hit.GetComponent()!=Stand->WoodTrial.Bed.Get() || FMath::Abs(Hit.ImpactPoint.Z-Spot.Z)>3. ||
            Hit.ImpactNormal.Z<.88 || Island.WaterAt(Spot,Island.GetWorld()->GetTimeSeconds()).Valid ||
            Island.GetWorld()->OverlapBlockingTestByChannel(Position,FQuat::Identity,ECC_Pawn,Shape,Query)) continue;
        const auto Facing=(Start-Position).GetSafeNormal2D().Rotation();
        if (!Walker->TeleportTo(Position,Facing) || !Walker->GetActorLocation().Equals(Position,5.)) return false;
        Walker->GetCharacterMovement()->StopMovementImmediately();
        PC.SetControlRotation(Facing);
        UE_LOG(LogTemp,Display,TEXT("PINE_FOOT ticket=%llu range=%.4f"),Stand->Pine.Ticket,.01*FVector::Dist2D(Spot,Start));
        return true;
    }
    return false;
}

bool ULivingLandscape::StormView(AIsland& Island,bool Positive,FVector& EyeCm,FVector& TargetCm) const
{
    if (!Stand || !Stand->WoodTrial.Storm || !Island.GetWorld() ||
        !Verdant::Wildwood::ReviewLayer(TEXT("ZephyrStormWitness"))) return false;
    const auto& Trial=Stand->WoodTrial;
    const auto& Fallen=Trial.Storm->Fallen;
    const auto Pose=Verdant::Relics::Bodies::Local(Fallen.Bed.Pose);
    const auto& Body=Verdant::Relics::Bodies::OverturnBody.Segments[2];
    // Leave the original particle transect intact. Frame the root plate and
    // the broken tip together from a second pair of ground-relative eyes.
    const bool Wide=Verdant::Wildwood::ReviewLayer(TEXT("ZephyrStormWide"));
    const bool Motion=FPinePreview::Requested(Island);
    const bool Detail=Motion && Verdant::Wildwood::ReviewLayer(TEXT("PineGladeDetail"));
    const double Radius=Motion && !Positive ? (Detail ? 198. : 212.) : Wide ? 540. : 385.;
    const double Along=Wide ? .25 : .5;
    const FVector Mid=Motion ? FVector(322.5,-1.5,25.) : 100.*FMath::Lerp(Verdant::Relics::Bodies::Vector(Body.A),
        Verdant::Relics::Bodies::Vector(Body.B),Along);
    TargetCm=Pose.TransformPosition(Mid);
    EyeCm=Pose.TransformPosition(Mid+FVector(0.,Positive ? Radius : -Radius,0.));
    const auto Origin=Island.GetActorTransform();
    double Height;
    if (!Island.FloorAt(Origin.TransformPosition(EyeCm),Height)) return false;
    EyeCm.Z=Height+(Motion && !Positive ? (Detail ? 72. : 106.) : 158.);
    Verdant::Zephyr::TrunkAir::Borrow Site;
    if (!StormAir(Island,EyeCm*.01,Site)) return false;
    const FVector Start=Origin.TransformPosition(EyeCm);
    FHitResult Hit;
    if (Island.GetWorld()->OverlapBlockingTestByChannel(Start,FQuat::Identity,
            ECC_Visibility,FCollisionShape::MakeSphere(20.f)) ||
        !Island.GetWorld()->LineTraceSingleByChannel(Hit,Start,Origin.TransformPosition(TargetCm),ECC_Visibility) ||
        Hit.bStartPenetrating || Hit.Item<0) return false;
    for (const auto& Group:Trial.Host.Groups)
    {
        if (Group.Component.Get()!=Hit.GetComponent() || Hit.Item>=int32(Group.Items.size()) ||
            Group.Items[Hit.Item].Event!=Fallen.Id) continue;
        const auto* Trees=Island.ReadyCanopy();
        const auto* Valley=Island.ReadyValley();
        if (!Trees || !Valley) return false;
        const FVector Probe=Pose.TransformPosition(Mid+FVector(0.,Positive ? 60. : -60.,0.));
        const auto Floor=Trees->At(*Valley,Probe.X*.01,Probe.Y*.01);
        if (!Floor || !(Floor->Sun>=0. && Floor->Sun<=1.)) return false;
        ObserveFallenHit(Island,Hit,FGuid{});
        if (Stand->RecoverySurvey.Ticket) Stand->RecoverySurvey.Start(Stand,Island);
        if (Motion && !Positive)
        {
            Stand->Pine.Start(Trial.Ticket);
            if (Stand->Pine.Return.Active)
            {
                // The trunk trace above witnesses the original log. Frame
                // the return perpendicular to the registered escape path.
                const auto& Pine=Stand->Pine;
                if (!Pine.Ticket) return false;
                const auto Landing=Pine.Body(Pose,Pine.Landing+1);
                const auto Grip=Pine.Body(Pose,Pine.Count-1);
                const auto Forward=(Grip-Landing).GetSafeNormal2D();
                TargetCm=(Landing+Grip)*.5;
                EyeCm=TargetCm+FVector::CrossProduct(FVector::UpVector,Forward)*305.-60.*Forward;
                if (!Island.FloorAt(Origin.TransformPosition(EyeCm),Height)) return false;
                EyeCm.Z=Height+95.;
                const FVector Eye=Origin.TransformPosition(EyeCm);
                if (!StormAir(Island,EyeCm*.01,Site) ||
                    Island.GetWorld()->OverlapBlockingTestByChannel(Eye,FQuat::Identity,ECC_Visibility,
                        FCollisionShape::MakeSphere(20.f))) return false;
                for (const auto& Point:{Landing,Grip})
                    if (Island.GetWorld()->LineTraceTestByChannel(Eye,Origin.TransformPosition(Point),ECC_Visibility))
                        return false;
                UE_LOG(LogTemp,Display,TEXT("PINE_BANK generation=%llu landing=%s grip=%s"),Trial.Ticket,
                    *Landing.ToCompactString(),*Grip.ToCompactString());
            }
        }
        UE_LOG(LogTemp,Display,TEXT("WOODLAND_VIEW generation=%llu event=%llu side=%d item=%d range_cm=%.3f canopy_sun=%.8f"),
            uint64(Site.Generation),uint64(Fallen.Id),Positive ? 1 : -1,Hit.Item,Hit.Distance,Floor->Sun);
        return true;
    }
    return false;
}

bool ULivingLandscape::StormAir(AIsland& Island,const FVector& EyeM,Verdant::Zephyr::TrunkAir::Borrow& Out) const
{
    if (!Stand || Stand->Owner.Get()!=&Island || Stand->Phase!=FWindwardStand::Complete ||
        Stand->World!=Island.WorldId || Stand->Digest!=Island.Digest || Stand->Revision!=Island.AuthoredRevision)
        return false;
    const auto& Trial=Stand->WoodTrial;
    if (!Trial.Storm || !Trial.Ticket || Trial.Ticket!=Trial.Host.Generation) return false;
    // Drift retains particles to 20 m. The complete 9 x 3 x 1.3 m
    // transmission window lies within 10 m of the uprooted end.
    const auto& P=Trial.Storm->Fallen.Bed.Pose.Origin;
    if (!(FVector::DistSquared(EyeM,FVector(P.X,P.Y,P.Z))<=32.*32.)) return false;
    const auto* Ground=Island.ReadyValley();
    const auto* Trees=Island.ReadyCanopy();
    if (!Ground || !Trees || !Trial.CurrentBed(Island) ||
        !Trial.StandingCurrent(Island) ||
        !Trial.Host.Current(Trial.Ticket)) return false;
    const auto View=Verdant::Zephyr::TrunkAir::ReadBody(Island,*Ground,*Trees,Trial,&*Trial.Storm);
    if (!View) return false;
    Out=*View;
    Out.Generation=Trial.Ticket;
    return true;
}
#endif

void ULivingLandscape::ContactSurfaces(const AIsland& Island,UMaterialInstanceDynamic* (&Out)[3]) const
{
    if (!Stand || Stand->Owner.Get()!=&Island || !Island.Ready || Stand->Phase==FWindwardStand::Failed ||
        Island.WorldId!=Stand->World || Island.Digest!=Stand->Digest || Island.AuthoredRevision!=Stand->Revision) return;
    for (int I=0;I<3;++I) Out[I]=Stand->Stems[I].Get();
}

bool ULivingLandscape::ShouldCreateSubsystem(UObject* Outer) const
{
    const UWorld* W=Cast<UWorld>(Outer);
    bool Enabled=bEnabled;
#if UE_BUILD_DEVELOPMENT
    if (FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest")) &&
        FParse::Param(FCommandLine::Get(),TEXT("unattended")) &&
        !FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty())
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("LivingLandscape"))) Enabled=true;
        if (FParse::Param(FCommandLine::Get(),TEXT("NoLivingLandscape"))) Enabled=false;
    }
#endif
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // The stock arm still needs the same scripted controller path.
    if (LandscapeWalk::Requested(W)) Enabled=true;
#endif
    return Enabled && W && W->IsGameWorld() && !W->IsNetMode(NM_DedicatedServer)
        && Super::ShouldCreateSubsystem(Outer);
}

void ULivingLandscape::Tick(float DeltaTime)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Stand && Stand->Pine.Ticket) Stand->Pine.Tick(*Stand);
    if (ReviewFrame==0 && !LandscapeWalk::Requested(GetWorld())) ReviewFrame=-1;
    if (ReviewFrame>=0)
    {
        const bool Active=FParse::Param(FCommandLine::Get(),TEXT("LivingLandscape"));
        const bool Changing=Stand && Stand->Phase==FWindwardStand::CanopyPass && !Stand->Swapped;
        if (Changing) ReviewAfterSwap=4;
        LandscapeWalk::Advance(GetWorld(),ReviewFrame,Active,Stand && Stand->Phase==FWindwardStand::Complete,ReviewAfterSwap>0);
        if (ReviewAfterSwap>0) --ReviewAfterSwap;
        if (!Active) return;
    }
#endif
    if (Stand)
    {
        auto* A=Stand->Owner.Get();
        if (A && A->Ready && A->WorldId==Stand->World && A->Digest==Stand->Digest && A->AuthoredRevision==Stand->Revision &&
            (Stand->Phase==FWindwardStand::Failed || Stand->Stock.IsValid()))
        {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            const bool HadCanopy=Stand->Swapped;
#endif
            Stand->Update();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Stand->Phase==FWindwardStand::Complete && !Stand->YoungPending &&
                Verdant::Wildwood::ReviewLayer(TEXT("WoodlandWalkWitness")))
                Stand->Witness.Step(*A);
            if (Stand->Phase==FWindwardStand::Complete && !Stand->YoungPending && Stand->Digest==0x845b1ddbu &&
                !Stand->Clearance.Finished && Verdant::Wildwood::ReviewLayer(TEXT("LivingCanopyClearance")))
                Stand->Clearance.Step(*Stand);
            if (!HadCanopy && Stand->Swapped && ReviewFrame>0)
                UE_LOG(LogTemp,Display,TEXT("LANDSCAPE swap frame=%d"),ReviewFrame-1);
#endif
            return;
        }
        Stand->Clear();
        Stand.Reset();
    }
    if (GetWorld()->GetTimeSeconds()<RetryAt) return;
    RetryAt=GetWorld()->GetTimeSeconds()+.25;
    for (TActorIterator<AIsland> It(GetWorld());It;++It)
    {
        AIsland* A=*It;
        if (!A->Ready || !A->WorldId.IsValid() || A->Recipe.SurfaceVersion()!=7 || !A->Spruce ||
            A->Spruce->GetFName()!=TEXT("SM_FirNanite") || !A->GetActorScale3D().Equals(FVector::OneVector) ||
            !A->GetActorRotation().IsNearlyZero() || A->Recipe.Radius<256 || A->Recipe.Radius>1024) continue;
        Stand=MakeShared<FWindwardStand>(A,Planting,bReplaceCanopy);
        break;
    }
}

void ULivingLandscape::CancelCoveBodies(const AIsland& Island)
{
    if (Stand && Stand->Owner.Get()==&Island && Stand->World==Island.WorldId)
        Stand->ValleyStand.Cancel();
}

TOptional<bool> ULivingLandscape::CoveBodies(const AIsland& Island) const
{
    if (!Stand || Stand->Owner.Get()!=&Island || Stand->World!=Island.WorldId) return {};
    if (Stand->Phase==FWindwardStand::Failed) return false;
    if (Island.IsWildwood())
    {
        const auto* C=Stand->Stock.Get();
        return C && C==Island.WildwoodCarrier() && !C->IsVisible() && C->IsRegistered() &&
            C->IsQueryCollisionEnabled() && Island.WildwoodBodies()>0 &&
            C->GetInstanceCount()==Island.WildwoodBodies();
    }
    if (Stand->ValleyStand.Job) return {};
    auto* Bodies=Stand->ValleyStand.Carriers.Get();
    const int32 Expected=Stand->ValleyStand.VerifiedBodies;
    if (!Island.IsVerdantJourney() || Expected<=0 ||
        Expected!=Verdant::CoveSelection::PhysicalTrees(Island.Digest) ||
        !Bodies || Bodies->GetOwner()!=&Island || !Bodies->IsRegistered() ||
        !Bodies->IsQueryCollisionEnabled() || Bodies->GetInstanceCount()!=Expected) return false;
    for (int32 I=0;I<Expected;++I)
        if (!Bodies->GetBodyInstance(NAME_None,false,I)) return false;
    return true;
}

void ULivingLandscape::ReleaseIsland(const AIsland& Island)
{
    if (Stand && Stand->Owner.Get()==&Island)
    {
        Stand->Clear();
        Stand.Reset();
        RetryAt=0.;
    }
}

void ULivingLandscape::Deinitialize()
{
    if (Stand) Stand->Clear();
    Stand.Reset();
    Super::Deinitialize();
}

TStatId ULivingLandscape::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(ULivingLandscape,STATGROUP_Tickables);
}


bool ULivingLandscape::ReadyToObserve() const
{
    if (!Stand || !Stand->ReplaceCanopy || Stand->Phase!=FWindwardStand::Complete || !Stand->Stock.IsValid() || !Stand->Realized(true)) return false;
    const auto* A=Stand->Owner.Get();
    return A && A->Ready && A->WorldId==Stand->World && A->AuthoredRevision==Stand->Revision &&
        A->Digest==Stand->Digest;
}

bool ULivingLandscape::ObserveGrove(const FVector& Eye,const FVector& Forward,uint64& StableKey) const
{
    StableKey=0;
    if (Eye.ContainsNaN() || Forward.ContainsNaN() || !ReadyToObserve()) return false;
    const FVector Dir=Forward.GetSafeNormal();
    const FVector Center=Stand->Origin.InverseTransformPosition(Eye)/365.;
    if (Center.GetAbsMax()>600.) return false;
    const FIntPoint Cell(FMath::FloorToInt(Center.X),FMath::FloorToInt(Center.Y));
    double Best=.94;
    FVector Target=FVector::ZeroVector;
    FIntPoint Trunk=FIntPoint::ZeroValue;
    for (int J=-6;J<=6;++J)
    for (int I=-6;I<=6;++I)
    {
        const FIntPoint Key=Cell+FIntPoint(I,J);
        const auto* Local=Stand->Groves.Find(Key);
        if (!Local) continue;
        const FVector P=Stand->Origin.TransformPosition(*Local);
        const double Facing=(P-Eye).GetSafeNormal()|Dir;
        if (Facing>Best && FVector::DistSquared(P,Eye)<1800.*1800.)
        {
            Best=Facing;
            Target=P;
            Trunk=Key;
        }
    }
    if (Best<=.94) return false;
    FHitResult Hit;
    if (!GetWorld()->LineTraceSingleByChannel(Hit,Eye,Target,ECC_Visibility) ||
        Hit.GetComponent()!=Stand->Stock.Get() || FVector::DistSquared(Hit.ImpactPoint,Target)>46.*46.) return false;
    // Group mature trunks within a fixed 29.2 m site. Signed cells map to
    // disjoint unsigned fields. No HISM index or enumeration order in the key.
    const int X=FMath::FloorToInt(Trunk.X/8.),Y=FMath::FloorToInt(Trunk.Y/8.);
    // The family is part of Expedition::GeographyId. A raw key is
    // meaningful only together with its family and the owning world.
    StableKey=0x4c4c010700000000ull | (uint64(uint16(X))<<16) | uint16(Y);
    return true;
}

bool ULivingLandscape::ObserveArch(const FVector& Eye,const FVector& Forward,uint64& StableKey) const
{
    StableKey=0;
    if (Eye.ContainsNaN() || Forward.ContainsNaN() || !ReadyToObserve() || !Stand->ArchKey) return false;
    const FVector To=Stand->ArchCenter-Eye;
    if (To.SizeSquared()>22000.*22000. || (To.GetSafeNormal()|Forward.GetSafeNormal())<.98) return false;
    if (GetWorld()->LineTraceTestByChannel(Eye,Stand->ArchCenter,ECC_Visibility)) return false;
    StableKey=Stand->ArchKey;
    return true;
}
