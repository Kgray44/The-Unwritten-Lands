#include "Horizon.h"
#include "LanternHollow.h"
#include "WildwoodStudio/StudioRoute.h"
#include "Homestead/Homestead.h"
#include "Verdant/Zephyr/Zephyr.h"
#include "Verdant/CanopyWind.h"
#include "Radiance/CrownClock.h"
#include "Interface_CollisionDataProviderCore.h"
#include "Landscape/LivingLandscape.h"
#include "Verdant/CoveSelection.h"
#include "Verdant/Wildwood.h"
#include "Verdant/LanternPalette.h"
#include "Verdant/LanternRules.h"
#include "Verdant/WoodlandDisplay.h"
#include "Verdant/ForestAssets.h"
#include "Verdant/Aesthetica/Catchment.h"
#include "Async/ParallelFor.h"
#include "Verdant/Aesthetica/LitterBinding.h"
#include "Verdant/Aesthetica/WildwoodStudies.h"
#include "Verdant/Aesthetica/RidgeSurface.h"
#include "Verdant/Terra/Valley.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Verdant/Terra/RavinesStudy.h"
#include "Verdant/Terra/CorriesFloor.h"
#include "Verdant/Terra/Seepage.h"
#include "Verdant/Terra/Fells.h"
#include "GameFramework/CharacterMovementComponent.h"
#endif
#include "Verdant/ValleyGrid.h"
#include "Verdant/ForestFields.h"
#include "Verdant/StoneFilter.h"
#include "Performance/Ground/GroundProbe.h"
#include "Character/ExplorerPresence.h"
#include "Character/ExplorerMotion.h"
#include "Character/ExplorerExpression.h"
#include "Character/ExplorerGear.h"
#include "Character/ExplorerWardrobe.h"
#include "Engine/SkeletalMesh.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"
#include "Math/Box2D.h"
#include "Misc/PackageName.h"
#include "CoastField.h"
#include "Habitat.h"
#include "OutletGrid.h"
#include "CoastLandform.h"
#include "CoastCreek.h"
#include "CoastRill.h"
#include "Spindrift.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Containers/Ticker.h"
#include "Misc/SecureHash.h"
#include "Misc/ScopeExit.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/Texture.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/Material.h"
#include "CoreGlobals.h"
#include "HAL/IConsoleManager.h"
#include "Net/UnrealNetwork.h"
#include "ProceduralMeshComponent.h"
#include "PhysicsEngine/BodySetup.h"

namespace
{
static_assert(Verdant::FValleyGrid::Recipe==Terra::Valley::Recipe);
static_assert(Verdant::FValleyGrid::Width==Terra::Valley::Width);
bool ValleyTrial(const AIsland& Island)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Line=FCommandLine::Get();
    return Island.GetWorld()->IsGameWorld() && Island.GetNetMode()==NM_Standalone &&
        FParse::Param(Line,TEXT("VerdantGenesis")) && FParse::Param(Line,TEXT("WaymarkTest")) &&
        FParse::Param(Line,TEXT("RenderOffscreen")) && FApp::IsUnattended() &&
        !FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty();
#else
    (void)Island;
    return false;
#endif
}

Terra::Valley::World FreshValley(const Coast::Field& Field)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Line=FCommandLine::Get();
    if (FParse::Param(Line,TEXT("VerdantGenesis")) && FParse::Param(Line,TEXT("ValleyUplands")) &&
        FParse::Param(Line,TEXT("WaymarkTest")) && FParse::Param(Line,TEXT("RenderOffscreen")) &&
        FApp::IsUnattended() && !FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty())
    {
        // A distinct, disposable generator. Never substitute it for a loaded world.
        namespace Study=Terra::Valley::Uplands;
        if (!FParse::Param(Line,TEXT("SaveToUserDir")) ||
            !FParse::Param(Line,TEXT("ValleyFooting")) || FParse::Param(Line,TEXT("ValleyCove")) ||
            FParse::Param(Line,TEXT("CovePassage")) || FParse::Param(Line,TEXT("LoadWaymark"))) return {};
        if (FParse::Param(Line,TEXT("WildwoodStudy")))
        {
            if (!FParse::Param(Line,TEXT("VerdantRoam")) ||
                FParse::Param(Line,TEXT("ValleyRavines")) || FParse::Param(Line,TEXT("ValleyPilot")) ||
                FParse::Param(Line,TEXT("ValleyForest")) || FParse::Param(Line,TEXT("UplandStand"))) return {};
            const bool Arete=FParse::Param(Line,TEXT("WildwoodAretes"));
            const bool Tor=FParse::Param(Line,TEXT("WildwoodTors"));
            const bool Scarp=FParse::Param(Line,TEXT("WildwoodCuesta"));
            const bool Fell=FParse::Param(Line,TEXT("WildwoodFells"));
            if (int(Arete)+int(Tor)+int(Scarp)+int(Fell)>1) return {};
            if (Arete || Tor || Scarp || Fell)
            {
                if ((Tor && !FParse::Param(Line,TEXT("CorrieRelief"))) || FParse::Param(Line,TEXT("CorrieHeadwall")) ||
                    FParse::Param(Line,TEXT("WildwoodCorries")) || FParse::Param(Line,TEXT("WildwoodSeepage")) ||
                    FParse::Param(Line,TEXT("WildwoodStorm")) || FParse::Param(Line,TEXT("WildwoodSpurs")) ||
                    FParse::Param(Line,TEXT("WildwoodTill")) || Field.Seed!=204) return {};
                if (Scarp || Fell)
                {
                    if (FParse::Param(Line,TEXT("CorrieRelief")) || FParse::Param(Line,TEXT("ValleyReturn"))) return {};
                    if (Fell)
                    {
                        auto Heights=Terra::Valley::Fells::Generate(Field);
                        if (!Terra::Valley::Fells::Matches(Field,Terra::Valley::Recipe,Heights.Producer,Heights.Digest)) return {};
                        return Heights;
                    }
                    auto Shelf=Terra::Valley::Cuesta::Generate(Field);
                    if (!Terra::Valley::Cuesta::Matches(Field,Terra::Valley::Recipe,Shelf.Producer,Shelf.Digest)) return {};
                    return Shelf;
                }
                if (Arete)
                {
                    auto Ridge=Terra::Valley::Aretes::Generate(Field);
                    if (!Terra::Valley::Aretes::Matches(Field,Terra::Valley::Recipe,Ridge.Producer,Ridge.Digest)) return {};
                    return Ridge;
                }
                auto Cut=Terra::Valley::Tors::Generate(Field);
                if (!Terra::Valley::Tors::Matches(Field,Terra::Valley::Recipe,Cut.Producer,Cut.Digest)) return {};
                return Cut;
            }
            if (FParse::Param(Line,TEXT("WildwoodSeepage")))
            {
                if ((Field.Seed==232)!=FParse::Param(Line,TEXT("WildwoodCorries")) ||
                    FParse::Param(Line,TEXT("CorrieRelief")) || FParse::Param(Line,TEXT("WildwoodStorm")) ||
                    FParse::Param(Line,TEXT("WildwoodSpurs")) || FParse::Param(Line,TEXT("WildwoodTill"))) return {};
                return Terra::Valley::Seepage::Generate(Field);
            }
            if (FParse::Param(Line,TEXT("WildwoodCorries")))
            {
                if (Field.Seed!=232 || FParse::Param(Line,TEXT("WildwoodStorm")) ||
                    FParse::Param(Line,TEXT("WildwoodSpurs")) || FParse::Param(Line,TEXT("WildwoodTill"))) return {};
                auto Cut=Terra::Valley::Corries::Generate(Field);
                if (!Terra::Valley::Corries::Matches(Field,Terra::Valley::Recipe,Cut.Producer,Cut.Digest)) return {};
                return Cut;
            }
            if (Field.Seed!=Verdant::CoveSelection::Wildwood.Seed) return {};
            if (FParse::Param(Line,TEXT("WildwoodStorm")))
            {
                if (FParse::Param(Line,TEXT("WildwoodSpurs")) || FParse::Param(Line,TEXT("WildwoodTill"))) return {};
                auto Cut=Terra::Valley::Storm::Generate(Field);
                if (!Terra::Valley::Storm::Matches(Field,Terra::Valley::Recipe,Cut.Producer,Cut.Digest)) return {};
                return Cut;
            }
            if (FParse::Param(Line,TEXT("WildwoodTill")))
            {
                if (FParse::Param(Line,TEXT("WildwoodSpurs"))) return {};
                auto Cut=Terra::Valley::Till::Generate(Field);
                if (!Terra::Valley::Till::Matches(Field,Terra::Valley::Recipe,Cut.Producer,Cut.Digest)) return {};
                return Cut;
            }
            if (FParse::Param(Line,TEXT("WildwoodSpurs")))
            {
                auto Cut=Terra::Valley::Spurs::Generate(Field);
                if (!Terra::Valley::Spurs::Matches(Field,Terra::Valley::Recipe,Cut.Producer,Cut.Digest)) return {};
                return Cut;
            }
            auto Control=Terra::Valley::Drumlins::Generate(Field);
            if (!Study::Matches(Field,Terra::Valley::Recipe,Control.Producer,Control.Digest)) return {};
            return Control;
        }
        if (!Study::Find(Field,Terra::Valley::Recipe)) return {};
        if (FParse::Param(Line,TEXT("ValleyRavines")))
        {
            // Compare the landform alone. Opening and continuation receipts
            // belong to the original relief and cannot authorize this trial.
            namespace Wall=Terra::Valley::Ravines;
            if (!Wall::Accepts(Field,Terra::Valley::Recipe) || FParse::Param(Line,TEXT("ValleyPilot")) ||
                FParse::Param(Line,TEXT("UplandStand")) || FParse::Param(Line,TEXT("ValleyForest"))) return {};
            auto Cut=Wall::Generate(Field);
            if (!Wall::Matches(Field,Terra::Valley::Recipe,Cut.Producer,Cut.Digest)) return {};
            return Cut;
        }
        auto Result=Study::Generate(Field);
        if (!Study::Matches(Field,Terra::Valley::Recipe,Result.Producer,Result.Digest)) return {};
        return Result;
    }
    if (FParse::Param(Line,TEXT("VerdantGenesis")) && FParse::Param(Line,TEXT("ValleyCove")) &&
        FParse::Param(Line,TEXT("WaymarkTest")) && FParse::Param(Line,TEXT("RenderOffscreen")) &&
        FApp::IsUnattended() && !FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty())
        return Terra::Valley::GenerateCove(Field);
#endif
    // The older valley producer is a private editor comparison only.
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (FParse::Param(Line,TEXT("VerdantGenesis")) && FParse::Param(Line,TEXT("WaymarkTest")) &&
        FApp::IsUnattended()) return Terra::Valley::Generate(Field);
#endif
    if (Field.Seed==Verdant::CoveSelection::Corrie.Seed)
        return Terra::Valley::Corries::Generate(Field);
    if (Field.Seed==Verdant::CoveSelection::Wildwood.Seed)
        return Terra::Valley::Drumlins::Generate(Field);
    if (Terra::Valley::Uplands::Find(Field,Terra::Valley::Recipe))
        return Terra::Valley::Uplands::Generate(Field);
    return Terra::Valley::GenerateCove(Field);
}

Coast::Field FieldFor(const FIslandRecipe& Recipe)
{
    return {uint32(Recipe.Seed), FMath::Clamp(Recipe.Radius,256.f,1024.f), FMath::Clamp(Recipe.Relief,10.f,150.f)};
}
}

// UE 5.9 appends collision data element by element. Only reserve space on
// the original single-section layout, after PMC has filtered bad faces.
// Super retains the exact winding, UV policy, materials and cooking flags.
bool UGenesisTerrain::GetPhysicsTriMeshData(FTriMeshCollisionData* Data,bool All)
{
    const FProcMeshSection* Section=GetNumSections()==1 ? GetProcMeshSection(0) : nullptr;
    if (!Data) return false;
    if (!Section || !Section->bEnableCollision || !Data->Vertices.IsEmpty() ||
        !Data->Indices.IsEmpty() || !Data->MaterialIndices.IsEmpty())
        return Super::GetPhysicsTriMeshData(Data,All);
    const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("GroundAudit"));
    const bool Reserve=!FParse::Param(FCommandLine::Get(),TEXT("GroundGrowthControl"));
    const double Start=Audit ? FPlatformTime::Seconds() : 0.;
    if (Reserve)
    {
        const int32 FacesCount=Section->ProcIndexBuffer.Num()/3;
        Data->Vertices.Reserve(Section->ProcVertexBuffer.Num());
        Data->Indices.Reserve(FacesCount);
        Data->MaterialIndices.Reserve(FacesCount);
    }
    const bool Success=Super::GetPhysicsTriMeshData(Data,All);
    if (Audit)
    {
        const double Ms=1000.*(FPlatformTime::Seconds()-Start);
        const uint64 Bytes=Data->Vertices.GetAllocatedSize()+Data->Indices.GetAllocatedSize()+
            Data->MaterialIndices.GetAllocatedSize();
        UE_LOG(LogTemp,Display,TEXT("GENESIS_GROUND_PROVIDER reserve=%d ok=%d points=%d faces=%d materials=%d bytes=%llu ms=%.4f"),
            int(Reserve),int(Success),Data->Vertices.Num(),Data->Indices.Num(),Data->MaterialIndices.Num(),Bytes,Ms);
    }
    return Success;
}

AIsland::AIsland()
{
    CreateDefaultSubobject<UHomestead>(TEXT("Homestead"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> DriftArt(
        TEXT("/Game/UnwrittenLands/Wildlife/M_WildPlumage.M_WildPlumage"));
    WoodlandDriftMaterial=DriftArt.Object;
    static ConstructorHelpers::FObjectFinder<USoundBase> Run(TEXT("/Game/UnwrittenLands/Audio/SW_Runnel.SW_Runnel"));
    static ConstructorHelpers::FObjectFinder<USoundBase> Fast(TEXT("/Game/UnwrittenLands/Audio/SW_Riffle.SW_Riffle"));
    Runnel=Run.Object;
    Riffle=Fast.Object;
    for (const TCHAR* Clip:{TEXT("SW_Curl"),TEXT("SW_LeafFold"),TEXT("SW_NeedleScuff"),TEXT("SW_Twig")})
    {
        const FString Package=FString(TEXT("/Game/UnwrittenLands/Audio/"))+Clip;
        if (!FPackageName::DoesPackageExist(Package)) { WoodlandSteps.Reset(); break; }
        ConstructorHelpers::FObjectFinder<USoundBase> Layer(*(Package+TEXT(".")+Clip));
        if (!Layer.Succeeded()) { WoodlandSteps.Reset(); break; }
        WoodlandSteps.Add(Layer.Object);
    }
    bReplicates = true;
    bAlwaysRelevant = true;
    bNetLoadOnClient = true;
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = .1f;
    Land = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Headland"));
    SetRootComponent(Land);
    Land->SetCanEverAffectNavigation(false);
    Land->SetCollisionProfileName(TEXT("BlockAll"));
    Land->bUseAsyncCooking = false;
    Sea = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Tide"));
    Sea->SetupAttachment(Land);
    Sea->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sea->SetCastShadow(false);
    auto View=[this](const TCHAR* Label,double X,double Y,double Z,double Pitch,double Yaw)
    {
        FCoastView& V=ReferenceViews.AddDefaulted_GetRef();
        V.Label=FName(Label);
        V.Location=100.*FVector(X,Y,Z);
        V.Rotation=FRotator(Pitch,Yaw,0.);
    };
    View(TEXT("Open water"),79,0,2.2,-6,-23);
    View(TEXT("Shallows"),83,0,1.5,-46,12);
    View(TEXT("Ridge"),-80,80,66,-13,-12);
    View(TEXT("Clearing"),10,0,10.4,-8,4);
    View(TEXT("Forest"),-6,60,13.71,4,53);
    View(TEXT("Forest edge"),-8,58,13.85,-6,-15);
    View(TEXT("Headland"),84,1,2.3,6,-68);
    View(TEXT("Cove"),110,-43,2.8,-4,148);
    CrosswindView.Label=TEXT("Crosswind");
    CrosswindView.Location=FVector(13100.,-6000.,135.);
    CrosswindView.Rotation=FRotator(-4.,102.,0.);
    CrosswindView.FieldOfView=66.f;
    SetFaceDefaults();
}

bool AIsland::IsShowcase() const
{
    return GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("FiveFaces"));
}

void AIsland::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AIsland,Recipe);
    DOREPLIFETIME(AIsland,WorldId);
    DOREPLIFETIME(AIsland,WindVelocity);
    DOREPLIFETIME(AIsland,WindFront);
    DOREPLIFETIME(AIsland,WindHistory);
    DOREPLIFETIME(AIsland,WindMultiplier);
    DOREPLIFETIME(AIsland,SwellMultiplier);
    DOREPLIFETIME(AIsland,WindRiseSeconds);
    DOREPLIFETIME(AIsland,SwellRiseSeconds);
    DOREPLIFETIME(AIsland,CloudDrift);
    DOREPLIFETIME(AIsland,SwellGain);
    DOREPLIFETIME(AIsland,Choppiness);
    DOREPLIFETIME(AIsland,WadeLimit);
    DOREPLIFETIME(AIsland,TreeCover);
    DOREPLIFETIME(AIsland,SunStart);
    DOREPLIFETIME(AIsland,Evening);
    DOREPLIFETIME(AIsland,Climate);
}

