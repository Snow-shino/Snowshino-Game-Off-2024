#include "NoirCardComponent.h"

#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NoirShockwaveRing.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "TimerManager.h"

UNoirCardComponent::UNoirCardComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // only ticks during a burn, dash or hover
	DefaultSlamEffectClass = ANoirShockwaveRing::StaticClass();
}

// ---------- pure math ----------

FVector UNoirCardComponent::ComputeRecoilVelocity(const FVector& Velocity, const FVector& AimDir, const FNoirAttackMovement& Settings, bool bInAir)
{
	const float Push = bInAir ? Settings.AirRecoilSpeed : Settings.GroundRecoilSpeed;
	const FVector Aim = AimDir.GetSafeNormal();
	if (Push <= 0.f || Aim.IsNearlyZero())
	{
		return Velocity;
	}

	FVector Out = Velocity - Aim * Push;

	// Horizontal cap: recoil can't push you past the cap, but never brakes you if you were already faster.
	const double Before2D = Velocity.Size2D();
	const double After2D = Out.Size2D();
	const double Cap = FMath::Max(static_cast<double>(Settings.RecoilMaxHorizontalSpeed), Before2D);
	if (After2D > Cap && After2D > UE_KINDA_SMALL_NUMBER)
	{
		Out.X *= Cap / After2D;
		Out.Y *= Cap / After2D;
	}

	// Shooting behind the way you're flying lifts you (so you can keep shooting while you fly backward).
	if (bInAir && Settings.BackwardFireLift > 0.f)
	{
		const FVector Travel2D = FVector(Velocity.X, Velocity.Y, 0.0).GetSafeNormal();
		const FVector Aim2D = FVector(Aim.X, Aim.Y, 0.0).GetSafeNormal();
		// 1 = aiming straight back along your path, 0 = sideways or forward. Standing still in the air counts as
		// "backward" for any level aim, so you can hover in place.
		const float Behind = Travel2D.IsNearlyZero() ? (Aim2D.IsNearlyZero() ? 0.f : 1.f)
			: FMath::Max(0.f, static_cast<float>(-FVector::DotProduct(Travel2D, Aim2D)));
		if (Behind > 0.f && Out.Z < Settings.MaxLiftSpeed)
		{
			Out.Z = FMath::Min(Out.Z + Settings.BackwardFireLift * Behind, static_cast<double>(Settings.MaxLiftSpeed));
		}
	}
	return Out;
}

FVector UNoirCardComponent::ComputeLungeVelocity(const FVector& Velocity, const FVector& LookDir, const FNoirAttackMovement& Settings)
{
	if (Settings.LungeSpeed <= 0.f)
	{
		return Velocity;
	}
	const FVector Dir = ComputeDashDirection(LookDir, Settings.LungeMaxPitchZ);
	const double Along = FVector::DotProduct(Velocity, Dir);
	if (Along >= Settings.LungeSpeed)
	{
		return Velocity; // already faster that way
	}
	FVector Out = Velocity + Dir * (Settings.LungeSpeed - Along);
	// A punch shouldn't cancel a fall into a float, but should stop you sinking while you swing.
	Out.Z = FMath::Max(Out.Z, FMath::Min(Velocity.Z, 0.0));
	return Out;
}

FVector UNoirCardComponent::ComputeDashDirection(const FVector& LookDir, float MaxPitchZ)
{
	FVector Dir = LookDir.GetSafeNormal();
	if (Dir.IsNearlyZero())
	{
		return FVector::ForwardVector;
	}
	const double Z = FMath::Clamp(Dir.Z, -static_cast<double>(MaxPitchZ), static_cast<double>(MaxPitchZ));
	FVector Flat(Dir.X, Dir.Y, 0.0);
	if (Flat.IsNearlyZero())
	{
		Flat = FVector::ForwardVector; // looking straight up/down: dash forward-ish
	}
	Flat = Flat.GetSafeNormal() * FMath::Sqrt(FMath::Max(0.0, 1.0 - Z * Z));
	return FVector(Flat.X, Flat.Y, Z);
}

void UNoirCardComponent::BeginPlay()
{
	Super::BeginPlay();

	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		Character->LandedDelegate.AddDynamic(this, &UNoirCardComponent::HandleOwnerLanded);
	}
}

