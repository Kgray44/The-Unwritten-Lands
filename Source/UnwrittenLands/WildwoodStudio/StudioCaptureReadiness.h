#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"
#include "ShaderCompiler.h"
#include "AssetCompilingManager.h"
namespace WildwoodStudio
{
// Actual asynchronous owner counters; never force compile or fake settle.
// Caller retains its own bounded stage deadline and texture-ready gates.
struct FStudioCaptureReadiness
{
    FString Stage;
    uint64 Frame=0;
    int32 Consecutive=0;
    bool Poll(const FString& Name)
    {
        if(Stage!=Name){Stage=Name;Frame=0;Consecutive=0;}
        if(Frame==GFrameCounter)return false;
        const bool Contiguous=Frame&&Frame+1==GFrameCounter;
        Frame=GFrameCounter;
        const int32 Shaders=GShaderCompilingManager?GShaderCompilingManager->GetNumRemainingJobs():0;
        const int32 Assets=FAssetCompilingManager::Get().GetNumRemainingAssets();
        const bool Compiling=GShaderCompilingManager&&GShaderCompilingManager->IsCompiling();
        if(Shaders||Assets||Compiling){Consecutive=0;return false;}
        Consecutive=Contiguous?Consecutive+1:1;
        if(Consecutive<8)return false;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_CAPTURE_READY stage=%s frame=%llu shaders=%d assets=%d compiling=%d editor_manager=%d streak=%d"),*Stage,GFrameCounter,Shaders,Assets,int32(Compiling),int32(GShaderCompilingManager!=nullptr),Consecutive);
        return true;
    }
};
}
#endif