void AIsland::BeginPlay()
{
    Super::BeginPlay();
    // Ambient motion follows the camera after actor updates. Keep the
    // island's slower cadence for sky, water and regional construction.
    if (GetNetMode()!=NM_DedicatedServer)
        WoodlandFrame=FWorldDelegates::OnWorldPostActorTick.AddUObject(this,&AIsland::AdvanceWoodland);
    // Match predicted and authoritative ground response, including late joins.
    // The standalone course can still compare its template control run.
    bool TemplateCourse=FParse::Param(FCommandLine::Get(),TEXT("ExplorerCourse"));
#if WITH_EDITOR
    // One disposable fitted sprint uses the same blocking meshes as the
    // template control, but needs the ordinary body and local camera.
    if (TemplateCourse && GetWorld()->WorldType==EWorldType::PIE && GetNetMode()==NM_Standalone &&
        FParse::Param(FCommandLine::Get(),TEXT("unattended")) &&
        FParse::Param(FCommandLine::Get(),TEXT("SprintStop")) &&
        FParse::Param(FCommandLine::Get(),TEXT("GazeSteps")) &&
        FParse::Param(FCommandLine::Get(),TEXT("FreeGaze")))
        TemplateCourse=false;
#endif
    if (!TemplateCourse)
    {
        ExplorerStarted=APawn::OnPawnBeginPlay.AddUObject(this,&AIsland::AttachExplorer);
        for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
            if (It->HasActorBegunPlay()) AttachExplorer(*It);
    }
    const bool Showcase=IsShowcase();
    const bool Classic=Showcase && (NewWorldVersion<5 || WindwardViews.IsEmpty() ||
        FParse::Param(FCommandLine::Get(),TEXT("ClassicCoast")));
    if (Classic)
    {
        Recipe=FIslandRecipe();
        Recipe.Seed=109;
        UE_LOG(LogTemp,Display,TEXT("GENESIS_REFERENCE route=1 waymarks=disabled"));
    }
    else if (Showcase)
    {
        UE_LOG(LogTemp,Display,TEXT("GENESIS_REFERENCE route=2 waymarks=disabled"));
    }
    FindSun();
    FindCloudLayer();
    if (HasAuthority()) Recipe.Version=Classic ? 2 : FMath::Clamp(NewWorldVersion,1,Coast::LatestRecipe);
    if (!Showcase && HasAuthority() && ValleyTrial(*this))
    {
        Recipe.Version=Terra::Valley::Recipe;
        FParse::Value(FCommandLine::Get(),TEXT("ValleySeed="),Recipe.Seed);
    }
    if (HasAuthority()) WorldId = FGuid::NewGuid();
    if (!Showcase && HasAuthority() && GetNetMode()==NM_Standalone &&
        GetWorld()->URL.HasOption(TEXT("FirstValley01")) && GetWorld()->GetMapName().EndsWith(TEXT("L_Windward")))
    {
        ClearGenerated();
        Land->ClearAllMeshSections();
        Sea->ClearAllMeshSections();
        Ready=false;
        BeginFirstValley();
        return;
    }
    if(!Showcase&&HasAuthority()&&WildwoodStudio::Visiting(GetWorld()))
    {
        StudioWorld=true;
        if(!BuildStudio()){EndStudio();ClearGenerated();Land->ClearAllMeshSections();Sea->ClearAllMeshSections();Surface=nullptr;Ready=false;UE_LOG(LogTemp,Error,TEXT("STUDIO_WORLD refused; return to Windward"));}
        return;
    }
    if (!Ready && WorldId.IsValid()) Build(true);
    if (Ready && HasAuthority() && GetNetMode()==NM_Standalone)
        if (auto* Homes=FindComponentByClass<UHomestead>(); Homes && !Homes->State().World.IsValid())
            Homes->Restore(WorldId,{});
}

void AIsland::AttachExplorer(APawn* Pawn)
{
    if (!IsValid(Pawn) || Pawn->GetWorld()!=GetWorld() || !GetWorld()->IsGameWorld()) return;
    ExplorerArrival::Fit(Pawn);
}

void ExplorerArrival::Fit(APawn* Pawn)
{
    if (Pawn->GetClass()->GetPathName()!=TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C")) return;
    auto* Walker=Cast<ACharacter>(Pawn);
    if (!UExplorerPresence::Install(Walker)) return;
    UE_LOG(LogTemp,Display,TEXT("GENESIS_EXPLORER installed pawn=%s role=%d"),*Pawn->GetName(),int32(Pawn->GetLocalRole()));
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("Embodiment"))) return;
#endif
    if (FParse::Param(FCommandLine::Get(),TEXT("ClassicWalker"))) return;
    if (Walker->HasAuthority())
    {
        if (!Walker->FindComponentByClass<UExplorerAttire>())
            NewObject<UExplorerAttire>(Walker,NAME_None,RF_Transient)->RegisterComponent();
        UExplorerExpression::Install(Walker);
    }
    if (Pawn->GetNetMode()==NM_DedicatedServer) return;
    if (!Walker->FindComponentByClass<UExplorerMotion>())
        NewObject<UExplorerMotion>(Walker,NAME_None,RF_Transient)->RegisterComponent();
    if (Walker->FindComponentByClass<UExplorerGear>()) return;
    // Resolve the whole fitted set before replacing any visible body material.
    const auto Load=[]<typename T>(const TCHAR* Name)->T*
    {
        const FString Path=FString(TEXT("/Game/UnwrittenLands/Characters/"))+Name;
        if (!FPackageName::DoesPackageExist(Path)) return nullptr;
        return LoadObject<T>(nullptr,*(Path+TEXT(".")+FPackageName::GetShortName(Path)));
    };
    auto* Gear=NewObject<UExplorerGear>(Walker,NAME_None,RF_Transient);
    auto* Dress=NewObject<UExplorerWardrobe>(Walker,NAME_None,RF_Transient);
    Gear->LayerMaterial=Load.operator()<UMaterialInterface>(TEXT("M_WandererBase"));
    Dress->TunicAsset=Load.operator()<USkeletalMesh>(TEXT("Tailor/SK_RidgeTunic"));
    Dress->BootsAsset=Load.operator()<USkeletalMesh>(TEXT("Tailor/SK_HillBoots"));
    Dress->BootFinish=Load.operator()<UMaterialInterface>(TEXT("Tailor/M_WeltLeather"));
    Dress->PortraitAsset=Load.operator()<UStaticMesh>(TEXT("Portrait/SM_WrenFace"));
    if (!FParse::Param(FCommandLine::Get(),TEXT("ExplorerLegacyHair")))
        Dress->PortraitFinish=Load.operator()<UMaterialInterface>(TEXT("Portrait/M_ChestnutFace"));
    if (Dress->PortraitFinish)
    {
        Dress->HairGravity=.86f;
        Dress->bFitHairAtJaw=true;
        Dress->bSimulateHairVolume=true;
    }
    else Dress->PortraitFinish=Load.operator()<UMaterialInterface>(TEXT("Portrait/M_SmileFace"));
    Dress->Wool=Load.operator()<UMaterialInterface>(TEXT("M_SaltWool"));
    if (!Gear->LayerMaterial || !Dress->TunicAsset || !Dress->BootsAsset || !Dress->BootFinish ||
        !Dress->PortraitAsset || !Dress->PortraitFinish || !Dress->Wool)
    {
        UE_LOG(LogTemp,Warning,TEXT("GENESIS_OUTFIT incomplete local set, keeping original walker"));
        return;
    }
    Gear->bSampleBootHeels=true;
    Gear->NearMaterial=Gear->LayerMaterial;
    Dress->bUseBootWaterline=true;
    Dress->bAdaptiveEyes=true;
    Dress->TurnResponse=.86f;
    Gear->RegisterComponent();
    Dress->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("GENESIS_OUTFIT Wren Ridge Welt role=%d"),int32(Pawn->GetLocalRole()));
}

void AIsland::EndPlay(const EEndPlayReason::Type Reason)
{
    ClearLanternCoverTiles();
    UpdateLanternTrialWindMode(false);
    EndFirstValley();
    EndStudio();
    LightResponse.Reset();
    ForestGold.Reset();
    Verdant::Zephyr::Release(ZephyrLocal);
    FWorldDelegates::OnWorldPostActorTick.Remove(WoodlandFrame);
    APawn::OnPawnBeginPlay.Remove(ExplorerStarted);
    Super::EndPlay(Reason);
}

// A network session keeps one immutable island. Wait for the initial bunch
// including the authority's ID before constructing the movement base.
void AIsland::OnRep_Recipe() { if (!Ready && WorldId.IsValid()) Build(); }

void AIsland::PostRegisterAllComponents()
{
    Super::PostRegisterAllComponents();
#if WITH_EDITOR
    if (IsTemplate() || IsRunningCommandlet() || PreviewQueued || Ready || !AutoPreview ||
        !GetWorld() || GetWorld()->WorldType != EWorldType::Editor) return;
    PreviewQueued = true;
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,[this](float)
    {
        PreviewQueued = false;
        if (IsValid(this) && AutoPreview && !Ready && GetWorld() &&
            GetWorld()->WorldType == EWorldType::Editor && Land->IsRegistered()) Preview();
        return false;
    }));
#endif
}

void AIsland::Preview() { if (!GetWorld()->IsGameWorld()) Build(); }
bool AIsland::IsVerdantCove() const
{
    return IsVerdantJourney() && ValleyWorld->Producer==Terra::Valley::CoveRevision;
}

bool AIsland::IsVerdantUplands() const
{
    return IsVerdantJourney() && ValleyWorld->Producer==Terra::Valley::Uplands::Producer;
}

bool AIsland::IsWildwood() const
{
    if (ValleyWorld && ValleyWorld->Producer==Terra::Valley::Aretes::Producer && !ValleyTrial(*this))
        return GetNetMode()==NM_Standalone && Terra::Valley::Aretes::Matches(
            FieldFor(Recipe),Recipe.Version,ValleyWorld->Producer,Digest);
    if (ValleyWorld && ValleyWorld->Producer==Terra::Valley::Corries::Producer)
        return Terra::Valley::Corries::Matches(FieldFor(Recipe),Recipe.Version,ValleyWorld->Producer,Digest);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (ValleyWorld && ValleyWorld->Producer==Terra::Valley::Fells::Producer)
        return ValleyTrial(*this) && !ReliefJob && !ValleyWorld->TrialFloor &&
            FParse::Param(FCommandLine::Get(),TEXT("WildwoodFells")) &&
            Terra::Valley::Fells::Matches(FieldFor(Recipe),Recipe.Version,ValleyWorld->Producer,Digest);
    if (ValleyWorld && ValleyWorld->Producer==Terra::Valley::Cuesta::Producer)
        return ValleyTrial(*this) && !ReliefJob && !ValleyWorld->TrialFloor &&
            FParse::Param(FCommandLine::Get(),TEXT("WildwoodCuesta")) &&
            Terra::Valley::Cuesta::Matches(FieldFor(Recipe),Recipe.Version,ValleyWorld->Producer,Digest);
    if (ValleyWorld && ValleyWorld->Producer==Terra::Valley::Seepage::Producer)
        return ValleyTrial(*this) && FParse::Param(FCommandLine::Get(),TEXT("WildwoodSeepage")) &&
            Terra::Valley::Seepage::Matches(FieldFor(Recipe),Recipe.Version,ValleyWorld->Producer,Digest);
    if (ValleyWorld && ValleyWorld->Producer==Terra::Valley::Storm::Producer)
        return ValleyTrial(*this) && FParse::Param(FCommandLine::Get(),TEXT("WildwoodStorm")) &&
            Terra::Valley::Storm::Matches(FieldFor(Recipe),Recipe.Version,ValleyWorld->Producer,Digest);
    if (ValleyWorld && ValleyWorld->Producer==Terra::Valley::Aretes::Producer)
        return ValleyTrial(*this) && FParse::Param(FCommandLine::Get(),TEXT("WildwoodAretes")) &&
            Terra::Valley::Aretes::Matches(FieldFor(Recipe),Recipe.Version,ValleyWorld->Producer,Digest);
    if (ValleyWorld && ValleyWorld->Producer==Terra::Valley::Tors::Producer)
        return ValleyTrial(*this) && FParse::Param(FCommandLine::Get(),TEXT("WildwoodTors")) &&
            FParse::Param(FCommandLine::Get(),TEXT("CorrieRelief")) &&
            Terra::Valley::Tors::Matches(FieldFor(Recipe),Recipe.Version,ValleyWorld->Producer,Digest);
    if (ValleyWorld && ValleyWorld->Producer==Terra::Valley::Till::Producer)
        return ValleyTrial(*this) && FParse::Param(FCommandLine::Get(),TEXT("WildwoodTill")) &&
            Terra::Valley::Till::Matches(FieldFor(Recipe),Recipe.Version,ValleyWorld->Producer,Digest);
    if (ValleyWorld && ValleyWorld->Producer==Terra::Valley::Spurs::Producer)
        return ValleyTrial(*this) && FParse::Param(FCommandLine::Get(),TEXT("WildwoodSpurs")) &&
            Terra::Valley::Spurs::Matches(FieldFor(Recipe),Recipe.Version,ValleyWorld->Producer,Digest);
#endif
    return Recipe.Version==Terra::Valley::Recipe && uint32(Recipe.Seed)==Verdant::CoveSelection::Wildwood.Seed &&
        Digest==Verdant::CoveSelection::Wildwood.Digest && ValleyWorld &&
        ValleyWorld->Producer==Terra::Valley::Drumlins::Producer;
}

bool AIsland::IsVerdantJourney() const
{
    const auto* Grid=ReadyValley();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (ReliefJob || (Grid && Grid->TrialFloor)) return false;
#endif
    return Grid && AuthoredRevision==1 && GetNetMode()==NM_Standalone && !ValleyTrial(*this) &&
        Verdant::CoveSelection::MatchesProducer(Grid->Field,Recipe.Version,Grid->Producer,Digest);
}

const Terra::Valley::World* AIsland::ReadyValley() const
{
    if (!IsInGameThread() || !Ready || Recipe.Version!=Terra::Valley::Recipe ||
        !WorldId.IsValid() || ValleyOwnerId!=WorldId || !ValleyWorld || !ValleyWorld->Valid() ||
        Digest!=ValleyWorld->Digest) return nullptr;
    const auto& Field=ValleyWorld->Field;
    if (Field.Seed!=uint32(Recipe.Seed) || Field.Radius!=Recipe.Radius || Field.Relief!=Recipe.Relief)
        return nullptr;
    return ValleyWorld.Get();
}

void AIsland::ClearGenerated()
{
    if (LitterGround) LitterGround->Reset();
    LitterGround.Reset();
    BuildingLitter=false;
    StandingTrunks=0;
    Verdant::Zephyr::Release(ZephyrLocal);
    RegionalSnapshot.Reset();
    WoodlandSeats.Reset();
    WoodlandParents.Reset();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    CanopyRegions.Reset();
    UpperInputs.Reset();
#endif
    MidstoryStand.Reset();
    MidstoryNeedles.Reset();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    ReliefJob.Reset();
#endif
    LanternStemVisuals.Reset();
    WildwoodTrunks.Reset();
    WoodlandWind.Reset();
    ValleyOwnerId.Invalidate();
    ValleyWorld.Reset();
    ClearLanternCoverTiles();
    for (UActorComponent* Part : Generated)
        if (IsValid(Part)) Part->DestroyComponent();
    Generated.Reset();
    MeadowTiles.Reset();
    MeadowResidency.Reset();
    StoneTiles.Reset();
    StoneRadius=0.;
    MeadowWind=nullptr;
#if WITH_EDITORONLY_DATA
    MeadowStudyGrass=nullptr;
#endif
    WetStone=nullptr;
    WetShingle=nullptr;
    MeadowSettled=false;
    NextMeadowLog=0.;
    WindSurfaces.Reset();
    WeatherApplied=false;
    FaceSettled=false;
    LegacyGust.Reset();
    Water=nullptr;
    StreamWater=nullptr;
    BankDraft.Reset();
    CreekNodes.Reset();
    RockLips.Reset();
    FlowRocks.Reset();
    CreekBounds.Init();
    MouthDepth.Reset();
    Outflow={};
    ChannelPath.Reset();
    ChannelSupply.Reset();
    CreekPitch=0.;
    BaseWaterSpecular=LastGlint=-1.f;
    Soil=nullptr;
    LastWetness=LastRain=-1.f;
    HasRainRipples=false;
    HasSpectrum=false;
    HasSwell=false;
    SwashReach=0.f;
    HighWater=-1.f;
    HasRings=false;
    NextRing=0;
    ShoreTracks.Reset();
    BootMarks.Reset();
    ShoreSpray.Reset();
}

