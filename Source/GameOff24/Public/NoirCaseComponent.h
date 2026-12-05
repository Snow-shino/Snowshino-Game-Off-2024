// Runs this level's murder case: picks the killer, turns clues into hints that clear suspects,
// and decides Closed (right kill) or Cold (wrong kill). Lives on ANoirGameMode; the only owner of case state.
// Rules: Docs/Features/cases.md.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Math/RandomStream.h"
#include "NoirRunTypes.h"
#include "NoirCaseComponent.generated.h"

class ANoirEnemy;
class UNoirCaseData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNoirCaseChanged);

UCLASS(ClassGroup = (Noir))
class GAMEOFF24_API UNoirCaseComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNoirCaseComponent();

	/** Fires whenever suspects, hints or the outcome change (HUD refresh). */
	UPROPERTY(BlueprintAssignable, Category = "Case") FNoirCaseChanged OnCaseChanged;

	/** Finds this level's case in the Noir Runner settings. Called by the game mode in InitGame. */
	void LoadCaseForLevel(FName LevelId);

	/** An enemy is starting play. True if it is one of this case's suspects (then it doesn't count as a normal enemy). */
	bool TryBindSuspect(ANoirEnemy* Enemy);

	/** The run starts: pick the killer. */
	void BeginCase();

	/** A clue was picked up: returns the hint to show (empty if there is no case). */
	FText RevealHint();

	/** A suspect died. Returns the message to show. */
	FText NotifySuspectKilled(ANoirEnemy* Enemy);

	UFUNCTION(BlueprintPure, Category = "Case") bool HasCase() const { return Case != nullptr && Bound.Num() > 0; }
	UFUNCTION(BlueprintPure, Category = "Case") const UNoirCaseData* GetCase() const { return Case; }
	UFUNCTION(BlueprintPure, Category = "Case") ENoirCaseOutcome GetOutcome() const { return Outcome; }
	/** Open, or Closed/Cold: the killer no longer needs to die for the exit. */
	UFUNCTION(BlueprintPure, Category = "Case") bool IsResolved() const { return Outcome == ENoirCaseOutcome::Closed || Outcome == ENoirCaseOutcome::Cold; }
	/** Suspects the clues haven't cleared yet (alive or not). */
	UFUNCTION(BlueprintPure, Category = "Case") int32 GetSuspectsLeft() const;
	UFUNCTION(BlueprintPure, Category = "Case") int32 GetSuspectsTotal() const { return Bound.Num(); }
	/** Short labels of the traits the clues revealed so far ("horns", "burnt hand"). */
	UFUNCTION(BlueprintPure, Category = "Case") TArray<FText> GetRevealedTraitLabels() const;
	UFUNCTION(BlueprintPure, Category = "Case") FText GetCulpritName() const;
	/** For tests and debug views only; the HUD never shows who it is before the clues do. */
	UFUNCTION(BlueprintPure, Category = "Case") ANoirEnemy* GetCulpritEnemy() const;
	UFUNCTION(BlueprintPure, Category = "Case") bool IsCulpritExposed() const { return bExposed; }
	/** Seconds the cold case adds to the final time (0 unless Cold with the TimePenalty rule). */
	UFUNCTION(BlueprintPure, Category = "Case") float GetPenaltySeconds() const;

	/** Debug/tests: force the killer by suspect id for the next BeginCase (console: noir.Case.Culprit <id>). */
	UFUNCTION(BlueprintCallable, Category = "Case") void SetForcedCulprit(FName SuspectId) { ForcedCulpritId = SuspectId; }

private:
	struct FBoundSuspect
	{
		int32 SuspectIndex = INDEX_NONE;
		TWeakObjectPtr<ANoirEnemy> Enemy;
		bool bCleared = false;
		bool bDead = false;
	};

	FBoundSuspect* FindBound(const ANoirEnemy* Enemy);
	void ClearSuspect(FBoundSuspect& S);
	void ExposeCulpritIfAlone();
	void CulpritFlees();

	UPROPERTY() TObjectPtr<UNoirCaseData> Case;
	TArray<FBoundSuspect> Bound;
	int32 Culprit = INDEX_NONE; // index into Bound
	TArray<FName> RevealedTraits;
	ENoirCaseOutcome Outcome = ENoirCaseOutcome::None;
	bool bExposed = false;
	FName ForcedCulpritId;
	FRandomStream Random;
};

namespace NoirCase
{
	/**
	 * The culprit trait a new clue should reveal: one not revealed yet that clears the most uncleared innocents
	 * (ties broken by Random). INDEX_NONE if the culprit has no unrevealed trait. Pure, for tests.
	 * SuspectTraits[i] = traits of suspect i; Cleared[i] = already cleared.
	 */
	GAMEOFF24_API int32 PickHintTrait(const TArray<TArray<FName>>& SuspectTraits, int32 CulpritIndex,
		const TArray<bool>& Cleared, const TArray<FName>& Revealed, FRandomStream& Random, FName& OutTrait);
}
