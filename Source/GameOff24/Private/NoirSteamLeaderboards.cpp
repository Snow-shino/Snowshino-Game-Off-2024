#include "NoirSteamLeaderboards.h"

#include "Async/Async.h"
#include "HAL/CriticalSection.h"
#include "Misc/ScopeLock.h"

#ifndef NOIR_WITH_STEAM
#define NOIR_WITH_STEAM 0
#endif

#if NOIR_WITH_STEAM
#include "OnlineSubsystem.h"
THIRD_PARTY_INCLUDES_START
#include "steam/steam_api.h"
THIRD_PARTY_INCLUDES_END
#endif

DEFINE_LOG_CATEGORY_STATIC(LogNoirSteamBoards, Log, All);

#if NOIR_WITH_STEAM

namespace NoirSteam
{
	// One pending Steam call result. Lives in FImpl::Requests until its result reaches the game thread.
	struct FRequestBase
	{
		virtual ~FRequestBase() = default;
	};

	template <typename TResult>
	struct TRequest : FRequestBase
	{
		CCallResult<TRequest<TResult>, TResult> Call;
		// Runs on whatever thread pumps Steam callbacks (OnlineSubsystemSteam's online thread).
		TFunction<void(const TResult&, bool /*bIOFailure*/)> OnResult;

		void Handle(TResult* Result, bool bIOFailure)
		{
			if (OnResult)
			{
				OnResult(*Result, bIOFailure);
			}
		}
	};
}

struct FNoirSteamLeaderboards::FImpl : public TSharedFromThis<FImpl, ESPMode::ThreadSafe>
{
	FCriticalSection Lock;
	TArray<TUniquePtr<NoirSteam::FRequestBase>> Requests;
	TMap<FString, SteamLeaderboard_t> BoardHandles;

	template <typename TResult>
	void Start(SteamAPICall_t Handle, TFunction<void(const TResult&, bool)> OnResult)
	{
		if (Handle == k_uAPICallInvalid)
		{
			TResult Empty{};
			OnResult(Empty, true);
			return;
		}
		auto* Request = new NoirSteam::TRequest<TResult>();
		Request->OnResult = MoveTemp(OnResult);
		FScopeLock ScopeLock(&Lock);
		Requests.Emplace(Request);
		Request->Call.Set(Handle, Request, &NoirSteam::TRequest<TResult>::Handle);
	}

	// Called on the game thread once a request's result has been handled.
	void Forget(const NoirSteam::FRequestBase* Request)
	{
		FScopeLock ScopeLock(&Lock);
		Requests.RemoveAll([Request](const TUniquePtr<NoirSteam::FRequestBase>& Item) { return Item.Get() == Request; });
	}

	bool FindCachedBoard(const FString& Name, SteamLeaderboard_t& Out)
	{
		FScopeLock ScopeLock(&Lock);
		if (const SteamLeaderboard_t* Found = BoardHandles.Find(Name))
		{
			Out = *Found;
			return true;
		}
		return false;
	}

	void CacheBoard(const FString& Name, SteamLeaderboard_t Board)
	{
		FScopeLock ScopeLock(&Lock);
		BoardHandles.Add(Name, Board);
	}

	/** Find (or create) a board, then call Next on the Steam callback thread with its handle (0 = failed / missing). */
	void WithBoard(const FString& Name, bool bCreate, TFunction<void(SteamLeaderboard_t)> Next)
	{
		SteamLeaderboard_t Cached = 0;
		if (FindCachedBoard(Name, Cached))
		{
			Next(Cached);
			return;
		}
		ISteamUserStats* Stats = SteamUserStats();
		if (!Stats)
		{
			Next(0);
			return;
		}
		const FTCHARToUTF8 NameUtf8(*Name);
		const SteamAPICall_t Call = bCreate
			? Stats->FindOrCreateLeaderboard(NameUtf8.Get(), k_ELeaderboardSortMethodAscending, k_ELeaderboardDisplayTypeTimeMilliSeconds)
			: Stats->FindLeaderboard(NameUtf8.Get());

		TWeakPtr<FImpl, ESPMode::ThreadSafe> WeakThis = AsShared();
		Start<LeaderboardFindResult_t>(Call, [WeakThis, Name, Next = MoveTemp(Next)](const LeaderboardFindResult_t& Result, bool bIOFailure)
		{
			const bool bFound = !bIOFailure && Result.m_bLeaderboardFound && Result.m_hSteamLeaderboard != 0;
			if (bFound)
			{
				if (TSharedPtr<FImpl, ESPMode::ThreadSafe> Pinned = WeakThis.Pin())
				{
					Pinned->CacheBoard(Name, Result.m_hSteamLeaderboard);
				}
			}
			else
			{
				UE_LOG(LogNoirSteamBoards, Log, TEXT("Leaderboard '%s' not found (io failure: %d)"), *Name, bIOFailure ? 1 : 0);
			}
			Next(bFound ? Result.m_hSteamLeaderboard : 0);
		});
	}