void AIsland::ClearPreview()
{
    if (GetWorld()->IsGameWorld()) return;
    ClearGenerated();
    Land->ClearAllMeshSections();
    Sea->ClearAllMeshSections();
    Ready = false;
}

float AIsland::ElevationMetres(FVector2D Metres) const
{
    if(StudioWorld)return StudioElevation(Metres);
    if (Recipe.Version==Terra::Valley::Recipe)
    {
        if (ValleyWorld)
            if (const auto Site=ValleyWorld->At(Metres.X,Metres.Y)) return float(Site->ElevationM);
        return -24.f;
    }
    return float(Coast::TerrainHeight(FieldFor(Recipe),Recipe.Version,Metres.X,Metres.Y));
}

uint32 AIsland::RecipeDigest(const FIslandRecipe& Data)
{
    const Coast::Field Field = FieldFor(Data);
    if (Data.Version==Terra::Valley::Recipe) return FreshValley(Field).Digest;
    const double Step = Field.Radius/128.;
    uint32 Result = Coast::Scramble(uint32(Data.Seed)^Data.Version);
    for (int32 Y=-128; Y<=128; ++Y)
    for (int32 X=-128; X<=128; ++X)
        Result = Coast::Scramble(Result ^ uint32(FMath::RoundToInt(Coast::TerrainHeight(Field,Data.Version,X*Step,Y*Step)*100.)));
    return Result;
}

// Stage UV0 separately until all material checks pass. Never publish an
// incomplete lane, and never change the fallbacks on unrecognised surfaces.
static bool PaintForest(const Terra::Valley::World& World,const TArray<FVector>& Points,
    TArray<FVector2D>& Rock,TArray<FVector2D>& Soil,TArray<FVector2D>& Cover)
{
    constexpr int32 Lanes=8;
    const int32 N=Points.Num();
    if (N<Verdant::FValleyGrid::Count || !World.Valid()) return false;
    const double Start=FPlatformTime::Seconds();
    Rock.SetNumUninitialized(N);
    Soil.SetNumUninitialized(N);
    Cover.SetNumUninitialized(N);
    const FVector* P=Points.GetData();
    FVector2D *R=Rock.GetData(),*S=Soil.GetData(),*C=Cover.GetData();
    bool Good[Lanes]={};
    ParallelFor(Lanes,[=,&Good,&World](int32 K)
    {
        const int32 First=N*K/Lanes, Last=N*(K+1)/Lanes;
        Good[K]=Verdant::ForestFields::Paint(World,P+First,Last-First,R+First,S+First,C+First);
    });
    const double Ms=1000.*(FPlatformTime::Seconds()-Start);
    bool Complete=true;
    for (bool Passed:Good) Complete&=Passed;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Complete && Verdant::Wildwood::ReviewLayer(TEXT("CheckCatchment")))
    {
        TArray<FVector2D> A,B,D;
        const SIZE_T Bytes=sizeof(FVector2D)*N;
        Complete=Verdant::FillValleyFields(World,Points,A,B) &&
            Verdant::Aesthetica::FillCatchment(World,Points,D,Verdant::Wildwood::Habitat) &&
            A.Num()==N && B.Num()==N && D.Num()==N &&
            !FMemory::Memcmp(R,A.GetData(),Bytes) && !FMemory::Memcmp(S,B.GetData(),Bytes) &&
            !FMemory::Memcmp(C,D.GetData(),Bytes);
        if (Complete)
        {
            UE_LOG(LogTemp,Display,TEXT("WILDWOOD_FIELDS identical=%d channels=3"),N);
        }
        else
        {
            UE_LOG(LogTemp,Error,TEXT("WILDWOOD_FIELDS mismatch"));
        }
    }
#endif
    if (!Complete)
    {
        Rock.Reset(); Soil.Reset(); Cover.Reset();
        return false;
    }
    UE_LOG(LogTemp,Display,TEXT("WILDWOOD_FIELDS samples=%d ms=%.3f combined=1"),N,Ms);
    return true;
}

// Island owns the immutable valley and final carved points until the join.
// Each lane writes its own array. Neither materials nor UObjects cross the join.
static bool ForestGroundFields(const Terra::Valley::World& World,const TArray<FVector>& Points,TArray<FVector2D>& Result)
{
    constexpr int32 Lanes=4;
    if (!World.Valid() || !Result.IsEmpty() || Points.Num()<Lanes) return false;
    const double Start=FPlatformTime::Seconds();
    TArray<FVector2D> Values[Lanes];
    bool Valid[Lanes]={};
    ParallelFor(Lanes,[&](int32 K)
    {
        const int32 First=Points.Num()*K/Lanes, Last=Points.Num()*(K+1)/Lanes;
        const TConstArrayView<FVector> Span(Points.GetData()+First,Last-First);
        Valid[K]=Verdant::Aesthetica::FillCatchment(World,Span,Values[K],Verdant::Wildwood::Habitat);
    });
    for (bool Good:Valid) if (!Good) return false;
    Result.Reserve(Points.Num());
    for (auto& Chunk:Values) Result.Append(MoveTemp(Chunk));
    const double Ms=1000.*(FPlatformTime::Seconds()-Start);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Verdant::Wildwood::ReviewLayer(TEXT("CheckCatchment")))
    {
        TArray<FVector2D> Reference;
        if (!Verdant::Aesthetica::FillCatchment(World,Points,Reference,Verdant::Wildwood::Habitat) ||
            Reference.Num()!=Result.Num() ||
            FMemory::Memcmp(Result.GetData(),Reference.GetData(),sizeof(FVector2D)*Result.Num()))
        {
            UE_LOG(LogTemp,Error,TEXT("WILDWOOD_FIELDS mismatch"));
            Result.Reset();
            return false;
        }
        UE_LOG(LogTemp,Display,TEXT("WILDWOOD_FIELDS identical=%d"),Reference.Num());
    }
#endif
    UE_LOG(LogTemp,Display,TEXT("WILDWOOD_FIELDS samples=%d ms=%.3f"),Result.Num(),Ms);
    return true;
}

void AIsland::UpdateLanternTrialWindMode(bool Enabled)
{
    if (GetNetMode()!=NM_Standalone || !GetWorld() || !GetWorld()->IsGameWorld()) return;
    auto* Mode=IConsoleManager::Get().FindConsoleVariable(TEXT("DynamicWind.Mode"));
    if (!Mode) return;
    // This converted Pivot Painter tree carries real authored aerodynamic
    // bone data, unlike the prior cardinal-wind spruce/Aspen comparison.
    // Force solver is exclusively selected for the explicit diagnostic.
    const bool NativeAlder=FParse::Param(FCommandLine::Get(),TEXT("LanternNativeAlderTrial")) && FParse::Param(FCommandLine::Get(),TEXT("LanternTwinSmoke"));
    const int32 TrialMode=NativeAlder?1:0;
    if (Enabled)
    {
        if (LanternTrialPriorWindMode.IsSet()) return;
        LanternTrialPriorWindMode=Mode->GetInt();
        // In exact 266 native A/B, the force solver gave zero matched
        // crown movement while the native parametric path visibly moved
        // spruce branches. This is a trial, not a claim of full qualification.
        if (Mode->GetInt()!=TrialMode) Mode->SetWithCurrentPriority(TrialMode);
        UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND_SOLVER trial=1 previous=%d active=%d"),LanternTrialPriorWindMode.GetValue(),Mode->GetInt());
    }
    else if (LanternTrialPriorWindMode.IsSet())
    {
        // Do not overwrite an outside change made while the trial was active.
        if (Mode->GetInt()==TrialMode && LanternTrialPriorWindMode.GetValue()!=TrialMode)
            Mode->SetWithCurrentPriority(LanternTrialPriorWindMode.GetValue());
        UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND_SOLVER trial=0 previous=%d restored=%d"),LanternTrialPriorWindMode.GetValue(),Mode->GetInt());
        LanternTrialPriorWindMode.Reset();
    }
}

