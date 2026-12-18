// Editor -game only. Two leased NullRHI processes, no renderer, extra RPC or persisted options.
#if WITH_EDITOR
#include "../FreeGazeCamera.h"
#include "../../Horizon.h"
#include "../../Character/ExplorerGear.h"
#include "../../Character/ExplorerWardrobe.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Misc/Paths.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/FileManager.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "ProceduralMeshComponent.h"

namespace FreeGazeLoopback
{
struct FRun
{
    FString Root, Yield;
    bool Host = false, Listening = false, Sent = false;
    int32 Stage = -1;
    double Deadline = 0., CheckAt = 0.;
    TWeakObjectPtr<ACharacter> Local, Remote;
    TWeakObjectPtr<UFreeGazeCamera> Rig;
    FGazeToken Token;

    bool Finish(const TCHAR* Result, const TCHAR* Detail)
    {
        UE_LOG(LogTemp, Display, TEXT("GAZE_LOOP %s role=%s stage=%d detail=%s"),
            Result, Host ? TEXT("host") : TEXT("peer"), Stage, Detail);
        FPlatformMisc::RequestExit(false);
        return false;
    }

    FString Marker(bool ForHost) const
    {
        return Root / FString::Printf(TEXT("%s-%d"),ForHost ? TEXT("host") : TEXT("peer"),Stage);
    }

    static bool Wardrobe(ACharacter* Pawn, bool Near)
    {
        auto* Gear = Pawn->FindComponentByClass<UExplorerGear>();
        auto* Dress = Pawn->FindComponentByClass<UExplorerWardrobe>();
        const auto Fitted = [Near](USkeletalMeshComponent* Part)
        {
            if (!Part || Part->bOwnerNoSee) return false;
            auto* Cloth = Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0));
            return Cloth && Cloth->K2_GetScalarParameterValue(TEXT("NearView"))==(Near ? 1.f : 0.f);
        };
        if (!Gear || IsValid(Gear->NearBody.Get())!=Near ||
            (Near && (!Gear->NearBody->bOnlyOwnerSee ||
                Gear->NearBody->GetCollisionEnabled()!=ECollisionEnabled::NoCollision))) return false;
        return Pawn->GetMesh() && Pawn->GetMesh()->bOwnerNoSee==Near && Dress && Dress->Portrait &&
            Dress->Cloak && Fitted(Dress->Boots.Get()) && Fitted(Dress->Tunic.Get()) &&
            Dress->Portrait->bOwnerNoSee==Near && Dress->Cloak->bOwnerNoSee==Near;
    }

    bool Tick(float)
    {
        auto& Files = IFileManager::Get();
        if (Files.FileExists(*Yield) || Files.FileExists(*(Root/TEXT("stop"))))
            return Finish(TEXT("DEFER"),TEXT("yield"));
        if (FPlatformTime::Seconds()>Deadline) return Finish(TEXT("FAIL"),TEXT("timeout"));
        // Both have verified restoration. Let the client finish and close
        // its connection before shutting down the listen server. Otherwise
        // a clean camera test can end in a real connection failure.
        if (Sent && Stage==5 && Files.FileSize(*Marker(!Host))>0)
        {
            if (Host && !Files.FileExists(*(Root/TEXT("peer-closed")))) return true;
            return Finish(TEXT("PASS"),TEXT("restored"));
        }
        if (!GEngine) return true;
        UWorld* World = nullptr;
        for (const auto& Context : GEngine->GetWorldContexts())
            if (Context.WorldType==EWorldType::Game && Context.World() &&
                Context.World()->GetNetMode()==(Host ? NM_ListenServer : NM_Client))
                World = Context.World();
        if (!World) return Stage<0 || Finish(TEXT("FAIL"),TEXT("travel"));
        auto* PC = Cast<AHorizonController>(GEngine->GetFirstLocalPlayerController(World));
        auto* Pawn = PC ? PC->GetCharacter() : nullptr;
        auto* Camera = UFreeGazeCamera::Find(PC);
        if (!Pawn || !Camera || !PC->LocalWalkState().bReady || Pawn!=PC->GetViewTarget())
            return Stage<0 || Finish(TEXT("FAIL"),TEXT("possession"));
        if (Host && !Listening)
        {
            if (!FFileHelper::SaveStringToFile(TEXT("ok"),*(Root/TEXT("ready"))))
                return Finish(TEXT("FAIL"),TEXT("listen_marker"));
            Listening = true;
        }
        ACharacter* Other = nullptr;
        for (TActorIterator<ACharacter> It(World); It; ++It)
        {
            if (*It==Pawn) continue;
            if (Other) return Finish(TEXT("FAIL"),TEXT("extra_player"));
            Other = *It;
        }
        if (!Other) return Stage<0 || Finish(TEXT("FAIL"),TEXT("disconnect"));
        if (Stage<0)
        {
            if (!Pawn->GetCharacterMovement()->IsMovingOnGround()) return true;
            TActorIterator<AIsland> Island(World);
            if (!Island || !Island->Ready || !Island->WorldId.IsValid()) return true;
            UE_LOG(LogTemp, Display, TEXT("GAZE_LOOP_JOIN digest=%08x revision=%d world=%s"),
                Island->Digest,Island->AuthoredRevision,*Island->WorldId.ToString());
            Rig = Camera;
            Local = Pawn;
            Remote = Other;
            Camera->EyeFov = Host ? 82.f : 71.f;
            Camera->ShoulderCm = Host ? 22.f : -22.f;
            Stage = 0;
            CheckAt = World->GetTimeSeconds()+1.;
            return true;
        }
        if (Local.Get()!=Pawn || Remote.Get()!=Other || Rig.Get()!=Camera || Other->IsLocallyControlled())
            return Finish(TEXT("FAIL"),TEXT("identity"));
        if (Sent)
        {
            if (Files.FileSize(*Marker(!Host))<=0) return true;
            if (Stage==5) return Finish(TEXT("PASS"),TEXT("restored"));
            ++Stage;
            Sent = false;
            if ((Host && (Stage==3 || Stage==5)) || (!Host && (Stage==1 || Stage==3))) PC->ToggleView();
            if (Stage==(Host ? 2 : 4))
            {
                FGazeRequest Request;
                Request.HorizontalFov = Host ? 36.f : 44.f;
                if (Camera->Request(Pawn->GetCapsuleComponent(),Request,Token)!=EGazePhase::Accepted)
                    return Finish(TEXT("FAIL"),TEXT("request"));
            }
            if (Stage==(Host ? 4 : 5))
            {
                auto* Owner = Pawn->GetCapsuleComponent();
                if (!Camera->Release(Owner,Token) || Camera->Release(Owner,Token))
                    return Finish(TEXT("FAIL"),TEXT("release"));
            }
            CheckAt = World->GetTimeSeconds()+.85;
            return true;
        }
        if (World->GetTimeSeconds()<CheckAt) return true;
        const bool First = Host ? (Stage==3 || Stage==4) : (Stage==1 || Stage==2);
        const bool Raised = Host ? (Stage==2 || Stage==3) : Stage==4;
        const bool Near = First || Raised;
        const float Expected = Raised ? (Host ? 36.f : 44.f) : First ? (Host ? 82.f : 71.f) : 90.f;
        auto* Manager = PC->PlayerCameraManager.Get();
        const FVector Offset = Manager->GetCameraLocation()-Pawn->GetActorLocation();
        const FVector Right = FRotator(0.,Manager->GetCameraRotation().Yaw,0.).RotateVector(FVector::RightVector);
        const double Side = FVector::DotProduct(Offset,Right);
        const bool Clothes = Wardrobe(Pawn,Near) && Wardrobe(Other,false);
        FGazeView Observed;
        const bool Ready = !Raised || (Camera->Observe(Pawn->GetCapsuleComponent(),Token,Observed)==EGazePhase::Ready &&
            FMath::IsNearlyEqual(Observed.HorizontalFov,Expected,.1f));
        UE_LOG(LogTemp, Display, TEXT("GAZE_LOOP_VIEW stage=%d first=%d fov=%.2f radius=%.2f side=%.2f clothes=%d ready=%d"),
            Stage,PC->LocalWalkState().bFirstPerson,Manager->GetFOVAngle(),Offset.Size(),Side,Clothes,Ready);
        if (!Ready || !Clothes || First!=PC->LocalWalkState().bFirstPerson ||
            !FMath::IsNearlyEqual(Manager->GetFOVAngle(),Expected,.1f) ||
            (Near ? Offset.Size()>=100. : Offset.Size()<150. || FMath::Abs(Side-(Host ? 22. : -22.))>2.))
            return Finish(TEXT("FAIL"),TEXT("view"));
        Sent = FFileHelper::SaveStringToFile(TEXT("ok"),*Marker(Host));
        return Sent || Finish(TEXT("FAIL"),TEXT("marker"));
    }
};