	// Steam call results finish on the online thread; hop to the game thread for the caller and cleanup.
	template <typename TFunc>
	static void ToGameThread(TFunc&& Func)
	{
		AsyncTask(ENamedThreads::GameThread, Forward<TFunc>(Func));
	}
};

FNoirSteamLeaderboards::FNoirSteamLeaderboards()
	: Impl(MakeShared<FImpl, ESPMode::ThreadSafe>())
{
}

FNoirSteamLeaderboards::~FNoirSteamLeaderboards()
{
	CancelAll();
}

bool FNoirSteamLeaderboards::IsAvailable() const
{
	// OnlineSubsystemSteam only keeps its instance if SteamAPI_Init succeeded.
	if (!IOnlineSubsystem::DoesInstanceExist(FName(TEXT("STEAM"))))
	{
		return false;
	}
	return SteamUserStats() != nullptr && SteamUser() != nullptr && SteamUser()->BLoggedOn();
}

void FNoirSteamLeaderboards::CancelAll()
{
	if (Impl)
	{
		FScopeLock ScopeLock(&Impl->Lock);
		Impl->Requests.Empty(); // CCallResult destructors unregister from Steam.
	}
}

void FNoirSteamLeaderboards::UploadTime(const FString& BoardName, int32 TimeMs, FUploadDone OnDone)
{
	TWeakPtr<FImpl, ESPMode::ThreadSafe> WeakImpl = Impl;
	auto Finish = [OnDone](bool bSuccess, int32 Rank)
	{
		FImpl::ToGameThread([OnDone, bSuccess, Rank]() { if (OnDone) { OnDone(bSuccess, Rank); } });
	};

	if (!IsAvailable() || TimeMs <= 0)
	{
		Finish(false, 0);
		return;
	}

	Impl->WithBoard(BoardName, /*bCreate*/ true, [WeakImpl, BoardName, TimeMs, Finish](SteamLeaderboard_t Board)
	{
		TSharedPtr<FImpl, ESPMode::ThreadSafe> Pinned = WeakImpl.Pin();
		ISteamUserStats* Stats = SteamUserStats();
		if (!Pinned || !Stats || Board == 0)
		{
			Finish(false, 0);
			return;
		}
		const SteamAPICall_t Call = Stats->UploadLeaderboardScore(Board, k_ELeaderboardUploadScoreMethodKeepBest, TimeMs, nullptr, 0);
		Pinned->Start<LeaderboardScoreUploaded_t>(Call, [BoardName, TimeMs, Finish](const LeaderboardScoreUploaded_t& Result, bool bIOFailure)
		{
			const bool bOk = !bIOFailure && Result.m_bSuccess;
			UE_LOG(LogNoirSteamBoards, Log, TEXT("Upload %d ms to '%s': %s (rank %d, changed %d)"),
				TimeMs, *BoardName, bOk ? TEXT("ok") : TEXT("FAILED"), Result.m_nGlobalRankNew, Result.m_bScoreChanged);
			Finish(bOk, bOk ? Result.m_nGlobalRankNew : 0);
		});
	});
}

