// Dev-only console command to test the leaderboard end to end without finishing a level by hand.
//
//   Noir.Leaderboard.Test <seconds> [quit]
//
// Submits <seconds> as a run of the loaded level, opens the leaderboard panel, then takes a
// screenshot of each tab (Global, Around you, Friends) into Saved/LeaderboardTest/ and logs the
// rows. With "quit" it exits afterwards. Steam only runs in Standalone / packaged games, not PIE:
//   UnrealEditor.exe GameOff24.uproject /Game/Levels/Test/L_MoveTest -game -windowed -ResX=1280 -ResY=720
//     -ExecCmds="Noir.Leaderboard.Test 42.5 quit"

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "NoirLeaderboardPanel.h"
#include "NoirLeaderboardSubsystem.h"
#include "NoirWidgets.h"
#include "TimerManager.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogNoirLeaderboardTest, Log, All);

namespace NoirLeaderboardTest
{
	static void LogRows(FName LevelId, ENoirLeaderboardScope Scope, UNoirLeaderboardSubsystem* Leaderboard)
	{
		Leaderboard->QueryLeaderboard(LevelId, Scope, 10, FNoirLeaderboardQueryDone::CreateLambda(
			[LevelId, Scope](const TArray<FNoirLeaderboardEntry>& Entries, bool bOnline)
			{
				UE_LOG(LogNoirLeaderboardTest, Display, TEXT("Rows %s scope %d: online %d, %d rows"),
					*LevelId.ToString(), static_cast<int32>(Scope), bOnline ? 1 : 0, Entries.Num());
				for (const FNoirLeaderboardEntry& Entry : Entries)
				{
					UE_LOG(LogNoirLeaderboardTest, Display, TEXT("  #%d %s %s%s"), Entry.Rank, *Entry.PlayerName,
						*UNoirLeaderboardLibrary::FormatRunTime(Entry.TimeSeconds), Entry.bIsLocalPlayer ? TEXT(" (you)") : TEXT(""));
				}
			}));
	}

	static void Run(const TArray<FString>& Args, UWorld* World)
	{
		UNoirLeaderboardSubsystem* Leaderboard = UNoirLeaderboardSubsystem::Get(World);
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		if (!Leaderboard || !PC)
		{
			UE_LOG(LogNoirLeaderboardTest, Error, TEXT("Noir.Leaderboard.Test: no world, player controller or leaderboard subsystem"));
			return;
		}
		const float Seconds = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 42.5f;
		const bool bQuit = Args.Contains(TEXT("quit"));
		const FName LevelId = UNoirLeaderboardSubsystem::GetCurrentLevelId(World);

		UE_LOG(LogNoirLeaderboardTest, Display, TEXT("Leaderboard test: level %s, time %s, Steam %s"),
			*LevelId.ToString(), *UNoirLeaderboardLibrary::FormatRunTime(Seconds), Leaderboard->IsOnline() ? TEXT("ONLINE") : TEXT("OFFLINE"));
		const bool bNewBest = Leaderboard->SubmitRunTime(LevelId, Seconds);
		UE_LOG(LogNoirLeaderboardTest, Display, TEXT("New local best: %d"), bNewBest ? 1 : 0);

		UNoirLeaderboardPanel* Panel = CreateWidget<UNoirLeaderboardPanel>(PC, UNoirLeaderboardPanel::StaticClass());
		Panel->AddToViewport(100);
		PC->SetShowMouseCursor(true);

		const FString Dir = FPaths::ProjectSavedDir() / TEXT("LeaderboardTest");
		struct FStep { ENoirLeaderboardScope Scope; const TCHAR* Shot; };
		static const FStep Steps[] = {
			{ ENoirLeaderboardScope::Global, TEXT("leaderboard_global.png") },
			{ ENoirLeaderboardScope::AroundPlayer, TEXT("leaderboard_around_you.png") },
			{ ENoirLeaderboardScope::Friends, TEXT("leaderboard_friends.png") },
		};

		// Give the upload time to land (the panel refreshes itself when it does), then switch tabs.
		float Delay = 5.f;
		for (const FStep& Step : Steps)
		{
			TWeakObjectPtr<UNoirLeaderboardPanel> WeakPanel(Panel);
			TWeakObjectPtr<UNoirLeaderboardSubsystem> WeakBoard(Leaderboard);
			FTimerHandle SwitchHandle, ShotHandle;
			World->GetTimerManager().SetTimer(SwitchHandle, FTimerDelegate::CreateWeakLambda(Panel, [WeakPanel, WeakBoard, LevelId, Step]()
			{
				if (WeakPanel.IsValid()) { WeakPanel->SetScope(Step.Scope); }
				if (WeakBoard.IsValid()) { LogRows(LevelId, Step.Scope, WeakBoard.Get()); }
			}), Delay, false);
			World->GetTimerManager().SetTimer(ShotHandle, FTimerDelegate::CreateWeakLambda(Panel, [Dir, Step]()
			{
				FScreenshotRequest::RequestScreenshot(Dir / Step.Shot, /*bShowUI*/ true, /*bAddFilenameSuffix*/ false);
				UE_LOG(LogNoirLeaderboardTest, Display, TEXT("Screenshot %s"), *(Dir / Step.Shot));
			}), Delay + 3.f, false);
			Delay += 4.f;
		}

		if (bQuit)
		{
			FTimerHandle QuitHandle;
			World->GetTimerManager().SetTimer(QuitHandle, FTimerDelegate::CreateWeakLambda(PC, [PC]()
			{
				PC->ConsoleCommand(TEXT("quit"));
			}), Delay + 2.f, false);
		}
	}