void AIsland::Build(bool FirstSurvey,TSharedPtr<Terra::Valley::World> DryValley,uint32 ExpectedTerrain)
{
    (void)FirstSurvey;
    // Constructed before all temporary arrays so the audit includes cleanup.
    Unwritten::Ground::FGroundProbe Probe;
    Ready = false;
    if (!GetWorld()->IsGameWorld()) Recipe.Version=FMath::Clamp(NewWorldVersion,1,Coast::LatestRecipe);
    const bool Cove=Recipe.Version==Terra::Valley::Recipe && !ValleyTrial(*this) &&
        GetWorld()->IsGameWorld() && GetNetMode()==NM_Standalone && HasAuthority() &&
        Verdant::CoveSelection::ForSeed(Recipe.Seed) && Recipe.Radius==512.f && Recipe.Relief==84.f && AuthoredRevision==1;
    if (Recipe.BankEdition && (Recipe.BankEdition!=1 || Recipe.ForestVersion!=2 ||
        Recipe.Seed!=int32(Verdant::CoveSelection::Wildwood.Seed))) return;
    if (Recipe.ForestVersion && (!Cove || (Recipe.ForestVersion!=1 && Recipe.ForestVersion!=2) || TreeCover!=.64f ||
        !Verdant::CoveSelection::ForestSeed(Recipe.Seed))) return;
    const bool Valley=Cove || (Recipe.Version==Terra::Valley::Recipe && ValleyTrial(*this));
    if (Recipe.Version<1 || (Recipe.Version>Coast::LatestRecipe && !Valley)) return;
    ClearGenerated();
    UpdateLanternTrialWindMode(LanternComparison && Verdant::Lantern::AspenTrialRequested());
    const double Start = FPlatformTime::Seconds();
    const Coast::Field Field = FieldFor(Recipe);
    TSharedPtr<FStreamableHandle> ForestLoad;
    if (Cove && Verdant::CoveSelection::ForestSeed(Field.Seed))
        ForestLoad=Verdant::Wildwood::PrefetchTrees();
    std::optional<Verdant::FValleyGrid> Prepared;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    TSharedPtr<Terra::Valley::World> Draft;
#endif
    if (Valley)
    {
        const bool Precomputed=Cove && DryValley.IsValid();
        if (!Precomputed)
        {
            const bool SignedForest=Cove && ExpectedTerrain && Verdant::CoveSelection::ForestSeed(Field.Seed);
            DryValley=MakeShared<Terra::Valley::World>(SignedForest ?
                Verdant::CoveSelection::ForestFor(Field,ExpectedTerrain) : FreshValley(Field));
        }
        else UE_LOG(LogTemp,Display,TEXT("WILDWOOD_DRAFT consumed=%08x"),DryValley->Digest);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Draft=MoveTemp(DryValley);
        // A private refined floor shares the signed coarse digest. Never
        // accept its occupancy or its mesh as a normal journey.
        if (Cove && (Draft->TrialFloor || ReliefJob)) return;
        const bool FellDraft=Draft->Producer==Terra::Valley::Fells::Producer;
        if ((FellDraft || Draft->Producer==Terra::Valley::Cuesta::Producer) &&
            (!FirstSurvey || !ValleyTrial(*this) || !HasAuthority() || !WorldId.IsValid() ||
             AuthoredRevision!=1 || IsShowcase() || Draft->TrialFloor || ReliefJob ||
             !FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudy")) ||
             !FParse::Param(FCommandLine::Get(),FellDraft ? TEXT("WildwoodFells") : TEXT("WildwoodCuesta")) ||
             !(FellDraft ? Terra::Valley::Fells::Matches(Field,Recipe.Version,Draft->Producer,Draft->Digest) :
                 Terra::Valley::Cuesta::Matches(Field,Recipe.Version,Draft->Producer,Draft->Digest)))) return;
        if (Draft->Producer==Terra::Valley::Seepage::Producer &&
            (!FirstSurvey || !ValleyTrial(*this) || AuthoredRevision!=1 || !WorldId.IsValid() ||
             !HasAuthority() || !FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudy")))) return;
        ValleyWorld=Draft;
        // Only the first build of a disposable standalone study may replace
        // the floor. The base digest still identifies the signed watershed.
        if (ValleyTrial(*this) && FParse::Param(FCommandLine::Get(),TEXT("CorrieRelief")))
        {
            namespace Detail=Terra::Valley::Terrain;
            const TCHAR* Line=FCommandLine::Get();
            const auto* Mode=GetWorld()->GetAuthGameMode<AHorizonMode>();
            const auto* Walker=Mode && Mode->DefaultPawnClass ?
                Cast<ACharacter>(Mode->DefaultPawnClass->GetDefaultObject()) : nullptr;
            const auto* Movement=Walker ? Walker->GetCharacterMovement() : nullptr;
            const bool Arete=FParse::Param(Line,TEXT("WildwoodAretes"));
            const bool Tors=Arete || FParse::Param(Line,TEXT("WildwoodTors"));
            const bool North=FParse::Param(Line,TEXT("WildwoodCorries"));
            const bool NewSurvey=FirstSurvey && HasAuthority() && WorldId.IsValid() && !IsShowcase() &&
                AuthoredRevision==1 && FParse::Param(Line,TEXT("WildwoodStudy")) &&
                (North!=Tors) && FParse::Param(Line,TEXT("BookRoute")) &&
                !FParse::Param(Line,TEXT("LoadWaymark")) && !FParse::Param(Line,TEXT("ValleyReturn")) &&
                (Arete ? Terra::Valley::Aretes::Matches(Field,Recipe.Version,Draft->Producer,Draft->Digest) :
                 Tors ? Terra::Valley::Tors::Matches(Field,Recipe.Version,Draft->Producer,Draft->Digest) :
                        Terra::Valley::Corries::Matches(Field,Recipe.Version,Draft->Producer,Draft->Digest));
            const bool NoOtherLayers=!FParse::Param(Line,TEXT("HomesteadTrial")) &&
                !FParse::Param(Line,TEXT("IngenuityField")) && !FParse::Param(Line,TEXT("CoveSupports")) &&
                !FParse::Param(Line,TEXT("CoveWest")) && !FParse::Param(Line,TEXT("ValleyPilot")) &&
                Generated.IsEmpty() && StoneTiles.IsEmpty() && MeadowTiles.IsEmpty() &&
                !StandingTrunks && !WoodlandParents && !Surface && CreekNodes.IsEmpty();
            const bool Stock=Verdant::CheckStoneSupport(Recipe.Version,Boulder.Get()) && Grass &&
                Grass->GetPathName()==TEXT("/Game/UnwrittenLands/Environment/SM_Marram.SM_Marram");
            if (!NewSurvey || !NoOtherLayers || !Stock || !Movement || !CreekMaterial)
            {
                UE_LOG(LogTemp,Error,TEXT("CORRIE_RELIEF refused fresh=%d empty=%d stock=%d movement=%d"),
                    int(NewSurvey),int(NoOtherLayers),int(Stock),int(Movement!=nullptr));
                ClearGenerated();
                return;
            }
            const double Limit=FMath::Tan(FMath::DegreesToRadians(double(Movement->GetWalkableFloorAngle())));
            ReliefJob=MakeShared<Detail::CorriesJob<FVector>>();
            auto& Job=*ReliefJob;
            // This synchronous survey runs once, before occupancy. The first
            // revisions cover the fitted bed, stock footprints and no edits.
            const bool Headwall=FParse::Param(Line,TEXT("CorrieHeadwall"));
            const auto SurfaceRevision=Arete ? Detail::AreteRevision : Tors ? Detail::TorRevision : Headwall ? Detail::HeadwallRevision : Detail::Revision;
            const Detail::Stamp Stamp{{WorldId.A,WorldId.B,WorldId.C,WorldId.D},Field.Seed,
                Draft->Digest,Draft->Producer,SurfaceRevision,1,1,1,0,1,Recipe.Version,Limit};
            Job.Input={Stamp,1,1,0};
            Job.Selected=Stamp;
            Job.Selected.Layout=Arete ? 0x0b17c1a0u : Tors ? 0xb51a92f9u : Headwall ? 0xfcff4ebau : 0x8d90676au;
            if (Tors) Job.Tiles=Detail::Stock::TorTiles(*Draft);
            else Job.Tiles.push_back({-4,-4,1});
            if (Headwall)
            {
                for (int Y=-1;Y<=2;++Y)
                for (int X=Y<=0 ? 0 : -1;X<=(Y==2 ? 1 : 2);++X)
                    Job.Tiles.push_back({X,Y,(Y==0 || Y==1) && X>=0 && X<=1 ? 1 : 2});
            }
            else if (!Tors)
            {
                for (int Y=-1;Y<=1;++Y)
                for (int X=0;X<=2;++X)
                    Job.Tiles.push_back({X,Y,Y==0 && X<2 ? 1 : 2});
            }
            Job.Boxes.emplace();
            // CoastSwash excludes elevations >= 1.2 m. This recipe has only
            // the surveyed tide and one channel, checked again before Stage.
            Job.Rights={{NewSurvey,NoOtherLayers,NoOtherLayers},Stock,true,true};
        }
#else
        ValleyWorld=MoveTemp(DryValley);
#endif
        ValleyOwnerId=WorldId;
        Prepared=Verdant::FValleyGrid::Prepare(Field,*ValleyWorld);
        if (LanternComparison && (!Prepared || !Verdant::Lantern::Rules::Control(Recipe.Seed,Prepared->Digest(),Recipe.ForestVersion,Recipe.BankEdition,ValleyWorld->Producer)))
        { UE_LOG(LogTemp,Error,TEXT("LANTERN_CONTROL rejected mismatched terrain producer")); ValleyWorld.Reset(); return; }
        if (!Prepared || Prepared->Digest()!=ValleyWorld->Digest ||
            (Cove && ExpectedTerrain && ExpectedTerrain!=Prepared->Digest()) ||
            (Cove && !Verdant::CoveSelection::MatchesProducer(Field,Recipe.Version,ValleyWorld->Producer,Prepared->Digest())))
        {
            UE_LOG(LogTemp,Error,TEXT("VALLEY_GENESIS refused invalid elevation or drainage"));
            ValleyWorld.Reset();
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("VALLEY_GENESIS recipe=%d digest=%08x nodes=%d generation_ms=%.3f"),
            Recipe.Version,Prepared->Digest(),Verdant::FValleyGrid::Count,1000.*(FPlatformTime::Seconds()-Start));
    }
    UProceduralMeshComponent* GroundMesh = Land;
    UProceduralMeshComponent* OceanMesh = Sea;
    if (!GetWorld()->IsGameWorld())
    {
        // Keep the preview out of the map file, including when an author saves the level.
        auto PreviewPart = [this]()
        {
            auto* Part = NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
            Part->SetupAttachment(Land);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->RegisterComponent();
            Generated.Add(Part);
            return Part;
        };
        GroundMesh = PreviewPart();
        OceanMesh = PreviewPart();
        OceanMesh->SetCastShadow(false);
    }
    else
    {
        const bool Shared = GetNetMode()!=NM_Standalone;
        Surface = NewObject<UGenesisTerrain>(this,Shared ? FName(TEXT("IslandGround")) : NAME_None,RF_Transient|RF_DuplicateTransient);
        if (Shared) Surface->SetNetAddressable();
        Surface->SetupAttachment(Land);
        Surface->SetCollisionProfileName(TEXT("BlockAll"));
        Surface->bUseAsyncCooking = false;
        Generated.Add(Surface);
        GroundMesh = Surface;
    }
    constexpr int32 N = 256;
    constexpr int32 Width = N+1;
    constexpr int32 Count = Width*Width;
    const double Step = Field.Radius*2./N;
    TArray<FVector> P,Normals,WaterP;
    TArray<FLinearColor> Color,Depth;
    TArray<FVector2D> UV,SignedUV;
    SignedUV.Reserve(Count);
    TArray<int32> Triangles;
    TArray<FProcMeshTangent> Tangents;
    auto OwnedBytes=[&]() -> uint64
    {
        return uint64(P.GetAllocatedSize())+Normals.GetAllocatedSize()+WaterP.GetAllocatedSize()+
            Color.GetAllocatedSize()+Depth.GetAllocatedSize()+UV.GetAllocatedSize()+
            SignedUV.GetAllocatedSize()+Triangles.GetAllocatedSize()+Tangents.GetAllocatedSize();
    };
    auto AddOffshore=[&](int32 i,int32 j,const FVector& Site,double H)
    {
        // Extend the outer submerged ring toward the horizon, without displacing land.
        WaterP.Emplace(i==0 ? -800000. : i==N ? 800000. : Site.X,
                       j==0 ? -800000. : j==N ? 800000. : Site.Y,0.);
        // Fade displacement before the stretched offshore skirt.
        const double Edge=FMath::Min(FMath::Min(i,N-i),FMath::Min(j,N-j));
        Depth.Emplace(float(FMath::Clamp(-H/8.,0.,1.)),float(.4+.6*Coast::Ramp(0.,9.,-H)),
                      float(Coast::Ramp(1.,8.,Edge)),1.f);
    };
    P.Reserve(Count);
    if (!Probe.Stage) { WaterP.Reserve(Count); Depth.Reserve(Count); }
    Color.Reserve(Count); UV.Reserve(Count); Tangents.Reserve(Count);
    Normals.Reserve(Count); Triangles.Reserve(6*N*N);
#if UE_BUILD_DEVELOPMENT && !WITH_EDITOR
    const bool ReuseShore=FParse::Param(FCommandLine::Get(),TEXT("IslandReuseShore")) &&
        GetWorld()->IsGameWorld() && GetNetMode()==NM_Standalone && Coast::HasCoves(Recipe.Version);
#else
    constexpr bool ReuseShore=false;
#endif
    Digest = Coast::Scramble(uint32(Recipe.Seed)^Recipe.Version);
    for (int32 j=0;j<=N;++j)
    for (int32 i=0;i<=N;++i)
    {
        const double X=(i-N/2)*Step, Y=(j-N/2)*Step;
        Coast::LandformV3::Exposure ShoreSample{};
        const double H=Prepared ? Prepared->HeightCm(j*Width+i)*.01 :
            ReuseShore ? Coast::SampleTerrain(Field,Recipe.Version,X,Y,ShoreSample)
                                  : Coast::TerrainHeight(Field,Recipe.Version,X,Y);
        P.Emplace(X*100.,Y*100.,Prepared ? Prepared->HeightCm(j*Width+i) : H*100.);
        if (ReuseShore)
        {
            // Only reuse the original exposure at precisely the same tint coordinates.
            // The deep radial skirt returns before sampling and is outside the mask band.
            const double TintX=P.Last().X*.01,TintY=P.Last().Y*.01,TintZ=P.Last().Z*.01;
            Coast::ShoreLandform Masks{};
            if (TintZ> -6. && TintZ<31.)
                Masks=TintX==X && TintY==Y ? Coast::ShoreMasks(ShoreSample,TintZ)
                    : Coast::LandformAt(Field,TintX,TintY,TintZ);
            // Reuse the reserved output slots and the original float casts.
            Color.Emplace(float(Masks.Rock),0.f,0.f,float(Masks.Sand));
        }
        UV.Emplace(X/4.,Y/4.);
        SignedUV.Emplace(-H,0.);
        Digest = Coast::Scramble(Digest ^ uint32(FMath::RoundToInt(H*100.)));
        if (!Probe.Stage) AddOffshore(i,j,P.Last(),H);
        if (i<N && j<N)
        {
            int32 K = j*Width+i;
            Triangles.Append({K,K+Width,K+1,K+1,K+Width,K+Width+1});
        }
    }
    // All neighbouring height reads are now stable. Bind only numerical
    // inputs and give each job exclusive output indices before carving.
    const bool HasCoves=Coast::HasCoves(Recipe.SurfaceVersion());
    const auto FrameAt=[Sites=P.GetData(),Masks=ReuseShore ? Color.GetData() : nullptr,Field,HasCoves](
        int32 k,FVector& OutNormal,FProcMeshTangent& OutTangent) -> FLinearColor
    {
        int32 i=k%Width, j=k/Width;
        FVector Dx = Sites[k+(i<N)]-Sites[k-(i>0)];
        FVector Dy = Sites[k+Width*(j<N)]-Sites[k-Width*(j>0)];
        FVector Normal = FVector::CrossProduct(Dx,Dy).GetSafeNormal();
        OutNormal=Normal;
        OutTangent=FProcMeshTangent(Dx.GetSafeNormal(),false);
        const double X=Sites[k].X*.01,Y=Sites[k].Y*.01,Z=Sites[k].Z*.01;
        const double Moisture = Field.Noise(X,Y,52.,12)*.5+.5;
        const FLinearColor Sward = FMath::Lerp(FLinearColor(.22f,.185f,.066f), FLinearColor(.044f,.106f,.038f),float(Moisture));
        const FLinearColor Beach = FMath::Lerp(FLinearColor(.39f,.29f,.165f),Sward,float(Coast::Ramp(1.,4.,Z)));
        const float Rock = float(Coast::Ramp(.06,.23,1.-Normal.Z));
        const auto Shore=Masks ? Coast::ShoreLandform{Masks[k].A,Masks[k].R,0.,0.} :
            HasCoves ? Coast::LandformAt(Field,X,Y,Z) : Coast::ShoreLandform{1.,0.,0.,0.};
        const float Exposed=FMath::Max(Rock,float(Shore.Rock));
        FLinearColor Tint=FMath::Lerp(Beach,FLinearColor(.13f,.115f,.1f),Exposed);
        Tint.A=float(Shore.Sand)*(1.f-Exposed);
        return Tint;
    };
    const bool WoodlandFrames=Prepared && !ReuseShore && IsWildwood() &&
        GetWorld()->IsGameWorld() && GetNetMode()==NM_Standalone
#if UE_BUILD_DEVELOPMENT
        && !FParse::Param(FCommandLine::Get(),TEXT("GroundSerialFrames"))
#endif
        ;
    const double FrameStart=Probe.Now();
    if (WoodlandFrames)
    {
        Normals.SetNumUninitialized(Count);
        Tangents.SetNum(Count);
        Color.SetNumUninitialized(Count);
        auto FillFrames=[&FrameAt,Up=Normals.GetData(),Axes=Tangents.GetData(),Tints=Color.GetData()](int32 Lane)
        {
            for (int32 K=Count*Lane/8;K<Count*(Lane+1)/8;++K)
                Tints[K]=FrameAt(K,Up[K],Axes[K]);
        };
        ParallelFor(8,FillFrames);
    }
    else
    {
        for (int32 k=0;k<Count;++k)
        {
            FVector Up;
            FProcMeshTangent Axis;
            const FLinearColor Tint=FrameAt(k,Up,Axis);
            Normals.Add(Up);
            Tangents.Add(Axis);
            if (ReuseShore) Color[k]=Tint;
            else Color.Add(Tint);
        }
    }
#if UE_BUILD_DEVELOPMENT
    if (Probe.Verify && Prepared && !ReuseShore)
    {
        for (int32 K=0;K<Count;++K)
        {
            FVector Up;
            FProcMeshTangent Axis;
            const auto Tint=FrameAt(K,Up,Axis);
            if (FMemory::Memcmp(&Up,&Normals[K],sizeof(FVector)) ||
                FMemory::Memcmp(&Axis.TangentX,&Tangents[K].TangentX,sizeof(FVector)) ||
                Axis.bFlipTangentY!=Tangents[K].bFlipTangentY ||
                FMemory::Memcmp(&Tint,&Color[K],sizeof(FLinearColor)))
            {
                UE_LOG(LogTemp,Error,TEXT("GENESIS_GROUND_FRAMES mismatch=%d"),K);
                ClearGenerated();
                return;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("GENESIS_GROUND_FRAMES parallel=%d count=%d verified=1"),
            int(WoodlandFrames),Count);
    }
#endif
    if (Probe.Audit)
    {
        UE_LOG(LogTemp,Display,TEXT("GENESIS_GROUND_FRAMES parallel=%d count=%d ms=%.4f"),
            int(WoodlandFrames),Count,(Probe.Now()-FrameStart)*1000.);
    }
    // Override only unedited Windward defaults during construction. The
    // resulting components retain their MIDs and weather bindings.
    const auto OriginalStone=BoulderOverride;
    const auto OriginalBank=BankMaterial;
    const auto* LandscapeSettings=GetDefault<ULivingLandscape>();
    bool Bedrock=LandscapeSettings->bValleyMaterials && LandscapeSettings->bValleyBedrock;
    bool Duff=LandscapeSettings->bValleyMaterials && !Bedrock;
    bool Pebbles=false,Shoulder=false,DistantRock=false;
    bool WatershedTrial=Cove, Escarpment=Cove;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Args=FCommandLine::Get();
    WatershedTrial|=Valley && FParse::Param(Args,TEXT("ValleyWatershed"));
    Escarpment|=WatershedTrial && FParse::Param(Args,TEXT("ValleyEscarpment"));
    if (GetWorld()->WorldType==EWorldType::PIE && FParse::Param(Args,TEXT("VerdantReview")) &&
        FParse::Param(Args,TEXT("WaymarkTest")) && FParse::Param(Args,TEXT("unattended")) &&
        FParse::Param(Args,TEXT("RenderOffscreen")))
    {
        Duff=FParse::Param(Args,TEXT("ValleyDuff"));
        Pebbles=FParse::Param(Args,TEXT("ValleyPebbles"));
        Bedrock=FParse::Param(Args,TEXT("ValleyBedrock"));
        DistantRock=Bedrock && FParse::Param(Args,TEXT("ValleyDistance"));
        Shoulder=FParse::Param(Args,TEXT("ValleyShoulder"));
    }
#endif
    if (WatershedTrial)
    {
        Duff=Pebbles=false;
        Bedrock=DistantRock=true;
    }
    const bool SurfaceTest=int(Duff)+int(Pebbles)+int(Bedrock)==1 &&
        GetWorld()->IsGameWorld() && GetNetMode()==NM_Standalone &&
        ((Recipe.Version==7 && Digest==0x84a44bd3) || Valley) && AuthoredRevision==1 &&
        OriginalStone && OriginalStone->GetPathName()==TEXT("/Game/UnwrittenLands/Environment/MI_StoneDetail.MI_StoneDetail") &&
        OriginalBank && OriginalBank->GetPathName()==TEXT("/Game/UnwrittenLands/Environment/MI_StreamDeposits.MI_StreamDeposits");
    if (SurfaceTest)
    {
        auto* StoneTest=LoadObject<UMaterialInterface>(nullptr,Verdant::Aesthetica::BoulderPath(Shoulder));
        auto* SoilTest=LoadObject<UMaterialInterface>(nullptr,DistantRock ?
            TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/F4B/MI_Bedrock.MI_Bedrock") : Bedrock ?
            TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/F4/MI_Bedrock.MI_Bedrock") : Duff ?
            TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/F1/MI_Duff.MI_Duff") :
            TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/F2/MI_Shingle.MI_Shingle"));
        if (StoneTest && SoilTest)
        {
            BoulderOverride=StoneTest;
            BankMaterial=SoilTest;
        }
        else UE_LOG(LogTemp,Error,TEXT("VERDANT material pair missing"));
    }
    ON_SCOPE_EXIT
    {
        if (SurfaceTest)
        {
            BoulderOverride=OriginalStone;
            BankMaterial=OriginalBank;
        }
    };
    CacheGrassBounds();
    TArray<FVector> Bed;
    TArray<int32> BedFaces;
    TArray<FVector2D> BedUV,Banks;
    if (Coast::HasCoves(Recipe.SurfaceVersion()) && CreekMaterial)
    {
        BedUV=UV;
        BuildCreek(P,Bed,BedFaces,Normals,BedUV,Banks,Color,Tangents);
    }
    auto& GroundPoints=Bed.IsEmpty()?P:Bed;
    auto& GroundFaces=Bed.IsEmpty()?Triangles:BedFaces;
    TArray<FVector2D> GeologyUV,DepositUV,HabitatUV;
    if (Prepared)
    {
        if (Digest!=Prepared->Digest() || Bed.IsEmpty() || ChannelPath.Num()<2 || Outflow.Rate<=0.)
        {
            UE_LOG(LogTemp,Error,TEXT("VALLEY_GENESIS invalid digest or missing fitted stream grid=%08x mesh=%08x recipe=%d water=%d points=%d bed=%d channel=%d rate=%.6f"),
                Prepared->Digest(),Digest,Recipe.Version,int(CreekMaterial!=nullptr),P.Num(),Bed.Num(),ChannelPath.Num(),Outflow.Rate);
            ClearGenerated();
            return;
        }
        Prepared.reset();
        const double Begin=FPlatformTime::Seconds();
        TArray<FVector2D> PendingCover;
        const bool Combined=WatershedTrial && SurfaceTest && BankMaterial!=OriginalBank && IsWildwood() &&
            Verdant::Wildwood::DisplayLayer(TEXT("WildwoodPaint")) &&
            !Verdant::Wildwood::ReviewLayer(TEXT("WildwoodFloorControl")) &&
            PaintForest(*ValleyWorld,GroundPoints,GeologyUV,DepositUV,PendingCover);
        const bool Mapped=Combined || Verdant::FillValleyFields(*ValleyWorld,GroundPoints,GeologyUV,DepositUV);
        // Both optional channels must cover the final carved mesh. Keep the
        // original F4B ground in place when the trial cannot be realized.
        if (WatershedTrial && SurfaceTest && Mapped && BankMaterial!=OriginalBank)
        {
            auto* Layer=LoadObject<UMaterialInterface>(nullptr,Escarpment ?
                TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Escarpment/MI_Escarpment.MI_Escarpment") :
                TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Valley/MI_Watershed.MI_Watershed"));
            bool Fracture=Cove && LandscapeSettings->bCoveFracture;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (FApp::IsUnattended() && FParse::Param(Args,TEXT("WaymarkTest")) &&
                FParse::Param(Args,TEXT("RenderOffscreen")))
            {
                Fracture|=FParse::Param(Args,TEXT("ValleyFracture"));
                if (FParse::Param(Args,TEXT("CoveSurfaceControl"))) Fracture=false;
            }
#endif
            bool KnownSurface=Verdant::CoveSelection::MatchesProducer(Field,Recipe.Version,ValleyWorld->Producer,Digest);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            KnownSurface|=IsWildwood();
            KnownSurface|=Terra::Valley::Ravines::Matches(Field,Recipe.Version,ValleyWorld->Producer,Digest);
#endif
            if (Escarpment && Fracture && KnownSurface)
            {
                auto* Study=LoadObject<UMaterialInterface>(nullptr,
                    TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Fracture/MI_Fracture.MI_Fracture"));
                float Joints=0.f,Relief=0.f,Fields=0.f;
                UTexture* JointMap=nullptr;
                UTexture* SectionMap=nullptr;
                if (Study && Study->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("JointMix")),Joints) &&
                    Study->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("JointRelief")),Relief) &&
                    Study->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("ValleyMix")),Fields) &&
                    Study->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VfField")),SectionMap) &&
                    Study->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VgField")),JointMap) &&
                    SectionMap && SectionMap->GetPathName()==TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Escarpment/T_Fissure_Field.T_Fissure_Field") &&
                    JointMap && JointMap->GetPathName()==TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Fracture/T_Fracture_Field.T_Fracture_Field") &&
                    FMath::IsNearlyEqual(Joints,1.f) && FMath::IsNearlyEqual(Relief,1.12f) && Fields>0.f)
                {
                    Layer=Study;
                    // UV0 and its consumer are a pair. The channel geometry,
                    // bank data and all legacy terrain material inputs stay intact.
                    bool UseCover=IsWildwood();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    if (FApp::IsUnattended() && FParse::Param(Args,TEXT("WaymarkTest")) &&
                        FParse::Param(Args,TEXT("RenderOffscreen")) &&
                        FParse::Param(Args,TEXT("WildwoodFloorControl"))) UseCover=false;
#endif
                    if (UseCover)
                    {
                        const double CoverStart=FPlatformTime::Seconds();
                        auto* Cover=LoadObject<UMaterialInterface>(nullptr,
                            TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Catchment/MI_Catchment.MI_Catchment"));
                        UTexture *CoverSection=nullptr,*CoverJoint=nullptr;
                        float Gain=0.f,RockGain=0.f,RockDepth=0.f,ValleyGain=0.f;
                        if (Cover &&
                            Cover->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("CatchmentMix")),Gain) &&
                            Cover->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("JointMix")),RockGain) &&
                            Cover->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("JointRelief")),RockDepth) &&
                            Cover->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("ValleyMix")),ValleyGain) &&
                            Cover->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VfField")),CoverSection) &&
                            Cover->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VgField")),CoverJoint) &&
                            CoverSection==SectionMap && CoverJoint==JointMap && Gain==1.f &&
                            RockGain==Joints && RockDepth==Relief && ValleyGain==Fields &&
                            (Combined || ForestGroundFields(*ValleyWorld,GroundPoints,HabitatUV)))
                        {
                            if (Combined) HabitatUV=MoveTemp(PendingCover);
                            Layer=Cover;
                            if (GetNetMode()==NM_Standalone && GetWorld()->IsGameWorld() &&
                                Verdant::Wildwood::DisplayLayer(TEXT("WildwoodLitter")) &&
                                FPackageName::DoesPackageExist(TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Litter/MI_Litter")))
                            {
                                auto* Trial=LoadObject<UMaterialInterface>(nullptr,
                                    TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Litter/MI_Litter.MI_Litter"));
                                float Valid=-1.f,Weight=0.f;
                                UTexture *Pigment=nullptr,*Detail=nullptr,*CanopyMap=nullptr;
                                if (Trial &&
                                    Trial->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("CanopyValid")),Valid) &&
                                    Trial->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("LitterMix")),Weight) &&
                                    Trial->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VlPigment")),Pigment) &&
                                    Trial->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VlField")),Detail) &&
                                    Trial->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VlCanopy")),CanopyMap) &&
                                    IsValid(Pigment) && IsValid(Detail) && Pigment!=Detail && CanopyMap==Detail &&
                                    Valid==0.f && Weight==1.f &&
                                    Pigment->GetPathName()==TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Litter/T_Litter_Pigment.T_Litter_Pigment") &&
                                    Detail->GetPathName()==TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Litter/T_Litter_Field.T_Litter_Field"))
                                    Layer=Trial;
                                else UE_LOG(LogTemp,Warning,TEXT("WILDWOOD_LITTER fallback=Catchment"));
                                if (Layer==Trial && Trial && Verdant::Wildwood::DisplayLayer(TEXT("WildwoodDrift")))
                                {
                                    UTexture *DriftMap=nullptr,*DriftFloor=nullptr,*Drop=nullptr,*Mask=nullptr;
                                    float CanopyState=0.f,LandGain=0.f,BankGain=0.f,DriftGain=0.f,DriftDepth=0.f;
                                    const TCHAR* Ref=TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Drift/MI_Drift");
                                    auto* DriftStudy=FPackageName::DoesPackageExist(Ref) ? LoadObject<UMaterialInterface>(nullptr,
                                        TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Drift/MI_Drift.MI_Drift")) : nullptr;
                                    if (DriftStudy &&
                                        DriftStudy->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("CanopyValid")),CanopyState) &&
                                        DriftStudy->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("LitterMix")),LandGain) &&
                                        DriftStudy->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("DriftMix")),DriftGain) &&
                                        DriftStudy->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("BankBlend")),BankGain) &&
                                        DriftStudy->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("DriftRelief")),DriftDepth) &&
                                        DriftDepth==1.f && CanopyState==0.f && LandGain==1.f && DriftGain==1.f && BankGain==1.f &&
                                        DriftStudy->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VlPigment")),Drop) &&
                                        DriftStudy->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VlField")),DriftFloor) &&
                                        DriftStudy->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VlCanopy")),Mask) &&
                                        DriftStudy->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VrField")),DriftMap) &&
                                        Drop==Pigment && DriftFloor==Detail && Mask==CanopyMap && IsValid(DriftMap) &&
                                        DriftMap->GetPathName()==TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Drift/T_Drift_Field.T_Drift_Field"))
                                    {
                                        const bool StudyMode=Verdant::Wildwood::Comparison();
                                        const bool ForestFloor=StudyMode && Verdant::Wildwood::ReviewLayer(TEXT("WildwoodUnderstory"));
                                        const bool Dunes=StudyMode && Verdant::Wildwood::ReviewLayer(TEXT("WildwoodBerm"));
                                        const bool Mulch=StudyMode ? Verdant::Wildwood::ReviewLayer(TEXT("WildwoodMulch")) :
                                            !Verdant::Wildwood::PreviousGround();
                                        const bool Swale=Verdant::Wildwood::DisplayLayer(TEXT("WildwoodSwale")) &&
                                            !Mulch && !ForestFloor && !Dunes;
                                        Layer=Verdant::Aesthetica::Study::FromDrift(DriftStudy,ForestFloor,Dunes,Swale,Mulch);
                                        if (Mulch && Layer==DriftStudy)
                                        {
                                            Layer=Verdant::Aesthetica::Study::FromDrift(DriftStudy,false,false,true);
                                            UE_LOG(LogTemp,Warning,TEXT("WILDWOOD_MULCH fallback=%s"),*Layer->GetName());
                                        }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                                        if (Mulch && GetNetMode()==NM_Standalone &&
                                            Verdant::Wildwood::ReviewLayer(TEXT("WildwoodMassif")) &&
                                            !Verdant::Wildwood::ReviewLayer(TEXT("WildwoodGranofels")))
                                        {
                                            auto* Candidate=Verdant::Aesthetica::Study::Massif(Layer);
                                            UE_LOG(LogTemp,Display,TEXT("WILDWOOD_MASSIF bound=%d material=%s"),
                                                int32(Candidate!=Layer),*GetNameSafe(Candidate));
                                            Layer=Candidate;
                                        }
#endif
                                    }
                                    else UE_LOG(LogTemp,Warning,TEXT("WILDWOOD_DRIFT fallback=Litter"));
                                }
                            }
                        }
                        else UE_LOG(LogTemp,Warning,TEXT("WILDWOOD_COVER fallback to Fracture"));
                        UE_LOG(LogTemp,Display,TEXT("WILDWOOD_COVER sampled=%d points=%d material=%s ms=%.3f"),
                            HabitatUV.Num(),GroundPoints.Num(),*Layer->GetName(),1000.*(FPlatformTime::Seconds()-CoverStart));
                    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    // Only the isolated book passage can opt into the new dry soil.
                    if (Cove && !IsWildwood() && Recipe.Seed!=int32(Verdant::CoveSelection::Published.Seed) &&
                        FParse::Param(Args,TEXT("CoveHumus")))
                    {
                        auto* SoilStudy=LoadObject<UMaterialInterface>(nullptr,
                            TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/Humus/MI_Humus.MI_Humus"));
                        UTexture *SoilJoint=nullptr,*SoilSection=nullptr;
                        float Humus=0.f,SoilJoints=0.f,SoilRelief=0.f,SoilFields=0.f;
                        if (SoilStudy &&
                            SoilStudy->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("HumusMix")),Humus) &&
                            SoilStudy->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("JointMix")),SoilJoints) &&
                            SoilStudy->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("JointRelief")),SoilRelief) &&
                            SoilStudy->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("ValleyMix")),SoilFields) &&
                            SoilStudy->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VfField")),SoilSection) &&
                            SoilStudy->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("VgField")),SoilJoint) &&
                            SoilSection==SectionMap && SoilJoint==JointMap && Humus==1.f && SoilJoints==Joints &&
                            SoilRelief==Relief && SoilFields==Fields)
                            Layer=SoilStudy;
                        else UE_LOG(LogTemp,Warning,TEXT("COVE_HUMUS fallback to Fracture"));
                    }
