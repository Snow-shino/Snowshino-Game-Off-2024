#include "NoirLeaderboardSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "NoirLeaderboardSave.h"
#include "NoirSteamLeaderboards.h"

// Level-complete hook. The run flow (UNoirProgressSubsystem) lives on another branch; this
// compiles with or without it, so either PR can merge first.
#if __has_include("NoirProgressSubsystem.h")
#include "NoirProgressSubsystem.h"
#define NOIR_HAS_PROGRESS_SUBSYSTEM 1
#else
#define NOIR_HAS_PROGRESS_SUBSYSTEM 0
#endif

DEFINE_LOG_CATEGORY_STATIC(LogNoirLeaderboard, Log, All);

void UNoirLeaderboardSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Steam = MakeShared<FNoirSteamLeaderboards>();
	LoadOrCreateSave();

#if NOIR_HAS_PROGRESS_SUBSYSTEM
	if (UNoirProgressSubsystem* Progress = Collection.InitializeDependency<UNoirProgressSubsystem>())
	{
		Progress->OnLevelCompletedNative.AddWeakLambda(this, [this](const FNoirLevelResult& Result)
		{
			SubmitRunTime(Result.LevelId, static_cast<float>(Result.TimeSeconds));
		});
	}
	else
	{
		UE_LOG(LogNoirLeaderboard, Warning, TEXT("No UNoirProgressSubsystem: finished levels won't be recorded automatically"));
	}
#endif
	UE_LOG(LogNoirLeaderboard, Log, TEXT("Leaderboard ready: %d local bests, %d pending uploads, Steam %s"),
		Save->BestMs.Num(), Save->PendingUploadMs.Num(), IsOnline() ? TEXT("online") : TEXT("offline"));
	FlushPendingUploads();
}

void UNoirLeaderboardSubsystem::Deinitialize()
{
	if (Steam)
	{
		Steam->CancelAll();
		Steam.Reset();
	}
	Super::Deinitialize();
}

UNoirLeaderboardSubsystem* UNoirLeaderboardSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UNoirLeaderboardSubsystem>() : nullptr;
}

void UNoirLeaderboardSubsystem::LoadOrCreateSave()
{
	if (UGameplayStatics::DoesSaveGameExist(SaveSlotName, 0))
	{
		Save = Cast<UNoirLeaderboardSave>(UGameplayStatics::LoadGameFromSlot(SaveSlotName, 0));
		if (!Save)
		{
			UE_LOG(LogNoirLeaderboard, Warning, TEXT("Save slot '%s' exists but isn't a leaderboard save; starting fresh"), *SaveSlotName);
		}
	}
	if (!Save)
	{
		Save = Cast<UNoirLeaderboardSave>(UGameplayStatics::CreateSaveGameObject(UNoirLeaderboardSave::StaticClass()));
	}
}

void UNoirLeaderboardSubsystem::WriteSave()
{
	if (Save && !UGameplayStatics::SaveGameToSlot(Save, SaveSlotName, 0))
	{
		UE_LOG(LogNoirLeaderboard, Warning, TEXT("Couldn't write save slot '%s'"), *SaveSlotName);
	}
}

bool UNoirLeaderboardSubsystem::SubmitRunTime(FName LevelId, float TimeSeconds)
{
	const int32 Ms = UNoirLeaderboardLibrary::SecondsToMs(TimeSeconds);
	if (LevelId.IsNone() || Ms <= 0 || !Save)
	{
		UE_LOG(LogNoirLeaderboard, Warning, TEXT("SubmitRunTime ignored: level '%s', time %f"), *LevelId.ToString(), TimeSeconds);
		return false;
	}

	const int32* Existing = Save->BestMs.Find(LevelId);
	const bool bNewBest = UNoirLeaderboardLibrary::IsBetterTime(Ms, Existing ? *Existing : 0);
	if (bNewBest)
	{
		Save->BestMs.Add(LevelId, Ms);
		Save->PendingUploadMs.Add(LevelId, Ms);
		WriteSave();
	}
	UE_LOG(LogNoirLeaderboard, Log, TEXT("Run %s: %s%s"), *LevelId.ToString(),
		*UNoirLeaderboardLibrary::FormatRunTime(TimeSeconds), bNewBest ? TEXT(" (new best)") : TEXT(""));

	OnRunSubmitted.Broadcast(LevelId, Ms / 1000.f, bNewBest);
	FlushPendingUploads();
	return bNewBest;
}

bool UNoirLeaderboardSubsystem::SubmitRunTimeForCurrentLevel(const UObject* WorldContextObject, float TimeSeconds)
{
	return SubmitRunTime(GetCurrentLevelId(WorldContextObject), TimeSeconds);
}