static void Start()
{
    const TCHAR* Args = FCommandLine::Get();
    FString Run;
    FGuid Id;
    if (GIsEditor || !FParse::Param(Args,TEXT("GazeLoopback")) || !FParse::Param(Args,TEXT("game")) ||
        !FParse::Param(Args,TEXT("FreeGaze")) || !FParse::Param(Args,TEXT("nullrhi")) ||
        !FParse::Param(Args,TEXT("unattended")) || !FParse::Param(Args,TEXT("WaymarkTest")) ||
        !FParse::Value(Args,TEXT("GazeRun="),Run) || !FGuid::ParseExact(Run,EGuidFormats::Digits,Id)) return;
    FRun Test;
    Test.Root = FPaths::ProjectDir()/TEXT("Local/Loopback")/Run;
    Test.Yield = FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD"));
    Test.Host = FParse::Param(Args,TEXT("GazeHost"));
    Test.Deadline = FPlatformTime::Seconds()+100.;
    if (Test.Yield.IsEmpty() || !IFileManager::Get().DirectoryExists(*Test.Root)) return;
    FTSTicker::GetCoreTicker().AddTicker(TEXT("FreeGaze.Loopback"),.10f,
        [State=MoveTemp(Test)](float Dt) mutable { return State.Tick(Dt); });
}

struct FInstall
{
    FInstall()
    {
        if (FCommandLine::IsInitialized() && FParse::Param(FCommandLine::Get(),TEXT("GazeLoopback")))
            FCoreDelegates::GetOnPostEngineInit().AddStatic(&Start);
    }
};
static FInstall Install;
}
#endif
