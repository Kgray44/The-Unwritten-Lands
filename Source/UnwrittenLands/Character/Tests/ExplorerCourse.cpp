#include "../ExplorerPresence.h"

#if WITH_EDITOR
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#endif

void UEmbodimentTrial::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
#if WITH_EDITOR
    // Disposable server-only sight barrier. The paired test moves it between
    // the two palms without pushing either capsule or moving either camera.
    if (World.WorldType == EWorldType::PIE && World.GetNetMode() == NM_ListenServer &&
        FParse::Param(FCommandLine::Get(), TEXT("unattended")) &&
        FParse::Param(FCommandLine::Get(), TEXT("CompanionTest")) &&
        FParse::Param(FCommandLine::Get(), TEXT("BlockHighFive")))
    {
        FActorSpawnParameters Params;
        Params.ObjectFlags |= RF_Transient;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        if (auto* Screen = World.SpawnActor<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, Params))
        {
            auto* Panel = NewObject<UBoxComponent>(Screen, NAME_None, RF_Transient);
            Panel->SetMobility(EComponentMobility::Movable);
            Panel->InitBoxExtent(FVector(4., 4., 18.));
            Panel->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Panel->SetCollisionResponseToAllChannels(ECR_Ignore);
            Panel->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
            Panel->SetGenerateOverlapEvents(false);
            Panel->SetCanEverAffectNavigation(false);
            Screen->SetRootComponent(Panel);
            Screen->Tags.Add(TEXT("EmbodimentReachTest"));
            Panel->SetWorldLocation(FVector(0., 0., 18000.));
            Panel->RegisterComponent();
        }
    }
    if (World.WorldType != EWorldType::PIE) return;
    const bool SeatStudy=World.GetNetMode()!=NM_Standalone &&
        FParse::Param(FCommandLine::Get(),TEXT("SharedSeatTest")) &&
        FParse::Param(FCommandLine::Get(),TEXT("CompanionTest")) &&
        FParse::Param(FCommandLine::Get(),TEXT("unattended"));
    if (!SeatStudy && (World.GetNetMode()!=NM_Standalone ||
        !FParse::Param(FCommandLine::Get(), TEXT("ExplorerCourse")))) return;

    // In a disposable PIE world only. Clear of the island, admission traces,
    // saved journeys and the editor world. Surfaces are real blocking meshes.
    UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (!Cube) return;
    const FVector Origin(0., 18000., 16000.);
    auto Box = [&](double X, double Z, double Width, double Height, double Pitch = 0.)
    {
        FActorSpawnParameters Args;
        Args.ObjectFlags |= RF_Transient;
        Args.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        const FRotator Rotation(Pitch, 0., 0.);
        const FVector Centre = Origin + FVector(X, 0., Z) - Rotation.RotateVector(FVector(0., 0., Height * .5));
        auto* Block = World.SpawnActor<AStaticMeshActor>(Centre, Rotation, Args);
        if (!Block) return;
        auto* Mesh = Block->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(Cube);
        Mesh->SetWorldScale3D(FVector(Width, 1600., Height) * .01);
        Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        Mesh->SetCanEverAffectNavigation(false);
    };

    // Matching disposable ground in both PIE worlds. The ordinary
    // handshake route stays on the island until its final assertion.
    if (SeatStudy)
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("ExplorerReading")))
        {
            // Firelight and sloping ground only. No Hearth object, fuel,
            // save, artificial movement, or replicated seat in this fixture.
            Box(2000.,0.,1600.,50.,-FMath::RadiansToDegrees(FMath::Atan(.12)));
            FActorSpawnParameters Args;
            Args.ObjectFlags|=RF_Transient;
            if (auto* StandIn=World.SpawnActor<AActor>(Origin,FRotator::ZeroRotator,Args))
            {
                auto* Fire=NewObject<UPointLightComponent>(StandIn,NAME_None,RF_Transient);
                StandIn->SetRootComponent(Fire);
                Fire->SetMobility(EComponentMobility::Movable);
                Fire->SetWorldLocation(Origin+FVector(2150.,0.,23.));
                Fire->SetLightColor(FLinearColor(1.f,.28f,.055f));
                Fire->SetIntensity(2400.f);
                Fire->SetAttenuationRadius(440.f);
                Fire->SetCastShadows(false);
                Fire->RegisterComponent();
            }
        }
        else Box(2000.,0.,1600.,50.);
        return;
    }
    Box(2000., 0., 5000., 50.);
    Box(-160., 300., 40., 300.); // camera compression
    for (int32 Step = 0; Step < 4; ++Step)
        Box(2630. + 60. * Step, 18. * (Step + 1), 60., 18. * (Step + 1));
    Box(2980., 72., 280., 72.);
    Box(3270., 36., FMath::Sqrt(300.*300. + 72.*72.), 20., -FMath::RadiansToDegrees(FMath::Atan2(72., 300.)));
    Box(3900., 300., 40., 300.); // blocking finish
#endif
}
