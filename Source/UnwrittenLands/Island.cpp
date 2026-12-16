#include "Horizon.h"
#include "CoastField.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "ProceduralMeshComponent.h"

namespace
{
Coast::Field FieldFor(const FIslandRecipe& Recipe)
{
    return {uint32(Recipe.Seed), FMath::Clamp(Recipe.Radius,256.f,1024.f), FMath::Clamp(Recipe.Relief,10.f,150.f)};
}
}

AIsland::AIsland()
{
    bReplicates = true;
    bAlwaysRelevant = true;
    bNetLoadOnClient = true;
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = .1f;
    Land = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Headland"));
    SetRootComponent(Land);
    Land->SetCollisionProfileName(TEXT("BlockAll"));
    Land->bUseAsyncCooking = false;
    Sea = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Tide"));
    Sea->SetupAttachment(Land);
    Sea->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sea->SetCastShadow(false);
}

void AIsland::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AIsland,Recipe);
}

void AIsland::BeginPlay()
{
    Super::BeginPlay();
    if (HasAuthority() || !Ready) Build();
}

void AIsland::OnRep_Recipe() { Build(); }
void AIsland::Preview() { if (!GetWorld()->IsGameWorld()) Build(); }
void AIsland::ClearPreview()
{
    if (GetWorld()->IsGameWorld()) return;
    Land->ClearAllMeshSections();
    Sea->ClearAllMeshSections();
    Ready = false;
}

float AIsland::ElevationMetres(FVector2D Metres) const
{
    return float(FieldFor(Recipe).Height(Metres.X,Metres.Y));
}

void AIsland::Build()
{
    Ready = false;
    if (Recipe.Version != 1) return;
    const double Start = FPlatformTime::Seconds();
    const Coast::Field Field = FieldFor(Recipe);
    constexpr int32 N = 256;
    constexpr int32 Width = N+1;
    constexpr int32 Count = Width*Width;
    const double Step = Field.Radius*2./N;
    TArray<FVector> P,Normals,WaterP;
    TArray<FLinearColor> Color,Depth;
    TArray<FVector2D> UV;
    TArray<int32> Triangles;
    TArray<FProcMeshTangent> Tangents;
    P.Reserve(Count); WaterP.Reserve(Count); Depth.Reserve(Count);
    Color.Reserve(Count); UV.Reserve(Count); Tangents.Reserve(Count);
    Normals.Reserve(Count); Triangles.Reserve(6*N*N);
    Digest = Coast::Scramble(uint32(Recipe.Seed)^Recipe.Version);
    for (int32 j=0;j<=N;++j)
    for (int32 i=0;i<=N;++i)
    {
        const double X=(i-N/2)*Step, Y=(j-N/2)*Step;
        const double H=Field.Height(X,Y);
        P.Emplace(X*100.,Y*100.,H*100.);
        UV.Emplace(X/4.,Y/4.);
        Digest = Coast::Scramble(Digest ^ uint32(FMath::RoundToInt(H*100.)));
        // Extend the outer submerged ring toward the horizon, without displacing land.
        WaterP.Emplace(i==0 ? -800000. : i==N ? 800000. : X*100.,
                       j==0 ? -800000. : j==N ? 800000. : Y*100.,0.);
        Depth.Emplace(float(Coast::Ramp(0.,1.,FMath::Clamp(-H/8.,0.,1.))),float(.4+.6*Coast::Ramp(0.,9.,-H)),0.f,1.f);
        if (i<N && j<N)
        {
            int32 K = j*Width+i;
            Triangles.Append({K,K+Width,K+1,K+1,K+Width,K+Width+1});
        }
    }
    for (int32 k=0;k<Count;++k)
    {
        int32 i=k%Width, j=k/Width;
        FVector Dx = P[k+(i<N)]-P[k-(i>0)];
        FVector Dy = P[k+Width*(j<N)]-P[k-Width*(j>0)];
        FVector Normal = FVector::CrossProduct(Dx,Dy).GetSafeNormal();
        Normals.Add(Normal);
        Tangents.Emplace(Dx.GetSafeNormal(),false);
        const double X=P[k].X*.01,Y=P[k].Y*.01,Z=P[k].Z*.01;
        const double Moisture = Field.Noise(X,Y,52.,12)*.5+.5;
        const FLinearColor Grass = FMath::Lerp(FLinearColor(.22f,.185f,.066f), FLinearColor(.044f,.106f,.038f),float(Moisture));
        const FLinearColor Beach = FMath::Lerp(FLinearColor(.39f,.29f,.165f),Grass,float(Coast::Ramp(1.,4.,Z)));
        const float Rock = float(Coast::Ramp(.06,.23,1.-Normal.Z));
        Color.Add(FMath::Lerp(Beach,FLinearColor(.13f,.115f,.1f),Rock));
    }
    double MeshStart = FPlatformTime::Seconds();
    Land->CreateMeshSection_LinearColor(0,P,Triangles,Normals,UV,Color,Tangents,true);
    if (TerrainMaterial) Land->SetMaterial(0,TerrainMaterial);
    double CollisionEnd = FPlatformTime::Seconds();
    Normals.Init(FVector::UpVector,Count);
    Sea->CreateMeshSection_LinearColor(0,WaterP,Triangles,Normals,UV,Depth,{},false);
    if (OceanMaterial)
    {
        if (GetWorld()->IsGameWorld())
            Water = Sea->CreateDynamicMaterialInstance(0,OceanMaterial);
        else Sea->SetMaterial(0,OceanMaterial);
    }
    Ready = true;
    UE_LOG(LogTemp,Display,TEXT("GENESIS_ISLAND digest=%08x vertices=%d sample_ms=%.2f collision_ms=%.2f total_ms=%.2f"),
        Digest,Count,(MeshStart-Start)*1000.,(CollisionEnd-MeshStart)*1000.,(FPlatformTime::Seconds()-Start)*1000.);
}

