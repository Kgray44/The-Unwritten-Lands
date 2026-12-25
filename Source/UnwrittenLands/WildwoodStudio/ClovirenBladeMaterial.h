#pragma once
// Private authoring candidate contract, not called from ordinary runtime.
// Exact UE5.9 vertex material helper GetPerInstanceCustomData(FMaterialVertexParameters,...)
// reads the same instance custom-data buffer used by the actual ISM component.
// Explicit PerInstanceCustomData expression for slot48 is required to enable
// USES_PER_INSTANCE_CUSTOM_DATA. No silent CPU-side fallback may count as proof.
namespace WildwoodStudio::Ecology::ClovirenBladeMaterial
{
inline constexpr const char* WorldOffsetHLSL=R"HLSL(
if (abs(Enable - 1.0) > 0.00001 || BladeUV.y != 0.625 ||
    !all(isfinite(BladeUV)) || BladeUV.x < 0.0 || BladeUV.x >= 48.0 ||
    floor(BladeUV.x) != BladeUV.x) return float3(0,0,0);
float OffsetCM = GetPerInstanceCustomData(Parameters, (int)BladeUV.x, 0.0);
if (!isfinite(OffsetCM) || abs(OffsetCM) > 6.000001) return float3(0,0,0);
return float3(0,0,OffsetCM);
)HLSL";
}
