using UnrealBuildTool;

public class OverpassEditorTarget : TargetRules
{
    public OverpassEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("Overpass");
    }
}
