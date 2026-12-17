#include "../ExplorerPresence.h"

#if WITH_EDITOR
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#endif

void UEmbodimentTrial::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
#if WITH_EDITOR
    if (World.WorldType != EWorldType::PIE || World.GetNetMode() != NM_Standalone ||
        !FParse::Param(FCommandLine::Get(), TEXT("ExplorerCourse"))) return;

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

    Box(2000., 0., 5000., 50.);
    Box(-160., 300., 40., 300.); // camera compression
    for (int32 Step = 0; Step < 4; ++Step)
        Box(2630. + 60. * Step, 18. * (Step + 1), 60., 18. * (Step + 1));
    Box(2980., 72., 280., 72.);
    Box(3270., 36., FMath::Sqrt(300.*300. + 72.*72.), 20., -FMath::RadiansToDegrees(FMath::Atan2(72., 300.)));
    Box(3900., 300., 40., 300.); // blocking finish
#endif
}
