using System.IO;
using UnrealBuildTool;
public class PveOpticalProof : ModuleRules
{
    public PveOpticalProof(ReadOnlyTargetRules Target):base(Target)
    {
        PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","RenderCore","RHI","ImageCore","DynamicWind","MeshDescription","StaticMeshDescription","SkeletalMeshDescription"});
        // Installed UE5.9 public DynamicWindSubsystem.h includes its Internal
        // log declaration. Resolve the actual installed module as production
        // does; do not patch/copy engine headers or widen public includes.
        PrivateIncludePaths.Add(Path.Combine(GetModuleDirectory("DynamicWind"),"Internal"));
    }
}
