using UnrealBuildTool;

public class GameOff24 : ModuleRules
{
	public GameOff24(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "Paper2D",
			"UMG", "Slate", "SlateCore", "Niagara", "DeveloperSettings", "ApplicationCore"
		});

		PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// NoirTestLibrary::StartPlayInNewWindow (scripted PIE tests) only.
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.Add("UnrealEd");
		}

		// Steam leaderboards (Docs/Features/leaderboard.md). Steam itself is started by the
		// OnlineSubsystemSteam plugin; we only call ISteamUserStats. Other platforms build without it.
		bool bSteamPlatform = Target.Platform == UnrealTargetPlatform.Win64
			|| Target.Platform == UnrealTargetPlatform.Linux
			|| Target.Platform == UnrealTargetPlatform.Mac;
		if (bSteamPlatform)
		{
			AddEngineThirdPartyPrivateStaticDependencies(Target, "Steamworks");
			PublicDefinitions.Add("NOIR_WITH_STEAM=1");
		}
		else
		{
			PublicDefinitions.Add("NOIR_WITH_STEAM=0");
		}
	}
}