	// Noir.Rank.TestComplete <seconds> [<seconds> ...] [quit]: show the level-complete screen with each
	// time in turn (2 s apart) and screenshot it to Saved/LeaderboardTest/rank_<seconds>.png.
	static void RunRankTest(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		if (!PC)
		{
			UE_LOG(LogNoirLeaderboardTest, Error, TEXT("Noir.Rank.TestComplete: no player controller"));
			return;
		}
		const FName LevelId = UNoirLeaderboardSubsystem::GetCurrentLevelId(World);
		const FString Dir = FPaths::ProjectSavedDir() / TEXT("LeaderboardTest");
		float Delay = 1.f;
		for (const FString& Arg : Args)
		{
			if (Arg == TEXT("quit"))
			{
				continue;
			}
			const float Seconds = FCString::Atof(*Arg);
			TWeakObjectPtr<APlayerController> WeakPC(PC);
			FTimerHandle ShowHandle, ShotHandle;
			World->GetTimerManager().SetTimer(ShowHandle, FTimerDelegate::CreateWeakLambda(PC, [WeakPC, LevelId, Seconds]()
			{
				if (!WeakPC.IsValid()) { return; }
				static TWeakObjectPtr<UUserWidget> Previous;
				if (Previous.IsValid()) { Previous->RemoveFromParent(); }
				FNoirLevelResult Result;
				Result.LevelId = LevelId;
				Result.LevelName = FText::FromName(LevelId);
				Result.TimeSeconds = Seconds;
				Result.TimeMilliseconds = UNoirLeaderboardLibrary::SecondsToMs(Seconds);
				UNoirLevelCompleteWidget* Widget = CreateWidget<UNoirLevelCompleteWidget>(WeakPC.Get(), UNoirLevelCompleteWidget::StaticClass());
				Widget->AddToViewport(200 + static_cast<int32>(Seconds));
				Widget->SetResult(Result);
				Previous = Widget;
				const FNoirRankResult Rank = UNoirRankLibrary::GetRankForLevel(LevelId, Seconds);
				UE_LOG(LogNoirLeaderboardTest, Display, TEXT("Rank test %s %.3f s: %s"), *LevelId.ToString(), Seconds,
					*UNoirRankLibrary::DescribeRank(Rank).ToString());
			}), Delay, false);
			World->GetTimerManager().SetTimer(ShotHandle, FTimerDelegate::CreateWeakLambda(PC, [Dir, Seconds]()
			{
				const FString File = Dir / FString::Printf(TEXT("rank_%.1f.png"), Seconds);
				FScreenshotRequest::RequestScreenshot(File, true, false);
				UE_LOG(LogNoirLeaderboardTest, Display, TEXT("Screenshot %s"), *File);
			}), Delay + 1.f, false);
			Delay += 2.f;
		}
		if (Args.Contains(TEXT("quit")))
		{
			FTimerHandle QuitHandle;
			World->GetTimerManager().SetTimer(QuitHandle, FTimerDelegate::CreateWeakLambda(PC, [PC]() { PC->ConsoleCommand(TEXT("quit")); }), Delay + 1.f, false);
		}
	}

	static FAutoConsoleCommandWithWorldAndArgs RankCommand(
		TEXT("Noir.Rank.TestComplete"),
		TEXT("Noir.Rank.TestComplete <seconds> [<seconds> ...] [quit]: show the level-complete screen for each time and screenshot it."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunRankTest));

	static FAutoConsoleCommandWithWorldAndArgs Command(
		TEXT("Noir.Leaderboard.Test"),
		TEXT("Noir.Leaderboard.Test <seconds> [quit]: submit a run time for this level, show the leaderboard, screenshot each tab."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Run));
}

#endif
