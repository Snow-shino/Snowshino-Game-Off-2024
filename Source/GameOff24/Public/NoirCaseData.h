// A level's murder case: who died, who might have done it, and what each clue can say about the killer.
// One DA_Case_<level> per level, listed in Project Settings > Game > Noir Runner > Cases.
// Suspects are enemies already placed in the level, matched by actor name, so a case never edits the map.
// Rules and the case list: Docs/Features/cases.md.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NoirCaseData.generated.h"

/** Something about a suspect a clue can point at: "horns", "smells of sulphur", "a burnt left hand". */
USTRUCT(BlueprintType)
struct FNoirCaseTrait
{
	GENERATED_BODY()

	/** Referenced by suspects' Traits. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trait")
	FName Id;

	/** Short word shown over a suspect's head ("horns"). Players match clues against it at a glance. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trait")
	FText Label;

	/** What a clue says when it points at this trait. Ends by naming the trait, so it reads at run speed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trait", meta = (MultiLine = true))
	FText HintText;
};

/** One suspect: a placed ANoirEnemy plus who they are. */
USTRUCT(BlueprintType)
struct FNoirCaseSuspect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Suspect")
	FName Id;

	/** Object name of the placed enemy in the level (e.g. "BP_NoirEnemy_C_2"), not its outliner label. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Suspect")
	FName EnemyActorName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Suspect")
	FText DisplayName;

	/** The suspect's sprite is tinted this colour (enemies stay in colour through the B&W post process). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Suspect")
	FLinearColor Tint = FLinearColor::White;

	/** Trait ids from the case's Traits list. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Suspect")
	TArray<FName> Traits;
};

/** What a wrong kill costs (Docs/Features/cases.md). */
UENUM(BlueprintType)
enum class ENoirColdCasePolicy : uint8
{
	/** The run goes on; the final time gets ColdCasePenaltySeconds added. Still ranked. */
	TimePenalty,
	/** The run fails like a death and the level reloads. */
	FailRun
};

UCLASS(BlueprintType)
class GAMEOFF24_API UNoirCaseData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** The level this case belongs to: the map's short name ("L_0-1"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Case")
	FName LevelId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Case")
	FText CaseTitle;

	/** Start screen: who died and how, in two lines. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Case", meta = (MultiLine = true))
	FText Brief;

	/** Complete screen when you got the right one: the lead this gives on your own murder. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Case", meta = (MultiLine = true))
	FText ClosedLine;

	/** Complete screen after a wrong kill. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Case", meta = (MultiLine = true))
	FText ColdLine;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Case")
	TArray<FNoirCaseTrait> Traits;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Case")
	TArray<FNoirCaseSuspect> Suspects;

	// ---------- Rules ----------

	/** On: each run picks the killer from Suspects. Off: FixedCulpritId every run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules")
	bool bRandomCulprit = true;

	/** The killer when bRandomCulprit is off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules")
	FName FixedCulpritId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules")
	ENoirColdCasePolicy ColdCasePolicy = ENoirColdCasePolicy::TimePenalty;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules", meta = (ClampMin = "0", EditCondition = "ColdCasePolicy == ENoirColdCasePolicy::TimePenalty"))
	float ColdCasePenaltySeconds = 10.f;

	/** Once the clues leave one suspect, that one draws a gun and shoots back. Suspects never shoot before that. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules")
	bool bCulpritFightsWhenExposed = true;

	const FNoirCaseTrait* FindTrait(FName TraitId) const
	{
		return Traits.FindByPredicate([TraitId](const FNoirCaseTrait& T) { return T.Id == TraitId; });
	}
};
