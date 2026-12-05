#include "NoirBoss.h"

#include "Blueprint/UserWidget.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NoirBossArena.h"
#include "NoirBossBarWidget.h"
#include "NoirEnemy.h"
#include "NoirEnemyData.h"
#include "NoirEnemyProjectile.h"
#include "NoirGameMode.h"
#include "NoirHealthComponent.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogNoirBoss, Log, All);

#define LOCTEXT_NAMESPACE "NoirBoss"

namespace
{
	const FLinearColor ShieldTint(0.45f, 0.65f, 1.f, 1.f);
	constexpr float ChargeKillRadius = 110.f;
	constexpr float SummonCircleRadius = 650.f;
	// Heights above the boss's feet for flat patterns. Player: standing top ~192, sliding top ~96, jump ~250.
	constexpr float ChestHeight = 90.f;
	constexpr float LowHeight = 35.f;   // jump it
	constexpr float HighHeight = 140.f; // slide under it
}

ANoirBoss::ANoirBoss()
{
	PrimaryActorTick.bCanEverTick = true;

	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	Capsule->InitCapsuleSize(70.f, 160.f);
	Capsule->SetCollisionProfileName(TEXT("Pawn"));
	// Card attacks trace on Visibility; the Pawn profile ignores it, so block it here (same as ANoirEnemy).
	Capsule->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Capsule->SetCanEverAffectNavigation(false);
	RootComponent = Capsule;

	Sprite = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("Sprite"));
	Sprite->SetupAttachment(Capsule);
	Sprite->SetRelativeRotation(FRotator(0.f, 90.f, 0.f)); // Paper2D draws in X-Z; face the actor's forward
	Sprite->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sprite->SetRenderCustomDepth(true);
	Sprite->SetCustomDepthStencilValue(1); // true colour through the B&W cel pass, like enemies

	Muzzle = CreateDefaultSubobject<USceneComponent>(TEXT("Muzzle"));
	Muzzle->SetupAttachment(Capsule);
	Muzzle->SetRelativeLocation(FVector(80.f, 0.f, 60.f));
}

void ANoirBoss::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (BossData && BossData->IdleFlipbook)
	{
		Sprite->SetFlipbook(BossData->IdleFlipbook);
	}
}

void ANoirBoss::BeginPlay()
{
	Super::BeginPlay();
	if (!BossData || BossData->Phases.Num() == 0)
	{
		UE_LOG(LogNoirBoss, Error, TEXT("%s has no BossData (or no phases); the fight can't start."), *GetName());
		SetActorTickEnabled(false);
		return;
	}
	HitsLeft = BossData->HitsToKill;
	PlayIdle();
	if (Arena)
	{
		Arena->OnPlayerEntered.AddDynamic(this, &ANoirBoss::HandlePlayerEnteredArena);
	}
}

