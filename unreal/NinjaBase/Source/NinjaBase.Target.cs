using UnrealBuildTool;

public class NinjaBaseTarget : TargetRules
{
	public NinjaBaseTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("NinjaBase");
	}
}
