// Level ranks: each level has target times for S / A / B / C; your run time earns the best rank it beats.
// Taylor, 2026-12-05: "per level a certain expectation of seconds and a rank for how fast you got it done."
// Targets are set per level in Project Settings > Game > Noir Runner > Levels (RankTargets), with
// DefaultRankTargets for levels that have none. Pure logic, no state: ranks are derived from times,
// so the best rank is always the rank of the best time (UNoirLeaderboardSubsystem owns best times).

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "NoirRankTypes.generated.h"

UENUM(BlueprintType)
enum class ENoirRank : uint8
{
	/** No targets set, or no time. */
	None,
	D,
	C,
	B,
	A,
	S
};

/** Times (seconds) to beat for each rank. At or under the time earns the rank. 0 = not set. */
USTRUCT(BlueprintType)
struct FNoirRankTargets
{
	GENERATED_BODY()

	/** Fastest rank. If only S is set, the others follow from it: A = S x 1.25, B = S x 1.5, C = S x 2. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rank", meta = (ClampMin = "0", Units = "s"))
	float S = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rank", meta = (ClampMin = "0", Units = "s"))
	float A = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rank", meta = (ClampMin = "0", Units = "s"))
	float B = 0.f;

	/** Slower than C is D (finished). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rank", meta = (ClampMin = "0", Units = "s"))
	float C = 0.f;

	bool IsSet() const { return S > 0.f; }

	/** Fill A/B/C from S where they are 0, and keep them in order (S <= A <= B <= C). */
	FNoirRankTargets Resolved() const;

	/** Target time for a rank (S..C). 0 for D / None. */
	float GetTime(ENoirRank Rank) const;
};

/** What a run earned and what the next rank needs. */
USTRUCT(BlueprintType)
struct FNoirRankResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Rank")
	ENoirRank Rank = ENoirRank::None;

	/** Next better rank (None if already S or no targets). */
	UPROPERTY(BlueprintReadOnly, Category = "Rank")
	ENoirRank NextRank = ENoirRank::None;

	/** Target time for NextRank. */
	UPROPERTY(BlueprintReadOnly, Category = "Rank")
	float NextRankTime = 0.f;

	/** How much faster the run needed to be for NextRank. */
	UPROPERTY(BlueprintReadOnly, Category = "Rank")
	float SecondsToNextRank = 0.f;
};

UCLASS()
class GAMEOFF24_API UNoirRankLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Rank for a time against explicit targets. */
	UFUNCTION(BlueprintPure, Category = "Noir|Rank")
	static FNoirRankResult ComputeRank(const FNoirRankTargets& Targets, float TimeSeconds);

	/** The level's targets (resolved), or the project default if the level has none. */
	UFUNCTION(BlueprintPure, Category = "Noir|Rank")
	static FNoirRankTargets GetRankTargets(FName LevelId);

	/** Rank for a run of a level. */
	UFUNCTION(BlueprintPure, Category = "Noir|Rank")
	static FNoirRankResult GetRankForLevel(FName LevelId, float TimeSeconds);

	/** Rank of your best time on a level (level select). None if you haven't finished it. */
	UFUNCTION(BlueprintPure, Category = "Noir|Rank", meta = (WorldContext = "WorldContextObject"))
	static ENoirRank GetBestRank(const UObject* WorldContextObject, FName LevelId);

	/** "S", "A", ... ; empty for None. */
	UFUNCTION(BlueprintPure, Category = "Noir|Rank")
	static FText RankToText(ENoirRank Rank);

	/** Colour for showing a rank (S gold ... D grey). */
	UFUNCTION(BlueprintPure, Category = "Noir|Rank")
	static FLinearColor RankColor(ENoirRank Rank);

	/** One line for the complete screen: "RANK A  ·  S at 0:40.000 (2.31 s faster)". */
	UFUNCTION(BlueprintPure, Category = "Noir|Rank")
	static FText DescribeRank(const FNoirRankResult& Result);
};