void ANoirBoss::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (BarWidget)
	{
		BarWidget->RemoveFromParent();
		BarWidget = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

// ---------- State ----------

bool ANoirBoss::IsFightActive() const
{
	return State == ENoirBossState::Intro || State == ENoirBossState::Fighting || State == ENoirBossState::PhaseTransition;
}

int32 ANoirBoss::GetHitsTotal() const
{
	return BossData ? BossData->HitsToKill : 1;
}

FText ANoirBoss::GetPhaseName() const
{
	const FNoirBossPhase* Phase = GetPhase();
	return Phase ? Phase->PhaseName : FText::GetEmpty();
}

int32 ANoirBoss::GetMinionsAlive() const
{
	int32 Alive = 0;
	for (const FMinionSlot& Slot : Minions)
	{
		if (Slot.Minion.IsValid() && !Slot.Minion->IsDead())
		{
			++Alive;
		}
	}
	return Alive;
}

bool ANoirBoss::IsShielded() const
{
	const FNoirBossPhase* Phase = GetPhase();
	return Phase && Phase->bShieldedWhileMinionsAlive && GetMinionsAlive() > 0;
}

bool ANoirBoss::IsVulnerable() const
{
	return State == ENoirBossState::Fighting && !IsShielded() && GetWorld()->GetTimeSeconds() >= InvulnerableUntil;
}

const FNoirBossPhase* ANoirBoss::GetPhase() const
{
	return BossData && BossData->Phases.IsValidIndex(PhaseIndex) ? &BossData->Phases[PhaseIndex] : nullptr;
}

const FNoirBossAttack* ANoirBoss::GetAttack() const
{
	const FNoirBossPhase* Phase = GetPhase();
	return Phase && Phase->Attacks.IsValidIndex(AttackIndex) ? &Phase->Attacks[AttackIndex] : nullptr;
}

float ANoirBoss::Tempo() const
{
	const FNoirBossPhase* Phase = GetPhase();
	return Phase ? Phase->Tempo : 1.f;
}

APawn* ANoirBoss::GetPlayer() const
{
	return UGameplayStatics::GetPlayerPawn(this, 0);
}

bool ANoirBoss::IsRunLive() const
{
	const ANoirGameMode* GM = ANoirGameMode::Get(this);
	return !GM || GM->IsRunning();
}

void ANoirBoss::SetState(ENoirBossState NewState)
{
	if (State == NewState)
	{
		return;
	}
	State = NewState;
	RefreshTint(GetWorld()->GetTimeSeconds());
	OnStateChanged.Broadcast(State);
}

// ---------- Fight flow ----------

void ANoirBoss::HandlePlayerEnteredArena()
{
	StartFight();
}

void ANoirBoss::StartFight()
{
	if (State != ENoirBossState::Dormant || !BossData || BossData->Phases.Num() == 0)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	StateEnd = Now + BossData->IntroTime;
	SetState(ENoirBossState::Intro);
	ShowBar();
	if (BossData->IntroSound)
	{
		UGameplayStatics::PlaySound2D(this, BossData->IntroSound);
	}
	Shout(BossData->BossName);
	UE_LOG(LogNoirBoss, Log, TEXT("%s: fight started (%d hits, %d phases)."), *GetName(), BossData->HitsToKill, BossData->Phases.Num());
}

void ANoirBoss::ShowBar()
{
	if (BarWidget)
	{
		return;
	}
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	TSubclassOf<UNoirBossBarWidget> Class = BossData->BarWidgetClass;
	if (!Class)
	{
		Class = UNoirBossBarWidget::StaticClass();
	}
	BarWidget = CreateWidget<UNoirBossBarWidget>(PC, Class);
	if (BarWidget)
	{
		BarWidget->SetBoss(this);
		BarWidget->AddToViewport(5);
	}
}

void ANoirBoss::EnterPhase(int32 NewPhase, bool bWithTransition)
{
	const double Now = GetWorld()->GetTimeSeconds();
	PhaseIndex = NewPhase;
	AttackIndex = -1;
	Stage = EAttackStage::Idle;
	ChargeLeft = 0.f;
	const FNoirBossPhase* Phase = GetPhase();
	UE_LOG(LogNoirBoss, Log, TEXT("%s: phase %d (%s), %d/%d hits left."), *GetName(), PhaseIndex,
		Phase ? *Phase->PhaseName.ToString() : TEXT("?"), HitsLeft, GetHitsTotal());

	if (bWithTransition)
	{
		StateEnd = Now + BossData->PhaseTransitionTime;
		SetState(ENoirBossState::PhaseTransition);
		Relocate();
	}
	else
	{
		StageEnd = Now + 0.3f;
		SetState(ENoirBossState::Fighting);
	}
	if (Phase)
	{
		if (!Phase->PhaseName.IsEmpty())
		{
			Shout(Phase->PhaseName);
		}
		if (Phase->MinionsOnEnter > 0)
		{
			Summon(Phase->MinionsOnEnter);
		}
	}
	OnPhaseChanged.Broadcast(PhaseIndex);
}

void ANoirBoss::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!BossData || State == ENoirBossState::Defeated)
	{
		return;
	}

	APawn* Player = GetPlayer();
	if (Player && ChargeLeft <= 0.f)
	{
		const FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
		SetActorRotation(FRotator(0.f, ToPlayer.Rotation().Yaw, 0.f));
	}

	if (State == ENoirBossState::Dormant)
	{
		// No arena: the fight starts with the run.
		if (!Arena && ANoirGameMode::Get(this) && ANoirGameMode::Get(this)->IsRunning())
		{
			StartFight();
		}
		return;
	}
	// Frozen before the first key press, while dead (level reloading) and after the finish.
	if (!IsRunLive())
	{
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	TickMinions(Now);
	RefreshTint(Now);

	switch (State)
	{
	case ENoirBossState::Intro:
		if (Now >= StateEnd)
		{
			EnterPhase(BossData->GetPhaseIndexForHits(HitsLeft), false);
		}
		break;
	case ENoirBossState::PhaseTransition:
		if (Now >= StateEnd)
		{
			StageEnd = Now + 0.2f;
			SetState(ENoirBossState::Fighting);
		}
		break;
	case ENoirBossState::Fighting:
		TickFight(Now, DeltaSeconds);
		break;
	default:
		break;
	}
}

