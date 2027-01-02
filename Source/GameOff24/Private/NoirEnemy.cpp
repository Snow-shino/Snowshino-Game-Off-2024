#include "NoirEnemy.h"

#include "Components/CapsuleComponent.h"
#include "Components/TextRenderComponent.h"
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

	SuspectLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("SuspectLabel"));
	SuspectLabel->SetupAttachment(Capsule);
	SuspectLabel->SetRelativeLocation(FVector(0.f, 0.f, 150.f));
	SuspectLabel->SetHorizontalAlignment(EHTA_Center);
	SuspectLabel->SetVerticalAlignment(EVRTA_TextBottom);
	SuspectLabel->SetWorldSize(LabelWorldSize);
	SuspectLabel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SuspectLabel->SetRenderCustomDepth(true);
	SuspectLabel->SetCustomDepthStencilValue(1); // keep its colour through the B&W post process
	SuspectLabel->SetHiddenInGame(true);
	SuspectLabel->SetVisibility(false);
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
		// Moving or bursting enemies need a smooth tick; the still gunman keeps the cheap 20 Hz one.
		if (EnemyData->StrafeDistance > 0.f || EnemyData->ShotsPerBurst > 1)
		{
			SetActorTickInterval(0.f);
		}
	}
	HomeLocation = GetActorLocation();
	StrafeDir = FMath::RandBool() ? 1.f : -1.f;
	Health->OnDied.AddDynamic(this, &ANoirEnemy::HandleDied);

	if (ANoirGameMode* GM = ANoirGameMode::Get(this))
	{
		// A case suspect is bound to the case (it counts through the case, not as a normal enemy).
		if (!GM->TryBindSuspect(this) && (!EnemyData || EnemyData->bCountsTowardClear))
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
		if (EnemyData->AimFlipbook)
		{
			Sprite->SetRelativeScale3D(FVector::OneVector);
			// The gun is painted on the billboard. Start just in front of its firing cel.
			Muzzle->SetRelativeLocation(FVector(2.f, EnemyData->MuzzleSide, EnemyData->MuzzleHeight));
		}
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
	if ((GM && !GM->IsRunning()) || bHoldFire || !CanSee(Player))
	{
		bAlerted = false;
		BurstShotsLeft = 0;
		SetWindUp(false);
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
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

	// The rest of a burst.
	if (BurstShotsLeft > 0)
	{
		if (Now >= NextBurstShotTime)
		{
			FireBullet(Player);
			--BurstShotsLeft;
			NextBurstShotTime = Now + EnemyData->BurstInterval;
		}
		if (EnemyData->bStrafeWhileShooting)
		{
			UpdateStrafe(Player, DeltaSeconds);
		}
		return;
	}

	const bool bShotComing = EnemyData->WindUpTime > 0.f && Now >= NextShotTime - EnemyData->WindUpTime;
	if (bShotComing && !bWindingUp)
	{
		SetWindUp(true);
		OnWindUp();
	}
	if (Now >= NextShotTime)
	{
		SetWindUp(false);
		NextShotTime = Now + EnemyData->FireInterval;
		Shoot(Player);
	}
	else if (!bShotComing || EnemyData->bStrafeWhileShooting)
	{
		UpdateStrafe(Player, DeltaSeconds);
	}
}

void ANoirEnemy::SetWindUp(bool bOn)
{
	if (bWindingUp == bOn)
	{
		return;
	}
	bWindingUp = bOn;
	if (EnemyData && EnemyData->AimFlipbook && !IsDead())
	{
		if (bOn)
		{
			GetWorldTimerManager().ClearTimer(ShootAnimTimer);
			Sprite->SetFlipbook(EnemyData->AimFlipbook);
			Sprite->SetLooping(false);
			Sprite->PlayFromStart();
		}
		else
		{
			PlayIdle();
		}
	}
	const bool bTinted = SuspectState == ENoirSuspectState::Suspect || SuspectState == ENoirSuspectState::Exposed;
	Sprite->SetSpriteColor(bOn && EnemyData ? EnemyData->WindUpColor : (bTinted ? SuspectTint : FLinearColor::White));
}

void ANoirEnemy::UpdateStrafe(const APawn* Player, float DeltaSeconds)
{
	if (EnemyData->StrafeDistance <= 0.f || EnemyData->StrafeSpeed <= 0.f)
	{
		return;
	}
	FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
	ToPlayer.Z = 0.0;
	// Sideways across the player's line of fire.
	const FVector Side = FVector::CrossProduct(ToPlayer.GetSafeNormal(), FVector::UpVector);
	if (Side.IsNearlyZero())
	{
		return;
	}
	const FVector Move = Side * StrafeDir;
	const FVector Next = GetActorLocation() + Move * (EnemyData->StrafeSpeed * DeltaSeconds);
	FVector FromHome = Next - HomeLocation;
	FromHome.Z = 0.0;
	bool bTurn = FromHome.Size() > EnemyData->StrafeDistance;
	if (!bTurn)
	{
		// Never walk off a ledge: there must be floor just ahead.
		const FVector Probe = Next + Move * Capsule->GetScaledCapsuleRadius();
		const FVector Down = FVector(0.0, 0.0, Capsule->GetScaledCapsuleHalfHeight() + 60.0);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(NoirEnemyFloor), false, this);
		FHitResult Floor;
		bTurn = !GetWorld()->LineTraceSingleByChannel(Floor, Probe, Probe - Down, ECC_Visibility, Params);
	}
	if (!bTurn)
	{
		FHitResult Blocked;
		SetActorLocation(Next, true, &Blocked);
		bTurn = Blocked.bBlockingHit;
	}
	if (bTurn)
	{
		StrafeDir = -StrafeDir;
	}
}

