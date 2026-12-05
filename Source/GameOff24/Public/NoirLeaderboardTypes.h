// Shared types for the per-level best-time leaderboard (local save + Steam).

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "NoirLeaderboardTypes.generated.h"

/** Which slice of a level's leaderboard to show. */
UENUM(BlueprintType)
enum class ENoirLeaderboardScope : uint8
{
	/** The fastest players in the world (rank 1 down). */
	Global,
	/** Players just above and below you. Empty until you have posted a time. */
	AroundPlayer,
	/** You and your Steam friends. */
	Friends
};

/** One row of a leaderboard. Offline, the only row is your local best with Rank 0. */
USTRUCT(BlueprintType)
struct FNoirLeaderboardEntry
{
	GENERATED_BODY()

	/** 1-based global rank. 0 = no online rank (offline / local best only). */
	UPROPERTY(BlueprintReadOnly, Category = "Leaderboard")
	int32 Rank = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Leaderboard")
	FString PlayerName;

	UPROPERTY(BlueprintReadOnly, Category = "Leaderboard")
	float TimeSeconds = 0.f;

	/** True for the row that is the person playing. */
	UPROPERTY(BlueprintReadOnly, Category = "Leaderboard")
	bool bIsLocalPlayer = false;

	/** Steam ID as text (empty offline). */
	UPROPERTY(BlueprintReadOnly, Category = "Leaderboard")
	FString PlayerId;
};

/** Pure helpers. Kept free of Steam so they can be unit tested. */
UCLASS()
class GAMEOFF24_API UNoirLeaderboardLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Seconds -> whole milliseconds (the leaderboard score). Negative or NaN -> 0. */
	static int32 SecondsToMs(float Seconds);

	/** "1:05.250" style, or "0:09.000". Hours roll into minutes. */
	UFUNCTION(BlueprintPure, Category = "Noir|Leaderboard")
	static FString FormatRunTime(float Seconds);

	/** True if NewMs should replace the stored best (lower time wins; 0 / missing = no best yet). */
	static bool IsBetterTime(int32 NewMs, int32 ExistingBestMs);

	/** Level id from a map package or object path: "/Game/Levels/Ch1/L_1-1.L_1-1" -> "L_1-1". Strips PIE prefixes. */
	UFUNCTION(BlueprintPure, Category = "Noir|Leaderboard")
	static FName LevelIdFromMapName(const FString& MapName);

	/** Steam leaderboard name for a level: Prefix + LevelId. Steam allows 128 chars. */
	static FString MakeBoardName(const FString& Prefix, FName LevelId);
};
