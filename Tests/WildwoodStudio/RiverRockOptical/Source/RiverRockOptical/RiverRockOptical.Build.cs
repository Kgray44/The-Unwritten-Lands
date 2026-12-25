using UnrealBuildTool;
public class RiverRockOptical : ModuleRules {
 public RiverRockOptical(ReadOnlyTargetRules Target):base(Target) {
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PrivateDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","RenderCore","RHI","ImageCore","MeshDescription","StaticMeshDescription","ProceduralMeshComponent","PhysicsCore"});
 }
}
