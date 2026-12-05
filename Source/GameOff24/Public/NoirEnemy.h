// A hand-placed enemy. Stands its ground, turns to face you, and shoots once it sees you.
// Counts toward the level clear (ANoirGameMode). Any card attack damages it (ApplyDamage family).
// Replaces the old CBP_Enemy for levels that use the new player.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NoirEnemy.generated.h"

class UCapsuleComponent;
class UNoirEnemyData;
class UNoirHealthComponent;
class UPaperFlipbookComponent;

UCLASS(Blueprintable)
class GAMEOFF24_API ANoirEnemy : public AActor
{
	GENERATED_BODY()

public:
	ANoirEnemy();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy")
	TObjectPtr<UNoirEnemyData> EnemyData;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCapsuleComponent> Capsule;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPaperFlipbookComponent> Sprite;

	/** Bullets leave from here. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Muzzle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNoirHealthComponent> Health;

	UFUNCTION(BlueprintPure, Category = "Enemy") bool IsDead() const;
	UFUNCTION(BlueprintPure, Category = "Enemy") bool IsAlerted() const { return bAlerted; }

	/** Blueprint hooks for extra polish (sounds and effects from the data asset already play). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy") void OnSpottedPlayer();
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy") void OnShot();
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy") void OnDeath(AActor* Killer);

	virtual void Tick(float DeltaSeconds) override;
	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

private:
	bool CanSee(const APawn* Target) const;
	void Shoot(const APawn* Target);
	void PlayIdle();

	UFUNCTION()
	void HandleDied(AActor* Killer);

	bool bAlerted = false;
	float NextShotTime = 0.f;
	FTimerHandle ShootAnimTimer;
};
