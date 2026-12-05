// The one owner of the leaderboard (AGENTS.md: one owner per mechanic).
//
// - Keeps each level's best time in a local save, so it works with no Steam at all.
// - When Steam is running, uploads bests to a Steam leaderboard per level ("KeepBest", ascending,
//   shown as a time) and reads Global / Around Player / Friends rows back.
// - Times Steam hasn't accepted yet stay queued in the save and are retried later.
//
// The run flow (game mode / finish line) calls SubmitRunTime when a level is finished; this class
// never reads the timer itself. Widgets call QueryLeaderboard (or use UNoirLeaderboardQueryAction).
// Steam setup and what Taylor must create in Steamworks: Docs/Features/leaderboard.md.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NoirLeaderboardTypes.h"
#include "NoirLeaderboardSubsystem.generated.h"

class UNoirLeaderboardSave;
class FNoirSteamLeaderboards;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FNoirRunSubmitted, FName, LevelId, float, TimeSeconds, bool, bNewLocalBest);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FNoirUploadFinished, FName, LevelId, bool, bSuccess, int32, GlobalRank);

/** Result callback for QueryLeaderboard. bOnline = rows came from Steam; otherwise one local-best row (or none). */
DECLARE_DELEGATE_TwoParams(FNoirLeaderboardQueryDone, const TArray<FNoirLeaderboardEntry>& /*Entries*/, bool /*bOnline*/);

UCLASS(Config = Game)
class GAMEOFF24_API UNoirLeaderboardSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static UNoirLeaderboardSubsystem* Get(const UObject* WorldContextObject);

	/**
	 * Record a finished run. Saves it locally if it beats your best and queues it for Steam.
	 * @return true if it is a new local best.
	 */
	UFUNCTION(BlueprintCallable, Category = "Noir|Leaderboard")
	bool SubmitRunTime(FName LevelId, float TimeSeconds);

	/** SubmitRunTime for the level that is loaded now (id = map name, e.g. "L_1-1"). */
	UFUNCTION(BlueprintCallable, Category = "Noir|Leaderboard", meta = (WorldContext = "WorldContextObject"))
	bool SubmitRunTimeForCurrentLevel(const UObject* WorldContextObject, float TimeSeconds);

	/** Your best time on this machine. False if you have none. */
	UFUNCTION(BlueprintCallable, Category = "Noir|Leaderboard")
	bool GetLocalBestTime(FName LevelId, float& OutSeconds) const;

	/** Your global Steam rank from the last upload this session (0 = unknown / offline). */
	UFUNCTION(BlueprintPure, Category = "Noir|Leaderboard")
	int32 GetLastGlobalRank(FName LevelId) const;

	/** Level id for the map that is loaded now. */
	UFUNCTION(BlueprintPure, Category = "Noir|Leaderboard", meta = (WorldContext = "WorldContextObject"))
	static FName GetCurrentLevelId(const UObject* WorldContextObject);

	/** True when Steam is running and signed in, so online rows and uploads work. */
	UFUNCTION(BlueprintPure, Category = "Noir|Leaderboard")
	bool IsOnline() const;

	/** Read rows. Count: Global = top N, AroundPlayer = N above and N below you, Friends ignores it. */
	void QueryLeaderboard(FName LevelId, ENoirLeaderboardScope Scope, int32 Count, FNoirLeaderboardQueryDone OnDone);

	/** Retry uploading any times Steam hasn't accepted yet. Called automatically; safe to call any time. */
	UFUNCTION(BlueprintCallable, Category = "Noir|Leaderboard")
	void FlushPendingUploads();

	/** Wipe local bests and pending uploads (debug / options menu). Does not touch Steam. */
	UFUNCTION(BlueprintCallable, Category = "Noir|Leaderboard")
	void ResetLocalTimes();

	UPROPERTY(BlueprintAssignable, Category = "Noir|Leaderboard")
	FNoirRunSubmitted OnRunSubmitted;

	UPROPERTY(BlueprintAssignable, Category = "Noir|Leaderboard")
	FNoirUploadFinished OnUploadFinished;

	/** Steam board name = prefix + level id. Prefixed so the shared test App ID 480 doesn't collide with other games. */
	UPROPERTY(Config, EditAnywhere, Category = "Leaderboard")
	FString BoardNamePrefix = TEXT("NoirRunner_");

	UPROPERTY(Config, EditAnywhere, Category = "Leaderboard")
	FString SaveSlotName = TEXT("NoirLeaderboard");

private:
	void LoadOrCreateSave();
	void WriteSave();
	void FillOfflineRows(FName LevelId, TArray<FNoirLeaderboardEntry>& OutRows) const;
	void HandleUploadResult(FName LevelId, int32 UploadedMs, bool bSuccess, int32 GlobalRank);

	UPROPERTY(Transient)
	TObjectPtr<UNoirLeaderboardSave> Save;

	/** Steam backend; null on platforms without Steam. Steam headers stay out of this file. */
	TSharedPtr<FNoirSteamLeaderboards> Steam;

	/** Rank Steam reported on the last upload, per level (session only). */
	TMap<FName, int32> LastGlobalRank;

	/** Levels with an upload in flight, so a flush doesn't double-send. */
	TSet<FName> UploadsInFlight;
};
