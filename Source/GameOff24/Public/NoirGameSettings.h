// Project-wide Noir Runner settings: the level list, the menu map and the default player.
// Edit in Project Settings > Game > Noir Runner (saved to Config/DefaultGame.ini).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "NoirRunTypes.h"
#include "NoirGameSettings.generated.h"

class APawn;
class UTexture2D;
class UNoirCaseData;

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

	/** Murder cases, one per level at most (each names its LevelId). Docs/Features/cases.md. */
	UPROPERTY(Config, EditAnywhere, Category = "Cases")
	TArray<TSoftObjectPtr<UNoirCaseData>> Cases;

	/** Pawn ANoirGameMode spawns (BP_NoirPlayer). Empty = the game mode's own DefaultPawnClass. */
	UPROPERTY(Config, EditAnywhere, Category = "Player")
	TSoftClassPtr<APawn> PlayerPawnClass;

	/** Red splatter that wipes over a menu button on hover (transparent PNG, splatter from the left edge,
	 *  about 6.4:1). Source art: AssetArtwork/UI/MenuHoverSplatter.svg. Empty = a plain red block. */
	UPROPERTY(Config, EditAnywhere, Category = "Menu")
	TSoftObjectPtr<UTexture2D> MenuHoverSplatter;

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	static const UNoirGameSettings* Get() { return GetDefault<UNoirGameSettings>(); }

	/** Index of the level with this id in Levels, or INDEX_NONE. */
	int32 FindLevelIndex(FName LevelId) const;
};
