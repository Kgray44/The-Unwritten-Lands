#include "IngenuityField.h"

#if WITH_EDITOR && __has_include("../UI/WayfinderWorkshop.cpp")
#include "IngenuityBench.h"
#include "../Horizon.h"
#include "../UI/WayfinderMenu.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace IngenuityField
{
// Match H01 HomePhysics and FJoint's empty-bed keepout in rig-local cm.
// This field trial never acquires a Homestead socket.
const FVector Extent(125.,235.,150.);
const FVector Centre(13.,-30.,145.);
constexpr double Plinth=-6.;

struct FFooting
{
    FTransform Pose;
    FVector Feet[6];
    UGenesisTerrain* Ground=nullptr;
    double Relief=0.;
};

bool Survey(UWorld& World,AIsland& Island,ACharacter& Walker,double Yaw,FFooting& Out)
{
    const FQuat Facing=FRotator(0.,Yaw,0.).Quaternion();
    // The grip is 120 cm straight ahead, the near edge of the bed is 68 cm away.
    FVector Origin=Walker.GetActorLocation()+Facing.RotateVector(FVector(180.,128.,0.));
    double Low=MAX_dbl,High=-MAX_dbl;
    auto Probe=[&](double X,double Y)
    {
        const FVector P=Origin+Facing.RotateVector(FVector(X,Y,0.));
        const auto Sample=Island.SampleEnvironment(P);
        if (!Sample.bValid || Sample.Water.Valid || !FMath::IsFinite(Sample.FloorZ) ||
            Sample.FloorZ<Island.GetActorLocation().Z+100.) return false;
        Low=FMath::Min(Low,Sample.FloorZ);
        High=FMath::Max(High,Sample.FloorZ);
        return High-Low<=35.;
    };
    for (int X=-1;X<=1;++X)
        for (int Y=-2;Y<=2;++Y)
            if (!Probe(Centre.X+X*Extent.X,Centre.Y+Y*Extent.Y*.5)) return false;

    // Verify the physical floor at each support. A high sample on rock,
    // missing terrain collision or a stale generated surface fails closed.
    int32 Index=0;
    // Place the stones directly below the deck rails and cross members.
    for (int X : {-1,1}) for (double Y : {-239.,-58.,179.})
    {
        FVector& Foot=Out.Feet[Index++];
        Foot=FVector(Centre.X+98.*X,Y,0.);
        const FVector P=Origin+Facing.RotateVector(Foot);
        const auto Sample=Island.SampleEnvironment(P);
        FHitResult Hit;
        if (!Sample.bValid || Sample.Water.Valid || !FMath::IsFinite(Sample.FloorZ) ||
            Sample.FloorZ<Island.GetActorLocation().Z+100. ||
            !World.LineTraceSingleByChannel(Hit,P+FVector(0,0,300),P-FVector(0,0,250),ECC_Visibility) ||
            Hit.GetActor()!=&Island || Hit.ImpactNormal.Z<.97 ||
            FMath::Abs(Hit.ImpactPoint.Z-Sample.FloorZ)>2.) return false;
        if (!Out.Ground) Out.Ground=Cast<UGenesisTerrain>(Hit.GetComponent());
        if (!Out.Ground || Out.Ground!=Hit.GetComponent()) return false;
        Foot.Z=Hit.ImpactPoint.Z;
        Low=FMath::Min(Low,Foot.Z);
        High=FMath::Max(High,Foot.Z);
        if (High-Low>35.) return false;
    }

    Out.Relief=High-Low;
    Origin.Z=High+4.-Plinth;
    Out.Pose=FTransform(Facing,Origin);
    const FVector Box=Out.Pose.TransformPosition(Centre);
    // The full case must clear terrain, including peaks between probes.
    if (World.OverlapBlockingTestByChannel(Box,Facing,ECC_Pawn,FCollisionShape::MakeBox(Extent))) return false;
    FCollisionQueryParams Filter;
    Filter.AddIgnoredComponent(Out.Ground); // Never ignore the island's trees and rocks.
    const double Below=(Box.Z-Extent.Z-Low+4.)*.5;
    const auto Shape=FCollisionShape::MakeBox(Extent+FVector(0.,0.,Below));
    const auto Full=Box-FVector(0.,0.,Below);
    if (World.OverlapBlockingTestByChannel(Full,Facing,ECC_Pawn,Shape,Filter) ||
        World.OverlapBlockingTestByChannel(Full,Facing,ECC_Visibility,Shape,Filter)) return false;
    Filter.AddIgnoredActor(&Walker);
    for (int Z : {124,156})
    {
        const FVector Grip=Out.Pose.TransformPosition(FVector(-60,-128,Z));
        if (FVector::DistSquared(Walker.GetActorLocation(),Grip)>FMath::Square(220.) ||
            World.LineTraceTestByChannel(Walker.GetPawnViewLocation(),Grip,ECC_Visibility,Filter)) return false;
    }
    return true;
}

bool BuildStand(AIngenuityBench& Bench,const FFooting& Site,TWeakObjectPtr<UBoxComponent>& Registered)
{
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (!Cube || !Paint) return false;
    auto* Stone=UMaterialInstanceDynamic::Create(Paint,&Bench);
    if (!Stone) return false;
    Stone->SetVectorParameterValue(TEXT("Color"),FLinearColor(.19f,.135f,.09f));
    for (const FVector& Foot : Site.Feet)
    {
        const double Bottom=Foot.Z-Site.Pose.GetLocation().Z-3.;
        auto* Block=NewObject<UStaticMeshComponent>(&Bench);
        Block->SetupAttachment(Bench.GetRootComponent());
        Block->SetStaticMesh(Cube);
        Block->SetMaterial(0,Stone);
        Block->SetRelativeLocation(FVector(Foot.X,Foot.Y,(Plinth+Bottom)*.5));
        Block->SetRelativeScale3D(FVector(.20,.20,(Plinth-Bottom)*.01));
        Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Block->SetGenerateOverlapEvents(false);
        Block->SetCanEverAffectNavigation(false);
        Block->RegisterComponent();
        if (!Block->IsRegistered()) return false;
    }
    auto* Blocker=NewObject<UBoxComponent>(&Bench);
    Blocker->SetupAttachment(Bench.GetRootComponent());
    Blocker->InitBoxExtent(Extent);
    Blocker->SetRelativeLocation(Centre);
    Blocker->SetCanEverAffectNavigation(false);
    Blocker->SetGenerateOverlapEvents(false);
    Blocker->CanCharacterStepUpOn=ECB_No;
    Blocker->SetCollisionObjectType(ECC_WorldDynamic);
    Blocker->SetCollisionResponseToAllChannels(ECR_Ignore);
    Blocker->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
    Blocker->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
    Blocker->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Blocker->RegisterComponent();
    Registered=Blocker;
    return Blocker->IsRegistered();
}
}

