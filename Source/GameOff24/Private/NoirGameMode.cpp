#include "NoirGameMode.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "NoirCaseComponent.h"
#include "NoirCaseData.h"
#include "NoirClue.h"
#include "NoirClueData.h"
#include "NoirEnemy.h"
#include "NoirGameSettings.h"
#include "NoirPlayerController.h"
#include "NoirProgressSubsystem.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogNoirRun, Log, All);

#define LOCTEXT_NAMESPACE "NoirRun"

ANoirGameMode::ANoirGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = false;
	PlayerControllerClass = ANoirPlayerController::StaticClass();
	Case = CreateDefaultSubobject<UNoirCaseComponent>(TEXT("Case"));
}

ANoirGameMode* ANoirGameMode::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetAuthGameMode<ANoirGameMode>() : nullptr;
}

void ANoirGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	// Before any level actor begins play, so suspects can bind as they register.
	Case->LoadCaseForLevel(UNoirProgressSubsystem::GetCurrentLevelId(this));

	// Project Settings > Game > Noir Runner > Player Pawn Class (BP_NoirPlayer) wins over the C++ default,
	// so levels don't each need a Blueprint game mode just to pick the player.
	const TSoftClassPtr<APawn>& PawnSetting = UNoirGameSettings::Get()->PlayerPawnClass;
	if (!PawnSetting.IsNull())
	{
		if (UClass* PawnClass = PawnSetting.LoadSynchronous())
		{
			DefaultPawnClass = PawnClass;
		}
		else
		{
			UE_LOG(LogNoirRun, Error, TEXT("PlayerPawnClass %s in Noir Runner settings did not load."), *PawnSetting.ToString());
		}
	}
}

void ANoirGameMode::BeginPlay()
{
	Super::BeginPlay();
	SetPhase(ENoirRunPhase::WaitingToStart);
	if (!bWaitForStartInput)
	{
		StartRun();
	}
}

void ANoirGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Phase == ENoirRunPhase::Running)
	{
		RunTime += DeltaSeconds;
	}
}

void ANoirGameMode::SetPhase(ENoirRunPhase NewPhase)
{
	Phase = NewPhase;
	OnRunPhaseChanged.Broadcast(Phase);
}

bool ANoirGameMode::HasActiveCase() const
{
	return Case && Case->HasCase() && Case->GetOutcome() != ENoirCaseOutcome::None;
}

int32 ANoirGameMode::GetEnemiesRemaining() const
{
	// The case's killer counts as one enemy until the case is closed or goes cold.
	const int32 KillerLeft = HasActiveCase() && !Case->IsResolved() ? 1 : 0;
	return FMath::Max(0, EnemiesTotal - EnemiesKilled) + KillerLeft;
}

int32 ANoirGameMode::GetEnemiesTotal() const
{
	return EnemiesTotal + (HasActiveCase() ? 1 : 0);
}

bool ANoirGameMode::TryBindSuspect(ANoirEnemy* Enemy)
{
	if (Case && Case->TryBindSuspect(Enemy))
	{
		BroadcastEnemyCount();
		return true;
	}
	return false;
}

bool ANoirGameMode::CanFinish() const
{
	return Phase == ENoirRunPhase::Running && (!bRequireClearToFinish || IsLevelCleared());
}

void ANoirGameMode::StartRun()
{
	if (Phase != ENoirRunPhase::WaitingToStart)
	{
		return;
	}
	RunTime = 0.0;
	Case->BeginCase();
	SetPhase(ENoirRunPhase::Running);
	UE_LOG(LogNoirRun, Log, TEXT("Run started: %d enemies, %d clues."), EnemiesTotal, CluesTotal);
}

bool ANoirGameMode::TryCompleteLevel()
{
	if (Phase == ENoirRunPhase::WaitingToStart)
	{
		StartRun(); // walking into the finish before pressing anything still counts as starting
	}
	if (Phase != ENoirRunPhase::Running)
	{
		return false;
	}
	if (!CanFinish())
	{
		const bool bOnlyKiller = HasActiveCase() && !Case->IsResolved() && EnemiesTotal == EnemiesKilled;
		ShowMessage(bOnlyKiller ? LOCTEXT("KillerLoose", "The killer's still in here. Find them first.")
			: FText::Format(LOCTEXT("NotCleared", "{0} still standing. Clear them first."), FText::AsNumber(GetEnemiesRemaining())));
		return false;
	}

	LastResult = FNoirLevelResult();
	LastResult.LevelId = UNoirProgressSubsystem::GetCurrentLevelId(this);
	if (HasActiveCase())
	{
		LastResult.CaseOutcome = Case->GetOutcome();
		LastResult.CulpritName = Case->GetCulpritName();
		LastResult.PenaltySeconds = Case->GetPenaltySeconds();
	}
	const double FinalTime = RunTime + LastResult.PenaltySeconds;
	LastResult.TimeSeconds = FinalTime;
	LastResult.TimeMilliseconds = NoirRun::ToMilliseconds(FinalTime);
	LastResult.EnemiesKilled = EnemiesKilled;
	LastResult.CluesFound = CluesThisRun.Num();
	LastResult.CluesTotal = CluesTotal;

	SetPhase(ENoirRunPhase::Completed);

	TArray<UNoirClueData*> Clues;
	for (const TObjectPtr<UNoirClueData>& Clue : CluesThisRun)
	{
		Clues.Add(Clue);
	}
	if (UNoirProgressSubsystem* Progress = UNoirProgressSubsystem::Get(this))
	{
		LastResult.LevelName = Progress->GetCurrentLevelName(this);
		Progress->ReportLevelCompleted(LastResult, Clues);
	}
	else
	{
		LastResult.LevelName = FText::FromName(LastResult.LevelId);
	}

	OnLevelCompleted.Broadcast(LastResult);
	return true;
}