void ANoirBoss::TickFight(double Now, float DeltaSeconds)
{
	const FNoirBossAttack* Attack = GetAttack();
	switch (Stage)
	{
	case EAttackStage::Idle:
		if (Now >= StageEnd)
		{
			BeginNextAttack(Now);
		}
		break;
	case EAttackStage::Windup:
		if (Now >= StageEnd)
		{
			ExecuteAttack(Now);
		}
		break;
	case EAttackStage::Active:
		if (!Attack)
		{
			EndAttack(Now);
			break;
		}
		if (IsPatternAttack(Attack->Type))
		{
			if (BulletsLeft > 0 && Now >= NextBulletTime)
			{
				FirePatternStep(*Attack);
				--BulletsLeft;
				++PatternStep;
				const bool bStream = Attack->Type == ENoirBossAttackType::AimedBurst || Attack->Type == ENoirBossAttackType::Spiral;
				NextBulletTime = Now + (bStream ? Attack->Interval : Attack->WaveInterval) * Tempo();
			}
			if (BulletsLeft <= 0)
			{
				EndAttack(Now);
			}
		}
		else if (Attack->Type == ENoirBossAttackType::Charge)
		{
			const float Step = FMath::Min(ChargeLeft, Attack->ChargeSpeed * DeltaSeconds);
			FHitResult Hit;
			AddActorWorldOffset(ChargeDir * Step, true, &Hit);
			ChargeLeft -= Step;
			if (APawn* Player = GetPlayer())
			{
				const FVector Diff = Player->GetActorLocation() - GetActorLocation();
				if (FVector(Diff.X, Diff.Y, 0.f).Size() < Capsule->GetScaledCapsuleRadius() + ChargeKillRadius
					&& FMath::Abs(Diff.Z) < Capsule->GetScaledCapsuleHalfHeight() + 100.f)
				{
					UGameplayStatics::ApplyDamage(Player, BossData->ProjectileDamage, nullptr, this, UDamageType::StaticClass());
					ChargeLeft = 0.f;
				}
			}
			if (Hit.bBlockingHit || ChargeLeft <= 0.f)
			{
				ChargeLeft = 0.f;
				EndAttack(Now);
			}
		}
		else
		{
			EndAttack(Now);
		}
		break;
	case EAttackStage::Recovery:
		if (Now >= StageEnd)
		{
			Stage = EAttackStage::Idle;
			StageEnd = Now;
		}
		break;
	}
}

