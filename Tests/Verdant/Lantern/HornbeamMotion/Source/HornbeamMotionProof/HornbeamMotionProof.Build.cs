using UnrealBuildTool;
public class HornbeamMotionProof : ModuleRules
{
    public HornbeamMotionProof(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","UnrealEd","RenderCore","RHI","ImageCore","Json"});
    }
}
