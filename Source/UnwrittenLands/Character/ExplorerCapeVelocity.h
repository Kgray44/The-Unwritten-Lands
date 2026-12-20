#pragma once

#if UE_BUILD_DEVELOPMENT
#include "../Radiance/LeadHistory.h"
#include "../Radiance/SurfaceReady.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/Material.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "SceneInterface.h"

// Single-player cape only. Only the selection site can load a material.
// The upload site must also accept Identity's dyed instance of the same base.
struct FExplorerCapeVelocity
{
    static constexpr const TCHAR* Path=TEXT("/Game/UnwrittenLands/Radiance/M_CapeMotion.M_CapeMotion");

    static bool Requested()
    {
#if !WITH_EDITOR
        static const bool Enabled=!FParse::Param(FCommandLine::Get(),TEXT("StockCapeMotion"));
#else
        static const bool Enabled=[]()
        {
            const TCHAR* Args=FCommandLine::Get();
            FString Folder,RequestedPath;
            if (!FParse::Param(Args,TEXT("RadianceCapeVelocity")) || IsRunningCommandlet() ||
                !FParse::Param(Args,TEXT("game")) || !FApp::IsUnattended() ||
                !FParse::Param(Args,TEXT("unattended")) || !FParse::Param(Args,TEXT("RenderOffscreen")) ||
                !FParse::Param(Args,TEXT("WaymarkTest")) || !FParse::Param(Args,TEXT("SaveToUserDir")) ||
                FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT")).IsEmpty() ||
                !FParse::Value(Args,TEXT("-UserDir="),Folder) || Folder.IsEmpty() || FPaths::IsRelative(Folder) ||
                !FParse::Value(Args,TEXT("-RadianceCapeMaterial="),RequestedPath) ||
                !RequestedPath.Equals(Path,ESearchCase::CaseSensitive)) return false;
            FPaths::NormalizeDirectoryName(Folder);
            return FPaths::CollapseRelativeDirectories(Folder) && !FPaths::IsDrive(Folder) &&
                FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Folder);
        }();
#endif
        return Enabled;
    }

    static bool Standalone(const UWorld* World)
    {
        return IsValid(World) && World->WorldType==EWorldType::Game && World->GetNetMode()==NM_Standalone &&
            World->GetGameInstance() && World->GetGameInstance()->GetNumLocalPlayers()==1;
    }

    void Invalidate()
    {
        if (History) History->Reset();
        bContinuous=false;
    }

    // A false result leaves the original one-UV path responsible for upload.
    // While a trial section exists we also clear stale deformation explicitly:
    // an omitted UV array on UpdateMeshSection can retain the old channel.
    template<class Send>
    bool Upload(UProceduralMeshComponent& Mesh,const TArray<FVector>& Points,
                bool& Reset,Send&& Publish)
    {
        if (!Requested()) return false;
        auto* World=Mesh.GetWorld();
        auto* Slot=Mesh.GetMaterial(0);
        auto* Base=IsValid(Slot) ? Slot->GetMaterial() : nullptr;
        const bool Bound=IsValid(Base) && (Base==Finish.Get() ||
            Base->GetPathName().Equals(Path,ESearchCase::CaseSensitive));
        if (!Bound && !History) return false;
        const auto* Section=Mesh.GetProcMeshSection(0);
        const bool Create=!Section || Section->ProcVertexBuffer.Num()!=Points.Num();
        auto Zero=[&](uint32 Reason)
        {
            if (LastFailure!=Reason)
                UE_LOG(LogTemp,Display,TEXT("CAPE_EXCLUDE f=%llu reason=%u vertices=%d"),GFrameCounter,Reason,Points.Num());
            LastFailure=Reason;
            Invalidate();
            Reset=true;
            if (Zeros.Num()!=Points.Num()) Zeros.Init(FVector2D::ZeroVector,Points.Num());
            Publish(Zeros,Zeros,Create);
            return true;
        };
        if (!Bound)
        {
            History.Reset();
            return Zero(1);
        }
        if (!Standalone(World) || !World->Scene || !Mesh.IsRegistered()) return Zero(2);
        if (Points.Num()!=Radiance::FCapeHistory::VertexCount) return Zero(3);
        if (!Radiance::SurfaceReady(*Base,*World->Scene,ShaderState)) return Zero(4);

        auto* PC=World->GetFirstPlayerController();
        auto* Camera=IsValid(PC) ? PC->PlayerCameraManager.Get() : nullptr;
        if (!IsValid(Camera) || !PC->IsLocalController() || !IsValid(Mesh.GetOwner()) || PC->GetPawn()!=Mesh.GetOwner()) return Zero(6);
        if (PC->IsPaused()) return Zero(7);
        if (!Mesh.IsVisible() || Mesh.bHiddenInGame || Mesh.bOwnerNoSee ||
            Mesh.GetOwner()->IsHidden() || (!Create && !Mesh.IsMeshSectionVisible(0))) return Zero(8);

        const uint64 Frame=GFrameCounter;
        const float Screen=Mesh.GetLastRenderTimeOnScreen();
        auto* View=PC->GetViewTarget();
        const bool SameFrame=Frame==LastFrame;
        const bool Gap=!SameFrame && (Frame==0 || Frame-1!=LastFrame || Screen<=0.f || Screen<=LastScreen);
        Reset|=Create || !bContinuous || Gap || Camera->bGameCameraCutThisFrame ||
            Camera!=LastCamera.Get() || View!=LastView.Get() || Slot!=LastSlot.Get() ||
            Base!=Finish.Get() || &Mesh!=LastMesh.Get();
        if (!History) History=MakeUnique<Radiance::FCapeHistory>();
        const uint32 Id=Mesh.GetUniqueID();
        const Radiance::FCapeSample Sample{Frame,1,Id,Id,Reset};
        const bool Sent=History->Submit(Sample,Points,Mesh.GetComponentTransform(),
            [&](const TArray<FVector2D>& XY,const TArray<FVector2D>& Z)
            {
                if (XY.Num()!=Points.Num() || Z.Num()!=Points.Num()) return false;
                Publish(XY,Z,Create);
                return true;
            });
        if (!Sent) return Zero(9);
        LastFailure=0;
        if (!bContinuous || Create)
            UE_LOG(LogTemp,Display,TEXT("CAPE_VELOCITY id=%u vertices=%d reset=%d"),Id,Points.Num(),int32(Reset));
        LastFrame=Frame;
        LastScreen=Screen;
        LastCamera=Camera;
        LastView=View;
        LastMesh=&Mesh;
        LastSlot=Slot;
        Finish=Base;
        bContinuous=true;
        return true;
    }

private:
    TUniquePtr<Radiance::FCapeHistory> History;
    TArray<FVector2D> Zeros;
    TWeakObjectPtr<UProceduralMeshComponent> LastMesh;
    TWeakObjectPtr<UMaterialInterface> LastSlot;
    TWeakObjectPtr<UMaterial> Finish;
    TWeakObjectPtr<APlayerCameraManager> LastCamera;
    TWeakObjectPtr<AActor> LastView;
    uint32 LastFailure=0,ShaderState=0;
    uint64 LastFrame=MAX_uint64;
    float LastScreen=-1.f;
    bool bContinuous=false;
};
#endif