void ANoirBoss::BeginNextAttack(double Now)
{
	const FNoirBossPhase* Phase = GetPhase();
	if (!Phase || Phase->Attacks.Num() == 0)
	{
		return;
	}
	const int32 Num = Phase->Attacks.Num();
	if (Phase->bRandomOrder && Num > 1)
	{
		int32 Next = FMath::RandRange(0, Num - 2);
		if (Next >= AttackIndex && AttackIndex >= 0)
		{
			++Next; // never the same twice in a row
		}
		AttackIndex = Next;
	}
	else
	{
		AttackIndex = (AttackIndex + 1) % Num;
	}

	const FNoirBossAttack& Attack = Phase->Attacks[AttackIndex];
	Stage = EAttackStage::Windup;
	StageEnd = Now + Attack.Windup * Tempo();
	RefreshTint(Now);
	if (BossData->WindupSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, BossData->WindupSound, GetActorLocation());
	}
	if (!Attack.Callout.IsEmpty())
	{
		Shout(Attack.Callout);
	}
	OnAttackWindup(Attack.Type);
}

void ANoirBoss::ExecuteAttack(double Now)
{
	const FNoirBossAttack* Attack = GetAttack();
	if (!Attack)
	{
		EndAttack(Now);
		return;
	}
	Stage = EAttackStage::Active;
	PlayAttackAnim();
	OnAttack(Attack->Type);

	switch (Attack->Type)
	{
	case ENoirBossAttackType::AimedBurst:
	case ENoirBossAttackType::Spiral:
		BulletsLeft = FMath::Max(1, Attack->Count);
		PatternStep = 0;
		PatternYaw = GetActorRotation().Yaw + FMath::FRandRange(0.f, 360.f);
		NextBulletTime = Now;
		break;
	case ENoirBossAttackType::Fan:
	case ENoirBossAttackType::Ring:
	case ENoirBossAttackType::Curtain:
		BulletsLeft = FMath::Max(1, Attack->Waves);
		PatternStep = 0;
		PatternYaw = GetActorRotation().Yaw + FMath::FRandRange(0.f, 360.f / FMath::Max(1, Attack->Count));
		NextBulletTime = Now;
		break;
	case ENoirBossAttackType::Summon:
		Summon(Attack->MinionCount);
		EndAttack(Now);
		break;
	case ENoirBossAttackType::Charge:
		if (const APawn* Player = GetPlayer())
		{
			const FVector To = Player->GetActorLocation() - GetActorLocation();
			ChargeDir = FVector(To.X, To.Y, 0.f).GetSafeNormal();
			ChargeLeft = Attack->ChargeDistance;
		}
		else
		{
			EndAttack(Now);
		}
		break;
	case ENoirBossAttackType::Relocate:
		Relocate();
		EndAttack(Now);
		break;
	}
}

bool ANoirBoss::IsPatternAttack(ENoirBossAttackType Type)
{
	return Type == ENoirBossAttackType::AimedBurst || Type == ENoirBossAttackType::Fan || Type == ENoirBossAttackType::Ring
		|| Type == ENoirBossAttackType::Spiral || Type == ENoirBossAttackType::Curtain;
}

FVector ANoirBoss::FlatOrigin(ENoirBulletHeight Height, int32 Step) const
{
	float Above = ChestHeight;
	switch (Height)
	{
	case ENoirBulletHeight::Low: Above = LowHeight; break;
	case ENoirBulletHeight::High: Above = HighHeight; break;
	case ENoirBulletHeight::Alternate: Above = (Step % 2 == 0) ? LowHeight : HighHeight; break;
	default: break;
	}
	return GetActorLocation() - FVector(0.f, 0.f, Capsule->GetScaledCapsuleHalfHeight() - Above);
}