void UNoirCardComponent::SetFlipbooks(UPaperFlipbookComponent* InHands, UPaperFlipbookComponent* InHotHands)
{
	Hands = InHands;
	HotHands = InHotHands;
	HandsMID = Hands ? Hands->CreateDynamicMaterialInstance(0) : nullptr;
	if (HotHands)
	{
		HotHands->SetHiddenInGame(true);
	}
	RefreshHands();
}

UNoirCardData* UNoirCardComponent::GetActiveCard() const
{
	return Cards.IsValidIndex(ActiveIndex) ? Cards[ActiveIndex].Data.Get() : UnarmedCard.Get();
}

int32 UNoirCardComponent::GetActiveAmmo() const
{
	return Cards.IsValidIndex(ActiveIndex) ? Cards[ActiveIndex].Ammo : 0;
}

bool UNoirCardComponent::TryAddCard(UNoirCardData* Card)
{
	if (!Card)
	{
		return false;
	}

	// Same card again: top up its ammo.
	for (int32 i = 0; i < Cards.Num(); ++i)
	{
		if (Cards[i].Data == Card)
		{
			Cards[i].Ammo += Card->Ammo;
			OnCardsChanged.Broadcast();
			return true;
		}
	}

	FNoirHeldCard NewCard;
	NewCard.Data = Card;
	NewCard.Ammo = Card->Ammo;

	if (Cards.Num() < MaxCards)
	{
		ActiveIndex = Cards.Add(NewCard);
	}
	else if (bReplaceActiveWhenFull && Cards.IsValidIndex(ActiveIndex))
	{
		Cards[ActiveIndex] = NewCard;
	}
	else
	{
		return false;
	}

	StopAttack();
	RefreshHands();
	OnCardsChanged.Broadcast();
	return true;
}

void UNoirCardComponent::CycleCard(int32 Direction)
{
	if (bBurning || Cards.Num() < 2 || Direction == 0)
	{
		return;
	}
	ActiveIndex = (ActiveIndex + (Direction > 0 ? 1 : -1) + Cards.Num()) % Cards.Num();
	StopAttack();
	RefreshHands();
	OnCardsChanged.Broadcast();
}

// ---------- attack ----------

void UNoirCardComponent::StartAttack()
{
	bTriggerHeld = true;
	HandleAutoFire();
	UpdateTickEnabled();
}

void UNoirCardComponent::StopAttack()
{
	bTriggerHeld = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AutoFireTimer);
	}
	UpdateTickEnabled();
}

void UNoirCardComponent::HandleAutoFire()
{
	const UNoirCardData* Card = GetActiveCard();
	if (!bTriggerHeld || bBurning || BurstShotsLeft > 0 || !Card)
	{
		return;
	}

	UWorld* World = GetWorld();
	const float Now = World->GetTimeSeconds();
	const float Wait = LastAttackTime + Card->FireInterval - Now;
	if (Wait > 0.f)
	{
		// Too soon: try again when the weapon is ready (also stops click-spam beating the fire rate).
		World->GetTimerManager().SetTimer(AutoFireTimer, this, &UNoirCardComponent::HandleAutoFire, Wait, false);
		return;
	}

	LastAttackTime = Now;
	AttackOnce(Card, Card->Damage, true);

	if (Card->bFullyAutomatic && bTriggerHeld && !bBurning)
	{
		World->GetTimerManager().SetTimer(AutoFireTimer, this, &UNoirCardComponent::HandleAutoFire, Card->FireInterval, false);
	}
}

bool UNoirCardComponent::GetAim(FVector& OutStart, FVector& OutDir) const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn)
	{
		return false;
	}
	FRotator Rot;
	if (const APlayerController* PC = Cast<APlayerController>(Pawn->GetController()))
	{
		PC->GetPlayerViewPoint(OutStart, Rot);
	}
	else
	{
		Pawn->GetActorEyesViewPoint(OutStart, Rot);
	}
	OutDir = Rot.Vector();
	return true;
}

