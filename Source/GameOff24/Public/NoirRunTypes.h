// Shared types for the run flow: level list entries, run phases and the level-complete result.

#pragma once

#include "CoreMinimal.h"
#include "UObject/SoftObjectPtr.h"
#include "NoirRankTypes.h"
#include "NoirRunTypes.generated.h"

class UWorld;

/** Where a level's run is. Owned by ANoirGameMode. */
UENUM(BlueprintType)
enum class ENoirRunPhase : uint8
{
	/** Level loaded, timer at 0, waiting for the first key press. */
	WaitingToStart,
	/** Timer running. */
	Running,
	/** Finish reached with the level cleared. Timer stopped. */
	Completed,
	/** Player died. The level restarts shortly. */
	Failed
};

/** How this level's murder case ended (Docs/Features/cases.md). */
UENUM(BlueprintType)
enum class ENoirCaseOutcome : uint8
{
	/** The level has no case. */
	None,
	/** Killer still out there. */
	Open,
	/** You got the killer. */
	Closed,
	/** You killed the wrong one; the killer slipped away. */
	Cold
};

/** One playable level, in play order. Listed in Project Settings > Game > Noir Runner. */
USTRUCT(BlueprintType)
struct FNoirLevelInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level")
	TSoftObjectPtr<UWorld> Map;

	/** Shown in level select and on the start / complete screens. Empty = the map name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level")
	FText DisplayName;

	/** Level select groups levels by chapter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level")
	FText Chapter;

	/** Times to beat for S / A / B / C (seconds). Only S set = the rest follow from it. Unset = DefaultRankTargets. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level")
	FNoirRankTargets RankTargets;

	/** The id saves and leaderboards use: the map's short name, e.g. "L_1-1". */
	FName GetLevelId() const { return FName(*Map.ToSoftObjectPath().GetAssetName()); }

	FText GetDisplayName() const
	{
		return DisplayName.IsEmpty() ? FText::FromName(GetLevelId()) : DisplayName;
	}
};

/** Everything about a finished run. Broadcast by UNoirProgressSubsystem::OnLevelCompleted (leaderboards bind there). */
USTRUCT(BlueprintType)
struct FNoirLevelResult
{
	GENERATED_BODY()

	/** Map short name, e.g. "L_1-1". */
	UPROPERTY(BlueprintReadOnly, Category = "Result")
	FName LevelId;

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	FText LevelName;

	/** Run time in seconds (game time, pauses excluded). */
	UPROPERTY(BlueprintReadOnly, Category = "Result")
	double TimeSeconds = 0.0;

	/** Same time rounded to whole milliseconds, the form Steam leaderboards store. */
	UPROPERTY(BlueprintReadOnly, Category = "Result")
	int32 TimeMilliseconds = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Result")
	int32 EnemiesKilled = 0;

	/** Clues picked up in this run. */
	UPROPERTY(BlueprintReadOnly, Category = "Result")
	int32 CluesFound = 0;

	/** Clues placed in the level. */
	UPROPERTY(BlueprintReadOnly, Category = "Result")
	int32 CluesTotal = 0;

	// ---------- Case (added 2026-12-05; fields above unchanged, the leaderboard binds to them) ----------

	UPROPERTY(BlueprintReadOnly, Category = "Result|Case")
	ENoirCaseOutcome CaseOutcome = ENoirCaseOutcome::None;

	/** The real killer's name (shown on the complete screen, closed or cold). */
	UPROPERTY(BlueprintReadOnly, Category = "Result|Case")
	FText CulpritName;

	/** Seconds a cold case added. Already included in TimeSeconds / TimeMilliseconds. */
	UPROPERTY(BlueprintReadOnly, Category = "Result|Case")
	double PenaltySeconds = 0.0;
};

namespace NoirRun
{
	/** "1:02.345" (m:ss.mmm). Negative shows "--:--.---". */
	GAMEOFF24_API FString FormatTime(double Seconds);

	/** Seconds to whole milliseconds, rounded, clamped to int32. */
	GAMEOFF24_API int32 ToMilliseconds(double Seconds);
}