bool AIsland::Landing(FVector& Location, int32 Offset) const
{
    if (!Ready) return false;
    const FVector Center=GetActorLocation()+FVector(-250.*(Offset/3),250.*((Offset+1)%3-1),0.);
    FHitResult Hit;
    if (!GetWorld()->LineTraceSingleByChannel(Hit,Center+FVector(0,0,2000),Center,ECC_Visibility)
        || Hit.GetComponent()!=Land || Hit.ImpactNormal.Z < .85 || Hit.ImpactPoint.Z < Center.Z+100.) return false;
    Location=Hit.ImpactPoint+FVector(0,0,112);
    return !GetWorld()->OverlapBlockingTestByChannel(Location,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(44.f,100.f));
}

void AIsland::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const AGameStateBase* State = GetWorld()->GetGameState();
    const double Now = GetWorld()->GetTimeSeconds();
    const double Time = State ? State->GetServerWorldTimeSeconds() : Now;
    if (Water)
    {
        Water->SetVectorParameterValue(TEXT("WindVelocity"),FLinearColor(WindVelocity.X,WindVelocity.Y,0));
        Water->SetScalarParameterValue(TEXT("TimeOffset"),float(Time-Now));
        Water->SetScalarParameterValue(TEXT("GustStrength"),float(Coast::Ramp(.2,1.,FMath::Sin(Time*.42))));
    }
    if (!HasAuthority()) return;
    for (FConstPlayerControllerIterator It=GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        APlayerController* Controller = It->Get();
        ACharacter* Pawn = Controller ? Controller->GetCharacter() : nullptr;
        if (!Pawn) continue;
        FVector Relative=Pawn->GetActorLocation()-GetActorLocation();
        if (Relative.Z > 24 && Relative.Size2D() < Recipe.Radius*98.) continue;
        FVector Safe;
        for (int32 i=0;i<8;++i)
            if (Landing(Safe,i) && Pawn->TeleportTo(Safe,Pawn->GetActorRotation())) break;
    }
}
