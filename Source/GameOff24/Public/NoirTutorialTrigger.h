// A tutorial tip in the level (replaces the old BP_TutorialSlide, which cast to CBP_Player).
// Walk into it: the game pauses (the run timer counts game time, so it stops too) and the
// player controller shows the tip until Continue. Works with any pawn whose controller is
// an ANoirPlayerController; no cast to a player class.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NoirTutorialTrigger.generated.h"

class USphereComponent;
class UPaperFlipbookComponent;
class URotatingMovementComponent;

UCLASS(Blueprintable)
class GAMEOFF24_API ANoirTutorialTrigger : public AActor
{
	GENERATED_BODY()

public:
	ANoirTutorialTrigger();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial", meta = (MultiLine = true))
	FText Body;

	/** Gone after it was shown once (until the level reloads). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial")
	bool bShowOnce = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> Sphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPaperFlipbookComponent> Sprite;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<URotatingMovementComponent> RotatingMovement;

	/** Sound or effect. Called after the tip was shown. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Tutorial")
	void OnShown(APawn* Viewer);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