void ANoirBoss::FirePatternStep(const FNoirBossAttack& Attack)
{
	const int32 N = FMath::Max(1, Attack.Count);
	switch (Attack.Type)
	{
	case ENoirBossAttackType::AimedBurst:
		FireBullet(AimAtPlayer(), Attack.ProjectileSpeed);
		break;
	case ENoirBossAttackType::Fan:
	{
		// Re-aimed every wave, so you have to keep moving.
		const FRotator Base = AimAtPlayer().Rotation();
		for (int32 i = 0; i < N; ++i)
		{
			const float Alpha = N > 1 ? float(i) / float(N - 1) - 0.5f : 0.f;
			FRotator Rot = Base;
			Rot.Yaw += Alpha * Attack.SpreadDegrees;
			FireBullet(Rot.Vector(), Attack.ProjectileSpeed);
		}
		break;
	}
	case ENoirBossAttackType::Ring:
	{
		const FVector Origin = FlatOrigin(Attack.Height, PatternStep);
		const float Yaw0 = PatternYaw + PatternStep * Attack.WaveYawStep;
		for (int32 i = 0; i < N; ++i)
		{
			FireBullet(FRotator(0.f, Yaw0 + 360.f * i / N, 0.f).Vector(), Attack.ProjectileSpeed, &Origin);
		}
		break;
	}
	case ENoirBossAttackType::Spiral:
	{
		const FVector Origin = FlatOrigin(Attack.Height, PatternStep);
		const int32 Arms = FMath::Max(1, Attack.Arms);
		const float Yaw0 = PatternYaw + PatternStep * Attack.SpinDegrees;
		for (int32 a = 0; a < Arms; ++a)
		{
			FireBullet(FRotator(0.f, Yaw0 + 360.f * a / Arms, 0.f).Vector(), Attack.ProjectileSpeed, &Origin);
		}
		break;
	}
	case ENoirBossAttackType::Curtain:
	{
		// A wall across the line to the player, with one hole somewhere new each wave.
		const APawn* Player = GetPlayer();
		FVector Forward = Player ? Player->GetActorLocation() - GetActorLocation() : GetActorForwardVector();
		Forward = FVector(Forward.X, Forward.Y, 0.f).GetSafeNormal();
		if (Forward.IsNearlyZero())
		{
			Forward = GetActorForwardVector();
		}
		const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward);
		const FVector Center = FlatOrigin(Attack.Height, PatternStep);
		const float Half = Attack.CurtainWidth * 0.5f;
		const float GapCenter = FMath::FRandRange(-Half + Attack.GapWidth, Half - Attack.GapWidth);
		for (int32 i = 0; i < N; ++i)
		{
			const float Offset = N > 1 ? FMath::Lerp(-Half, Half, float(i) / float(N - 1)) : 0.f;
			if (Attack.GapWidth > 0.f && FMath::Abs(Offset - GapCenter) < Attack.GapWidth * 0.5f)
			{
				continue;
			}
			const FVector Origin = Center + Right * Offset;
			FireBullet(Forward, Attack.ProjectileSpeed, &Origin);
		}
		break;
	}
	default:
		break;
	}
}

void ANoirBoss::EndAttack(double Now)
{
	const FNoirBossAttack* Attack = GetAttack();
	Stage = EAttackStage::Recovery;
	StageEnd = Now + (Attack ? Attack->Recovery : 0.5f) * Tempo();
	BulletsLeft = 0;
	ChargeLeft = 0.f;
	RefreshTint(Now);
}

void ANoirBoss::CancelAttack(double Now, float Delay)
{
	Stage = EAttackStage::Idle;
	StageEnd = Now + Delay;
	BulletsLeft = 0;
	ChargeLeft = 0.f;
}

// ---------- Hits ----------