#endif
                }
                else UE_LOG(LogTemp,Warning,TEXT("VERDANT_FRACTURE fallback to Escarpment"));
            }
            float Mix=0.f;
            if (Layer && Layer->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("ValleyMix")),Mix) && Mix>0.f)
                BankMaterial=Layer;
            else UE_LOG(LogTemp,Error,TEXT("VALLEY_GENESIS missing or disabled watershed material"));
        }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (ReliefJob)
        {
            const auto& Job=*ReliefJob;
            const Terra::Valley::Terrain::Guid OwnerId{WorldId.A,WorldId.B,WorldId.C,WorldId.D};
            const auto Packed=[](const auto& W,const FLinearColor& A,const FLinearColor& B,const FLinearColor& C)
            {
                const auto P0=A.ToFColor(false),P1=B.ToFColor(false),P2=C.ToFColor(false);
                auto MixByte=[&](uint8 X,uint8 Y,uint8 Z){return float(W.Mix(X,Y,Z)/255.);};
                return FLinearColor(MixByte(P0.R,P1.R,P2.R),MixByte(P0.G,P1.G,P2.G),
                    MixByte(P0.B,P1.B,P2.B),MixByte(P0.A,P1.A,P2.A));
            };
            if (!Draft || !Mapped || !Job.Ready || !Job.Ready->Valid() || !IsWildwood() ||
                !WorldId.IsValid() || OwnerId!=Job.Input.Base.WorldId || AuthoredRevision!=1 ||
                !HasAuthority() || GetNetMode()!=NM_Standalone || !GetWorld()->IsGameWorld() ||
                !Job.Ready->Append(Bed,BedFaces,Normals,HabitatUV.IsEmpty()?BedUV:HabitatUV,
                    Banks,GeologyUV,DepositUV,Color,Tangents,Packed))
            {
                ClearGenerated();
                return;
            }
            Draft->TrialFloor=Job.Ready;
            const auto& Cost=Job.Ready->Stats();
            UE_LOG(LogTemp,Display,TEXT("CORRIE_RELIEF version=%08x layout=%08x shape=%08x cells=%d added=%d changed=%d triangles=%d grade=%.10f scratch_bytes=%llu floor_bytes=%llu"),
                Job.Selected.Version,Job.Selected.Layout,Cost.Shape,Cost.Cells,Cost.Added,Cost.Changed,Cost.Triangles,
                Job.Selected.WalkGrade,static_cast<unsigned long long>(Cost.WorkBytes),
                static_cast<unsigned long long>(Job.Ready->Bytes()));
        }
#endif
        UE_LOG(LogTemp,Display,TEXT("VALLEY_MESH points=%d faces=%d fields=%d sampled=%d stream=%d rate=%.6f field_ms=%.3f"),
            GroundPoints.Num(),GroundFaces.Num()/3,int(Mapped),GeologyUV.Num(),ChannelPath.Num(),Outflow.Rate,
            1000.*(FPlatformTime::Seconds()-Begin));
    }
    if (GetWorld()->IsGameWorld())
    {
        const double HashStart=Probe.Now();
        FSHA1 Hash;
        Hash.Update(reinterpret_cast<const uint8*>(GroundPoints.GetData()),GroundPoints.Num()*sizeof(FVector));
        Hash.Update(reinterpret_cast<const uint8*>(GroundFaces.GetData()),GroundFaces.Num()*sizeof(int32));
        Hash.Final();
        uint8 Bytes[20];
        Hash.GetHash(Bytes);
        Surface->GeometryKey = TEXT("Genesis_") + BytesToHex(Bytes,20);
        const double RegisterStart=Probe.Now();
        {
            TRACE_CPUPROFILER_EVENT_SCOPE_CONDITIONAL(GenesisGroundRegister,Probe.Audit);
            Surface->RegisterComponent();
        }
        if (Probe.Audit)
        {
            Probe.HashMs=(RegisterStart-HashStart)*1000.;
            Probe.RegisterMs=(Probe.Now()-RegisterStart)*1000.;
            Probe.AfterRegistration=Probe.State(*GroundMesh);
        }
    }
    auto GroundBytes=[&]() -> uint64
    {
        return OwnedBytes()+Bed.GetAllocatedSize()+BedFaces.GetAllocatedSize()+
            HabitatUV.GetAllocatedSize()+BedUV.GetAllocatedSize()+Banks.GetAllocatedSize()+GeologyUV.GetAllocatedSize()+DepositUV.GetAllocatedSize();
    };
    if (Probe.Audit) Probe.AtSection=GroundBytes();
    double MeshStart = FPlatformTime::Seconds();
    {
        TRACE_CPUPROFILER_EVENT_SCOPE_CONDITIONAL(GenesisGroundSection,Probe.Audit);
        GroundMesh->CreateMeshSection_LinearColor(0,GroundPoints,GroundFaces,Normals,
            HabitatUV.IsEmpty()?(Bed.IsEmpty()?UV:BedUV):HabitatUV,
            Banks,GeologyUV,DepositUV,Color,Tangents,GetWorld()->IsGameWorld());
    }
    if (Probe.Audit)
    {
        Probe.SectionMs=(Probe.Now()-MeshStart)*1000.;
        if (GetWorld()->IsGameWorld()) Probe.AfterSection=Probe.State(*GroundMesh);
    }
    const double SoilStart=Probe.Now();
    auto* SoilMaterial=!Bed.IsEmpty() && BankMaterial ? BankMaterial.Get() : TerrainMaterial.Get();
    if (LanternComparison)
    {
        SoilMaterial=Verdant::Lantern::ComparisonFloor(SoilMaterial);
        if (!SoilMaterial) { UE_LOG(LogTemp,Error,TEXT("LANTERN_FLOOR missing exact private ground variant")); ClearGenerated(); return; }
    }
    if (SoilMaterial)
    {
        GroundMesh->SetMaterial(0,SoilMaterial);
        float DefaultWetness=0.f;
        if (GetWorld()->IsGameWorld() && GetNetMode()!=NM_DedicatedServer &&
            SoilMaterial->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("GroundWetness")),DefaultWetness))
            Soil=GroundMesh->CreateDynamicMaterialInstance(0,SoilMaterial);
        if (LanternComparison && !Verdant::Lantern::ConfigureFloor(Soil.Get()))
        { UE_LOG(LogTemp,Error,TEXT("LANTERN_FLOOR missing scanned surface or compatible parameters")); ClearGenerated(); return; }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (IsWildwood() && Soil && GetNetMode()==NM_Standalone &&
            Verdant::Wildwood::ReviewLayer(TEXT("WildwoodMassif")) &&
            !Verdant::Wildwood::ReviewLayer(TEXT("WildwoodGranofels")))
        {
            const bool bSubdued=Verdant::Wildwood::ReviewLayer(TEXT("WildwoodSubdued"));
            const bool bLamina=Verdant::Wildwood::ReviewLayer(TEXT("WildwoodLamina"));
            if (bSubdued || bLamina)
            {
                const bool bBound=bSubdued!=bLamina && Verdant::Aesthetica::Study::BedStudy(Soil,bLamina);
                UE_LOG(LogTemp,Display,TEXT("WILDWOOD_BEDS bound=%d subdued=%d lamina=%d"),
                    int32(bBound),int32(bSubdued),int32(bLamina));
            }
        }
        if (IsWildwood() && Soil && GetNetMode()==NM_Standalone &&
            Verdant::Wildwood::ReviewLayer(TEXT("WildwoodGranofels")))
        {
            const bool bApplied=Verdant::Aesthetica::Study::Granofels(Soil);
            UE_LOG(LogTemp,Display,TEXT("WILDWOOD_GRANOFELS bound=%d"),int32(bApplied));
        }
