// Local best times. Works with no Steam at all; also remembers times Steam hasn't accepted yet.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "NoirLeaderboardSave.generated.h"

UCLASS()
class GAMEOFF24_API UNoirLeaderboardSave : public USaveGame
{
	GENERATED_BODY()

public:
	/** Level id -> best time in milliseconds. */
	UPROPERTY()
	TMap<FName, int32> BestMs;

	/** Level id -> best time not yet confirmed uploaded to Steam (retried when Steam is up). */
	UPROPERTY()
	TMap<FName, int32> PendingUploadMs;
};