void UNoirCardComponent::AttackOnce(const UNoirCardData* Card, float DamageAmount, bool bUseAmmo)
{
	UWorld* World = GetWorld();
	APawn* Pawn = Cast<APawn>(GetOwner());
	FVector Start, Dir;
	if (!World || !Pawn || !Card || !GetAim(Start, Dir))
	{
		return;
	}
	AController* InstigatorController = Pawn->GetController();

	if (Card->AttackSound)
	{
		UGameplayStatics::PlaySound2D(this, Card->AttackSound);
	}
	PlayAttackFlipbook(Card);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(NoirAttack), true, Pawn);

	if (Card->ProjectileClass && !Card->bMelee)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = Pawn;
		SpawnParams.Instigator = Pawn;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		World->SpawnActor<AActor>(Card->ProjectileClass, Start + Dir * 60.0, Dir.Rotation(), SpawnParams);
	}
	else if (Card->bMelee)
	{
		TArray<FHitResult> Hits;
		World->SweepMultiByChannel(Hits, Start, Start + Dir * Card->Range, FQuat::Identity, ECC_Visibility,
			FCollisionShape::MakeSphere(Card->MeleeRadius), Params);
		TSet<AActor*> Damaged;
		for (const FHitResult& Hit : Hits)
		{
			AActor* Target = Hit.GetActor();
			if (Target && Target != Pawn && !Damaged.Contains(Target))
			{
				Damaged.Add(Target);
				UGameplayStatics::ApplyPointDamage(Target, DamageAmount, Dir, Hit, InstigatorController, Pawn, UDamageType::StaticClass());
			}
		}
	}
	else
	{
		FHitResult Hit;
		if (World->LineTraceSingleByChannel(Hit, Start, Start + Dir * Card->Range, ECC_Visibility, Params) && Hit.GetActor())
		{
			UGameplayStatics::ApplyPointDamage(Hit.GetActor(), DamageAmount, Dir, Hit, InstigatorController, Pawn, UDamageType::StaticClass());
		}
	}

	ApplyAttackMovement(Card, Dir);
	OnAttack.Broadcast(const_cast<UNoirCardData*>(Card));

	// Spend ammo; an empty card burns away.
	if (bUseAmmo && Card->AmmoPerAttack > 0 && Cards.IsValidIndex(ActiveIndex) && Cards[ActiveIndex].Data == Card)
	{
		Cards[ActiveIndex].Ammo = FMath::Max(0, Cards[ActiveIndex].Ammo - Card->AmmoPerAttack);
		OnCardsChanged.Broadcast();
		if (Cards[ActiveIndex].Ammo <= 0)
		{
			BeginBurn(false);
		}
	}
}

void UNoirCardComponent::ApplyAttackMovement(const UNoirCardData* Card, const FVector& AimDir)
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Card || !Move || DashTimeLeft > 0.f)
	{
		return;
	}
	const FNoirAttackMovement& M = Card->AttackMovement;
	const bool bInAir = Move->IsFalling();
	if (M.LungeSpeed > 0.f && M.LungeDuration > 0.f)
	{
		LungeDir = ComputeDashDirection(AimDir, M.LungeMaxPitchZ);
		LungeDir.Z = 0.0;
		LungeDir = LungeDir.GetSafeNormal();
		LungeHoldSpeed = M.LungeSpeed;
		LungeTimeLeft = M.LungeDuration;
	}
	FVector V = Move->Velocity;
	V = ComputeLungeVelocity(V, AimDir, M);
	V = ComputeRecoilVelocity(V, AimDir, M, bInAir);
	if (V.Equals(Move->Velocity, 0.1))
	{
		return;
	}
	if (!bInAir && V.Z > 1.0)
	{
		// Leave the ground cleanly if a shot lifts you (otherwise walking eats the Z).
		Move->SetMovementMode(MOVE_Falling);
	}
	Move->Velocity = V;
	UpdateTickEnabled();
}

void UNoirCardComponent::TickLunge(float DeltaTime)
{
	LungeTimeLeft -= DeltaTime;
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Move || LungeDir.IsNearlyZero() || DashTimeLeft > 0.f)
	{
		LungeTimeLeft = 0.f;
		return;
	}
	// Keep the punch dash going against ground braking (never slows you if you're faster).
	const double Along = FVector::DotProduct(FVector(Move->Velocity.X, Move->Velocity.Y, 0.0), LungeDir);
	if (Along < LungeHoldSpeed)
	{
		Move->Velocity += LungeDir * (LungeHoldSpeed - Along);
	}
}

void UNoirCardComponent::TickHover()
{
	const UNoirCardData* Card = BurstShotsLeft > 0 ? BurstCard.Get() : ((bTriggerHeld && !bBurning) ? GetActiveCard() : nullptr);
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Card || !Move || !Move->IsFalling() || Card->AttackMovement.HoverMaxFallSpeed <= 0.f)
	{
		return;
	}
	// Only while the gun can actually fire (an empty card burns, so this ends by itself).
	Move->Velocity.Z = FMath::Max(Move->Velocity.Z, -static_cast<double>(Card->AttackMovement.HoverMaxFallSpeed));
}

