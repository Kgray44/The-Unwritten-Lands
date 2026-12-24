#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && RHI_RAYTRACING
#include "CoreMinimal.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "Engine/SkinnedAsset.h"
#include "PrimitiveSceneProxy.h"
#include "SkeletalRenderPublic.h"
#include "RayTracingGeometry.h"
#include "HAL/IConsoleManager.h"
#include "RenderingThread.h"

namespace WildwoodStudio
{
// One actual resident component, observed in render-command order. No
// additional geometry collected, built, enabled or replaced by this helper.
// Caller provides the actual registered spruce C component in the explicit
// offscreen diagnostic route and retains it through the queued observation.
inline void QueueSkeletalRTGeometryWitness(UInstancedSkinnedMeshComponent& Component,const TCHAR* Scene)
{
    check(IsInGameThread());
    const FString Asset=GetPathNameSafe(Component.GetSkinnedAsset());
    if(!Asset.EndsWith(TEXT("Tree_Norway_Spruce_01_C.Tree_Norway_Spruce_01_C")))return;
    const FSkeletalMeshObject* MeshObject=Component.GetMeshObject();
    FPrimitiveSceneProxy* Proxy=Component.GetSceneProxy();
    const int32 RegisteredInstances=Component.GetInstanceCount();
    const FString View=Scene;
    if(!MeshObject||!Proxy||RegisteredInstances<=0)
    {
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SKELETAL_RT scene=%s actual_component=1 observed=0 instances=%d reason=no_proxy_or_mesh"),*View,RegisteredInstances);
        return;
    }
    // Proxy and mesh resources are deferred-deleted in render-command order.
    // Do not retain either pointer beyond this single queued read.
    ENQUEUE_RENDER_COMMAND(StudioSkeletalRTRead)([MeshObject,Proxy,RegisteredInstances,View,Asset](FRHICommandListImmediate&)
    {
        const auto Read=[](const TCHAR* Key){const auto* V=IConsoleManager::Get().FindConsoleVariable(Key);return V?V->GetInt():-999;};
        const int32 Mode=Read(TEXT("r.RayTracing.Nanite.Mode"));
        const int32 Skinned=Read(TEXT("r.RayTracing.Geometry.NaniteSkinnedProxies"));
        const int32 Nanite=Read(TEXT("r.RayTracing.Geometry.NaniteProxies"));
        const int32 Bias=Read(TEXT("r.RayTracing.Geometry.NaniteProxies.LODBias"));
        const uint32 Flags=uint32(Proxy->GetRayTracingPrimitiveFlags());
        const bool bStatic=Proxy->IsRayTracingStaticRelevant();
        // UE5.9 Nanite FSkinnedSceneProxy dynamic path first reads the
        // actual mesh object's dynamic BLAS, falling back to its static BLAS.
        // Static-relevant proxies select first valid static RT LOD via renderer;
        // don't claim mesh-object LOD pointer is the submitted static LOD.
        const FRayTracingGeometry* Dynamic=MeshObject->GetRayTracingGeometry();
        const FRayTracingGeometry* Static=MeshObject->GetStaticRayTracingGeometry();
        const FRayTracingGeometry* Selected=!bStatic&&Mode==0?(Dynamic?Dynamic:Static):nullptr;
        const auto Count=[](const FRayTracingGeometry* G)->int64{return G?int64(G->GetInitializer().TotalPrimitiveCount):-1;};
        const auto Valid=[](const FRayTracingGeometry* G){return G&&G->IsValid()&&!G->IsEvicted()&&!G->HasPendingBuildRequest();};
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SKELETAL_RT scene=%s actual_component=1 observed=1 asset=%s instances=%d nanite_mesh=%d mode=%d nanite_proxies=%d skinned_proxies=%d lod_bias=%d mesh_lod=%d rt_lod=%d proxy_flags=%u rt_representation=%d rt_static_relevant=%d rt_visible=%d dynamic_available=%d dynamic_triangles=%lld dynamic_valid=%d static_available=%d static_triangles=%lld static_valid=%d selected_dynamic_path_triangles=%lld selected_valid=%d submission_claim=0"),
            *View,*Asset,RegisteredInstances,int32(MeshObject->IsNaniteMesh()),Mode,Nanite,Skinned,Bias,
            MeshObject->GetLOD(),MeshObject->GetRayTracingLOD(),Flags,int32(Proxy->HasRayTracingRepresentation()),
            int32(bStatic),int32(Proxy->IsVisibleInRayTracing()),int32(Dynamic!=nullptr),Count(Dynamic),int32(Valid(Dynamic)),
            int32(Static!=nullptr),Count(Static),int32(Valid(Static)),Count(Selected),int32(Valid(Selected)));
    });
}
}
#endif