float ANoirBoss::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (DamageAmount <= 0.f || !BossData || State != ENoirBossState::Fighting)
	{
		return 0.f;
	}
	// Its own bullets and minions never hurt it.
	if (DamageCauser && (DamageCauser == this || DamageCauser->GetOwner() == this || DamageCauser->IsA<ANoirEnemy>()))
	{
		return 0.f;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < InvulnerableUntil)
	{
		return 0.f;
	}
	if (IsShielded())
	{
		if (BossData->ShieldBlockSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, BossData->ShieldBlockSound, GetActorLocation());
		}
		if (Now - LastShieldMessage > 1.5)
		{
			LastShieldMessage = Now;
			Shout(FText::Format(LOCTEXT("Shielded", "Shielded. Put down the {0} standing first."), FText::AsNumber(GetMinionsAlive())));
		}
		OnShieldBlocked();
		return 0.f;
	}

	--HitsLeft;
	InvulnerableUntil = Now + BossData->HitInvulnerability;
	TintUntil = Now + 0.15;
	SetTint(BossData->HitColor);
	SpawnPuff(BossData->HitEffect, GetActorLocation());
	if (BossData->HitSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, BossData->HitSound, GetActorLocation());
	}
	UE_LOG(LogNoirBoss, Log, TEXT("%s: hit by %s, %d/%d left."), *GetName(), *GetNameSafe(DamageCauser), HitsLeft, GetHitsTotal());
	OnHit.Broadcast(HitsLeft, GetHitsTotal());

	if (HitsLeft <= 0)
	{
		Defeat(DamageCauser);
		return DamageAmount;
	}

	const int32 NewPhase = BossData->GetPhaseIndexForHits(HitsLeft);
	if (NewPhase > PhaseIndex)
	{
		EnterPhase(NewPhase, true);
	}
	else if (const FNoirBossPhase* Phase = GetPhase())
	{
		if (Phase->bRelocateOnHit)
		{
			Relocate();
			CancelAttack(Now, 0.5f * Phase->Tempo);
		}
	}
	return DamageAmount;
}

void ANoirBoss::Defeat(AActor* Killer)
{
	SetState(ENoirBossState::Defeated);
	Stage = EAttackStage::Idle;
	Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetWorldTimerManager().ClearTimer(AnimTimer);

	for (FMinionSlot& Slot : Minions)
	{
		if (Slot.Minion.IsValid() && !Slot.Minion->IsDead())
		{
			Slot.Minion->Health->Kill(this);
		}
	}
	Minions.Reset();

	SpawnPuff(BossData->DeathEffect, GetActorLocation());
	if (BossData->DeathSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, BossData->DeathSound, GetActorLocation());
	}
	Sprite->SetHiddenInGame(true);
	Shout(BossData->DefeatMessage.IsEmpty()
		? FText::Format(LOCTEXT("Defeated", "{0} is done."), BossData->BossName)
		: BossData->DefeatMessage);
	UE_LOG(LogNoirBoss, Log, TEXT("%s: defeated by %s."), *GetName(), *GetNameSafe(Killer));
	OnDefeated();

	if (BossData->bCompleteLevelOnDefeat)
	{
		GetWorldTimerManager().SetTimer(DefeatTimer, this, &ANoirBoss::CompleteLevel, FMath::Max(0.01f, BossData->DefeatDelay));
	}
}

void ANoirBoss::CompleteLevel()
{
	if (ANoirGameMode* GM = ANoirGameMode::Get(this))
	{
		GM->TryCompleteLevel();
	}
}

// ---------- Attacks ----------

FVector ANoirBoss::AimAtPlayer() const
{
	const APawn* Player = GetPlayer();
	if (!Player)
	{
		return GetActorForwardVector();
	}
	return (Player->GetActorLocation() - Muzzle->GetComponentLocation()).GetSafeNormal();
}

ANoirEnemyProjectile* ANoirBoss::FireBullet(const FVector& Direction, float Speed, const FVector* Origin)
{
	const float UseSpeed = Speed > 0.f ? Speed : BossData->ProjectileSpeed;
	TSubclassOf<ANoirEnemyProjectile> Class = BossData->ProjectileClass;
	if (!Class)
	{
		Class = ANoirEnemyProjectile::StaticClass();
	}
	const FVector Start = Origin ? *Origin : Muzzle->GetComponentLocation();
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ANoirEnemyProjectile* Bullet = GetWorld()->SpawnActor<ANoirEnemyProjectile>(Class, Start, Direction.Rotation(), Params);
	if (Bullet)
	{
		// Boss bullets never stop each other (dense patterns spawn on top of each other and cross).
		LiveBullets.RemoveAll([](const TWeakObjectPtr<ANoirEnemyProjectile>& B) { return !B.IsValid(); });
		for (const TWeakObjectPtr<ANoirEnemyProjectile>& Other : LiveBullets)
		{
			Bullet->Collision->IgnoreActorWhenMoving(Other.Get(), true);
			Other->Collision->IgnoreActorWhenMoving(Bullet, true);
		}
		LiveBullets.Add(Bullet);
		Bullet->Launch(Direction * UseSpeed, BossData->ProjectileDamage);
	}
	if (BossData->ShootSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, BossData->ShootSound, Start);
	}
	return Bullet;
}

