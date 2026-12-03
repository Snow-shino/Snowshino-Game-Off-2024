#include "NoirCardComponent.h"

#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "TimerManager.h"

UNoirCardComponent::UNoirCardComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // only ticks during a burn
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
}

void UNoirCardComponent::StopAttack()
{
	bTriggerHeld = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AutoFireTimer);
	}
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
	{
		// Lunge where you look. Don't let it fire you straight into the sky.
		FVector DashDir = Dir;
		DashDir.Z = FMath::Clamp(DashDir.Z, -0.5, 0.35);
		Character->LaunchCharacter(DashDir.GetSafeNormal() * Card->AbilityStrength, true, true);
		BeginBurn(true);
		break;
	}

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
	const FVector Origin = Hit.ImpactPoint.IsNearlyZero() ? Pawn->GetActorLocation() : FVector(Hit.ImpactPoint);
	TArray<AActor*> Ignore;
	Ignore.Add(Pawn);
	UGameplayStatics::ApplyRadialDamage(this, SlamCard->AbilityDamage, Origin, SlamCard->AbilityRadius,
		UDamageType::StaticClass(), Ignore, Pawn, Pawn->GetController(), true, ECC_Visibility);
	OnSlamLanded.Broadcast(SlamCard);
	SlamCard = nullptr;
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

	if (!bBurning)
	{
		SetComponentTickEnabled(false);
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
	SetComponentTickEnabled(false);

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