void ANoirGameMode::NotifyPlayerDied()
{
	FailRun(LOCTEXT("Dead", "Dead."));
}

void ANoirGameMode::FailRun(const FText& Message)
{
	if (Phase == ENoirRunPhase::Completed || Phase == ENoirRunPhase::Failed)
	{
		return;
	}
	SetPhase(ENoirRunPhase::Failed);
	ShowMessage(Message);
	GetWorldTimerManager().SetTimer(RestartTimer, this, &ANoirGameMode::RestartLevel, FMath::Max(0.01f, RestartDelayAfterDeath));
}

void ANoirGameMode::RestartLevel()
{
	if (UNoirProgressSubsystem* Progress = UNoirProgressSubsystem::Get(this))
	{
		Progress->RestartCurrentLevel(this);
	}
}

void ANoirGameMode::ShowMessage(const FText& Message)
{
	OnGameMessage.Broadcast(Message);
}

void ANoirGameMode::RegisterEnemy(ANoirEnemy* Enemy)
{
	if (!Enemy || CountedEnemies.Contains(Enemy))
	{
		return;
	}
	CountedEnemies.Add(Enemy);
	++EnemiesTotal;
	BroadcastEnemyCount();
}

void ANoirGameMode::NotifyEnemyKilled(ANoirEnemy* Enemy)
{
	FText Message;
	if (Enemy && Enemy->IsSuspect())
	{
		const bool bWasResolved = Case->IsResolved();
		Message = Case->NotifySuspectKilled(Enemy);
		if (!bWasResolved && Case->GetOutcome() == ENoirCaseOutcome::Cold
			&& Case->GetCase() && Case->GetCase()->ColdCasePolicy == ENoirColdCasePolicy::FailRun)
		{
			FailRun(Message);
			return;
		}
	}
	else
	{
		const int32 Index = CountedEnemies.IndexOfByKey(Enemy);
		if (Index == INDEX_NONE)
		{
			return; // not counted toward the clear
		}
		CountedEnemies.RemoveAtSwap(Index);
		++EnemiesKilled;
	}
	BroadcastEnemyCount();

	if (IsLevelCleared() && !bClearAnnounced)
	{
		bClearAnnounced = true;
		Message = Message.IsEmpty() ? LOCTEXT("Cleared", "Room clear. Get to the exit.")
			: FText::Format(LOCTEXT("ClearedAfter", "{0} Get to the exit."), Message);
		OnLevelCleared.Broadcast();
	}
	if (!Message.IsEmpty())
	{
		ShowMessage(Message);
	}
}

void ANoirGameMode::BroadcastEnemyCount()
{
	OnEnemyCountChanged.Broadcast(GetEnemiesRemaining(), EnemiesTotal);
}

void ANoirGameMode::RegisterClue(ANoirClue* Clue)
{
	if (Clue)
	{
		++CluesTotal;
	}
}

bool ANoirGameMode::CollectClue(UNoirClueData* Clue)
{
	if (!Clue || CluesThisRun.Contains(Clue) || Phase == ENoirRunPhase::Completed || Phase == ENoirRunPhase::Failed)
	{
		return false;
	}
	CluesThisRun.Add(Clue);
	OnClueCollected.Broadcast(Clue, CluesThisRun.Num(), CluesTotal);
	// In a case, the clue's point is what it says about the killer (Docs/Features/cases.md).
	const FText Hint = HasActiveCase() ? Case->RevealHint() : FText::GetEmpty();
	ShowMessage(Hint.IsEmpty() ? FText::Format(LOCTEXT("Clue", "Clue: {0}"), Clue->ClueName) : Hint);
	return true;
}


ANoirMenuGameMode::ANoirMenuGameMode()
{
	PlayerControllerClass = ANoirMenuPlayerController::StaticClass();
	DefaultPawnClass = nullptr;
	bStartPlayersAsSpectators = true;
}

#undef LOCTEXT_NAMESPACE
