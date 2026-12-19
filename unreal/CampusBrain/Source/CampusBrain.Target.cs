using UnrealBuildTool;

public class CampusBrainTarget : TargetRules
{
	public CampusBrainTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("CampusBrain");
	}
}
