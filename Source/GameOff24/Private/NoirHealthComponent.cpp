#include "NoirHealthComponent.h"

#include "Engine/World.h"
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
	LastHitTime = -1000.0;
	OnHealthChanged.Broadcast(Health, 0.f);
}

double UNoirHealthComponent::Now() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

bool UNoirHealthComponent::IsInHitGrace() const
{
	return HitInvulnerableTime > 0.f && GetWorld() && Now() - LastHitTime < HitInvulnerableTime;
}

void UNoirHealthComponent::HandleTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	ApplyHealthDamage(Damage, DamageCauser);
}

float UNoirHealthComponent::ApplyHealthDamage(float Amount, AActor* Causer)
{
	if (bDead || bInvulnerable || Amount <= 0.f || IsInHitGrace())
	{
		return 0.f;
	}
	if (bCountHits)
	{
		Amount = 1.f;
	}
	LastHitTime = Now();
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
	// Straight to zero: ignores invulnerability, hit grace and hit counting (falling out of the world).
	const float Old = Health;
	Health = 0.f;
	LastHitTime = Now();
	OnHealthChanged.Broadcast(Health, Health - Old);
	bDead = true;
	OnDied.Broadcast(Causer);
}