#endif
    }
    double CollisionEnd = FPlatformTime::Seconds();
    if (Probe.Audit) Probe.SoilMs=(CollisionEnd-SoilStart)*1000.;
    if (Probe.Stage)
    {
        // The section has copied its streams. The material decision above
        // still needed Bed. Leave P, UV and Triangles intact on all routes.
        Bed.Empty(); BedFaces.Empty(); BedUV.Empty(); Banks.Empty();
        HabitatUV.Empty(); GeologyUV.Empty(); DepositUV.Empty();
        Color.Empty(); Tangents.Empty(); Normals.Empty();
        WaterP.Reserve(Count); Depth.Reserve(Count);
        for (int32 k=0;k<Count;++k)
            AddOffshore(k%Width,k/Width,P[k],-SignedUV[k].X);
    }
    if (ShoreDetailDepth>0.f)
    {
        TArray<int32> Cache, Detailed;
        Cache.Init(-1,3*Count);
        bool Refine=Outflow.Rate>0. && GetNetMode()!=NM_DedicatedServer;
#if WITH_EDITOR
        if (FParse::Param(FCommandLine::Get(),TEXT("CoarseOutlet"))) Refine=false;
#endif
        Detailed.Reserve(Triangles.Num()+Triangles.Num()/4+(Refine ? 20000 : 0));
        auto Insert=[&](int32 A,int32 B,double D)
        {
            // Interpolate collision depth before encoding to vertex colours.
            UV.Add((UV[A]+UV[B])*.5);
            SignedUV.Emplace(D,0.);
            Depth.Emplace(float(FMath::Clamp(D/8.,0.,1.)),float(.4+.6*Coast::Ramp(0.,9.,D)),1.f,1.f);
            return WaterP.Add((WaterP[A]+WaterP[B])*.5);
        };
        auto Emit=[&](int32 A,int32 B,int32 C){ Detailed.Append({A,B,C}); };
        const FVector Mouth=GetActorTransform().InverseTransformPosition(FVector(Outflow.X,Outflow.Y,0.)*100.);
        const FVector Axis=GetActorTransform().InverseTransformVectorNoScale(FVector(Outflow.U,Outflow.V,0.));
        const Coast::OutletGrid Grid{Mouth.X*.01,Mouth.Y*.01,Axis.X,Axis.Y,Step};
        TMap<uint64,int32> OutletEdges;
        if (Refine) OutletEdges.Reserve(2600);
        auto Mid=[&](int32 A,int32 B,int32 Level) -> int32
        {
            const FVector Site=(WaterP[A]+WaterP[B])*.005;
            const double D=.5*(SignedUV[A].X+SignedUV[B].X);
            if (!Grid.Split(Site.X,Site.Y,D,Level)) return INDEX_NONE;
            const uint64 Key=(uint64(FMath::Min(A,B))<<32)|uint32(FMath::Max(A,B));
            if (const int32* Found=OutletEdges.Find(Key)) return *Found;
            const int32 Id=Insert(A,B,D);
            OutletEdges.Add(Key,Id);
            return Id;
        };
        Coast::ShoreGrid<Width>(Triangles.GetData(),Triangles.Num(),ShoreDetailDepth,Cache.GetData(),
            [&](int32 I){ return -P[I].Z*.01; },Insert,
            [&](int32 A,int32 B,int32 C)
            {
                if (Refine && Grid.Near(WaterP[A].X*.01,WaterP[A].Y*.01)) Grid.Refine(A,B,C,Mid,Emit);
                else Emit(A,B,C);
            });
        if (Probe.Audit || FParse::Param(FCommandLine::Get(),TEXT("CreekReview")))
            UE_LOG(LogTemp,Display,TEXT("GENESIS_OUTLET_GRID added=%d cache_bytes=%llu"),
                OutletEdges.Num(),static_cast<unsigned long long>(OutletEdges.GetAllocatedSize()));
        Triangles=MoveTemp(Detailed);
    }
    // UV1.x retains the original depth that drives the swash. Its spare
    // component records the uncovered river level under the sea mesh.
    // Do this once on the final lattice, including all inserted vertices.
    if (Outflow.Rate>0. && CreekPitch>0. && GetNetMode()!=NM_DedicatedServer)
    {
        int32 Contacts=0;
        for (int32 I=0; I<WaterP.Num(); ++I)
        {
            const double D=SignedUV[I].X;
            if (D<-.69 || D>.65 || !CreekBounds.IsInside(FVector2D(WaterP[I]))) continue;
            const auto F=Coast::RillFace(WaterP[I].X/CreekPitch,WaterP[I].Y/CreekPitch);
            const auto* A=CreekNodes.Find(FIntPoint(F.X,F.Y));
            const auto* B=CreekNodes.Find(FIntPoint(F.X+F.Step,F.Y));
            const auto* C=CreekNodes.Find(FIntPoint(F.X,F.Y+F.Step));
            if (!A || !B || !C) continue;
            const double Cm=F.At(A->X,B->X,C->X);
            if (Cm<=0.) continue;
            const double Z=F.At(A->W,B->W,C->W)*.01;
            // A low tide isolates the feeder term. Recede a little at
            // the fringes where the runoff rise falls below three cm.
            const double Feed=Z+Coast::TidalShift(D,Z,0.,-2.);
            SignedUV[I].Y=2.+Feed-.11*(1.-Coast::Ramp(0.,11.,Cm));
            ++Contacts;
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("CreekReview")))
            UE_LOG(LogTemp,Display,TEXT("GENESIS_FOAM_JOIN vertices=%d"),Contacts);
    }
    Normals.Init(FVector::UpVector,WaterP.Num());
    if (Probe.Audit) Probe.AtOcean=GroundBytes();
    OceanMesh->CreateMeshSection_LinearColor(0,WaterP,Triangles,Normals,UV,SignedUV,{},{},Depth,{},false);
    UE_LOG(LogTemp,Display,TEXT("GENESIS_SEA vertices=%d triangles=%d depth_m=%.2f build_ms=%.2f"),
        WaterP.Num(),Triangles.Num()/3,ShoreDetailDepth,(FPlatformTime::Seconds()-CollisionEnd)*1000.);
    if (Probe.Stage)
    {
        WaterP.Empty(); Triangles.Empty(); Normals.Empty();
        UV.Empty(); SignedUV.Empty(); Depth.Empty();
    }
    if (OceanMaterial)
    {
        float Gain=0.f;
        OceanMaterial->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("SwashReach")),SwashReach);
        SwashReach=FMath::Clamp(SwashReach,0.f,1.f);
        HasSwell=OceanMaterial->GetScalarParameterValue(FHashedMaterialParameterInfo(FName(TEXT("SwellGain"))),Gain);
        HasRainRipples=OceanMaterial->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("RainIntensity")),Gain);
        HasSpectrum=OceanMaterial->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("CrossChopRelief")),Gain);
        FLinearColor Ring;
        HasRings=OceanMaterial->GetVectorParameterValue(FHashedMaterialParameterInfo(FName(TEXT("WakeA"))),Ring);
        if (GetWorld()->IsGameWorld() || HasSwell)
        {
            Water = OceanMesh->CreateDynamicMaterialInstance(0,OceanMaterial);
            if (Water && Outflow.Rate>0.)
            {
                Water->SetVectorParameterValue(TEXT("RiverMouth"),FLinearColor(Outflow.X,Outflow.Y,0.f));
                Water->SetVectorParameterValue(TEXT("RiverJet"),FLinearColor(Outflow.U,Outflow.V,Outflow.Rate));
            }
            float Specular=0.f;
            if (Water && OceanMaterial->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("WaterSpecular")),Specular))
                BaseWaterSpecular=Specular;
            if (Water) WindSurfaces.Add(Water);
        }
        else OceanMesh->SetMaterial(0,OceanMaterial);
    }
    if (Probe.Audit) Probe.AtPopulate=GroundBytes();
    LanternVisualFailed=false;
    Populate(P);
    if (LanternVisualFailed) { ClearGenerated(); return; }
    if (IsWildwood())
    {
        const bool Resident=ForestLoad && ForestLoad->HasLoadCompleted();
        if (!PlantWildwood()) { ClearGenerated(); return; }
        UE_LOG(LogTemp,Display,TEXT("WILDWOOD_RESIDENCY prefetched=%d"),int(Resident));
    }
    if (SurfaceTest && WetStone && WetShingle && Soil && WetStone->Parent==WetShingle->Parent)
    {
        UE_LOG(LogTemp,Display,TEXT("VERDANT_SURFACES rock=%s soil=%s"),
            *GetNameSafe(WetStone->Parent.Get()),*GetNameSafe(Soil->Parent.Get()));
    }
    if (Recipe.Version>=2 && Grass && GrassCover>0.f && GetNetMode()!=NM_DedicatedServer)
    {
        UMaterialInterface* Mat=GrassOverride ? GrassOverride.Get() : Grass->GetMaterial(0);
        if (Mat && GetWorld()->IsGameWorld())
        {
            MeadowWind=UMaterialInstanceDynamic::Create(Mat,this);
            WindSurfaces.Add(MeadowWind);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (GetNetMode()==NM_Standalone && IsWildwood() && MeadowWind &&
                (Verdant::Wildwood::ReviewLayer(TEXT("WildwoodDuneBent")) ||
                 Verdant::Wildwood::ReviewLayer(TEXT("WildwoodSunBent")) ||
                 Verdant::Wildwood::ReviewLayer(TEXT("WildwoodTillerBent"))))
                SelectMeadowStudy();
#endif
        }
        else if (!GetWorld()->IsGameWorld())
            if (const auto* Grid=GroundMesh->GetProcMeshSection(0))
                UpdateMeadow(*Grid,FVector::ZeroVector,FVector::ForwardVector,true);
    }
    if (SprayMaterial && Water && GetWorld()->IsGameWorld() && GetNetMode()!=NM_DedicatedServer)
    {
        auto* Spray=NewObject<USpindrift>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Generated.Add(Spray);
        Spray->SetupAttachment(Land);
        Spray->SetMaterial(0,SprayMaterial);
        Spray->RegisterComponent();
        ShoreSpray=Spray;
    }
    for (UMaterialInstanceDynamic* Material : WindSurfaces)
    {
        float Value = 0.f;
        LegacyGust.Add(Material->GetScalarParameterValue(FHashedMaterialParameterInfo(FName(TEXT("GustStrength"))),Value));
    }
    const AGameStateBase* Clock=GetWorld()->GetGameState();
    const double Now=GetWorld()->GetTimeSeconds();
    ApplyWeather(Clock ? Clock->GetServerWorldTimeSeconds() : Now,Now,0.f);
    Ready = true;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (ReliefJob)
    {
        // Validate cooked triangles, CPU floor and the habitat lookup together,
        // before this initial Build returns to the player or vegetation jobs.
        const auto& Floor=*ReliefJob->Ready;
        const FTransform LocalFrame=GetActorTransform();
        const FProcMeshSection* Section=Surface->GetProcMeshSection(0);
        FCollisionQueryParams Params(SCENE_QUERY_STAT(CorrieSurface),true);
        const double T0=FPlatformTime::Seconds();
        int32 Samples=0,Refined=0;
        double MaxError=0.;
        auto TestSite=[&](double X,double Y)
        {
            const auto Hit=Floor.SampleCm(X*100.,Y*100.);
            const auto Site=ValleyWorld->At(X,Y);
            if (!Hit || !Site || Hit->HeightCm<=120.) return false;
            const FVector Point=LocalFrame.TransformPosition(FVector(X*100.,Y*100.,Hit->HeightCm));
            const FVector Up=LocalFrame.TransformVector(FVector(0.,0.,150.));
            double Z=0.;
            FHitResult Trace;
            if (!FloorAt(Point,Z) || !Surface->LineTraceComponent(Trace,Point+Up,Point-Up,Params)) return false;
            const double MeshZ=LocalFrame.InverseTransformPosition(Trace.ImpactPoint).Z;
            const double Error=FMath::Max3(FMath::Abs(MeshZ-Hit->HeightCm),FMath::Abs(Z-Hit->HeightCm),
                                           FMath::Abs(100.*Site->ElevationM-Hit->HeightCm));
            MaxError=FMath::Max(Error,MaxError);
            ++Samples;
            Refined+=int(Hit->Refined);
            return FMath::IsFinite(Error) && Error<=.1;
        };
        auto Leg=[&](double X,double Y,double DX=0.,double DY=0.)
        {
            const int32 Steps=FMath::CeilToInt(std::hypot(DX,DY)*5.);
            for (int32 K=0;K<=Steps;++K)
            {
                const double T=Steps ? double(K)/Steps : 0.;
                if (!TestSite(X+DX*T,Y+DY*T)) return false;
            }
            return true;
        };
        const bool Headwall=ReliefJob->Selected.Version==Terra::Valley::Terrain::HeadwallRevision;
        const bool Arete=ReliefJob->Selected.Version==Terra::Valley::Terrain::AreteRevision;
        const bool Tors=Arete || ReliefJob->Selected.Version==Terra::Valley::Terrain::TorRevision;
        const int32 VertexCount=Arete ? 206494 : Tors ? 184348 : Headwall ? 141520 : 137762;
        const int32 IndexCount=Arete ? 1231602 : Tors ? 1098528 : Headwall ? 843564 : 821544;
        bool Verified=Section && Section->bEnableCollision && Surface->IsQueryCollisionEnabled() &&
            Section->ProcVertexBuffer.Num()==VertexCount && Section->ProcIndexBuffer.Num()==IndexCount && Leg(0.,0.);
        if (Verified && FParse::Param(FCommandLine::Get(),TEXT("CheckCatchment")))
        {
            // Recover barycentric coordinates from the published XY stream,
            // independently of the material weights used during construction.
            const auto& Buffer=Section->ProcVertexBuffer;
            const int32 First=Tors ? 127987 : 131612;
            int32 Checked=0;
            for (int32 I=First;Verified && I<VertexCount;++I)
            {
                const auto& V=Buffer[I];
                const FVector2D XY(V.Position.X,V.Position.Y);
                const int32 X=FMath::FloorToInt(XY.X/400.)+128,Y=FMath::FloorToInt(XY.Y/400.)+128;
                if (X<0 || Y<0 || X>=256 || Y>=256) { Verified=false; break; }
                const int32 K=Y*257+X;
                const auto& B=Buffer[K+1];
                const auto& C=Buffer[K+257];
                const auto& A=Buffer[XY.X+XY.Y>B.Position.X+B.Position.Y ? K+258 : K];
                const FVector2D AB(B.Position.X-A.Position.X,B.Position.Y-A.Position.Y);
                const FVector2D AC(C.Position.X-A.Position.X,C.Position.Y-A.Position.Y);
                const FVector2D AP(XY.X-A.Position.X,XY.Y-A.Position.Y);
                const double Det=FVector2D::CrossProduct(AB,AC);
                if (FMath::Abs(Det)!=160000.) { Verified=false; break; }
                const double U=FVector2D::CrossProduct(AP,AC)/Det;
                const double T=FVector2D::CrossProduct(AB,AP)/Det;
                auto MatchesUV=[&](FVector2D FProcMeshVertex::*Channel)
                {
                    const auto Value=V.*Channel;
                    const auto Expected=(A.*Channel)*(1.-U-T)+(B.*Channel)*U+(C.*Channel)*T;
                    return !Value.ContainsNaN() && Value.Equals(Expected,1.e-7);
                };
                Verified=U>=0. && T>=0. && U+T<=1. && MatchesUV(&FProcMeshVertex::UV0) &&
                    MatchesUV(&FProcMeshVertex::UV1) && MatchesUV(&FProcMeshVertex::UV2) && MatchesUV(&FProcMeshVertex::UV3);
                Checked+=int32(Verified);
            }
            UE_LOG(LogTemp,Display,TEXT("CORRIE_FIELDS checked=%d expected=%d channels=4"),Checked,VertexCount-First);
        }
        for (int32 K=0;Verified && K<8;++K) Verified=Leg(-2.5*(K/3),2.5*((K+1)%3-1));
        Verified=Verified && Leg(0.,0.,47.718,0.) && Leg(47.718,0.,0.,3.463) &&
            Leg(47.718,3.463,8.84,0.) && Samples==314 && Refined==(Tors ? 0 : 309);
        const int32 RouteSamples=Samples,RouteRefined=Refined;
        // Displaced sites across all patches, including the isolated summit.
        for (int32 I=Tors ? 127987 : 131612;Verified && I<VertexCount;I+=43)
        {
            const auto Pnt=Section->ProcVertexBuffer[I].Position;
            Verified=TestSite(.01*Pnt.X,.01*Pnt.Y);
        }
        UE_LOG(LogTemp,Display,TEXT("CORRIE_CONTACT verified=%d walk=%d fine=%d remote=%d peak_cm=%.6f check_ms=%.3f"),
            int(Verified),RouteSamples,RouteRefined,Samples-RouteSamples,MaxError,1000.*(FPlatformTime::Seconds()-T0));
        if (!Verified)
        {
            Ready=false;
            ClearGenerated();
            return;
        }
    }
