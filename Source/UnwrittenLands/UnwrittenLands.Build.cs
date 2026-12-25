using System.IO;
using UnrealBuildTool;

public class UnwrittenLands : ModuleRules
{
    public UnwrittenLands(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        if (Target.Configuration != UnrealTargetConfiguration.Shipping)
            PrivateDependencyModuleNames.AddRange(new[] { "Renderer", "ApplicationCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "RenderCore", "RHI", "MeshDescription", "StaticMeshDescription" });
        if (Target.bBuildEditor)
        {
            PrivateDependencyModuleNames.AddRange(new[] { "AudioMixer", "CanopyReview" });
            PrivateDefinitions.Add("VERDANT_RELICS_RIB_3303=1");
        }
        PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore", "PhysicsCore", "DynamicWind" });
        // UE 5.9's experimental plugin exposes public headers which
        // themselves include its Internal log declaration. Resolve the
        // installed module path using UBT; do not patch
        // or copy Epic source files into the project.
        string WindModule = GetModuleDirectory("DynamicWind");
        PrivateIncludePaths.Add(Path.Combine(WindModule, "Internal"));
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "ProceduralMeshComponent"
        });
    }
}
