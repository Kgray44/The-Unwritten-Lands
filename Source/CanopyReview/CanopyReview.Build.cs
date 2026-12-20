using UnrealBuildTool;

public class CanopyReview : ModuleRules
{
    public CanopyReview(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "Engine" });
        PrivateDependencyModuleNames.AddRange(new[] { "CoreUObject", "RenderCore", "Renderer", "RHI" });
    }
}
