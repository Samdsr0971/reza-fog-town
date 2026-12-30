using UnrealBuildTool;
using System.Collections.Generic;

public class FogTownEditorTarget : TargetRules
{
    public FogTownEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("FogTown");
    }
}
