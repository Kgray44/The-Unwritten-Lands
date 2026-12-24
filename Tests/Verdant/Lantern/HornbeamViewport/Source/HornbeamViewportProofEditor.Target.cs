using UnrealBuildTool;
public class HornbeamViewportProofEditorTarget : TargetRules
{
    public HornbeamViewportProofEditorTarget(TargetInfo Target) : base(Target)
    {
        Type=TargetType.Editor;
        DefaultBuildSettings=BuildSettingsVersion.V8;
        IncludeOrderVersion=EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("HornbeamViewportProof");
    }
}
