// Health for anything that can die: the player and enemies. Listens to the owner's damage
// (ApplyDamage / ApplyPointDamage / ApplyRadialDamage all arrive through OnTakeAnyDamage).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NoirHealthComponent.generated.h"

class AController;
class UDamageType;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNoirHealthChanged, float, NewHealth, float, Delta);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNoirDied, AActor*, Killer);

UCLASS(ClassGroup = (Noir), meta = (BlueprintSpawnableComponent))
class GAMEOFF24_API UNoirHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNoirHealthComponent();

	/** Hits it takes to die = MaxHealth / damage per hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health", meta = (ClampMin = "1"))
	float MaxHealth = 100.f;

	/** Every damage event takes exactly 1 health, whatever its amount, so MaxHealth = hits to die.
	 *  The player uses this (MaxHealth = ANoirCharacter::MaxHits). Enemies keep real damage numbers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	bool bCountHits = false;

	/** After taking a hit, ignore damage for this long (seconds), so one bullet-hell wave can't drain every hit at once. 0 = off. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health", meta = (ClampMin = "0"))
	float HitInvulnerableTime = 0.f;

	/** Ignore all damage (debug, cutscenes). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	bool bInvulnerable = false;

	UPROPERTY(BlueprintAssignable, Category = "Health|Events") FNoirHealthChanged OnHealthChanged;
	UPROPERTY(BlueprintAssignable, Category = "Health|Events") FNoirDied OnDied;

	UFUNCTION(BlueprintPure, Category = "Health") float GetHealth() const { return Health; }
	UFUNCTION(BlueprintPure, Category = "Health") bool IsDead() const { return bDead; }
	UFUNCTION(BlueprintPure, Category = "Health") float GetMaxHealth() const { return MaxHealth; }
	/** 1 = full, 0 = dead. */
	UFUNCTION(BlueprintPure, Category = "Health") float GetHealthFraction() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }
	/** True during the short no-damage window after a hit (HitInvulnerableTime). */
	UFUNCTION(BlueprintPure, Category = "Health") bool IsInHitGrace() const;

	/** Sets MaxHealth and refills (enemies call this from their data asset). */
	UFUNCTION(BlueprintCallable, Category = "Health")
	void ResetHealth(float NewMaxHealth);

	/** Returns the damage actually taken. */
	UFUNCTION(BlueprintCallable, Category = "Health")
	float ApplyHealthDamage(float Amount, AActor* Causer);

	UFUNCTION(BlueprintCallable, Category = "Health")
	void Kill(AActor* Causer);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser);

	float Health = 100.f;
	bool bDead = false;
	double LastHitTime = -1000.0;

	double Now() const;
};