bool UNoirLeaderboardSubsystem::GetLocalBestTime(FName LevelId, float& OutSeconds) const
{
	const int32* Ms = Save ? Save->BestMs.Find(LevelId) : nullptr;
	OutSeconds = Ms ? *Ms / 1000.f : 0.f;
	return Ms && *Ms > 0;
}

int32 UNoirLeaderboardSubsystem::GetLastGlobalRank(FName LevelId) const
{
	const int32* Rank = LastGlobalRank.Find(LevelId);
	return Rank ? *Rank : 0;
}

FName UNoirLeaderboardSubsystem::GetCurrentLevelId(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	return World ? UNoirLeaderboardLibrary::LevelIdFromMapName(World->GetMapName()) : NAME_None;
}

bool UNoirLeaderboardSubsystem::IsOnline() const
{
	return Steam && Steam->IsAvailable();
}

void UNoirLeaderboardSubsystem::FlushPendingUploads()
{
	if (!Save || !IsOnline())
	{
		return;
	}
	for (const TPair<FName, int32>& Pending : Save->PendingUploadMs)
	{
		const FName LevelId = Pending.Key;
		const int32 Ms = Pending.Value;
		if (UploadsInFlight.Contains(LevelId))
		{
			continue;
		}
		UploadsInFlight.Add(LevelId);
		TWeakObjectPtr<UNoirLeaderboardSubsystem> WeakThis(this);
		Steam->UploadTime(UNoirLeaderboardLibrary::MakeBoardName(BoardNamePrefix, LevelId), Ms,
			[WeakThis, LevelId, Ms](bool bSuccess, int32 GlobalRank)
			{
				if (UNoirLeaderboardSubsystem* This = WeakThis.Get())
				{
					This->HandleUploadResult(LevelId, Ms, bSuccess, GlobalRank);
				}
			});
	}
}

void UNoirLeaderboardSubsystem::HandleUploadResult(FName LevelId, int32 UploadedMs, bool bSuccess, int32 GlobalRank)
{
	UploadsInFlight.Remove(LevelId);
	if (bSuccess)
	{
		LastGlobalRank.Add(LevelId, GlobalRank);
		// Only clear the queue if a better time didn't arrive while this one was uploading.
		const int32* Pending = Save ? Save->PendingUploadMs.Find(LevelId) : nullptr;
		if (Pending && *Pending == UploadedMs)
		{
			Save->PendingUploadMs.Remove(LevelId);
			WriteSave();
		}
		else if (Pending)
		{
			FlushPendingUploads();
		}
	}
	OnUploadFinished.Broadcast(LevelId, bSuccess, bSuccess ? GlobalRank : 0);
}

void UNoirLeaderboardSubsystem::FillOfflineRows(FName LevelId, TArray<FNoirLeaderboardEntry>& OutRows) const
{
	float Best = 0.f;
	if (GetLocalBestTime(LevelId, Best))
	{
		FNoirLeaderboardEntry& Row = OutRows.AddDefaulted_GetRef();
		Row.Rank = 0;
		Row.PlayerName = NSLOCTEXT("Noir", "LocalBestName", "You").ToString();
		Row.TimeSeconds = Best;
		Row.bIsLocalPlayer = true;
	}
}

void UNoirLeaderboardSubsystem::QueryLeaderboard(FName LevelId, ENoirLeaderboardScope Scope, int32 Count, FNoirLeaderboardQueryDone OnDone)
{
	if (!IsOnline())
	{
		TArray<FNoirLeaderboardEntry> Rows;
		FillOfflineRows(LevelId, Rows);
		OnDone.ExecuteIfBound(Rows, false);
		return;
	}

	FlushPendingUploads();
	TWeakObjectPtr<UNoirLeaderboardSubsystem> WeakThis(this);
	Steam->Query(UNoirLeaderboardLibrary::MakeBoardName(BoardNamePrefix, LevelId), Scope, Count,
		[WeakThis, LevelId, OnDone](bool bSuccess, TArray<FNoirLeaderboardEntry>&& Rows)
		{
			UNoirLeaderboardSubsystem* This = WeakThis.Get();
			if (!bSuccess && This)
			{
				Rows.Reset();
				This->FillOfflineRows(LevelId, Rows);
			}
			OnDone.ExecuteIfBound(Rows, bSuccess);
		});
}

void UNoirLeaderboardSubsystem::ResetLocalTimes()
{
	if (Save)
	{
		Save->BestMs.Empty();
		Save->PendingUploadMs.Empty();
		WriteSave();
	}
	LastGlobalRank.Empty();
}