void UNoirCardComponent::UpdateTickEnabled()
{
	const UNoirCardData* Active = GetActiveCard();
	const bool bHoverCard = (BurstCard && BurstCard->AttackMovement.HoverMaxFallSpeed > 0.f)
		|| (bTriggerHeld && Active && Active->AttackMovement.HoverMaxFallSpeed > 0.f);
	SetComponentTickEnabled(bBurning || DashTimeLeft > 0.f || LungeTimeLeft > 0.f || bHoverCard);
}

void UNoirCardComponent::PlayAttackFlipbook(const UNoirCardData* Card)
{
	if (!Hands || !Card || !Card->AttackFlipbook)
	{
		return;
	}
	Hands->SetFlipbook(Card->AttackFlipbook);
	Hands->SetLooping(false);
	Hands->PlayFromStart();

	const float Length = Card->AttackFlipbook->GetTotalDuration();
	GetWorld()->GetTimerManager().SetTimer(AttackAnimTimer, [this]()
	{
		if (!bBurning)
		{
			RefreshHands();
		}
	}, FMath::Max(Length, 0.05f), false);
}

// ---------- ability ----------

void UNoirCardComponent::UseAbility()
{
	if (bBurning || !Cards.IsValidIndex(ActiveIndex))
	{
		return;
	}
	UNoirCardData* Card = Cards[ActiveIndex].Data;
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Card || !Character || Card->Ability == ENoirAbility::None)
	{
		return;
	}

	StopAttack();
	if (Card->AbilitySound)
	{
		UGameplayStatics::PlaySound2D(this, Card->AbilitySound);
	}

	FVector Start, Dir;
	GetAim(Start, Dir);

	switch (Card->Ability)
	{
	case ENoirAbility::DoubleJump:
		Character->LaunchCharacter(FVector(0.0, 0.0, Card->AbilityStrength), false, true);
		BeginBurn(true);
		break;

	case ENoirAbility::Dash:
		// Big straight-line dash where you look; you stab through enemies on the way.
		StartDash(Card, Dir);
		BeginBurn(true);
		break;

	case ENoirAbility::Slam:
		SlamCard = Card;
		if (Character->GetCharacterMovement() && Character->GetCharacterMovement()->IsMovingOnGround())
		{
			// Already on the ground: shockwave right away.
			FHitResult Fake;
			Fake.ImpactPoint = Character->GetActorLocation();
			bSlamming = true;
			HandleOwnerLanded(Fake);
		}
		else
		{
			bSlamming = true;
			Character->LaunchCharacter(FVector(0.0, 0.0, -Card->AbilityStrength), true, true);
		}
		BeginBurn(true);
		break;

	case ENoirAbility::RapidFire:
		// Fire a burst, then burn (the burn starts when the burst is done).
		BurstCard = Card;
		BurstShotsLeft = Card->AbilityShots;
		Cards.RemoveAt(ActiveIndex);
		ActiveIndex = INDEX_NONE;
		OnCardsChanged.Broadcast();
		GetWorld()->GetTimerManager().SetTimer(BurstTimer, this, &UNoirCardComponent::HandleBurstShot, Card->AbilityFireInterval, true, 0.f);
		UpdateTickEnabled();
		break;

	default:
		break;
	}

	OnAbilityUsed.Broadcast(Card, Card->Ability);
}

void UNoirCardComponent::HandleBurstShot()
{
	if (!BurstCard || BurstShotsLeft <= 0)
	{
		GetWorld()->GetTimerManager().ClearTimer(BurstTimer);
		return;
	}
	AttackOnce(BurstCard, BurstCard->AbilityDamage, false);
	if (--BurstShotsLeft <= 0)
	{
		GetWorld()->GetTimerManager().ClearTimer(BurstTimer);
		// The card is already out of the hand; burn its flipbook now.
		BurningCard = BurstCard;
		BurstCard = nullptr;
		bBurnFromAbility = true;
		bBurning = true;
		BurnElapsed = 0.f;
		if (Hands && BurningCard->HandsFlipbook)
		{
			Hands->SetFlipbook(BurningCard->HandsFlipbook);
			Hands->SetLooping(true);
			Hands->Play();
		}
		if (HotHands && HotHandsFlipbook)
		{
			HotHands->SetFlipbook(HotHandsFlipbook);
			HotHands->SetHiddenInGame(false);
			HotHands->PlayFromStart();
		}
		SetComponentTickEnabled(true);
		OnBurnStarted.Broadcast(BurningCard, true);
	}
}

