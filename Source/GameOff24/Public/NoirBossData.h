// A boss, as data: name, how many hits it takes, its phases and each phase's attack list.
// A new boss is a new DA_Boss_* asset (plus a BP child of ANoirBoss for its art), not new code.
// Design and rules: Docs/Features/bosses.md.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NoirBossData.generated.h"

class ANoirEnemy;
class ANoirEnemyProjectile;
class UNiagaraSystem;
class UNoirBossBarWidget;
class UNoirEnemyData;
class UPaperFlipbook;
class USoundBase;

/** What one attack in a phase's list does. */
UENUM(BlueprintType)
enum class ENoirBossAttackType : uint8
{
	/** Count bullets at the player, one every Interval seconds. */
	AimedBurst,
	/** Count bullets at once in a flat fan (SpreadDegrees wide) toward the player. */
	Fan,
	/** Count bullets in a full flat circle at muzzle height. Jump it or put a wall between you. */
	Ring,
	/** MinionCount minions at the arena's minion points (up to MaxMinionsAlive). */
	Summon,
	/** Rushes at the player for ChargeDistance at ChargeSpeed; touching it kills. */
	Charge,
	/** Moves to another of the arena's boss points. */
	Relocate,
	/** Bullet hell: Arms streams turning SpinDegrees per shot, Count shots per arm, one every Interval. */
	Spiral,
	/** Bullet hell: a wall of bullets toward the player, CurtainWidth wide, with one gap (GapWidth) to slip through. */
	Curtain
};

/** Height of flat patterns (Ring, Spiral, Curtain) above the boss's feet: what the player has to do. */
UENUM(BlueprintType)
enum class ENoirBulletHeight : uint8
{
	/** Chest height: jump it, or get behind cover. */
	Chest,
	/** Ankle height: jump it. */
	Low,
	/** Head height: slide under it. */
	High,
	/** Low, High, Low...: per wave (Ring, Curtain) or per shot (Spiral). Jump, slide, jump. */
	Alternate
};

