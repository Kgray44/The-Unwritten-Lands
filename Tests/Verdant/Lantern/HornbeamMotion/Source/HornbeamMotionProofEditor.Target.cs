using UnrealBuildTool;
public class HornbeamMotionProofEditorTarget : TargetRules
{
    public HornbeamMotionProofEditorTarget(TargetInfo Target) : base(Target)
    {
        Type=TargetType.Editor;
        DefaultBuildSettings=BuildSettingsVersion.V6;
        IncludeOrderVersion=EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("HornbeamMotionProof");
    }
}