bool UIngenuityField::ShouldCreateSubsystem(UObject* Outer) const
{
    const auto* World=Cast<UWorld>(Outer);
    const TCHAR* Args=FCommandLine::Get();
    return Super::ShouldCreateSubsystem(Outer) && World && World->WorldType==EWorldType::Game &&
        !IsRunningCommandlet() && FParse::Param(Args,TEXT("game")) &&
        FParse::Param(Args,TEXT("IngenuityField")) && FParse::Param(Args,TEXT("WaymarkTest")) &&
        FParse::Param(Args,TEXT("SaveToUserDir")) && !FParse::Param(Args,TEXT("FiveFaces")) &&
        !FParse::Param(Args,TEXT("HomesteadTrial")) && !FParse::Param(Args,TEXT("HomesteadCheck")) &&
        !FParse::Param(Args,TEXT("HomesteadRig"));
}

void UIngenuityField::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);
    if (InWorld.GetNetMode()!=NM_Standalone) return;
    const TCHAR* Args=FCommandLine::Get();
    Automatic=FParse::Param(Args,TEXT("IngenuityFieldReview")) && FParse::Param(Args,TEXT("unattended")) &&
        FParse::Param(Args,TEXT("RenderOffscreen"));
    Deadline=FPlatformTime::Seconds()+30.;
    // The Wayfinder menu pauses game timers. Keep the review watchdog live.
    Timer=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this,&UIngenuityField::Pulse),.1f);
}

