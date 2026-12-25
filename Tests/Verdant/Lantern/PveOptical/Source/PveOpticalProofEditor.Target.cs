using UnrealBuildTool;
public class PveOpticalProofEditorTarget : TargetRules { public PveOpticalProofEditorTarget(TargetInfo Target):base(Target) {Type=TargetType.Editor;DefaultBuildSettings=BuildSettingsVersion.V8;IncludeOrderVersion=EngineIncludeOrderVersion.Latest;ExtraModuleNames.Add("PveOpticalProof");} }
