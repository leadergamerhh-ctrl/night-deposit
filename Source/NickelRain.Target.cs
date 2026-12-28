using UnrealBuildTool;

public class NickelRainTarget : TargetRules
{
	public NickelRainTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("NickelRain");
	}
}
