// The level exit. Walk into it once every enemy is dead to finish the run (ANoirGameMode decides).
// Replaces the old BP_FinishLine for levels that use the new player.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NoirFinishLine.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class GAMEOFF24_API ANoirFinishLine : public AActor
{
	GENERATED_BODY()

public:
	ANoirFinishLine();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> Trigger;

	/** What the player sees (glowing door, light beam). Set the mesh/material in the level or a BP child. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Visual;

	/** Hide Visual until the level is cleared, so "open" reads at a glance. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finish")
	bool bHideVisualWhileLocked = false;

	UFUNCTION(BlueprintPure, Category = "Finish")
	bool IsOpen() const { return bOpen; }

	/** Blueprint polish: sound, light, material change when it opens / locks. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Finish")
	void OnOpenChanged(bool bNowOpen);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleLevelCleared();

	void SetOpen(bool bNewOpen);
	void TryFinish(AActor* Actor);

	bool bOpen = false;
};