void UIngenuityField::OnWorldEndPlay(UWorld& InWorld)
{
    FTSTicker::RemoveTicker(Timer);
    Retire();
    Super::OnWorldEndPlay(InWorld);
}

void UIngenuityField::Retire()
{
    if (auto* Root=WalkerRoot.Get()) Root->TransformUpdated.Remove(Moved);
    WalkerRoot.Reset();
    if (auto* Bench=Stand.Get())
    {
        Bench->ValidateMount=nullptr;
        Bench->SetActorEnableCollision(false);
        Bench->Destroy();
    }
    Stand.Reset();
}

bool UIngenuityField::Stop(const TCHAR* Reason)
{
    Retire();
    if (Automatic && !IsEngineExitRequested())
    {
        UE_LOG(LogTemp,Error,TEXT("INGENUITY FIELD FAIL %s step=%d attempts=%d"),Reason,ReviewStep,Attempts);
        FPlatformMisc::RequestExitWithStatus(false,2);
    }
    else UE_LOG(LogTemp,Display,TEXT("INGENUITY FIELD retired: %s"),Reason);
    return false;
}

bool UIngenuityField::Pulse(float)
{
    auto* World=GetWorld();
    if (IsEngineExitRequested()) return false;
    if (!World || World->bIsTearingDown || World->GetNetMode()!=NM_Standalone) return Stop(TEXT("world changed"));
    const bool Mounted=!Stand.IsExplicitlyNull();
    if ((!Mounted || Automatic) && FPlatformTime::Seconds()>Deadline)
        return Stop(Mounted ? TEXT("review timeout") : TEXT("no ready dry site"));
    auto* PC=Cast<AHorizonController>(World->GetFirstPlayerController());
    if (!IsValid(PC)) return Mounted ? Stop(TEXT("controller lost")) : true;
    // Trial owns the shared Play/Review exclusivity, private absolute -UserDir
    // pattern and containment of the effective project Saved directory.
    if (!WayfinderWorkshop::Trial(PC) || !PC->GetLocalPlayer()) return Stop(TEXT("trial gate closed"));
    if (Mounted)
    {
        auto* Bench=Stand.Get();
        if (!Bench || !Bench->MountedIn(Bench->SampleWorld)) return Stop(TEXT("site changed"));
        if (Automatic) Review(*PC,*Bench);
        return !IsEngineExitRequested();
    }

    auto* Walker=PC->GetCharacter();
    if (!IsValid(Walker) || !Walker->GetCharacterMovement() ||
        !Walker->GetCharacterMovement()->IsMovingOnGround()) return true;
    TActorIterator<AIsland> It(World);
    if (!It || !It->Ready || !It->WorldId.IsValid()) return true;
    AIsland& Island=**It;
    ++It;
    if (Island.IsShowcase() || It) return Stop(TEXT("ambiguous or showcase island"));
    const auto Here=Island.SampleEnvironment(Walker->GetActorLocation());
    if (!Here.bValid || Here.Water.Valid) return true;
    if (TActorIterator<AIngenuityBench> Existing(World); Existing) return Stop(TEXT("another rig present"));
    return Install(*PC,Island);
}

