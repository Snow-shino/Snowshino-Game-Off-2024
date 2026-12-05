// Lives as long as the game: the level list, moving between levels, saved progress (finished levels,
// clues) and the level-complete event that leaderboards and achievements bind to.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NoirRunTypes.h"
#include "NoirProgressSubsystem.generated.h"

class UNoirClueData;
class UNoirSaveGame;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNoirLevelCompletedEvent, const FNoirLevelResult&, Result);
DECLARE_MULTICAST_DELEGATE_OneParam(FNoirLevelCompletedNative, const FNoirLevelResult&);

UCLASS()
class GAMEOFF24_API UNoirProgressSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** The game instance's progress subsystem (also reachable from editor Python, which has no subsystem getter). */
	UFUNCTION(BlueprintPure, Category = "Noir|Progress", meta = (WorldContext = "WorldContext", DisplayName = "Get Noir Progress"))
	static UNoirProgressSubsystem* Get(const UObject* WorldContext);

	/** Fired once per finished level, before the complete screen opens. Leaderboards bind here. */
	UPROPERTY(BlueprintAssignable, Category = "Noir|Progress")
	FNoirLevelCompletedEvent OnLevelCompleted;

	/** C++ version of OnLevelCompleted. */
	FNoirLevelCompletedNative OnLevelCompletedNative;

	// ---------- Levels ----------

	UFUNCTION(BlueprintPure, Category = "Noir|Progress")
	const TArray<FNoirLevelInfo>& GetLevels() const;

	/** Index of the loaded map in the level list, or INDEX_NONE (test maps, menu). */
	UFUNCTION(BlueprintPure, Category = "Noir|Progress", meta = (WorldContext = "WorldContext"))
	int32 GetCurrentLevelIndex(const UObject* WorldContext) const;

	/** The loaded map's id (short name, e.g. "L_1-1"). Works for maps outside the list too. */
	UFUNCTION(BlueprintPure, Category = "Noir|Progress", meta = (WorldContext = "WorldContext"))
	static FName GetCurrentLevelId(const UObject* WorldContext);

	/** Display name from the level list, else the map name. */
	UFUNCTION(BlueprintPure, Category = "Noir|Progress", meta = (WorldContext = "WorldContext"))
	FText GetCurrentLevelName(const UObject* WorldContext) const;

	UFUNCTION(BlueprintPure, Category = "Noir|Progress")
	bool IsLevelUnlocked(int32 LevelIndex) const;

	UFUNCTION(BlueprintPure, Category = "Noir|Progress")
	bool IsLevelCompleted(FName LevelId) const;

	/** First level not finished yet (for "Play"), or 0 when all are done. */
	UFUNCTION(BlueprintPure, Category = "Noir|Progress")
	int32 GetContinueLevelIndex() const;

	UFUNCTION(BlueprintCallable, Category = "Noir|Progress", meta = (WorldContext = "WorldContext"))
	bool OpenLevelByIndex(const UObject* WorldContext, int32 LevelIndex);

	/** Next level in the list; the main menu after the last one or outside the list. */
	UFUNCTION(BlueprintCallable, Category = "Noir|Progress", meta = (WorldContext = "WorldContext"))
	void OpenNextLevel(const UObject* WorldContext);

	UFUNCTION(BlueprintCallable, Category = "Noir|Progress", meta = (WorldContext = "WorldContext"))
	void RestartCurrentLevel(const UObject* WorldContext);

	UFUNCTION(BlueprintCallable, Category = "Noir|Progress", meta = (WorldContext = "WorldContext"))
	void OpenMainMenu(const UObject* WorldContext);

	// ---------- Clues ----------

	UFUNCTION(BlueprintPure, Category = "Noir|Progress")
	bool HasFoundClue(const UNoirClueData* Clue) const;

	UFUNCTION(BlueprintPure, Category = "Noir|Progress")
	int32 GetFoundClueCount() const;

	// ---------- Called by the game mode ----------

	/** Saves progress from a finished run and broadcasts OnLevelCompleted. */
	void ReportLevelCompleted(const FNoirLevelResult& Result, const TArray<UNoirClueData*>& CluesFound);

	/** Wipes local progress (finished levels, clues). */
	UFUNCTION(BlueprintCallable, Category = "Noir|Progress")
	void ResetProgress();

	static FName GetClueId(const UNoirClueData* Clue);

private:
	void Save();

	UPROPERTY()
	TObjectPtr<UNoirSaveGame> SaveData;

	static const TCHAR* SlotName;
};
