// A card lying in the level. Place by hand; it's gone once taken (unless bRespawns).
// Works with anything that has a UNoirCardComponent, no cast to a player class.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NoirCardPickup.generated.h"

class UNoirCardData;
class USphereComponent;
class UPaperSpriteComponent;
class URotatingMovementComponent;

UCLASS(Blueprintable)
class GAMEOFF24_API ANoirCardPickup : public AActor
{
	GENERATED_BODY()

public:
	ANoirCardPickup();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup", meta = (ExposeOnSpawn = true))
	TObjectPtr<UNoirCardData> Card;

	/** Off for normal levels (hand-placed, one per spot). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	bool bRespawns = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup", meta = (EditCondition = "bRespawns", ClampMin = "0"))
	float RespawnDelay = 5.f;

	/** Tutorial pickups: on pickup the game pauses and shows the card's CardName + TutorialDesc (ANoirPlayerController::ShowTutorial). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	bool bShowTutorial = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> PickupSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPaperSpriteComponent> Sprite;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<URotatingMovementComponent> RotatingMovement;

	/** Sound, effect, tutorial card. Called after the card was taken. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Pickup")
	void OnPickedUp(AActor* Taker);

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void SetAvailable(bool bAvailable);
	void Respawn();

	FTimerHandle RespawnTimer;
};
