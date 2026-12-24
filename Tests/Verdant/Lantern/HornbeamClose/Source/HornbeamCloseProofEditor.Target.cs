using UnrealBuildTool;
public class HornbeamCloseProofEditorTarget : TargetRules
{
    public HornbeamCloseProofEditorTarget(TargetInfo Target) : base(Target)
    {
        Type=TargetType.Editor;
        DefaultBuildSettings=BuildSettingsVersion.V8;
        IncludeOrderVersion=EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("HornbeamCloseProof");
    }
}
