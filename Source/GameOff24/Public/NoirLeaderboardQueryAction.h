// Blueprint node "Query Noir Leaderboard": reads a level's rows (Steam, or your local best offline).

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "NoirLeaderboardTypes.h"
#include "NoirLeaderboardQueryAction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNoirLeaderboardQueryPin, const TArray<FNoirLeaderboardEntry>&, Entries, bool, bOnline);

UCLASS()
class GAMEOFF24_API UNoirLeaderboardQueryAction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	/**
	 * Read a level's leaderboard. Online: Steam rows for the scope. Offline: one row, your local best (or none).
	 * @param Count Global: top N. AroundPlayer: N above and N below you. Friends: ignored.
	 */
	UFUNCTION(BlueprintCallable, Category = "Noir|Leaderboard",
		meta = (BlueprintInternalUseOnly = "true", WorldContext = "WorldContextObject", DisplayName = "Query Noir Leaderboard"))
	static UNoirLeaderboardQueryAction* QueryNoirLeaderboard(const UObject* WorldContextObject, FName LevelId,
		ENoirLeaderboardScope Scope = ENoirLeaderboardScope::Global, int32 Count = 10);

	/** Fires once with the rows. bOnline false = Steam unavailable; rows are local only. */
	UPROPERTY(BlueprintAssignable)
	FNoirLeaderboardQueryPin OnLoaded;

	virtual void Activate() override;

private:
	TWeakObjectPtr<const UObject> WorldContext;
	FName LevelId;
	ENoirLeaderboardScope Scope = ENoirLeaderboardScope::Global;
	int32 Count = 10;
};
