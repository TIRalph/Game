using UnrealBuildTool;

public class NinjaBaseEditorTarget : TargetRules
{
	public NinjaBaseEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("NinjaBase");
	}
}
