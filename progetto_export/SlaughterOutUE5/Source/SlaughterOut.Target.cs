using UnrealBuildTool;
using System.Collections.Generic;

public class SlaughterOutTarget : TargetRules
{
    public SlaughterOutTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
        ExtraModuleNames.Add("SlaughterOut");
    }
}
