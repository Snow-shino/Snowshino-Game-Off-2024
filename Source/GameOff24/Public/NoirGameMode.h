// Owns one level's run: start, timer, enemies left, clues picked up, finish, death and restart.
// Widgets and actors read from here and ask it to act; nothing else stores this state.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NoirRunTypes.h"
#include "NoirGameMode.generated.h"

class ANoirEnemy;
class ANoirClue;
class UNoirClueData;
class UNoirCaseComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNoirRunPhaseChanged, ENoirRunPhase, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNoirEnemyCountChanged, int32, Remaining, int32, Total);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNoirLevelCleared);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FNoirClueCollected, UNoirClueData*, Clue, int32, Found, int32, Total);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNoirRunResult, const FNoirLevelResult&, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNoirGameMessage, const FText&, Message);

UCLASS()
class GAMEOFF24_API ANoirGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ANoirGameMode();

	/** The ANoirGameMode of this world, or null (other game modes, clients). */
	static ANoirGameMode* Get(const UObject* WorldContext);

	// ---------- Tuning ----------

	/** On: the timer waits for the first key press. Off: the run starts on spawn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Run")
	bool bWaitForStartInput = true;

	/** The finish only works once every enemy is dead (Taylor, 2026-12-03). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Run")
	bool bRequireClearToFinish = true;

	/** Seconds between dying and the level reloading. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Run", meta = (ClampMin = "0"))
	float RestartDelayAfterDeath = 0.8f;

	/** This level's murder case (empty if the level has none). Docs/Features/cases.md. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run")
	TObjectPtr<UNoirCaseComponent> Case;

	// ---------- Events ----------

	UPROPERTY(BlueprintAssignable, Category = "Run|Events") FNoirRunPhaseChanged OnRunPhaseChanged;
	UPROPERTY(BlueprintAssignable, Category = "Run|Events") FNoirEnemyCountChanged OnEnemyCountChanged;
	/** Last enemy died: the finish opens. */
	UPROPERTY(BlueprintAssignable, Category = "Run|Events") FNoirLevelCleared OnLevelCleared;
	UPROPERTY(BlueprintAssignable, Category = "Run|Events") FNoirClueCollected OnClueCollected;
	/** Same result UNoirProgressSubsystem::OnLevelCompleted gets; the complete screen opens from here. */
	UPROPERTY(BlueprintAssignable, Category = "Run|Events") FNoirRunResult OnLevelCompleted;
	/** Short message for the HUD ("Clear the room first", "Dead"). */
	UPROPERTY(BlueprintAssignable, Category = "Run|Events") FNoirGameMessage OnGameMessage;

	// ---------- State (read by HUD, enemies, finish line) ----------

	UFUNCTION(BlueprintPure, Category = "Run") ENoirRunPhase GetPhase() const { return Phase; }
	UFUNCTION(BlueprintPure, Category = "Run") bool IsRunning() const { return Phase == ENoirRunPhase::Running; }
	/** Seconds since the run started (pauses excluded). */
	UFUNCTION(BlueprintPure, Category = "Run") double GetRunTime() const { return RunTime; }
	UFUNCTION(BlueprintPure, Category = "Run") int32 GetEnemiesRemaining() const;
	/** Normal enemies plus one for the case's killer, if the level has a case. */
	UFUNCTION(BlueprintPure, Category = "Run") int32 GetEnemiesTotal() const;
	UFUNCTION(BlueprintPure, Category = "Run") bool IsLevelCleared() const { return GetEnemiesRemaining() == 0; }
	UFUNCTION(BlueprintPure, Category = "Run") bool CanFinish() const;
	UFUNCTION(BlueprintPure, Category = "Run") int32 GetCluesFound() const { return CluesThisRun.Num(); }
	UFUNCTION(BlueprintPure, Category = "Run") int32 GetCluesTotal() const { return CluesTotal; }
	UFUNCTION(BlueprintPure, Category = "Run") const FNoirLevelResult& GetLastResult() const { return LastResult; }

	// ---------- Actions ----------

	/** First key press. Does nothing unless waiting to start. */
	UFUNCTION(BlueprintCallable, Category = "Run") void StartRun();
	/** The finish line calls this. Refused (with a message) until the level is cleared. */
	UFUNCTION(BlueprintCallable, Category = "Run") bool TryCompleteLevel();
	/** Player died: run failed, level reloads after RestartDelayAfterDeath. */
	UFUNCTION(BlueprintCallable, Category = "Run") void NotifyPlayerDied();
	/** Reload this level now (the R key). */
	UFUNCTION(BlueprintCallable, Category = "Run") void RestartLevel();
	/** The run fails (death, or a cold case under the FailRun rule): message, then the level reloads. */
	UFUNCTION(BlueprintCallable, Category = "Run") void FailRun(const FText& Message);

	UFUNCTION(BlueprintCallable, Category = "Run") void ShowMessage(const FText& Message);

	// ---------- Registration (enemies and clues call these themselves) ----------

	void RegisterEnemy(ANoirEnemy* Enemy);
	/** True if the enemy is one of the case's suspects (then don't RegisterEnemy it). */
	bool TryBindSuspect(ANoirEnemy* Enemy);
	void NotifyEnemyKilled(ANoirEnemy* Enemy);
	void RegisterClue(ANoirClue* Clue);
	/** Returns false if this clue was already taken this run. */
	bool CollectClue(UNoirClueData* Clue);

	// AGameModeBase
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	void SetPhase(ENoirRunPhase NewPhase);
	void BroadcastEnemyCount();
	bool HasActiveCase() const;
	void CheckCleared();

	ENoirRunPhase Phase = ENoirRunPhase::WaitingToStart;
	double RunTime = 0.0;

	TArray<TWeakObjectPtr<ANoirEnemy>> CountedEnemies;
	int32 EnemiesTotal = 0;
	int32 EnemiesKilled = 0;

	int32 CluesTotal = 0;
	UPROPERTY() TArray<TObjectPtr<UNoirClueData>> CluesThisRun;

	bool bClearAnnounced = false;

	FNoirLevelResult LastResult;
	FTimerHandle RestartTimer;
};

/** Main menu map: no player, ANoirMenuPlayerController shows the menu. */
UCLASS()
class GAMEOFF24_API ANoirMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ANoirMenuGameMode();
};
