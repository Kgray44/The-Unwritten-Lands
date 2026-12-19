#if WITH_EDITOR

#include "../ExplorerWardrobe.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkinWeightVertexBuffer.h"

// Standalone PIE survey only. Query the follower after the leader pose
// has flipped. Never enable CPU skinning, change LOD or edit a material.
namespace ExplorerSoleSurvey
{
static bool Sample(UWorld& World, int32 Stage, int32 Index)
{
    auto* PC=World.GetFirstPlayerController();
    auto* Pawn=PC ? PC->GetCharacter() : nullptr;
    const auto* Dress=Pawn ? Pawn->FindComponentByClass<UExplorerWardrobe>() : nullptr;
    auto* Boots=Dress ? Dress->Boots.Get() : nullptr;
    if (!IsValid(Boots) || !Boots->IsRegistered() || !Boots->IsVisible() ||
        Boots->LeaderPoseComponent.Get()!=Pawn->GetMesh() || Boots->GetPredictedLODLevel()!=0 ||
        !Pawn->GetCharacterMovement()->IsMovingOnGround() || Pawn->GetVelocity().SizeSquared()>1.) return false;

    auto* Data=Boots->GetSkeletalMeshRenderData();
    if (!Data || !Data->LODRenderData.IsValidIndex(0)) return false;
    const auto& LOD=Data->LODRenderData[0];
    const auto& Rest=LOD.StaticVertexBuffers.PositionVertexBuffer;
    auto* Weights=Boots->GetSkinWeightBuffer(0);
    if (!Weights || !Weights->GetNeedsCPUAccess() || !Rest.GetVertexData() ||
        Rest.GetNumVertices()!=Weights->GetNumVertices()) return false;

    // Independently check the actual blocking face against the intended
    // course. The entire boot footprint is well inside the same planar box.
    // 600..602 face down, up and across the ramp. 603 uses its raised landing.
    const bool Landing=Stage==603;
    const FVector Footing=Landing ? FVector(2980.,18000.,16072.) :
        Stage==0 ? FVector(2000.,18000.,16000.) : FVector(3270.,18000.,16036.);
    const FVector Normal=(Stage==0 || Landing) ? FVector::UpVector : FVector(.24,0.,1.).GetSafeNormal();
    const FVector Here=Pawn->GetActorLocation();
    if (FVector::DistSquared2D(Here,Footing)>16.) return false;
    FHitResult Floor;
    if (!World.LineTraceSingleByChannel(Floor,Here,Here-FVector(0.,0.,160.),ECC_Visibility,
        FCollisionQueryParams(SCENE_QUERY_STAT(ExplorerSoleSurvey),false,Pawn)) ||
        !Floor.ImpactNormal.Equals(Normal,.001) || FMath::Abs((Floor.ImpactPoint-Footing)|Normal)>.05)
        return false;

    // LOD0 of SK_HillBoots has a block heel, four transverse treads and
    // an arch above .5 cm. Use only the undersides, never the turned toe.
    // Positive transverse X is the left foot on the fitted +Y rig.
    double Gap[2][4];
    int32 Count[2][4]{};
    for (auto& Leg : Gap) for (double& Value : Leg) Value=1.e6;
    const FTransform ToWorld=Boots->GetComponentTransform();
    for (uint32 I=0;I<Rest.GetNumVertices();++I)
    {
        const auto P=Rest.VertexPosition(I);
        if (P.Z>.40f || P.Z<-.2f) continue;
        const int32 Side=P.X>0.f ? 0 : 1;
        const bool Heel=P.Y<2.f;
        if (!Heel && P.Y<6.5f) continue;
        const float Centre=Heel ? 14.2f : 15.65f+.42f*FMath::Clamp((P.Y-7.9f)/2.62f,0.f,3.f);
        const int32 Patch=(Heel ? 0 : 2)+(FMath::Abs(P.X)>Centre ? 1 : 0);
        const FVector Local(USkinnedMeshComponent::GetSkinnedVertexPosition(Boots,int32(I),LOD,*Weights));
        const FVector Point=ToWorld.TransformPosition(Local);
        const double Signed=(Point-Floor.ImpactPoint)|Floor.ImpactNormal;
        if (!FMath::IsFinite(Signed) || FMath::Abs(Signed)>40. || FVector::DistSquared2D(Point,Here)>80.*80.)
            return false;
        Gap[Side][Patch]=FMath::Min(Signed,Gap[Side][Patch]);
        ++Count[Side][Patch];
    }
    static const FName Ankle[] = {TEXT("foot_l"),TEXT("foot_r")};
    static const FName Ball[] = {TEXT("ball_l"),TEXT("ball_r")};
    for (int32 Foot=0;Foot<2;++Foot)
    {
        const auto* C=Count[Foot];
        for (int32 N : Count[Foot]) if (N<3) return false;
        const auto* D=Gap[Foot];
        if (Stage>=600 && Stage<=603 &&
            (FMath::Abs(FMath::Min(D[0],D[1]))>=.5 || FMath::Min(D[2],D[3])<=-.5)) return false;
        const auto A=Boots->GetSocketLocation(Ankle[Foot]);
        const auto B=Boots->GetSocketLocation(Ball[Foot]);
        UE_LOG(LogTemp,Display,TEXT("EMBODY_SOLE stage=%d index=%d foot=%d count=%d,%d,%d,%d cm=%.4f,%.4f,%.4f,%.4f ankle=%.4f ball=%.4f"),
            Stage,Index,Foot,C[0],C[1],C[2],C[3],D[0],D[1],D[2],D[3],(A-Footing)|Normal,(B-Footing)|Normal);
    }
    return true;
}

static void Read(const TArray<FString>& Args, UWorld* World)
{
    if (!World || World->WorldType!=EWorldType::PIE || World->GetNetMode()!=NM_Standalone ||
        !FParse::Param(FCommandLine::Get(),TEXT("unattended")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("ExplorerCourse")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("ExplorerSoleStudy"))) return;
    if (Args.Num()!=2 || !Sample(*World,FCString::Atoi(*Args[0]),FCString::Atoi(*Args[1])))
        UE_LOG(LogTemp,Error,TEXT("EMBODY_SOLE FAIL Check settled pose, course, LOD0 and CPU buffers"));
}

static FAutoConsoleCommandWithWorldAndArgs SoleCommand(
    TEXT("ExplorerSoleSurvey"),TEXT("Measure fitted heel and tread clearance in the unattended boot study."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Read));
}
#endif
