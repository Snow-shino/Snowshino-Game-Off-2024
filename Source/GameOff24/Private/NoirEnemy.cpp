#include "NoirEnemy.h"

#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NoirEnemyData.h"
#include "NoirEnemyProjectile.h"
#include "NoirGameMode.h"
#include "NoirHealthComponent.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogNoirEnemy, Log, All);

ANoirEnemy::ANoirEnemy()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.05f; // spotting doesn't need every frame

	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	Capsule->InitCapsuleSize(45.f, 95.f);
	Capsule->SetCollisionProfileName(TEXT("Pawn"));
	// Card attacks trace on Visibility; the Pawn profile ignores it, so block it here.
	Capsule->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Capsule->SetCanEverAffectNavigation(false);
	RootComponent = Capsule;

	Sprite = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("Sprite"));
	Sprite->SetupAttachment(Capsule);
	Sprite->SetRelativeRotation(FRotator(0.f, 90.f, 0.f)); // Paper2D draws in X-Z; face the actor's forward
	Sprite->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// Stencil 1 = true colour through the B&W cel post process (Docs/BW_CEL_POSTPROCESS.md).
	Sprite->SetRenderCustomDepth(true);
	Sprite->SetCustomDepthStencilValue(1);

	Muzzle = CreateDefaultSubobject<USceneComponent>(TEXT("Muzzle"));
	Muzzle->SetupAttachment(Capsule);
	Muzzle->SetRelativeLocation(FVector(50.f, 0.f, 40.f));

	Health = CreateDefaultSubobject<UNoirHealthComponent>(TEXT("Health"));
}

void ANoirEnemy::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (EnemyData && EnemyData->IdleFlipbook)
	{
		Sprite->SetFlipbook(EnemyData->IdleFlipbook);
	}
}

void ANoirEnemy::BeginPlay()
{
	Super::BeginPlay();

	if (!EnemyData)
	{
		UE_LOG(LogNoirEnemy, Error, TEXT("%s has no EnemyData; it will stand still and can't shoot."), *GetName());
		SetActorTickEnabled(false);
	}
	else
	{
		Health->ResetHealth(EnemyData->MaxHealth);
		PlayIdle();
	}
	Health->OnDied.AddDynamic(this, &ANoirEnemy::HandleDied);

	if (!EnemyData || EnemyData->bCountsTowardClear)
	{
		if (ANoirGameMode* GM = ANoirGameMode::Get(this))
		{
			GM->RegisterEnemy(this);
		}
	}
}

bool ANoirEnemy::IsDead() const
{
	return Health && Health->IsDead();
}

void ANoirEnemy::PlayIdle()
{
	if (EnemyData && EnemyData->IdleFlipbook)
	{
		Sprite->SetFlipbook(EnemyData->IdleFlipbook);
		Sprite->SetLooping(true);
		Sprite->PlayFromStart();
	}
}

bool ANoirEnemy::CanSee(const APawn* Target) const
{
	const FVector Eye = Muzzle->GetComponentLocation();
	const FVector TargetLoc = Target->GetActorLocation();
	if (FVector::DistSquared(Eye, TargetLoc) > FMath::Square(EnemyData->SightRange))
	{
		return false;
	}
	if (!EnemyData->bNeedsLineOfSight)
	{
		return true;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(NoirEnemySight), false, this);
	FHitResult Hit;
	const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, Eye, TargetLoc, ECC_Visibility, Params);
	return !bBlocked || Hit.GetActor() == Target;
}

void ANoirEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (IsDead() || !EnemyData)
	{
		return;
	}

	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player)
	{
		return;
	}

	if (EnemyData->bFacePlayer)
	{
		const FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
		SetActorRotation(FRotator(0.f, ToPlayer.Rotation().Yaw, 0.f));
	}

	// Only fight while the run is on (not before the first key press, not after the finish).
	const ANoirGameMode* GM = ANoirGameMode::Get(this);
	if (GM && !GM->IsRunning())
	{
		bAlerted = false;
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if (!CanSee(Player))
	{
		bAlerted = false;
		return;
	}
	if (!bAlerted)
	{
		bAlerted = true;
		NextShotTime = Now + EnemyData->FirstShotDelay;
		if (EnemyData->SpotSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, EnemyData->SpotSound, GetActorLocation());
		}
		OnSpottedPlayer();
	}
	if (Now >= NextShotTime)
	{
		NextShotTime = Now + EnemyData->FireInterval;
		Shoot(Player);
	}
}

void ANoirEnemy::Shoot(const APawn* Target)
{
	const FVector Start = Muzzle->GetComponentLocation();
	FVector Aim = Target->GetActorLocation();
	if (EnemyData->AimLead > 0.f)
	{
		const float TimeToHit = FVector::Dist(Start, Aim) / EnemyData->ProjectileSpeed;
		Aim += Target->GetVelocity() * TimeToHit * EnemyData->AimLead;
	}
	const FVector Dir = (Aim - Start).GetSafeNormal();

	TSubclassOf<ANoirEnemyProjectile> Class = EnemyData->ProjectileClass;
	if (!Class)
	{
		Class = ANoirEnemyProjectile::StaticClass();
	}
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ANoirEnemyProjectile* Bullet = GetWorld()->SpawnActor<ANoirEnemyProjectile>(Class, Start, Dir.Rotation(), Params))
	{
		Bullet->Launch(Dir * EnemyData->ProjectileSpeed, EnemyData->ProjectileDamage);
	}

	if (EnemyData->ShootSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, EnemyData->ShootSound, Start);
	}
	if (EnemyData->MuzzleEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, EnemyData->MuzzleEffect, Start, Dir.Rotation());
	}
	if (EnemyData->ShootFlipbook)
	{
		Sprite->SetFlipbook(EnemyData->ShootFlipbook);
		Sprite->SetLooping(false);
		Sprite->PlayFromStart();
		GetWorldTimerManager().SetTimer(ShootAnimTimer, this, &ANoirEnemy::PlayIdle,
			FMath::Max(0.05f, EnemyData->ShootFlipbook->GetTotalDuration()));
	}
	OnShot();
}

void ANoirEnemy::HandleDied(AActor* Killer)
{
	GetWorldTimerManager().ClearTimer(ShootAnimTimer);
	SetActorTickEnabled(false);
	Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (EnemyData)
	{
		if (EnemyData->DeathSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, EnemyData->DeathSound, GetActorLocation());
		}
		if (EnemyData->DeathEffect)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, EnemyData->DeathEffect, GetActorLocation(), FRotator::ZeroRotator,
				FVector(EnemyData->DeathEffectScale));
		}
	}
	if (EnemyData && EnemyData->DeathFlipbook)
	{
		Sprite->SetFlipbook(EnemyData->DeathFlipbook);
		Sprite->SetLooping(false);
		Sprite->PlayFromStart();
	}
	else
	{
		Sprite->SetHiddenInGame(true);
	}

	if (ANoirGameMode* GM = ANoirGameMode::Get(this))
	{
		GM->NotifyEnemyKilled(this);
	}
	OnDeath(Killer);
}
