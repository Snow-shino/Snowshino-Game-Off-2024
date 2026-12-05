// Owns the cards the player holds: ammo, attacking, abilities, swapping, and the burn-away.
// Pickups find this component on whatever touched them, so they never cast to a player class.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NoirCardData.h"
#include "NoirCardComponent.generated.h"

class UPaperFlipbookComponent;
class UMaterialInstanceDynamic;

USTRUCT(BlueprintType)
struct FNoirHeldCard
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Card")
	TObjectPtr<UNoirCardData> Data = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Card")
	int32 Ammo = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNoirCardsChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNoirCardBurn, UNoirCardData*, Card, bool, bUsedAbility);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNoirCardAttack, UNoirCardData*, Card);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNoirCardAbility, UNoirCardData*, Card, ENoirAbility, Ability);

UCLASS(ClassGroup = (Noir), meta = (BlueprintSpawnableComponent))
class GAMEOFF24_API UNoirCardComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNoirCardComponent();

	/** The cigar: what you hold with no card. AmmoPerAttack 0, Ability None. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cards")
	TObjectPtr<UNoirCardData> UnarmedCard;

	/** How many different cards you can carry. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cards", meta = (ClampMin = "1"))
	int32 MaxCards = 2;

	/** When full, picking up a new card replaces the one in your hand. Off = the pickup stays in the level. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cards")
	bool bReplaceActiveWhenFull = false;

	/** Seconds the burn-away takes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burn", meta = (ClampMin = "0.05"))
	float BurnDuration = 0.6f;

	/** Scalar parameter on the hands material driven from 0 to 1 during the burn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burn")
	FName BurnParameterName = TEXT("Burn");

	/** Hands shaking "it's hot!" flipbook, played on the HotHands layer during the burn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burn")
	TObjectPtr<UPaperFlipbook> HotHandsFlipbook;

	UPROPERTY(BlueprintAssignable, Category = "Cards|Events") FNoirCardsChanged OnCardsChanged;
	UPROPERTY(BlueprintAssignable, Category = "Cards|Events") FNoirCardAttack OnAttack;
	UPROPERTY(BlueprintAssignable, Category = "Cards|Events") FNoirCardAbility OnAbilityUsed;
	UPROPERTY(BlueprintAssignable, Category = "Cards|Events") FNoirCardBurn OnBurnStarted;
	UPROPERTY(BlueprintAssignable, Category = "Cards|Events") FNoirCardBurn OnBurnFinished;
	/** Fired when the slam lands, at the impact point (play NS_GroundSlam here). */
	UPROPERTY(BlueprintAssignable, Category = "Cards|Events") FNoirCardAttack OnSlamLanded;
	/** Switchblade dash started / ended. */
	UPROPERTY(BlueprintAssignable, Category = "Cards|Events") FNoirCardAttack OnDashStarted;
	UPROPERTY(BlueprintAssignable, Category = "Cards|Events") FNoirCardAttack OnDashEnded;

	/** Ring spawned by slams whose card doesn't name its own SlamEffectClass. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cards")
	TSubclassOf<AActor> DefaultSlamEffectClass;

	/** Last slam impact point (for tests and effects). */
	UFUNCTION(BlueprintPure, Category = "Cards") FVector GetLastSlamLocation() const { return LastSlamLocation; }
	UFUNCTION(BlueprintPure, Category = "Cards") bool IsDashing() const { return DashTimeLeft > 0.f; }
	UFUNCTION(BlueprintPure, Category = "Cards") bool IsSlamming() const { return bSlamming; }
	UFUNCTION(BlueprintPure, Category = "Cards") bool IsTriggerHeld() const { return bTriggerHeld; }

	// ---------- Pure math (unit tested in NoirWeaponTests.cpp) ----------

	/** Velocity after one shot's recoil: pushed opposite AimDir, horizontal speed capped (never slowed), lift when shooting behind. */
	static FVector ComputeRecoilVelocity(const FVector& Velocity, const FVector& AimDir, const FNoirAttackMovement& Settings, bool bInAir);
	/** Velocity after a lunge: at least LungeSpeed along the (flattened) look direction, other motion kept. */
	static FVector ComputeLungeVelocity(const FVector& Velocity, const FVector& LookDir, const FNoirAttackMovement& Settings);
	/** Direction of a straight-line dash: where you look, Z limited. */
	static FVector ComputeDashDirection(const FVector& LookDir, float MaxPitchZ);

	/** Hook up the first-person flipbooks (the character does this in BeginPlay). */
	UFUNCTION(BlueprintCallable, Category = "Cards")
	void SetFlipbooks(UPaperFlipbookComponent* InHands, UPaperFlipbookComponent* InHotHands);

	/** Returns false if the card can't be taken (hands full); the pickup then stays. */
	UFUNCTION(BlueprintCallable, Category = "Cards")
	bool TryAddCard(UNoirCardData* Card);

	UFUNCTION(BlueprintCallable, Category = "Cards") void StartAttack();
	UFUNCTION(BlueprintCallable, Category = "Cards") void StopAttack();
	UFUNCTION(BlueprintCallable, Category = "Cards") void UseAbility();
	/** +1 next card, -1 previous. */
	UFUNCTION(BlueprintCallable, Category = "Cards") void CycleCard(int32 Direction);

	UFUNCTION(BlueprintPure, Category = "Cards") UNoirCardData* GetActiveCard() const;
	UFUNCTION(BlueprintPure, Category = "Cards") int32 GetActiveAmmo() const;
	UFUNCTION(BlueprintPure, Category = "Cards") const TArray<FNoirHeldCard>& GetCards() const { return Cards; }
	UFUNCTION(BlueprintPure, Category = "Cards") int32 GetActiveIndex() const { return ActiveIndex; }
	UFUNCTION(BlueprintPure, Category = "Cards") bool IsBurning() const { return bBurning; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	void AttackOnce(const UNoirCardData* Card, float DamageOverride, bool bUseAmmo);
	void HandleAutoFire();
	void HandleBurstShot();
	void BeginBurn(bool bUsedAbility);
	void FinishBurn();
	void RefreshHands();
	void PlayAttackFlipbook(const UNoirCardData* Card);
	bool GetAim(FVector& OutStart, FVector& OutDir) const;

	UFUNCTION()
	void HandleOwnerLanded(const FHitResult& Hit);

	void ApplyAttackMovement(const UNoirCardData* Card, const FVector& AimDir);
	void StartDash(UNoirCardData* Card, const FVector& LookDir);
	void TickDash(float DeltaTime);
	void EndDash();
	void TickHover();
	void TickLunge(float DeltaTime);
	void UpdateTickEnabled();

	UPROPERTY() TArray<FNoirHeldCard> Cards;
	int32 ActiveIndex = INDEX_NONE;

	UPROPERTY() TObjectPtr<UPaperFlipbookComponent> Hands;
	UPROPERTY() TObjectPtr<UPaperFlipbookComponent> HotHands;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> HandsMID;

	bool bTriggerHeld = false;
	float LastAttackTime = -100.f;
	FTimerHandle AutoFireTimer;
	FTimerHandle AttackAnimTimer;

	// Rapid-fire burst
	FTimerHandle BurstTimer;
	UPROPERTY() TObjectPtr<UNoirCardData> BurstCard = nullptr;
	int32 BurstShotsLeft = 0;

	// Slam
	bool bSlamming = false;
	UPROPERTY() TObjectPtr<UNoirCardData> SlamCard = nullptr;

	FVector LastSlamLocation = FVector::ZeroVector;

	// Punch lunge carry
	float LungeTimeLeft = 0.f;
	FVector LungeDir = FVector::ZeroVector;
	float LungeHoldSpeed = 0.f;

	// Dash
	float DashTimeLeft = 0.f;
	FVector DashDir = FVector::ZeroVector;
	float DashSpeed = 0.f;
	UPROPERTY() TObjectPtr<UNoirCardData> DashCard = nullptr;
	UPROPERTY() TSet<TObjectPtr<AActor>> DashHitActors;

	// Burn
	bool bBurning = false;
	bool bBurnFromAbility = false;
	UPROPERTY() TObjectPtr<UNoirCardData> BurningCard = nullptr;
	float BurnElapsed = 0.f;
};
