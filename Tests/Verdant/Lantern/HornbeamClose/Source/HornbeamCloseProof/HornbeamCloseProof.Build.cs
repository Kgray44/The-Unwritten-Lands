using UnrealBuildTool;
public class HornbeamCloseProof : ModuleRules
{
    public HornbeamCloseProof(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","RenderCore","RHI","ImageCore"});
    }
}
