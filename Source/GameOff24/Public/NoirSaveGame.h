// Local progress: finished levels and clues found. Best times are NOT here: the leaderboard
// subsystem owns them (one owner per mechanic, see Docs/ARCHITECTURE.md).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "NoirSaveGame.generated.h"

UCLASS()
class GAMEOFF24_API UNoirSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** Level ids (map short names) finished at least once. */
	UPROPERTY(SaveGame)
	TSet<FName> CompletedLevels;

	/** Clue ids (clue Data Asset names) found in a finished run. */
	UPROPERTY(SaveGame)
	TSet<FName> FoundClues;
};