void UNoirCardComponent::HandleOwnerLanded(const FHitResult& Hit)
{
	if (!bSlamming)
	{
		return;
	}
	bSlamming = false;

	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || !SlamCard)
	{
		return;
	}
	FVector Origin = Hit.ImpactPoint.IsNearlyZero() ? Pawn->GetActorLocation() : FVector(Hit.ImpactPoint);
	if (const ACharacter* Character = Cast<ACharacter>(Pawn))
	{
		// Put the ring on the floor under you, not at the capsule centre.
		Origin = Character->GetActorLocation() - FVector(0.0, 0.0, Character->GetSimpleCollisionHalfHeight() - 2.0);
	}
	LastSlamLocation = Origin;
	TArray<AActor*> Ignore;
	Ignore.Add(Pawn);
	UGameplayStatics::ApplyRadialDamage(this, SlamCard->AbilityDamage, Origin, SlamCard->AbilityRadius,
		UDamageType::StaticClass(), Ignore, Pawn, Pawn->GetController(), true, ECC_Visibility);

	// Knock physics things in the ring away.
	if (SlamCard->SlamImpulse > 0.f)
	{
		TArray<FOverlapResult> Overlaps;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(NoirSlam), false, Pawn);
		GetWorld()->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, FCollisionObjectQueryParams(ECC_PhysicsBody),
			FCollisionShape::MakeSphere(SlamCard->AbilityRadius), Params);
		for (const FOverlapResult& O : Overlaps)
		{
			if (UPrimitiveComponent* Prim = O.GetComponent(); Prim && Prim->IsSimulatingPhysics())
			{
				Prim->AddRadialImpulse(Origin, SlamCard->AbilityRadius, SlamCard->SlamImpulse, RIF_Linear, false);
			}
		}
	}

	// The ring.
	TSubclassOf<AActor> EffectClass = SlamCard->SlamEffectClass ? SlamCard->SlamEffectClass : DefaultSlamEffectClass;
	if (EffectClass)
	{
		const FTransform At(FRotator::ZeroRotator, Origin);
		if (AActor* Effect = GetWorld()->SpawnActorDeferred<AActor>(EffectClass, At, Pawn, Pawn, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			if (ANoirShockwaveRing* Ring = Cast<ANoirShockwaveRing>(Effect))
			{
				Ring->EndRadius = SlamCard->AbilityRadius;
			}
			Effect->FinishSpawning(At);
		}
	}
	OnSlamLanded.Broadcast(SlamCard);
	SlamCard = nullptr;
}

// ---------- dash ----------

void UNoirCardComponent::StartDash(UNoirCardData* Card, const FVector& LookDir)
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Card || !Move)
	{
		return;
	}
	DashCard = Card;
	DashDir = ComputeDashDirection(LookDir, Card->Dash.MaxPitchZ);
	DashSpeed = Card->AbilityStrength;
	DashTimeLeft = Card->Dash.Duration;
	DashHitActors.Reset();

	// Flying = no gravity, so the dash is a straight line. Ends wall runs and slides too.
	Move->SetMovementMode(MOVE_Flying);
	Move->Velocity = DashDir * DashSpeed;
	UpdateTickEnabled();
	OnDashStarted.Broadcast(Card);
}

void UNoirCardComponent::TickDash(float DeltaTime)
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Move || !DashCard)
	{
		EndDash();
		return;
	}

	// Stab whoever is on the path (once each).
	if (DashCard->Dash.HitRadius > 0.f && DashCard->AbilityDamage > 0.f)
	{
		const FVector Here = Character->GetActorLocation();
		TArray<FHitResult> Hits;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(NoirDash), false, Character);
		GetWorld()->SweepMultiByChannel(Hits, Here, Here + DashDir * DashSpeed * DeltaTime, FQuat::Identity, ECC_Visibility,
			FCollisionShape::MakeSphere(DashCard->Dash.HitRadius), Params);
		for (const FHitResult& Hit : Hits)
		{
			AActor* Target = Hit.GetActor();
			if (Target && Target != Character && !DashHitActors.Contains(Target) && Target->CanBeDamaged())
			{
				DashHitActors.Add(Target);
				UGameplayStatics::ApplyPointDamage(Target, DashCard->AbilityDamage, DashDir, Hit, Character->GetController(), Character, UDamageType::StaticClass());
			}
		}
	}

	DashTimeLeft -= DeltaTime;
	if (DashTimeLeft <= 0.f || Move->MovementMode != MOVE_Flying)
	{
		EndDash();
		return;
	}
	// Hold the line: speed and direction stay fixed (walls still stop you through normal collision).
	Move->Velocity = DashDir * DashSpeed;
}

