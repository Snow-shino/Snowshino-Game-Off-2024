// Thin wrapper around ISteamUserStats leaderboards. All Steam headers and calls live in the .cpp.
//
// Steam is initialised by OnlineSubsystemSteam (enabled in GameOff24.uproject, App ID in
// DefaultEngine.ini). If that failed (Steam not running, PIE, no Steam on this platform)
// IsAvailable() is false and the subsystem works from the local save only.
//
// OnlineSubsystemSteam pumps SteamAPI_RunCallbacks on its online thread, so Steam call results
// arrive there; every callback here copies its data and hops back to the game thread before
// calling the TFunction it was given.

#pragma once

#include "CoreMinimal.h"
#include "NoirLeaderboardTypes.h"

class FNoirSteamLeaderboards
{
public:
	using FUploadDone = TFunction<void(bool /*bSuccess*/, int32 /*GlobalRank*/)>;
	using FQueryDone = TFunction<void(bool /*bSuccess*/, TArray<FNoirLeaderboardEntry>&& /*Rows*/)>;

	FNoirSteamLeaderboards();
	~FNoirSteamLeaderboards();

	/** Steam API is up and the user is logged on. */
	bool IsAvailable() const;

	/** Upload a time (ms) to BoardName, creating the board if it doesn't exist. Steam keeps the best. */
	void UploadTime(const FString& BoardName, int32 TimeMs, FUploadDone OnDone);

	/** Download rows. Count meaning matches UNoirLeaderboardSubsystem::QueryLeaderboard. */
	void Query(const FString& BoardName, ENoirLeaderboardScope Scope, int32 Count, FQueryDone OnDone);

	/** Drop in-flight requests; their callbacks won't fire. */
	void CancelAll();

private:
	struct FImpl;
	TSharedPtr<FImpl, ESPMode::ThreadSafe> Impl;
};
