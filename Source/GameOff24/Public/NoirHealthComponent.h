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

	/** Ignore all damage (debug, cutscenes). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	bool bInvulnerable = false;

	UPROPERTY(BlueprintAssignable, Category = "Health|Events") FNoirHealthChanged OnHealthChanged;
	UPROPERTY(BlueprintAssignable, Category = "Health|Events") FNoirDied OnDied;

	UFUNCTION(BlueprintPure, Category = "Health") float GetHealth() const { return Health; }
	UFUNCTION(BlueprintPure, Category = "Health") bool IsDead() const { return bDead; }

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
};
