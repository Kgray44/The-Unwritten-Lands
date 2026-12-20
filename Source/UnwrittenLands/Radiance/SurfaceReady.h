#pragma once

#if UE_BUILD_DEVELOPMENT
#include "Materials/Material.h"
#include "MaterialShared.h"
#include "SceneInterface.h"

namespace Radiance
{
// The offscreen editor may request shader maps for levels other than the
// one used by this scene. Check the active map just as Wildwood does.
inline bool SurfaceReady(UMaterial& Material,const FSceneInterface& Scene,uint32& Last)
{
    const auto Platform=Scene.GetShaderPlatform();
    const auto* Resource=Material.GetMaterialResource(Platform);
    const auto* Map=Resource ? Resource->GetGameThreadShaderMap() : nullptr;
    const bool Drawable=Map && Map->IsValidForRendering();
#if WITH_EDITOR
    const bool Errors=!Resource || !Resource->GetCompileErrors().IsEmpty();
    const bool Busy=Material.IsCompiling();
    const bool Complete=Material.IsComplete();
    const bool Pending=Material.IsCompilingOrHadCompileError(Platform);
    const uint32 State=32u | uint32(Drawable) | uint32(Errors)*2u | uint32(Busy)*4u |
        uint32(Complete)*8u | uint32(Pending)*16u;
    if (Last!=State)
    {
        Last=State;
        UE_LOG(LogTemp,Display,TEXT("RAD_SURFACE f=%llu name=%s drawable=%d errors=%d busy=%d complete=%d pending=%d"),
            GFrameCounter,*Material.GetName(),int(Drawable),int(Errors),int(Busy),int(Complete),int(Pending));
    }
    return Drawable && !Errors && !Busy && !Pending;
#else
    (void)Last;
    return Drawable && Resource->IsGameThreadShaderMapComplete();
#endif
}
}
#endif