bool UIngenuityField::Install(AHorizonController& PC,AIsland& Island)
{
    // One candidate per pulse. Prefer the current view, then alternate sides.
    const int32 N=Attempts++;
    const double Turn=(N%2 ? 1. : -1.)*((N+1)/2)*15.;
    auto* Walker=PC.GetCharacter();
    auto* World=PC.GetWorld();
    IngenuityField::FFooting Footing;
    if (!IngenuityField::Survey(*World,Island,*Walker,PC.GetControlRotation().Yaw+Turn,Footing))
        return Attempts<24 ? true : Stop(TEXT("no clear level approach"));

    FActorSpawnParameters Params;
    Params.ObjectFlags|=RF_Transient;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Bench=World->SpawnActor<AIngenuityBench>(Footing.Pose.GetLocation(),Footing.Pose.Rotator(),Params);
    if (!IsValid(Bench)) return Stop(TEXT("spawn failed"));
    Stand=Bench;
    Bench->FieldStand=true;
    Bench->Site=&Island;
    Bench->StructureId=FGuid::NewGuid();
    Bench->Installation=FGuid::NewGuid();
    Bench->SiteDigest=Island.Digest;
    Bench->SampleWorld=Island.WorldId;
    Bench->SetOwner(&PC);
    TWeakObjectPtr<UBoxComponent> Blocker;
    if (!IngenuityField::BuildStand(*Bench,Footing,Blocker)) return Stop(TEXT("invalid stand"));
    Bench->ValidateMount=[Device=Stand,Owner=TWeakObjectPtr<AHorizonController>(&PC),
        Pawn=TWeakObjectPtr<ACharacter>(Walker),Site=TWeakObjectPtr<AIsland>(&Island),
        Ground=TWeakObjectPtr<UGenesisTerrain>(Footing.Ground),Place=Footing.Pose,
        Base=Island.GetActorTransform(),Authored=Island.AuthoredRevision,Version=Island.Recipe.Version,Blocker]
    {
        return Device.IsValid() && Owner.IsValid() && Pawn.IsValid() && Site.IsValid() &&
            Blocker.IsValid() && Blocker->IsRegistered() && Blocker->GetOwner()==Device.Get() &&
            Blocker->IsQueryCollisionEnabled() && Blocker->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block &&
            Blocker->GetCollisionResponseToChannel(ECC_Camera)==ECR_Block &&
            Ground.IsValid() && Ground->IsRegistered() && Ground->GetOwner()==Site.Get() &&
            Device->Site==Site.Get() && Device->GetOwner()==Owner.Get() && Owner->GetCharacter()==Pawn.Get() &&
            Owner->IsLocalController() && Owner->GetNetMode()==NM_Standalone &&
            Owner->GetWorld()==Site->GetWorld() && Device->GetWorld()==Site->GetWorld() &&
            Site->AuthoredRevision==Authored && Site->Recipe.Version==Version &&
            Site->GetActorTransform().Equals(Base,.01) && Device->GetActorTransform().Equals(Place,.01);
    };
    if (!Bench->CanReach(&PC))
        return Stop(TEXT("invalid mount"));
    for (int32 I=0;I<4;++I)
        if (!Bench->Operate(Ingenuity::Action::Snap)) return Stop(TEXT("assembly failed"));

    // A same-island waymark can preserve both world ID and terrain digest.
    // Close the ticket and remove collision synchronously on its teleport.
    // Destroy components outside the movement callback on the next pulse.
    WalkerRoot=Walker->GetRootComponent();
    Moved=WalkerRoot->TransformUpdated.AddWeakLambda(this,
        [this](USceneComponent*,EUpdateTransformFlags,ETeleportType Teleport)
    {
        if (Teleport==ETeleportType::None) return;
        auto* Current=Stand.Get();
        auto* Controller=Current ? Cast<AHorizonController>(Current->GetOwner()) : nullptr;
        if (Controller && Controller->LocalWalkState().CooldownSeconds>0.)
        {
            Current->ValidateMount=nullptr;
            Current->SetActorEnableCollision(false);
        }
    });
    Deadline=FPlatformTime::Seconds()+90.;
    UE_LOG(LogTemp,Display,TEXT("INGENUITY FIELD mounted temporary stand parts=4 turn=%.0f relief_cm=%.2f"),
        Turn,Footing.Relief);
    return true;
}

#else

bool UIngenuityField::ShouldCreateSubsystem(UObject*) const { return false; }
void UIngenuityField::OnWorldBeginPlay(UWorld& InWorld) { Super::OnWorldBeginPlay(InWorld); }
void UIngenuityField::OnWorldEndPlay(UWorld& InWorld) { Super::OnWorldEndPlay(InWorld); }

#endif
