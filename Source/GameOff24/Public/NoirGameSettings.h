// Project-wide Noir Runner settings: the level list, the menu map and the default player.
// Edit in Project Settings > Game > Noir Runner (saved to Config/DefaultGame.ini).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "NoirRunTypes.h"
#include "NoirGameSettings.generated.h"

class APawn;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Noir Runner"))
class GAMEOFF24_API UNoirGameSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UNoirGameSettings();

	/** Levels in play order. "Next level" and level select use this list. */
	UPROPERTY(Config, EditAnywhere, Category = "Levels")
	TArray<FNoirLevelInfo> Levels;

	/** Map with the main menu (game mode ANoirMenuGameMode). */
	UPROPERTY(Config, EditAnywhere, Category = "Levels")
	TSoftObjectPtr<UWorld> MainMenuMap;

	/** Rank times for levels that don't set their own RankTargets. */
	UPROPERTY(Config, EditAnywhere, Category = "Levels")
	FNoirRankTargets DefaultRankTargets;

	/** Off: a level unlocks once the one before it is finished. */
	UPROPERTY(Config, EditAnywhere, Category = "Levels")
	bool bUnlockAllLevels = true;

	/** Pawn ANoirGameMode spawns (BP_NoirPlayer). Empty = the game mode's own DefaultPawnClass. */
	UPROPERTY(Config, EditAnywhere, Category = "Player")
	TSoftClassPtr<APawn> PlayerPawnClass;

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	static const UNoirGameSettings* Get() { return GetDefault<UNoirGameSettings>(); }

	/** Index of the level with this id in Levels, or INDEX_NONE. */
	int32 FindLevelIndex(FName LevelId) const;
};
