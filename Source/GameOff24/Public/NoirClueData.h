// A clue: what it is and what the detective learns. Same fields as the old PDA_Clues.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NoirClueData.generated.h"

class UPaperSprite;

UCLASS(BlueprintType)
class GAMEOFF24_API UNoirClueData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clue")
	FText ClueName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clue", meta = (MultiLine = true))
	FText ClueDescription;

	/** Shown on the clue screens. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clue")
	TObjectPtr<UPaperSprite> ClueArt;
};
