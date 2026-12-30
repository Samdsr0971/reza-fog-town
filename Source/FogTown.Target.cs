using UnrealBuildTool;
using System.Collections.Generic;

public class FogTownTarget : TargetRules
{
    public FogTownTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("FogTown");
    }
}
