using UnrealBuildTool;

public class GameOff24EditorTarget : TargetRules
{
	public GameOff24EditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("GameOff24");
	}
}
