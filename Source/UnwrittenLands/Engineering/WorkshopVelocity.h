#pragma once

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../Radiance/LeadHistory.h"
#include "../Radiance/SurfaceReady.h"
#include "StrandMesh.h"
#include "Engine/World.h"
#include "Materials/Material.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "SceneInterface.h"
#include "UObject/StrongObjectPtr.h"

namespace Ingenuity::Forge
{
// One private, single-viewport review. Neither the placement nor the
// material name comes from a player or a saved workshop.
struct FWorkshopVelocity
{
    TStrongObjectPtr<UMaterial> Finish;
    TOptional<FTransform> Camera;
    bool Cut=false;
    uint32 ShaderState=0;

    void Arm(UWorld& World)
    {
        const TCHAR* Args=FCommandLine::Get();
        FString Directory,Requested;
        constexpr auto Path=TEXT("/Game/UnwrittenLands/Radiance/M_LeadMotion.M_LeadMotion");
        if (!FParse::Param(Args,TEXT("RadianceVelocity")) || IsRunningCommandlet() ||
            World.WorldType!=EWorldType::Game || World.GetNetMode()!=NM_Standalone ||
            !FParse::Param(Args,TEXT("game")) || !FParse::Param(Args,TEXT("unattended")) ||
            !FApp::IsUnattended() || !FParse::Param(Args,TEXT("RenderOffscreen")) ||
            !FParse::Param(Args,TEXT("WaymarkTest")) || !FParse::Param(Args,TEXT("SaveToUserDir")) ||
            FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT")).IsEmpty() ||
            !FParse::Value(Args,TEXT("-UserDir="),Directory) || Directory.IsEmpty() || FPaths::IsRelative(Directory) ||
            !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Directory) ||
            !FParse::Value(Args,TEXT("-RadianceLeadMaterial="),Requested) ||
            !Requested.Equals(Path,ESearchCase::CaseSensitive)) return;
        auto* Material=LoadObject<UMaterial>(nullptr,Path,nullptr,LOAD_NoRedirects|LOAD_NoWarn);
        if (IsValid(Material) && Material->GetPathName().Equals(Path,ESearchCase::CaseSensitive) &&
            Material->MaterialDomain==MD_Surface && Material->GetBlendMode()==BLEND_Opaque)
            Finish.Reset(Material);
        UE_LOG(LogTemp,Display,TEXT("WORKSHOP_VELOCITY admittedAsset=%d"),int32(Finish.IsValid()));
    }
    // The fixed review camera can jump to its side pose without signalling
    // a camera cut. Reacquire even when it remains the same actor.
    bool View(UWorld& World,const FTransform& Pose,bool CameraCut)
    {
        if (!IsValid(Finish.Get()) || !World.Scene || !Pose.IsValid() ||
            !Radiance::SurfaceReady(*Finish.Get(),*World.Scene,ShaderState)) return false;
        Cut=CameraCut || !Camera.IsSet() || !Camera.GetValue().Equals(Pose);
        Camera=Pose;
        return true;
    }
};

struct FWorkshopLead
{
    // Per call, including the no-upload and stock-finish paths. A successful
    // PublishBoard can still mean its fallback writer ran without UV history.
    struct FSubmission
    {
        bool Reset=false;
        bool ScreenGap=false;
    };

    TUniquePtr<Radiance::FLeadHistory> History;
    float LastScreen=-1.f;
    uint64 LastSubmission=MAX_uint64;

    bool NeedsFlush() const {return History && History->NeedsFlush();}
    void Stop(FStrandMesh& Span,UMaterialInterface* Original)
    {
        // The original finish ignores the experimental channels. Never
        // re-enable them without writing fresh zeroes on the next upload.
        if (!History) return;
        if (auto* Mesh=Span.LiveMesh(); Mesh && Original && Mesh->GetMaterial(0)!=Original)
            Mesh->SetMaterial(0,Original);
        History.Reset();
        LastScreen=-1.f;
        LastSubmission=MAX_uint64;
    }

    bool Publish(FStrandMesh& Span,bool Redraw,UMaterialInterface* Original,
                 UMaterial* Trial,Radiance::FLeadSample Sample,FSubmission& Out)
    {
        Out={Sample.bReset,false};
        auto* Mesh=Span.LiveMesh();
        const auto* Section=Mesh ? Mesh->GetProcMeshSection(0) : nullptr;
        constexpr int Count=Radiance::FLeadHistory::VertexCount;
        if (!Trial || !Original || !Mesh || !Mesh->IsRegistered() || !Mesh->IsVisible() ||
            Mesh->bHiddenInGame || !Section || Section->ProcVertexBuffer.Num()!=Count ||
            (History && (!Mesh->IsMeshSectionVisible(0) || Mesh->GetMaterial(0)!=Trial)))
        {
            Out.Reset=true;
            Stop(Span,Original);
            return Redraw && Span.Publish();
        }
        if (History && Sample.bReset) History->Reset();
        if (!Redraw && !NeedsFlush()) return false;
        const float Screen=Mesh->GetLastRenderTimeOnScreen();
        // The game thread only sees completed visibility timestamps. Break
        // correspondence on a missing update rather than extrapolate motion.
        const bool NewFrame=Sample.Frame!=LastSubmission;
        Out.ScreenGap=NewFrame && (Screen<0.f || Screen<=LastScreen);
        Sample.bReset|=!History || Out.ScreenGap;
        Sample.Mesh=Mesh->GetUniqueID();
        if (!History) History=MakeUnique<Radiance::FLeadHistory>();
        // Fail closed until the trial upload actually succeeds. A skipped
        // submission also breaks pairing inside TShapeHistory::Submit, even
        // if the mesh kept drawing and its screen timestamp advanced.
        Out.Reset=true;
        return Span.PublishBoard(Redraw,[&](UProceduralMeshComponent& Target,const TArray<FVector>& Points,
            const TArray<FVector>& Normals,const TArray<FProcMeshTangent>& Tangents,bool Visible)
        {
            Sample.bReset|=!Visible;
            const bool Sent=History->Submit(Sample,Points,Target.GetComponentTransform(),
                [&](const TArray<FVector2D>& UV1,const TArray<FVector2D>& UV2)
                {
                    // UpdateMeshSection returns void. Reject invalid lengths
                    // before it can silently leave stale attributes in place.
                    if (Normals.Num()!=Count || Tangents.Num()!=Count || UV1.Num()!=Count || UV2.Num()!=Count)
                        return false;
                    if (Target.GetMaterial(0)!=Trial) Target.SetMaterial(0,Trial);
                    Target.UpdateMeshSection(0,Points,Normals,{},UV1,UV2,{},{},Tangents);
                    return true;
                });
            if (Sent)
            {
                Out.Reset=Sample.bReset || (NewFrame && (!Sample.Frame || Sample.Frame-1!=LastSubmission));
                LastScreen=Screen;
                LastSubmission=Sample.Frame;
            }
            else Stop(Span,Original);
            return Sent;
        });
    }
};
}
#endif