void ANoirEnemy::Shoot(const APawn* Target)
{
	BurstShotsLeft = FMath::Max(0, EnemyData->ShotsPerBurst - 1);
	NextBurstShotTime = GetWorld()->GetTimeSeconds() + EnemyData->BurstInterval;
	FireBullet(Target);
	OnShot();
}

void ANoirEnemy::FireBullet(const APawn* Target)
{
	if (EnemyData->ShootFlipbook)
	{
		Sprite->SetFlipbook(EnemyData->ShootFlipbook);
		Sprite->SetLooping(false);
		Sprite->PlayFromStart();
		GetWorldTimerManager().SetTimer(ShootAnimTimer, this, &ANoirEnemy::PlayIdle,
			FMath::Max(0.05f, EnemyData->ShootFlipbook->GetTotalDuration()));
	}
	const FVector Start = Muzzle->GetComponentLocation();
	FVector Aim = Target->GetActorLocation();
	if (EnemyData->AimLead > 0.f)
	{
		const float TimeToHit = FVector::Dist(Start, Aim) / EnemyData->ProjectileSpeed;
		Aim += Target->GetVelocity() * TimeToHit * EnemyData->AimLead;
	}
	FVector Dir = (Aim - Start).GetSafeNormal();
	if (EnemyData->SpreadDegrees > 0.f)
	{
		Dir = FMath::VRandCone(Dir, FMath::DegreesToRadians(EnemyData->SpreadDegrees));
	}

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
}

void ANoirEnemy::SetupAsSuspect(const FText& Name, const FText& TraitsLine, const FLinearColor& Tint)
{
	SuspectName = Name;
	SuspectTraits = TraitsLine;
	SuspectTint = Tint;
	SetSuspectState(ENoirSuspectState::Suspect);
}

void ANoirEnemy::SetSuspectState(ENoirSuspectState NewState, bool bShootBack)
{
	SuspectState = NewState;
	// Cleared witnesses still take hits, but shouldn't stop a runner mid-route.
	Capsule->SetCollisionResponseToChannel(ECC_Pawn,
		NewState == ENoirSuspectState::Cleared ? ECR_Ignore : ECR_Block);
	bHoldFire = NewState == ENoirSuspectState::Suspect || NewState == ENoirSuspectState::Cleared
		|| (NewState == ENoirSuspectState::Exposed && !bShootBack);

	switch (NewState)
	{
	case ENoirSuspectState::Suspect:
	case ENoirSuspectState::Exposed:
		Sprite->SetSpriteColor(SuspectTint);
		break;
	case ENoirSuspectState::Cleared:
		Sprite->SetSpriteColor(FLinearColor(0.35f, 0.35f, 0.35f, 0.6f));
		break;
	case ENoirSuspectState::Fled:
		// The killer slips away: gone from the level, can't be shot, doesn't block.
		SetActorTickEnabled(false);
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
		break;
	default:
		break;
	}
	RefreshSuspectLabel();
	OnSuspectStateChanged(NewState);
}

void ANoirEnemy::RefreshSuspectLabel()
{
	const bool bShow = !IsDead() && (SuspectState == ENoirSuspectState::Suspect || SuspectState == ENoirSuspectState::Cleared
		|| SuspectState == ENoirSuspectState::Exposed);
	SuspectLabel->SetVisibility(bShow);
	SuspectLabel->SetHiddenInGame(!bShow);
	if (!bShow)
	{
		return;
	}
	FText Line;
	FColor Colour = SuspectTint.ToFColor(true);
	if (SuspectState == ENoirSuspectState::Cleared)
	{
		Line = FText::Format(NSLOCTEXT("NoirCase", "LabelCleared", "{0}\n(cleared)"), SuspectName);
		Colour = FColor(140, 140, 140);
	}
	else if (SuspectState == ENoirSuspectState::Exposed)
	{
		Line = FText::Format(NSLOCTEXT("NoirCase", "LabelExposed", "{0}\nTHE KILLER"), SuspectName);
		Colour = FColor(235, 25, 25);
	}
	else
	{
		Line = FText::Format(NSLOCTEXT("NoirCase", "LabelSuspect", "{0}\n{1}"), SuspectName, SuspectTraits);
	}
	// Readable from across a room (2026-12-05 screenshots: 22 was ~10 px at spawn distance); the killer's is bigger.
	SuspectLabel->SetWorldSize(SuspectState == ENoirSuspectState::Exposed ? LabelWorldSize * 1.4f : LabelWorldSize);
	SuspectLabel->SetText(Line);
	SuspectLabel->SetTextRenderColor(Colour);
}

void ANoirEnemy::HandleDied(AActor* Killer)
{
	if (SuspectLabel)
	{
		SuspectLabel->SetVisibility(false);
		SuspectLabel->SetHiddenInGame(true);
	}
	GetWorldTimerManager().ClearTimer(ShootAnimTimer);
	SetWindUp(false);
	BurstShotsLeft = 0;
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
