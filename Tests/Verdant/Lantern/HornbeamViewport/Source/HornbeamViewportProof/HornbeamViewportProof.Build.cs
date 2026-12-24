using UnrealBuildTool;
public class HornbeamViewportProof : ModuleRules
{
    public HornbeamViewportProof(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","RenderCore","RHI","ImageCore"});
    }
}
