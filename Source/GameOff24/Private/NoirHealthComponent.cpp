#include "NoirHealthComponent.h"

#include "GameFramework/Actor.h"

UNoirHealthComponent::UNoirHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UNoirHealthComponent::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;
	bDead = false;
	if (AActor* Owner = GetOwner())
	{
		Owner->OnTakeAnyDamage.AddDynamic(this, &UNoirHealthComponent::HandleTakeAnyDamage);
	}
}

void UNoirHealthComponent::ResetHealth(float NewMaxHealth)
{
	MaxHealth = FMath::Max(1.f, NewMaxHealth);
	Health = MaxHealth;
	bDead = false;
	OnHealthChanged.Broadcast(Health, 0.f);
}

void UNoirHealthComponent::HandleTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	ApplyHealthDamage(Damage, DamageCauser);
}

float UNoirHealthComponent::ApplyHealthDamage(float Amount, AActor* Causer)
{
	if (bDead || bInvulnerable || Amount <= 0.f)
	{
		return 0.f;
	}
	const float Old = Health;
	Health = FMath::Max(0.f, Health - Amount);
	OnHealthChanged.Broadcast(Health, Health - Old);
	if (Health <= 0.f)
	{
		bDead = true;
		OnDied.Broadcast(Causer);
	}
	return Old - Health;
}

void UNoirHealthComponent::Kill(AActor* Causer)
{
	if (bDead)
	{
		return;
	}
	const bool bWasInvulnerable = bInvulnerable;
	bInvulnerable = false;
	ApplyHealthDamage(Health, Causer);
	bInvulnerable = bWasInvulnerable;
}
