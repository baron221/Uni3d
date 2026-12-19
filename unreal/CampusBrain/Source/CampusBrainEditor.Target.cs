using UnrealBuildTool;

public class CampusBrainEditorTarget : TargetRules
{
	public CampusBrainEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("CampusBrain");
	}
}
