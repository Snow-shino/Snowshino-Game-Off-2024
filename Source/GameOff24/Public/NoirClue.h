// A clue in the level. Touch it to pick it up; it's saved when you finish the level.
// Replaces the old BP_Clues for levels that use the new player.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NoirClue.generated.h"

class UNoirClueData;
class UPaperFlipbookComponent;
class USoundBase;
class USphereComponent;

UCLASS(Blueprintable)
class GAMEOFF24_API ANoirClue : public AActor
{
	GENERATED_BODY()

public:
	ANoirClue();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clue")
	TObjectPtr<UNoirClueData> Clue;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clue")
	TObjectPtr<USoundBase> PickupSound;

	/** Opacity of a clue you already found in an earlier run (still collectable for 100%). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clue", meta = (ClampMin = "0", ClampMax = "1"))
	float AlreadyFoundOpacity = 0.35f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> PickupSphere;

	/** Set FB_clue here. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPaperFlipbookComponent> Sprite;

	UFUNCTION(BlueprintImplementableEvent, Category = "Clue")
	void OnCollected(AActor* Taker);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
