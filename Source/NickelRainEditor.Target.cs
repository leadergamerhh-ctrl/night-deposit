using UnrealBuildTool;

public class NickelRainEditorTarget : TargetRules
{
	public NickelRainEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("NickelRain");
	}
}
