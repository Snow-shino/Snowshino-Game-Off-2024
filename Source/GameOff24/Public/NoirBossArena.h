// The boss's room: a trigger box that starts the fight when the player walks in, plus the spots
// the boss moves between (BossPoints) and where its minions come up (MinionPoints).
// Drag the diamond handles in the viewport to place the points. Docs/Features/bosses.md.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NoirBossArena.generated.h"

class UBoxComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNoirArenaEntered);

UCLASS(Blueprintable)
class GAMEOFF24_API ANoirBossArena : public AActor
{
	GENERATED_BODY()

public:
	ANoirBossArena();

	/** Walk into this to start the fight. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> Trigger;

	/** Where the boss stands; it jumps to another one when hit (relative to the arena). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena", meta = (MakeEditWidget))
	TArray<FVector> BossPoints;

	/** Where summoned minions come up (relative). Empty = a circle around the boss. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena", meta = (MakeEditWidget))
	TArray<FVector> MinionPoints;

	/** Fires once, the first time the player enters during a run. */
	UPROPERTY(BlueprintAssignable, Category = "Arena") FNoirArenaEntered OnPlayerEntered;

	UFUNCTION(BlueprintPure, Category = "Arena") bool HasPlayerEntered() const { return bEntered; }

	UFUNCTION(BlueprintPure, Category = "Arena") FVector GetBossPoint(int32 Index) const;
	UFUNCTION(BlueprintPure, Category = "Arena") FVector GetMinionPoint(int32 Index) const;

	/** Fire OnPlayerEntered now (tests, scripted starts). */
	UFUNCTION(BlueprintCallable, Category = "Arena") void TriggerEnter();

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	bool bEntered = false;
};
