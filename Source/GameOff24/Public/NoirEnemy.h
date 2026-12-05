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
class UTextRenderComponent;

/** Where a suspect stands in the level's case (UNoirCaseComponent sets it). Normal enemies stay NotSuspect. */
UENUM(BlueprintType)
enum class ENoirSuspectState : uint8
{
	NotSuspect,
	/** Could be the killer. Holds fire. */
	Suspect,
	/** The clues ruled them out. Holds fire, greyed. */
	Cleared,
	/** The clues point only at them: the killer. Shoots back if the case says so. */
	Exposed,
	/** The killer got away after a wrong kill (cold case). Gone from the level. */
	Fled
};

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

	/** Case suspects only: name and traits over their head. Hidden on normal enemies. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UTextRenderComponent> SuspectLabel;

	// ---------- Case (Docs/Features/cases.md) ----------

	/** Turns this enemy into a case suspect: tint, label, holds fire. Called by UNoirCaseComponent. */
	void SetupAsSuspect(const FText& Name, const FText& TraitsLine, const FLinearColor& Tint);
	void SetSuspectState(ENoirSuspectState NewState, bool bShootBack = true);

	UFUNCTION(BlueprintPure, Category = "Enemy|Case") ENoirSuspectState GetSuspectState() const { return SuspectState; }
	UFUNCTION(BlueprintPure, Category = "Enemy|Case") bool IsSuspect() const { return SuspectState != ENoirSuspectState::NotSuspect; }

	/** Blueprint polish when the case changes this suspect (cleared puff, exposed sting, flee smoke). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Case") void OnSuspectStateChanged(ENoirSuspectState NewState);

	UFUNCTION(BlueprintPure, Category = "Enemy") bool IsDead() const;
	UFUNCTION(BlueprintPure, Category = "Enemy") bool IsAlerted() const { return bAlerted; }

	/** Blueprint hooks for extra polish (sounds and effects from the data asset already play). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy") void OnSpottedPlayer();
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy") void OnShot();
	/** The enemy is about to shoot (EnemyData->WindUpTime before the shot): sound / flash polish. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy") void OnWindUp();
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy") void OnDeath(AActor* Killer);

	virtual void Tick(float DeltaSeconds) override;
	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

private:
	bool CanSee(const APawn* Target) const;
	void Shoot(const APawn* Target);
	void FireBullet(const APawn* Target);
	void UpdateStrafe(const APawn* Player, float DeltaSeconds);
	void SetWindUp(bool bOn);
	void PlayIdle();

	UFUNCTION()
	void HandleDied(AActor* Killer);

	void RefreshSuspectLabel();

	static constexpr float LabelWorldSize = 44.f;
	ENoirSuspectState SuspectState = ENoirSuspectState::NotSuspect;
	/** Suspects don't shoot until exposed. */
	bool bHoldFire = false;
	FText SuspectName;
	FText SuspectTraits;
	FLinearColor SuspectTint = FLinearColor::White;

	bool bAlerted = false;
	float NextShotTime = 0.f;
	FTimerHandle ShootAnimTimer;

	// Burst / wind-up / strafe state.
	int32 BurstShotsLeft = 0;
	float NextBurstShotTime = 0.f;
	bool bWindingUp = false;
	FVector HomeLocation = FVector::ZeroVector;
	float StrafeDir = 1.f;
};
