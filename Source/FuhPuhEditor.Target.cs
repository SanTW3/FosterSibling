using UnrealBuildTool;
using System.Collections.Generic;
public class FuhPuhEditorTarget : TargetRules
{
    public FuhPuhEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("FuhPuh");
    }
}
