// A boss fight: one actor that runs its phases and attack lists from a UNoirBossData asset.
// Takes HitsToKill hits (any damaging hit = one), moves between its arena's boss points when hit,
// can summon minions (ANoirEnemy), hide behind them (shield) and stitch them back up (revive).
// Its health bar sits at the bottom of the screen (UNoirBossBarWidget) while the fight is on.
// Docs/Features/bosses.md.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NoirBossData.h"
#include "NoirBoss.generated.h"

class ANoirBossArena;
class ANoirEnemy;
class ANoirEnemyProjectile;
class UCapsuleComponent;
class UNoirBossBarWidget;
class UPaperFlipbookComponent;

UENUM(BlueprintType)
enum class ENoirBossState : uint8
{
	/** Waiting for the player to walk into the arena (or the run to start, with no arena). */
	Dormant,
	/** Bar slides in, name card; no attacks yet. */
	Intro,
	Fighting,
	/** Between phases: taunt, relocate, summon. Can't be hit. */
	PhaseTransition,
	Defeated
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNoirBossStateChanged, ENoirBossState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNoirBossHit, int32, HitsLeft, int32, HitsTotal);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNoirBossPhaseChanged, int32, PhaseIndex);

UCLASS(Blueprintable)
class GAMEOFF24_API ANoirBoss : public AActor
{
	GENERATED_BODY()

public:
	ANoirBoss();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss")
	TObjectPtr<UNoirBossData> BossData;

	/** Walking into it starts the fight; its boss points and minion points are where it moves and summons.
	 *  Empty = the fight starts with the run, it stays put and summons in a circle around itself. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Boss")
	TObjectPtr<ANoirBossArena> Arena;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCapsuleComponent> Capsule;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPaperFlipbookComponent> Sprite;

	/** Bullets leave from here. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Muzzle;

	// ---------- Events (Blueprint polish, the bar, tests) ----------

	UPROPERTY(BlueprintAssignable, Category = "Boss|Events") FNoirBossStateChanged OnStateChanged;
	UPROPERTY(BlueprintAssignable, Category = "Boss|Events") FNoirBossHit OnHit;
	UPROPERTY(BlueprintAssignable, Category = "Boss|Events") FNoirBossPhaseChanged OnPhaseChanged;

	UFUNCTION(BlueprintImplementableEvent, Category = "Boss") void OnAttackWindup(ENoirBossAttackType Type);
	UFUNCTION(BlueprintImplementableEvent, Category = "Boss") void OnAttack(ENoirBossAttackType Type);
	UFUNCTION(BlueprintImplementableEvent, Category = "Boss") void OnShieldBlocked();
	UFUNCTION(BlueprintImplementableEvent, Category = "Boss") void OnDefeated();

	// ---------- State ----------

	UFUNCTION(BlueprintPure, Category = "Boss") ENoirBossState GetBossState() const { return State; }
	UFUNCTION(BlueprintPure, Category = "Boss") bool IsFightActive() const;
	UFUNCTION(BlueprintPure, Category = "Boss") bool IsDefeated() const { return State == ENoirBossState::Defeated; }
	UFUNCTION(BlueprintPure, Category = "Boss") int32 GetHitsLeft() const { return HitsLeft; }
	UFUNCTION(BlueprintPure, Category = "Boss") int32 GetHitsTotal() const;
	UFUNCTION(BlueprintPure, Category = "Boss") int32 GetPhaseIndex() const { return PhaseIndex; }
	UFUNCTION(BlueprintPure, Category = "Boss") FText GetPhaseName() const;
	/** Minions up and fighting (not dead, not waiting to be stitched back). */
	UFUNCTION(BlueprintPure, Category = "Boss") int32 GetMinionsAlive() const;
	/** Shielded right now (its phase says so and minions stand). */
	UFUNCTION(BlueprintPure, Category = "Boss") bool IsShielded() const;
	/** Can a hit land right now (fighting, not shielded, not in the after-hit window). */
	UFUNCTION(BlueprintPure, Category = "Boss") bool IsVulnerable() const;
	/** Index into the arena's boss points it stands at (-1 = its placed spot). */
	UFUNCTION(BlueprintPure, Category = "Boss") int32 GetPointIndex() const { return PointIndex; }
	UFUNCTION(BlueprintPure, Category = "Boss") UNoirBossBarWidget* GetBarWidget() const { return BarWidget; }

	// ---------- Actions ----------

	/** The arena calls this when the player walks in. Does nothing unless dormant. */
	UFUNCTION(BlueprintCallable, Category = "Boss") void StartFight();

	virtual void Tick(float DeltaSeconds) override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	enum class EAttackStage : uint8 { Idle, Windup, Active, Recovery };

	struct FMinionSlot
	{
		TWeakObjectPtr<ANoirEnemy> Minion;
		FVector Spot = FVector::ZeroVector;
		double DiedAt = -1.0;
	};

	void SetState(ENoirBossState NewState);
	void EnterPhase(int32 NewPhase, bool bWithTransition);
	void TickFight(double Now, float DeltaSeconds);
	void TickMinions(double Now);
	void BeginNextAttack(double Now);
	void ExecuteAttack(double Now);
	void EndAttack(double Now);
	void CancelAttack(double Now, float Delay);

	const FNoirBossPhase* GetPhase() const;
	const FNoirBossAttack* GetAttack() const;
	float Tempo() const;

	ANoirEnemyProjectile* FireBullet(const FVector& Direction, float Speed, const FVector* Origin = nullptr);
	FVector AimAtPlayer() const;
	static bool IsPatternAttack(ENoirBossAttackType Type);
	/** One shot of a stream, or one wave of a pattern. */
	void FirePatternStep(const FNoirBossAttack& Attack);
	FVector FlatOrigin(ENoirBulletHeight Height, int32 Step) const;
	void Summon(int32 Count);
	ANoirEnemy* SpawnMinion(const FVector& Spot);
	void Relocate();
	void Defeat(AActor* Killer);
	void CompleteLevel();

	void SetTint(const FLinearColor& Color);
	void RefreshTint(double Now);
	void PlayIdle();
	void PlayAttackAnim();
	void Shout(const FText& Message);
	void SpawnPuff(UNiagaraSystem* Effect, const FVector& Where) const;
	void ShowBar();

	UFUNCTION() void HandlePlayerEnteredArena();

	APawn* GetPlayer() const;
	bool IsRunLive() const;

	ENoirBossState State = ENoirBossState::Dormant;
	int32 HitsLeft = 1;
	int32 PhaseIndex = -1;
	int32 PointIndex = -1;

	EAttackStage Stage = EAttackStage::Idle;
	int32 AttackIndex = -1;
	double StageEnd = 0.0;
	double StateEnd = 0.0;
	double InvulnerableUntil = 0.0;
	double TintUntil = 0.0;
	double LastShieldMessage = -100.0;
	int32 BulletsLeft = 0;
	int32 PatternStep = 0;
	float PatternYaw = 0.f;
	TArray<TWeakObjectPtr<ANoirEnemyProjectile>> LiveBullets;
	double NextBulletTime = 0.0;
	FVector ChargeDir = FVector::ZeroVector;
	float ChargeLeft = 0.f;

	TArray<FMinionSlot> Minions;

	UPROPERTY() TObjectPtr<UNoirBossBarWidget> BarWidget;

	FTimerHandle AnimTimer;
	FTimerHandle DefeatTimer;
};
