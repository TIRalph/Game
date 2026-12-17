using UnrealBuildTool;
using System.Collections.Generic;

public class NinjaVilaTarget : TargetRules
{
	public NinjaVilaTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("NinjaVila");
	}
}
