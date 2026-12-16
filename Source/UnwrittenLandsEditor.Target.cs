using UnrealBuildTool;

public class UnwrittenLandsEditorTarget : TargetRules
{
    public UnwrittenLandsEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("UnwrittenLands");
    }
}