void ANoirBoss::Summon(int32 Count)
{
	int32 Spawned = 0;
	for (int32 i = 0; i < Count; ++i)
	{
		if (GetMinionsAlive() >= BossData->MaxMinionsAlive)
		{
			break;
		}
		// Use the next free minion point; with no points, a circle around the boss.
		FVector Spot;
		const int32 Slot = Minions.Num();
		if (Arena && Arena->MinionPoints.Num() > 0)
		{
			// Prefer a point nobody stands on.
			int32 Best = Slot % Arena->MinionPoints.Num();
			for (int32 p = 0; p < Arena->MinionPoints.Num(); ++p)
			{
				const FVector Candidate = Arena->GetMinionPoint(p);
				const bool bTaken = Minions.ContainsByPredicate([&](const FMinionSlot& S)
				{
					return S.Minion.IsValid() && !S.Minion->IsDead() && FVector::DistSquared(S.Spot, Candidate) < 100.f * 100.f;
				});
				if (!bTaken)
				{
					Best = p;
					break;
				}
			}
			Spot = Arena->GetMinionPoint(Best);
		}
		else
		{
			const float Yaw = 360.f * float(Slot) / 6.f + GetActorRotation().Yaw;
			Spot = GetActorLocation() + FRotator(0.f, Yaw, 0.f).Vector() * SummonCircleRadius;
		}

		if (ANoirEnemy* Minion = SpawnMinion(Spot))
		{
			// Reuse a slot whose minion is gone for good, so the revive list doesn't grow forever.
			FMinionSlot* Free = Minions.FindByPredicate([](const FMinionSlot& S) { return !S.Minion.IsValid(); });
			FMinionSlot& Target = Free ? *Free : Minions.AddDefaulted_GetRef();
			Target.Minion = Minion;
			Target.Spot = Spot;
			Target.DiedAt = -1.0;
			++Spawned;
		}
	}
	UE_LOG(LogNoirBoss, Log, TEXT("%s: summoned %d (alive %d)."), *GetName(), Spawned, GetMinionsAlive());
}

ANoirEnemy* ANoirBoss::SpawnMinion(const FVector& Spot)
{
	UWorld* World = GetWorld();
	// Stand it on the floor under the spot.
	FVector Where = Spot;
	FHitResult Hit;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(NoirBossSummon), false, this);
	if (World->LineTraceSingleByChannel(Hit, Spot + FVector(0, 0, 300.f), Spot - FVector(0, 0, 3000.f), ECC_WorldStatic, Query))
	{
		Where = Hit.ImpactPoint + FVector(0, 0, 100.f);
	}
	const APawn* Player = GetPlayer();
	const FRotator Facing = Player ? FRotator(0.f, (Player->GetActorLocation() - Where).Rotation().Yaw, 0.f) : FRotator::ZeroRotator;

	TSubclassOf<ANoirEnemy> Class = BossData->MinionClass;
	if (!Class)
	{
		Class = ANoirEnemy::StaticClass();
	}
	ANoirEnemy* Minion = World->SpawnActorDeferred<ANoirEnemy>(Class, FTransform(Facing, Where), this, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Minion)
	{
		return nullptr;
	}
	if (BossData->MinionData)
	{
		Minion->EnemyData = BossData->MinionData;
	}
	UGameplayStatics::FinishSpawningActor(Minion, FTransform(Facing, Where));
	SpawnPuff(BossData->TeleportEffect, Where);
	return Minion;
}

