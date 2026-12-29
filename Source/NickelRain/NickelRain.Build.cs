using UnrealBuildTool;

public class NickelRain : ModuleRules
{
	public NickelRain(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bUseUnity = false; // each file for itself: the rules of version 1 and version 2 use the same short names
		PublicIncludePaths.Add(ModuleDirectory);
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "UMG" }); // fonts and widgets of the screen
		PrivateDependencyModuleNames.Add("ApplicationCore"); // tells when a controller is unplugged
	}
}