#endif
    if (IsWildwood() && Soil && Soil->Parent &&
        Verdant::Aesthetica::Study::LitterParent(Soil->Parent->GetPathName(),LanternComparison))
    {
        LitterFrames=0;
        LitterTotalMs=LitterPeakMs=0.;
        LitterGround=MakeShared<Verdant::Aesthetica::Litter::FBinding>();
        BuildingLitter=LitterGround->Start(*this,Soil.Get())==Verdant::Aesthetica::Litter::EStage::Rows;
        const auto* Frozen=ReadyCanopy();
        UE_LOG(LogTemp,Display,TEXT("WILDWOOD_LITTER building=%d digest=%08x snapshot=%016llx"),
            int(BuildingLitter),Digest,Frozen ? uint64(Frozen->Snapshot()) : uint64(0));
    }
#if UE_BUILD_DEVELOPMENT
    if (Valley || FParse::Param(FCommandLine::Get(),TEXT("GenesisSurvey")))
    {
        const auto* SourceWorld=ReadyValley();
        UE_LOG(LogTemp,Display,TEXT("VALLEY_READY recipe=%d available=%d producer=%08x digest=%08x"),
            Recipe.Version,int(SourceWorld!=nullptr),SourceWorld ? SourceWorld->Producer : 0u,Digest);
        ensureAlwaysMsgf(Valley==(SourceWorld!=nullptr),TEXT("Valley lifetime mismatch"));
    }
#endif
    UE_LOG(LogTemp,Display,TEXT("GENESIS_ISLAND digest=%08x vertices=%d sample_ms=%.2f collision_ms=%.2f total_ms=%.2f"),
        Digest,Count,(MeshStart-Start)*1000.,(CollisionEnd-MeshStart)*1000.,(FPlatformTime::Seconds()-Start)*1000.);
    if (ReuseShore)
        UE_LOG(LogTemp,Display,TEXT("GENESIS_REUSE_SHORE version=%d vertices=%d"),Recipe.Version,Count);
    if (Probe.Audit || Probe.Verify)
        Probe.Report(*GroundMesh,*OceanMesh,GetWorld()->IsGameWorld());
}

void AIsland::Populate(const TArray<FVector>& Points)
{
    const Coast::Field Field = FieldFor(Recipe);
    const double Step = Field.Radius/128.;
    // Keep trunks and low branches out of the channel on every role.
    // Confer no dependence on local camera, rain or grass settings.
    FBox2D BankBounds(ForceInit);
    for (const FVector& Point : ChannelPath) BankBounds+=FVector2D(Point);
    auto OnBank=[&](double X,double Y,double Scale)
    {
        const FVector2D Trunk(X*100.,Y*100.);
        const double RadiusCm=196.+128.*Scale;
        // Every projected point lies in this box, including segment ends.
        if (!BankBounds.ExpandBy(RadiusCm+1.).IsInside(Trunk)) return false;
        const double Reach=FMath::Square(RadiusCm);
        for (int32 I=1;I<ChannelPath.Num();++I)
        {
            const FVector2D A(ChannelPath[I-1]);
            const FVector2D D=FVector2D(ChannelPath[I])-A;
            const double Along=FMath::Clamp(((Trunk-A)|D)/FMath::Max(.001,D.SizeSquared()),0.,1.);
            if ((Trunk-A-D*Along).SizeSquared()<Reach) return true;
        }
        return false;
    };
    auto Scatter = [&](UStaticMesh* Mesh, int32 Layer, double Cell, int32 Cull, bool Moves)
    {
        if (!Mesh) return;
        const double PlaceStart=FPlatformTime::Seconds();
        TArray<FTransform> Instances;
        const bool CheckStones=Layer==2 && Verdant::CheckStoneSupport(Recipe.Version,Mesh);
        const auto OriginalHeight=[&](int K){return Points[K].Z;};
        const int32 Cells = Layer==3 && GrassCover<=0.f ? 0 : FMath::Min(360, FMath::FloorToInt(Field.Radius/Cell));
        for (int32 j=-Cells;j<Cells;++j)
        for (int32 i=-Cells;i<Cells;++i)
        {
            if (Layer==2)
            {
                Coast::StoneSite Site;
                if (!Coast::BoulderAt(Field,i,j,Coast::HasCoves(Recipe.SurfaceVersion()),OriginalHeight,Site)) continue;
                if (CheckStones && !Terra::Valley::BoulderSupported(Recipe.Version,Site,OriginalHeight)) continue;
                FVector Pos(Site.X*100.,Site.Y*100.,Site.GroundCm);
                if (!ChannelPath.IsEmpty()) BedAt(FVector(Pos.X,Pos.Y,0.),Pos.Z);
                Pos.Z-=15.*Site.Scale;
                Instances.Emplace(FRotator(0.,Site.Yaw,Site.Roll),Pos,FVector(Site.Scale,Site.ScaleY,Site.ScaleZ));
                continue;
            }
            auto Rand = [&](int32 Salt){ return Coast::Unit(Field.Seed,i,j,Layer*16+Salt); };
            const double Roll=Rand(2);
            if (Layer==3 && Roll>GrassCover*(.055+.44)) continue;
            const double X = (i+.12+Rand(0)*.76)*Cell;
            const double Y = (j+.12+Rand(1)*.76)*Cell;
            const double D2 = X*X+Y*Y;
            if (D2 > .90*Field.Radius*Field.Radius) continue;
            const bool IsTree = Layer==1;
            if (IsTree && (D2 < 36. || (X>0. && FMath::Abs(Y)<3.))) continue;
            const double U=X/Step+128., V=Y/Step+128.;
            const int32 Col=int32(U), Row=int32(V), K=Row*257+Col;
            // Interpolate the actual collision triangle, including the diagonal.
            const double A=U-Col, B=V-Row;
            double Z = A+B<=1.
                ? Points[K].Z*(1.-A-B)+Points[K+1].Z*A+Points[K+257].Z*B
                : Points[K+258].Z*(A+B-1.)+Points[K+1].Z*(1.-B)+Points[K+257].Z*(1.-A);
            if (Z<(IsTree ? 420. : 210.)) continue;
            const double Corner=Points[Layer==3 && FollowGrassSlope && A+B>1. ? K+258 : K].Z;
            const double Slope = FMath::Max(FMath::Abs(Points[K+1].Z-Corner),
                                            FMath::Abs(Points[K+257].Z-Corner))/(100.*Step);
            double Odds;
            double Stature=1.;
            if (Recipe.Version>=2 && IsTree)
            {
                const auto Patch=Coast::HabitatAt(Field,X,Y,Z*.01,Slope);
                Odds=TreeCover*(.014+.16*(1.-Patch.Meadow)+1.26*Patch.Woods);
                Stature=.87+.31*Patch.Woods;
                if (Rand(9)<.16) Stature*=.56;
            }
            else
            {
                const double Moisture = Field.Noise(X,Y,52.,12)*.5+.5;
                const double Thicket = Coast::Ramp(.23,.7,Moisture+.24*Field.Noise(X,Y,19.,14));
                Odds = IsTree ? TreeCover*(.13+.87*Thicket) : GrassCover*(.055+.44*Thicket);
            }
            if (Roll>Odds || Slope>.58) continue;
            const double Scale = IsTree ? Stature*(.64+.78*Rand(3)) : .48+.9*Rand(3);
            if (IsTree && !ChannelPath.IsEmpty() && OnBank(X,Y,Scale)) continue;
            FRotator Rot(0.,Rand(4)*360.,(Rand(5)-.5)*6.);
            if (Layer==3 && FollowGrassSlope)
            {
                // Match the actual supporting triangle, including its far half.
                const FVector Across=A+B<=1. ? Points[K+1]-Points[K] : Points[K+258]-Points[K+257];
                const FVector Along=A+B<=1. ? Points[K+257]-Points[K] : Points[K+258]-Points[K+1];
                Rot=FRotationMatrix::MakeFromZX(Across ^ Along,Rot.Vector()).Rotator();
            }
            Instances.Emplace(Rot,FVector(X*100.,Y*100.,Z-2.*Scale),
                FVector(Scale,Scale*(.83+.34*Rand(6)),Scale*(.78+.44*Rand(7))));
            if (Layer==3 && !FitGrass(Instances.Last())) Instances.Pop(EAllowShrinking::No);
        }
        if (Layer==2 && Grass && GrassCover>0.f && (Recipe.Version==1 || GetNetMode()!=NM_DedicatedServer))
            IndexStones(Instances);
        const double RegisterStart=FPlatformTime::Seconds();
        auto* Batch = NewObject<UHierarchicalInstancedStaticMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
        Generated.Add(Batch);
        Batch->SetupAttachment(Land);
        Batch->SetStaticMesh(Mesh);
        if (Layer==1 && SpruceOverride) Batch->SetMaterial(0,SpruceOverride);
        // Preserve the close branch silhouette. Reduce the reach of the
        // 21k and 6k triangle levels in the denser version 2 stands.
        if (Layer==1 && Recipe.Version>=2 &&
            (Mesh->GetFName()==FName(TEXT("SM_Fir")) || Mesh->GetFName()==FName(TEXT("SM_FirRange")) ||
             Mesh->GetFName()==FName(TEXT("SM_FirNanite"))) &&
            !FParse::Param(FCommandLine::Get(),TEXT("NativeFirLOD")))
            Batch->SetLODDistanceScale(.72f);
        if (Layer==2 && BoulderOverride) Batch->SetMaterial(0,BoulderOverride);
        if (Layer==3 && GrassOverride) Batch->SetMaterial(0,GrassOverride);
        const bool Blocks = Layer!=3 && GetWorld()->IsGameWorld() && Mesh->GetBodySetup()
            && Mesh->GetBodySetup()->AggGeom.GetElementCount()>0;
        if (Blocks) Batch->SetCollisionProfileName(TEXT("BlockAll"));
        Batch->SetCollisionEnabled(Blocks ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
        Batch->SetCanEverAffectNavigation(false);
        Batch->SetCastShadow(Layer!=3);
        if (Moves)
        {
            // Stable per-plant stiffness and timing across visits and peers.
            Batch->InstancingRandomSeed=int32((Coast::Scramble(Field.Seed^uint32(Layer))&0x7ffffffeu)+1u);
            Batch->SetEvaluateWorldPositionOffset(true);
            Batch->SetWorldPositionOffsetDisableDistance(Layer==1 ? FMath::RoundToInt(
                100.f*FMath::Clamp(CanopyMotionDistance,0.f,350.f)) : 0);
            Batch->SetBoundsScale(Layer==1 ? 1.55f : 1.6f);
        }
        Batch->SetCullDistances(Cull*8/10,Cull);
        Batch->RegisterComponent();
        Batch->AddInstances(Instances,false,false,false);
        if (Layer==2) Verdant::Lantern::Record(TEXT("canonical_form0"),Mesh->GetPathName(),Instances);
        if (Layer==2 && LanternComparison && !ReplaceLanternBatch(*Batch))
        {
            LanternVisualFailed=true;
            UE_LOG(LogTemp,Error,TEXT("LANTERN_GAP rock replacement failed count=%d"),Instances.Num());
        }
        if (Layer==2 && BoulderOverride && GetWorld()->IsGameWorld())
        {
            float Value=0.f;
            if (BoulderOverride->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("GroundWetness")),Value))
                WetStone=Batch->CreateDynamicMaterialInstance(0);
        }
        const double Registered=FPlatformTime::Seconds();
        if (Blocks && !Instances.IsEmpty() && FParse::Param(FCommandLine::Get(),TEXT("GroveTest")))
        {
            const FTransform WorldInstance=Instances[0]*GetActorTransform();
            const FVector Center=WorldInstance.TransformPosition(FVector(0,0,Layer==1?100.:25.));
            const FVector Across=WorldInstance.TransformVector(FVector(180.,0,0));
            FHitResult Hit;
            const bool HitShape=Batch->LineTraceComponent(Hit,Center-Across,Center+Across,FCollisionQueryParams::DefaultQueryParam);
            UE_LOG(LogTemp,Display,TEXT("GENESIS_OBSTACLE %s hit=%d item=%d"),*Mesh->GetName(),HitShape,Hit.Item);
        }
        if (Moves && GetWorld()->IsGameWorld())
            if (auto* Mid=Batch->CreateDynamicMaterialInstance(0))
            {
                WindSurfaces.Add(Mid);
                UE_LOG(LogTemp,Display,TEXT("GENESIS_FLEX layer=%d material=%s wpo=%d"),Layer,*Mid->Parent->GetName(),Batch->bEvaluateWorldPositionOffset);
            }
        UE_LOG(LogTemp,Display,TEXT("GENESIS_GROVE %s count=%d placement_ms=%.2f register_ms=%.2f"),
            *Mesh->GetName(),Instances.Num(),1000.*(RegisterStart-PlaceStart),1000.*(Registered-RegisterStart));
    };
    if (!IsWildwood()) Scatter(Spruce,1,Recipe.Version>=2 ? 3.65 : 8.,35000,true);
    Scatter(Boulder,2,5.5,20000,false);
    if (Recipe.Version==1) Scatter(Grass,3,FMath::Max(1.8,Field.Radius/300.),5800,true);
}

#if WITH_EDITOR
bool AIsland::AddMissingGroveCollision()
{
    if (GetWorld()->IsGameWorld() || !Spruce || !Boulder) return false;
    for (UStaticMesh* Asset : {Spruce.Get(),Boulder.Get()})
    {
        if (!Asset->GetPathName().StartsWith(TEXT("/Game/UnwrittenLands/Environment/SM_"))) return false;
        if (Asset->GetBodySetup() && Asset->GetBodySetup()->AggGeom.GetElementCount()) continue;
        Asset->Modify();
        Asset->CreateBodySetup();
        UBodySetup* Body=Asset->GetBodySetup();
        if (!Body) return false;
        Body->Modify();
        if (Asset==Spruce)
        {
            FKSphylElem Trunk;
            Trunk.Center=FVector(4.,-2.,199.);
            Trunk.Radius=16.f;
            Trunk.Length=435.f;
            Body->AggGeom.SphylElems.Add(Trunk);
        }
        else
        {
            FKSphereElem Rock;
            Rock.Center=FVector(0.,0.,9.);
            Rock.Radius=79.f;
            Body->AggGeom.SphereElems.Add(Rock);
        }
        Body->CollisionTraceFlag=CTF_UseSimpleAsComplex;
        Body->InvalidatePhysicsData();
        Asset->PostEditChange();
        Asset->MarkPackageDirty();
    }
    return true;
}
#endif