void UNoirCardComponent::EndDash()
{
	UNoirCardData* Card = DashCard;
	const bool bWasDashing = DashTimeLeft > 0.f || DashCard != nullptr;
	DashTimeLeft = 0.f;
	DashCard = nullptr;
	DashHitActors.Reset();

	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;
	if (Move && Move->MovementMode == MOVE_Flying)
	{
		Move->SetMovementMode(MOVE_Falling);
		Move->Velocity = DashDir * DashSpeed * (Card ? Card->Dash.ExitSpeedFraction : 0.5f);
	}
	UpdateTickEnabled();
	if (bWasDashing)
	{
		OnDashEnded.Broadcast(Card);
	}
}

// ---------- burn ----------

void UNoirCardComponent::BeginBurn(bool bUsedAbility)
{
	if (!Cards.IsValidIndex(ActiveIndex))
	{
		return;
	}
	StopAttack();

	// The card leaves the hand now (can't be used again); the flipbook burns for BurnDuration.
	BurningCard = Cards[ActiveIndex].Data;
	Cards.RemoveAt(ActiveIndex);
	ActiveIndex = INDEX_NONE;
	OnCardsChanged.Broadcast();

	bBurning = true;
	bBurnFromAbility = bUsedAbility;
	BurnElapsed = 0.f;

	GetWorld()->GetTimerManager().ClearTimer(AttackAnimTimer);
	if (Hands && BurningCard && BurningCard->HandsFlipbook)
	{
		Hands->SetFlipbook(BurningCard->HandsFlipbook);
		Hands->SetLooping(true);
		Hands->Play();
	}
	if (HotHands && HotHandsFlipbook)
	{
		HotHands->SetFlipbook(HotHandsFlipbook);
		HotHands->SetHiddenInGame(false);
		HotHands->PlayFromStart();
	}

	SetComponentTickEnabled(true);
	OnBurnStarted.Broadcast(BurningCard, bUsedAbility);
}

void UNoirCardComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (DashTimeLeft > 0.f)
	{
		TickDash(DeltaTime);
	}
	if (LungeTimeLeft > 0.f)
	{
		TickLunge(DeltaTime);
	}
	TickHover();

	if (!bBurning)
	{
		UpdateTickEnabled();
		return;
	}

	BurnElapsed += DeltaTime;
	const float Alpha = FMath::Clamp(BurnElapsed / BurnDuration, 0.f, 1.f);
	if (HandsMID)
	{
		HandsMID->SetScalarParameterValue(BurnParameterName, Alpha);
	}
	if (Alpha >= 1.f)
	{
		FinishBurn();
	}
}

void UNoirCardComponent::FinishBurn()
{
	UNoirCardData* Burned = BurningCard;
	bBurning = false;
	BurningCard = nullptr;
	UpdateTickEnabled();

	if (HandsMID)
	{
		HandsMID->SetScalarParameterValue(BurnParameterName, 0.f);
	}
	if (HotHands)
	{
		HotHands->SetHiddenInGame(true);
		HotHands->Stop();
	}

	// Back to the cigar. If you still carry another card, it comes back up.
	ActiveIndex = Cards.Num() > 0 ? Cards.Num() - 1 : INDEX_NONE;
	RefreshHands();
	OnCardsChanged.Broadcast();
	OnBurnFinished.Broadcast(Burned, bBurnFromAbility);
}

void UNoirCardComponent::RefreshHands()
{
	if (!Hands)
	{
		return;
	}
	const UNoirCardData* Card = GetActiveCard();
	if (Card && Card->HandsFlipbook)
	{
		Hands->SetFlipbook(Card->HandsFlipbook);
	}
	Hands->SetLooping(true);
	Hands->Play();
}
