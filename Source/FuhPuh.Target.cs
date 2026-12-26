using UnrealBuildTool;
using System.Collections.Generic;
public class FuhPuhTarget : TargetRules
{
    public FuhPuhTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("FuhPuh");
    }
}