bool AIsland::Landing(FVector& Location, int32 Offset) const
{
    if (!Ready) return false;
    if(StudioWorld)return StudioLanding(Location,Offset);
    const FVector Center=GetActorLocation()+FVector(-250.*(Offset/3),250.*((Offset+1)%3-1),0.);
    FHitResult Hit;
    if (!GetWorld()->LineTraceSingleByChannel(Hit,Center+FVector(0,0,2000),Center,ECC_Visibility)
        || Hit.GetComponent()!=Surface || Hit.ImpactNormal.Z < .85 || Hit.ImpactPoint.Z < Center.Z+100.) return false;
    Location=Hit.ImpactPoint+FVector(0,0,112);
    return !GetWorld()->OverlapBlockingTestByChannel(Location,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(44.f,100.f));
}

void AIsland::AdvanceWoodland(UWorld* World,ELevelTick TickMode,float DeltaSeconds)
{
    if (World!=GetWorld() || TickMode==LEVELTICK_PauseTick || !(DeltaSeconds>0.f) || World->IsPaused()) return;
    if (FirstValley) { AdvanceFirstValley(DeltaSeconds); return; }
    if(StudioWorld){AdvanceStudio(DeltaSeconds);return;}
    if (Ready && Recipe.ForestVersion==2 && IsWildwood())
    {
        const AGameStateBase* Clock=World->GetGameState();
        if (!Clock && GetNetMode()==NM_Client) return;
        const double Time=Clock ? Clock->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
        int32 VisibleBudget=WoodlandDriftBudget;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        static const bool CompareDrift=Verdant::Wildwood::ReviewLayer(TEXT("WoodlandSample")) &&
            Verdant::Wildwood::ReviewLayer(TEXT("VerdantRoam")) &&
            (Verdant::Wildwood::ReviewLayer(TEXT("ZephyrAudit")) || Verdant::Wildwood::ReviewLayer(TEXT("ZephyrMeasure")));
        if (CompareDrift && GetNetMode()==NM_Standalone)
        {
            static const bool Disable=Verdant::Wildwood::ReviewLayer(TEXT("ZephyrOff"));
            if (Disable) VisibleBudget=0;
            static bool Logged=false;
            if (!Logged)
            {
                const auto* Material=WoodlandDriftMaterial.Get();
                UE_LOG(LogTemp,Display,TEXT("ZEPHYR_CONTROL budget=%d disabled=%d material=%s blend=%d"),
                    VisibleBudget,int(Disable),*GetNameSafe(Material),Material ? int(Material->GetBlendMode()) : -1);
                Logged=true;
            }
        }
#endif
        const auto DriftStats=Verdant::Zephyr::Update(ZephyrLocal,*this,Time,DeltaSeconds,
            WoodlandDriftMaterial.Get(),VisibleBudget,WoodlandSeats);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (DriftStats.LeafParent && StreamWater && GetNetMode()==NM_Standalone &&
            StreamWater->GetBaseMaterial() &&
            StreamWater->GetBaseMaterial()->GetPathName()==TEXT("/Game/UnwrittenLands/Verdant/Water/M_LeafRing.M_LeafRing"))
        {
            // The shader expires one pulse on the existing river clock.
            // Retain an unfinished one even if a second leaf lands nearby.
            const FName Arrival(TEXT("LeafArrival"));
            FLinearColor Last;
            if (StreamWater->GetVectorParameterValue(FHashedMaterialParameterInfo(Arrival),Last) &&
                Time-double(Last.B)>=.25)
            {
                const auto& Point=DriftStats.LeafXY;
                const auto& Velocity=DriftStats.LeafVelocity;
                const FName CarryName(TEXT("LeafCarry"));
                // Matched offscreen control. Keep the material, event, clock
                // and velocity identical and suppress only the normal pulse.
                static const bool Still=Verdant::Wildwood::ReviewLayer(TEXT("ZephyrLeafStill"));
                const FLinearColor CarryValue(float(Velocity.X),float(Velocity.Y),
                    Still ? 0.f : float(DriftStats.LeafLength),0.f);
                const FLinearColor LandingValue(float(Point.X),float(Point.Y),float(Time),0.f);
                StreamWater->SetVectorParameterValue(CarryName,CarryValue);
                StreamWater->SetVectorParameterValue(Arrival,LandingValue);
                FLinearColor CarryRead=FLinearColor::Transparent,LandingRead=FLinearColor::Transparent;
                const bool Applied=StreamWater->GetVectorParameterValue(FHashedMaterialParameterInfo(Arrival),LandingRead) &&
                    StreamWater->GetVectorParameterValue(FHashedMaterialParameterInfo(CarryName),CarryRead) &&
                    CarryRead==CarryValue && LandingRead==LandingValue;
                UE_LOG(LogTemp,Display,TEXT("ZEPHYR_LEAF_RING tick=%llu parent=%llu slot=%u world_m=%.5f,%.5f velocity=%.5f,%.5f length=%.6f applied=%d amplitude=%d"),
                    GFrameCounter,DriftStats.LeafParent,DriftStats.LeafSlot,Point.X,Point.Y,Velocity.X,Velocity.Y,
                    DriftStats.LeafLength,int(Applied),int(CarryRead.B>0.f));
            }
        }
        if (CompareDrift && MeasuringAir)
        {
            ++AirTicks;
            if (DriftStats.Visible>0 && DriftStats.SubmittedTriangles>0) ++AirDrawTicks;
            AirTriangles+=DriftStats.SubmittedTriangles;
        }
#endif
        static const bool AuditDrift=FParse::Param(FCommandLine::Get(),TEXT("ZephyrAudit"));
        if (AuditDrift)
        {
            static bool LoggedCadence=false;
            if (!LoggedCadence)
            {
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_DRIFT cadence=frame"));
                LoggedCadence=true;
            }
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_DRIFT parents=%d emitted=%d contacts=%d alive=%d resting=%d floating=%d visible=%d triangles=%d ms=%.4f air=%x water=%x rest=%x"),
                DriftStats.ParentReads,DriftStats.Emitted,DriftStats.Contacts,DriftStats.Alive,
                DriftStats.Resting,DriftStats.Floating,DriftStats.Visible,DriftStats.SubmittedTriangles,DriftStats.CpuMs,
                DriftStats.AirKinds,DriftStats.WaterKinds,DriftStats.RestKinds);
        }
    }
    else if (ZephyrLocal) Verdant::Zephyr::Release(ZephyrLocal);
}

void AIsland::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const AGameStateBase* State = GetWorld()->GetGameState();
    const double Now = GetWorld()->GetTimeSeconds();
    const double Time = WildwoodStudio::Preview02ClimateTime(GetWorld(),HasAuthority(),State ? State->GetServerWorldTimeSeconds() : Now);
    if (HasFace()) ApplyFace(Time);
    else UpdateSun(Time);
    UpdateClouds(Time,Now);
    ApplyWeather(Time,Now,DeltaSeconds);
    if (BuildingLitter && LitterGround)
    {
        using Verdant::Aesthetica::Litter::EStage;
        const double BeginLitter=FPlatformTime::Seconds();
        const EStage LitterStep=LitterGround->Advance(*this,Soil.Get());
        const double LitterMs=1000.*(FPlatformTime::Seconds()-BeginLitter);
        ++LitterFrames;
        LitterPeakMs=FMath::Max(LitterPeakMs,LitterMs);
        LitterTotalMs+=LitterMs;
        if (LitterStep==EStage::Pending && LitterMs>.25)
            UE_LOG(LogTemp,Display,TEXT("WILDWOOD_LITTER pending_ms=%.4f"),LitterMs);
        if (LitterStep==EStage::Bound || LitterStep==EStage::Fallback)
        {
            BuildingLitter=false;
            UE_LOG(LogTemp,Display,TEXT("WILDWOOD_LITTER bound=%d frames=%d total_ms=%.4f peak_ms=%.4f"),
                int(LitterStep==EStage::Bound),LitterFrames,LitterTotalMs,LitterPeakMs);
            if (LanternComparison)
            {
                const auto* Frozen=ReadyCanopy();
                const auto* Canopy=Soil ? Cast<UTexture2D>(Soil->K2_GetTextureParameterValue(TEXT("VlCanopy"))) : nullptr;
                const bool Valid=LitterStep==EStage::Bound && Soil &&
                    Soil->K2_GetScalarParameterValue(TEXT("CanopyValid"))==1.f && Canopy &&
                    Canopy->GetSizeX()==513 && Canopy->GetSizeY()==513 && !Canopy->SRGB &&
                    Frozen && Frozen->Snapshot();
                UE_LOG(LogTemp,Display,TEXT("LANTERN_LITTER_BOUND native=%d digest=%08x snapshot=%016llx"),int32(Valid),
                    ReadyValley()?ReadyValley()->Digest:0u,Frozen?uint64(Frozen->Snapshot()):uint64(0));
            }
        }
    }
    UpdateShore(Time);
    if (MeadowWind && Ready && Surface)
    {
        // The survey has its own meadow five kilometres away. Keep the
        // journey's last grass tiles in place for the return to the pawn.
        if (const auto* PC=UGameplayStatics::GetPlayerController(this,0))
        {
            if (const auto* Target=PC->GetViewTarget(); Target && Target->ActorHasTag(TEXT("WayfinderTerrainSurvey")) &&
                !FParse::Param(FCommandLine::Get(),TEXT("SurveyRefreshHomeGrass"))) return;
            if (IsWildwood())
                if (const auto* Horizon=Cast<AHorizonController>(PC); Horizon && Horizon->AwaitingMeadowView(WorldId)) return;
        }
        if (const auto* Camera=UGameplayStatics::GetPlayerCameraManager(this,0))
            if (const auto* Grid=Surface->GetProcMeshSection(0))
                UpdateMeadow(*Grid,GetActorTransform().InverseTransformPosition(Camera->GetCameraLocation()),
                             GetActorTransform().InverseTransformVectorNoScale(Camera->GetCameraRotation().Vector()),false);
    }
}

void AIsland::ApplyWeather(double Time, double Now, float Elapsed)
{
    Time=WildwoodStudio::Preview02ClimateTime(GetWorld(),HasAuthority(),Time);
    // Drying continues after the weather profile has finished blending.
    if (Soil || WetStone || WetShingle || StreamWater)
    {
        const float Wet=GroundWetness(Time);
        if (FMath::Abs(LastWetness-Wet)>.0005f || (LastWetness>0.f && Wet<.0005f))
        {
            LastWetness=Wet<.0005f ? 0.f : Wet;
            if (Soil) Soil->SetScalarParameterValue(TEXT("GroundWetness"),LastWetness);
            if (WetStone) WetStone->SetScalarParameterValue(TEXT("GroundWetness"),LastWetness);
            if (WetShingle) WetShingle->SetScalarParameterValue(TEXT("GroundWetness"),
                FMath::Lerp(.28f*FMath::Clamp(ShingleWear,0.f,1.f),1.f,LastWetness));
            // Studio has no dynamic runoff-height authority yet. Keep the exact
            // shared mesh water stage; rain ripples still update below.
            if (StreamWater&&!StudioRun) StreamWater->SetScalarParameterValue(TEXT("Runoff"),LastWetness);
            if (Outflow.Rate>0.&&!StudioRun)
            {
                const FLinearColor Jet(Outflow.U,Outflow.V,Outflow.WithRunoff(LastWetness).Rate);
                if (Water)
                {
                    Water->SetVectorParameterValue(TEXT("RiverJet"),Jet);
                    Water->SetVectorParameterValue(TEXT("RiverMouth"),FLinearColor(Outflow.X,Outflow.Y,LastWetness));
                }
                if (StreamWater) StreamWater->SetVectorParameterValue(TEXT("RiverJet"),Jet);
            }
        }
    }
    if (Water && BaseWaterSpecular>=0.f && GetNetMode()!=NM_DedicatedServer)
    {
        const float Glint=FMath::Lerp(1.f,FMath::Clamp(SunGlintScale,0.f,1.f),DaylightWeight());
        if (Glint!=LastGlint)
        {
            if (Glint!=1.f || LastGlint>=0.f)
                Water->SetScalarParameterValue(TEXT("WaterSpecular"),BaseWaterSpecular*Glint);
            LastGlint=Glint;
        }
    }
    if ((StreamWater || (Water && HasRainRipples)) && GetNetMode()!=NM_DedicatedServer)
    {
        const auto* View=Climate.RainEpoch>=0. ? UGameplayStatics::GetPlayerCameraManager(this,0) : nullptr;
        const float Rain=View ? RainAt(View->GetCameraLocation(),Time) : 0.f;
        if (LastRain!=Rain)
        {
            if (Water && HasRainRipples) Water->SetScalarParameterValue(TEXT("RainIntensity"),Rain);
            if (StreamWater) StreamWater->SetScalarParameterValue(TEXT("RainIntensity"),Rain);
            LastRain=Rain;
        }
    }
    const float Gain=SwellAt(Time), Chop=FMath::Clamp(Choppiness,0.f,1.f);
    const float Offset=float(Time-Now);
    if (Soil && (!WeatherApplied || AppliedSwell!=Gain))
        Soil->SetScalarParameterValue(TEXT("WashGain"),SwashReach*Gain);
    if (Soil && (!WeatherApplied || AppliedTimeOffset!=Offset))
        Soil->SetScalarParameterValue(TEXT("TimeOffset"),Offset);
    if (Soil && SwashReach>0.f)
    {
        const float Target=42.f*SwashReach*FMath::Clamp(Gain,0.f,2.f);
        const float Line=FMath::Max(Target,HighWater-FMath::Max(Elapsed,0.f)*.8f);
        if (Line!=HighWater)
        {
            Soil->SetScalarParameterValue(TEXT("RunupCm"),Line);
            HighWater=Line;
        }
    }
    if (Water && HasSwell)
    {
        if (!WeatherApplied || AppliedSwell!=Gain) Water->SetScalarParameterValue(TEXT("SwellGain"),Gain);
        if (!WeatherApplied || AppliedChop!=Chop) Water->SetScalarParameterValue(TEXT("Choppiness"),Chop);
    }
    if (StreamWater && !StudioRun && !MouthDepth.IsEmpty())
    {
        if (!WeatherApplied || AppliedSwell!=Gain)
            StreamWater->SetScalarParameterValue(TEXT("SwellGain"),HasSwell ? Gain : 0.f);
        if (!WeatherApplied) StreamWater->SetScalarParameterValue(TEXT("SwashReach"),SwashReach);
    }
    const FVector2D Wind=WindAt(Time);
    const FLinearColor Vector(Wind.X,Wind.Y,0);
    // Studio's zero-flow inland derivative consumes actual atmospheric wind
    // directly, not the legacy ocean surface list (which also owns swell/gust).
    if (StudioRun && StreamWater && (FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioWaterOpticsTrial"))||FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioWaterOpticsV2Trial"))||FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioWaterOpticsV3Trial"))||FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioWaterLocalAirTrial"))||FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioWaterLocalAirSpectrumTrial"))||FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudioWaterPixelFootprintTrial"))))
    {
        if (!WeatherApplied || AppliedWind!=Vector) StreamWater->SetVectorParameterValue(TEXT("WindVelocity"),Vector);
        if (!WeatherApplied || AppliedTimeOffset!=Offset) StreamWater->SetScalarParameterValue(TEXT("TimeOffset"),Offset);
    }
    if (LanternComparison && (!WeatherApplied || AppliedWind!=Vector))
        Verdant::Lantern::ApplyWind(GetWorld(),Wind,WindVelocity.Size());
    for (int32 Index=0; Index<WindSurfaces.Num(); ++Index)
    {
        UMaterialInstanceDynamic* Material=WindSurfaces[Index];
        if (!WeatherApplied || AppliedWind!=Vector) Material->SetVectorParameterValue(TEXT("WindVelocity"),Vector);
        if (!WeatherApplied || AppliedTimeOffset!=Offset) Material->SetScalarParameterValue(TEXT("TimeOffset"),Offset);
        if (LegacyGust[Index])
            Material->SetScalarParameterValue(TEXT("GustStrength"),float(Coast::Ramp(.2,1.,FMath::Sin(Time*.42))));
    }
    if (WoodlandWind.Num())
    {
        const auto Crown=Wind*Verdant::Wildwood::CrownGain(Wind.Size(),CrownFlex);
        const FLinearColor Breeze(Crown.X,Crown.Y,HasFace() ? Climate.GustAt(Time) : 1.f,1.f);
        const float Damp=GroundWetness(Time);
        for (const auto& Tree:WoodlandWind) if (auto* M=Tree.Get())
        {
            M->SetVectorParameterValue(TEXT("Wind"),Breeze);
            M->SetScalarParameterValue(TEXT("Wetness"),Damp);
            M->SetScalarParameterValue(TEXT("Epoch"),Offset);
        }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Radiance::CrownClock(*this,WoodlandWind,Time,Now,Breeze,Damp,Offset);
#endif
    }
    AppliedWind=Vector;
    AppliedTimeOffset=Offset;
    AppliedChop=Chop;
    AppliedSwell=Gain;
    WeatherApplied=true;
}
