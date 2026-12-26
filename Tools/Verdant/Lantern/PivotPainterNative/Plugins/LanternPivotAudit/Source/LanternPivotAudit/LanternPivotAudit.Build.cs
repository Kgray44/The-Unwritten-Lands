using UnrealBuildTool;

public class LanternPivotAudit : ModuleRules
{
    public LanternPivotAudit(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "UnrealEd", "AssetRegistry", "MeshDescription", "StaticMeshDescription", "ImageCore", "DynamicWind", "DynamicWindEditor" });
    }
}