void FNoirSteamLeaderboards::Query(const FString& BoardName, ENoirLeaderboardScope Scope, int32 Count, FQueryDone OnDone)
{
	TWeakPtr<FImpl, ESPMode::ThreadSafe> WeakImpl = Impl;
	auto Finish = [OnDone](bool bSuccess, TArray<FNoirLeaderboardEntry>&& Rows)
	{
		FImpl::ToGameThread([OnDone, bSuccess, Rows = MoveTemp(Rows)]() mutable { if (OnDone) { OnDone(bSuccess, MoveTemp(Rows)); } });
	};

	if (!IsAvailable())
	{
		Finish(false, {});
		return;
	}

	Count = FMath::Clamp(Count, 1, 100);
	ELeaderboardDataRequest Request = k_ELeaderboardDataRequestGlobal;
	int32 RangeStart = 1;
	int32 RangeEnd = Count;
	switch (Scope)
	{
	case ENoirLeaderboardScope::AroundPlayer:
		Request = k_ELeaderboardDataRequestGlobalAroundUser;
		RangeStart = -Count;
		RangeEnd = Count;
		break;
	case ENoirLeaderboardScope::Friends:
		Request = k_ELeaderboardDataRequestFriends;
		RangeStart = 0;
		RangeEnd = 0;
		break;
	default:
		break;
	}

	// Reading never creates a board: a level nobody has finished just has no rows.
	Impl->WithBoard(BoardName, /*bCreate*/ false, [WeakImpl, Request, RangeStart, RangeEnd, Finish](SteamLeaderboard_t Board)
	{
		TSharedPtr<FImpl, ESPMode::ThreadSafe> Pinned = WeakImpl.Pin();
		ISteamUserStats* Stats = SteamUserStats();
		if (!Pinned || !Stats)
		{
			Finish(false, {});
			return;
		}
		if (Board == 0)
		{
			Finish(true, {}); // board doesn't exist yet: online, but empty
			return;
		}
		const SteamAPICall_t Call = Stats->DownloadLeaderboardEntries(Board, Request, RangeStart, RangeEnd);
		Pinned->Start<LeaderboardScoresDownloaded_t>(Call, [Finish](const LeaderboardScoresDownloaded_t& Result, bool bIOFailure)
		{
			TArray<FNoirLeaderboardEntry> Rows;
			ISteamUserStats* StatsNow = SteamUserStats();
			ISteamFriends* Friends = SteamFriends();
			if (bIOFailure || !StatsNow)
			{
				Finish(false, MoveTemp(Rows));
				return;
			}
			const CSteamID Me = SteamUser() ? SteamUser()->GetSteamID() : CSteamID();
			// Read entries here: the handle is only valid inside this callback.
			for (int32 Index = 0; Index < Result.m_cEntryCount; ++Index)
			{
				LeaderboardEntry_t Entry;
				if (!StatsNow->GetDownloadedLeaderboardEntry(Result.m_hSteamLeaderboardEntries, Index, &Entry, nullptr, 0))
				{
					continue;
				}
				FNoirLeaderboardEntry& Row = Rows.AddDefaulted_GetRef();
				Row.Rank = Entry.m_nGlobalRank;
				Row.TimeSeconds = Entry.m_nScore / 1000.f;
				Row.bIsLocalPlayer = Entry.m_steamIDUser == Me;
				Row.PlayerId = FString::Printf(TEXT("%llu"), Entry.m_steamIDUser.ConvertToUint64());
				if (Friends)
				{
					// Unknown names come back as "[unknown]"; ask Steam so the next refresh has them.
					Friends->RequestUserInformation(Entry.m_steamIDUser, /*bRequireNameOnly*/ true);
					Row.PlayerName = UTF8_TO_TCHAR(Friends->GetFriendPersonaName(Entry.m_steamIDUser));
				}
			}
			Finish(true, MoveTemp(Rows));
		});
	});
}

#else // !NOIR_WITH_STEAM: platforms without Steam. Everything reports "not available".

struct FNoirSteamLeaderboards::FImpl {};

FNoirSteamLeaderboards::FNoirSteamLeaderboards() {}
FNoirSteamLeaderboards::~FNoirSteamLeaderboards() {}
bool FNoirSteamLeaderboards::IsAvailable() const { return false; }
void FNoirSteamLeaderboards::CancelAll() {}

void FNoirSteamLeaderboards::UploadTime(const FString&, int32, FUploadDone OnDone)
{
	AsyncTask(ENamedThreads::GameThread, [OnDone]() { if (OnDone) { OnDone(false, 0); } });
}

void FNoirSteamLeaderboards::Query(const FString&, ENoirLeaderboardScope, int32, FQueryDone OnDone)
{
	AsyncTask(ENamedThreads::GameThread, [OnDone]() { if (OnDone) { OnDone(false, {}); } });
}

#endif