USTRUCT(BlueprintType)
struct FNoirBossAttack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	ENoirBossAttackType Type = ENoirBossAttackType::AimedBurst;

	/** Telegraph: the boss flashes WindupColor this long before the attack lands. Your window to react. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0"))
	float Windup = 0.6f;

	/** Pause after the attack before the next one starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0"))
	float Recovery = 1.0f;

	/** Bullets (AimedBurst, Fan, Ring, Curtain per wave; Spiral shots per arm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "1"))
	int32 Count = 3;

	/** AimedBurst, Spiral: seconds between shots. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0.02"))
	float Interval = 0.2f;

	/** Fan: total width in degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0", ClampMax = "360"))
	float SpreadDegrees = 40.f;

	/** Bullet speed (cm/s). 0 = the boss's default. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0"))
	float ProjectileSpeed = 0.f;

	/** Summon: how many. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0"))
	int32 MinionCount = 2;

	/** Charge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "100"))
	float ChargeSpeed = 2400.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "100"))
	float ChargeDistance = 1800.f;

	// ---------- Bullet hell (Fan, Ring, Curtain repeat; Spiral streams) ----------

	/** Fan, Ring, Curtain: fire the pattern this many times, WaveInterval apart. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Bullet Hell", meta = (ClampMin = "1", ClampMax = "30"))
	int32 Waves = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Bullet Hell", meta = (ClampMin = "0.05"))
	float WaveInterval = 0.45f;

	/** Ring: each wave turns this much, so the gaps move and you have to move with them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Bullet Hell")
	float WaveYawStep = 7.5f;

	/** Spiral: how many streams at once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Bullet Hell", meta = (ClampMin = "1", ClampMax = "12"))
	int32 Arms = 2;

	/** Spiral: degrees the streams turn per shot (negative = the other way). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Bullet Hell")
	float SpinDegrees = 12.f;

	/** Curtain: width of the wall (cm). Count bullets spread across it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Bullet Hell", meta = (ClampMin = "100"))
	float CurtainWidth = 2400.f;

	/** Curtain: width of the hole (cm), somewhere new each wave. 0 = no hole (jump or slide it). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Bullet Hell", meta = (ClampMin = "0"))
	float GapWidth = 260.f;

	/** Ring, Spiral, Curtain: how high the bullets fly. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Bullet Hell")
	ENoirBulletHeight Height = ENoirBulletHeight::Chest;

	/** Optional shout on the HUD when it starts ("Back on the slab!"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	FText Callout;
};

USTRUCT(BlueprintType)
struct FNoirBossPhase
{
	GENERATED_BODY()

	/** Shown under the bar while this phase runs ("He's stitching them back up"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase")
	FText PhaseName;

	/** Phase starts once the boss's hits left / total drops to this or below. The first phase should be 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase", meta = (ClampMin = "0", ClampMax = "1"))
	float StartsAtHealthFraction = 1.f;

	/** Played in order and looped, or picked at random (never the same twice in a row). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase")
	TArray<FNoirBossAttack> Attacks;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase")
	bool bRandomOrder = false;

	/** Minions summoned the moment the phase starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase", meta = (ClampMin = "0"))
	int32 MinionsOnEnter = 0;

	/** Can't be hurt while any of its minions stand: clear them, then hit it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase")
	bool bShieldedWhileMinionsAlive = false;

	/** After every hit it takes, it moves to another boss point (Neon White style: you chase it). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase")
	bool bRelocateOnHit = true;

	/** Multiplies every Windup and Recovery in this phase (0.7 = 30% faster). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase", meta = (ClampMin = "0.1"))
	float Tempo = 1.f;
};

UCLASS(BlueprintType)
class GAMEOFF24_API UNoirBossData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Big name on the bar ("The Coroner"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss")
	FText BossName;

	/** Small line over the name ("Suspect: your murder"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss")
	FText Title;

	/** Hits to kill. Any damaging hit counts as one, whatever the weapon, so the bar reads in clean segments. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss", meta = (ClampMin = "1", ClampMax = "50"))
	int32 HitsToKill = 9;

	/** After a hit it can't be hit again for this long (stops a Tommy Gun burst from deleting it). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss", meta = (ClampMin = "0"))
	float HitInvulnerability = 0.5f;

	/** Untouchable while it changes phase (taunt, relocate, summon). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss", meta = (ClampMin = "0"))
	float PhaseTransitionTime = 1.2f;

	/** From the fight starting (bar slides in) to its first attack. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss", meta = (ClampMin = "0"))
	float IntroTime = 1.5f;

	/** Ordered by StartsAtHealthFraction, highest first. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss")
	TArray<FNoirBossPhase> Phases;

	/** Killing it finishes the level (no exit to reach), after DefeatDelay. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss")
	bool bCompleteLevelOnDefeat = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss", meta = (ClampMin = "0"))
	float DefeatDelay = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss")
	FText DefeatMessage;

	// ---------- Shooting ----------

	/** Empty = the plain ANoirEnemyProjectile. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shooting")
	TSubclassOf<ANoirEnemyProjectile> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shooting", meta = (ClampMin = "1"))
	float ProjectileSpeed = 2200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shooting", meta = (ClampMin = "0"))
	float ProjectileDamage = 100.f;

	// ---------- Minions ----------

	/** What Summon spawns. Empty = plain ANoirEnemy. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minions")
	TSubclassOf<ANoirEnemy> MinionClass;

	/** Their data. Set bCountsTowardClear off in it: the boss is the clear. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minions")
	TObjectPtr<UNoirEnemyData> MinionData;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minions", meta = (ClampMin = "0"))
	int32 MaxMinionsAlive = 4;

	/** Dead minions get back up after ReviveDelay while the boss lives (The Coroner). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minions")
	bool bReviveMinions = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Minions", meta = (ClampMin = "0.1"))
	float ReviveDelay = 5.f;

	// ---------- Look and sound ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UPaperFlipbook> IdleFlipbook;

	/** Played once per attack, then back to idle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UPaperFlipbook> AttackFlipbook;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	FLinearColor WindupColor = FLinearColor(1.f, 0.15f, 0.1f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	FLinearColor HitColor = FLinearColor(1.f, 1.f, 1.f, 0.35f);

	/** Puff where it leaves and where it lands when it relocates, and where a minion gets back up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UNiagaraSystem> TeleportEffect;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UNiagaraSystem> HitEffect;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UNiagaraSystem> DeathEffect;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals", meta = (ClampMin = "0.01"))
	float EffectScale = 0.5f;

	/** Empty = UNoirBossBarWidget's code layout. A WBP_ child restyles it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TSubclassOf<UNoirBossBarWidget> BarWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound") TObjectPtr<USoundBase> IntroSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound") TObjectPtr<USoundBase> WindupSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound") TObjectPtr<USoundBase> ShootSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound") TObjectPtr<USoundBase> HitSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound") TObjectPtr<USoundBase> ShieldBlockSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound") TObjectPtr<USoundBase> DeathSound;

	/** Index of the phase for this many hits left: the last phase whose StartsAtHealthFraction >= left / total. */
	UFUNCTION(BlueprintPure, Category = "Boss")
	int32 GetPhaseIndexForHits(int32 HitsLeft) const;

	/** Same rule on a plain list (tests). */
	static int32 PhaseIndexFor(const TArray<FNoirBossPhase>& InPhases, int32 HitsLeft, int32 HitsTotal);

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
