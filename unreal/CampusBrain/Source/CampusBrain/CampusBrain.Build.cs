using UnrealBuildTool;

public class CampusBrain : ModuleRules
{
	public CampusBrain(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine", "InputCore", "HTTP", "Json"
		});
	}
}
