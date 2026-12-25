using UnrealBuildTool;
public class PveOpticalProof : ModuleRules { public PveOpticalProof(ReadOnlyTargetRules Target):base(Target) {PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;PrivateDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","RenderCore","RHI","ImageCore","DynamicWind"});} }