void ANoirBoss::TickMinions(double Now)
{
	for (FMinionSlot& Slot : Minions)
	{
		if (!Slot.Minion.IsValid() || !Slot.Minion->IsDead())
		{
			continue;
		}
		if (Slot.DiedAt < 0.0)
		{
			Slot.DiedAt = Now;
			continue;
		}
		if (BossData->bReviveMinions && Now - Slot.DiedAt >= BossData->ReviveDelay)
		{
			// Stitched back up: a fresh one where the body fell.
			const FVector Spot = Slot.Spot;
			Slot.Minion->Destroy();
			Slot.Minion = SpawnMinion(Spot);
			Slot.DiedAt = -1.0;
			Shout(LOCTEXT("Revived", "Stitched back up."));
		}
	}
}

void ANoirBoss::Relocate()
{
	if (!Arena || Arena->BossPoints.Num() == 0)
	{
		return;
	}
	const int32 Num = Arena->BossPoints.Num();
	if (PointIndex < 0)
	{
		// Placed by hand, not moved yet: count the nearest point as the one it stands on, so the first move goes elsewhere.
		float BestDist = TNumericLimits<float>::Max();
		for (int32 i = 0; i < Num; ++i)
		{
			const float Dist = FVector::DistSquared(Arena->GetBossPoint(i), GetActorLocation());
			if (Dist < BestDist)
			{
				BestDist = Dist;
				PointIndex = i;
			}
		}
	}
	int32 Next = 0;
	if (Num > 1)
	{
		Next = FMath::RandRange(0, Num - 2);
		if (PointIndex >= 0 && Next >= PointIndex)
		{
			++Next;
		}
	}
	SpawnPuff(BossData->TeleportEffect, GetActorLocation());
	PointIndex = Next;
	SetActorLocation(Arena->GetBossPoint(PointIndex), false, nullptr, ETeleportType::TeleportPhysics);
	SpawnPuff(BossData->TeleportEffect, GetActorLocation());
}

// ---------- Look ----------

void ANoirBoss::SetTint(const FLinearColor& Color)
{
	Sprite->SetSpriteColor(Color);
}

void ANoirBoss::RefreshTint(double Now)
{
	if (Now < TintUntil)
	{
		return; // hit flash still showing
	}
	if (State == ENoirBossState::Fighting && Stage == EAttackStage::Windup && BossData)
	{
		SetTint(BossData->WindupColor);
	}
	else if (IsShielded() || State == ENoirBossState::PhaseTransition)
	{
		SetTint(ShieldTint);
	}
	else
	{
		SetTint(FLinearColor::White);
	}
}

void ANoirBoss::PlayIdle()
{
	if (BossData && BossData->IdleFlipbook)
	{
		Sprite->SetFlipbook(BossData->IdleFlipbook);
		Sprite->SetLooping(true);
		Sprite->PlayFromStart();
	}
}

void ANoirBoss::PlayAttackAnim()
{
	if (!BossData || !BossData->AttackFlipbook)
	{
		return;
	}
	Sprite->SetFlipbook(BossData->AttackFlipbook);
	Sprite->SetLooping(false);
	Sprite->PlayFromStart();
	GetWorldTimerManager().SetTimer(AnimTimer, this, &ANoirBoss::PlayIdle, FMath::Max(0.05f, BossData->AttackFlipbook->GetTotalDuration()));
}

void ANoirBoss::Shout(const FText& Message)
{
	if (ANoirGameMode* GM = ANoirGameMode::Get(this))
	{
		GM->ShowMessage(Message);
	}
}

void ANoirBoss::SpawnPuff(UNiagaraSystem* Effect, const FVector& Where) const
{
	if (Effect && BossData)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Effect, Where, FRotator::ZeroRotator, FVector(BossData->EffectScale));
	}
}

#undef LOCTEXT_NAMESPACE
