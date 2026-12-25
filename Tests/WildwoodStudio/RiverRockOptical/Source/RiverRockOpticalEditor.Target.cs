using UnrealBuildTool;
public class RiverRockOpticalEditorTarget : TargetRules { public RiverRockOpticalEditorTarget(TargetInfo Target):base(Target) {Type=TargetType.Editor;DefaultBuildSettings=BuildSettingsVersion.V8;IncludeOrderVersion=EngineIncludeOrderVersion.Latest;ExtraModuleNames.Add("RiverRockOptical");} }
