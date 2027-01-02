// An enemy type: health, how it spots and shoots you, how it looks and sounds.
// A new enemy type is a new DA_Enemy_* asset (and maybe a BP child of ANoirEnemy for its art), not new code.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NoirEnemyData.generated.h"

class ANoirEnemyProjectile;
class UNiagaraSystem;
class UPaperFlipbook;
class USoundBase;

UCLASS(BlueprintType)
class GAMEOFF24_API UNoirEnemyData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy")
	FText EnemyName;

	/** Card damage is 100 by default, so 100 = one shot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "1"))
	float MaxHealth = 100.f;

	/** Must die before the finish opens. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy")
	bool bCountsTowardClear = true;

	// ---------- Spotting ----------

	/** How far it sees the player (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spotting", meta = (ClampMin = "0"))
	float SightRange = 4000.f;

	/** Only shoots with a clear line to the player. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spotting")
	bool bNeedsLineOfSight = true;

	/** Turns the sprite to face the player (Paper2D billboard). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spotting")
	bool bFacePlayer = true;

	// ---------- Shooting ----------

	/** Spawned toward the player. Empty = the plain ANoirEnemyProjectile. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shooting")
	TSubclassOf<ANoirEnemyProjectile> ProjectileClass;

	/** Seconds from first seeing you to the first shot (your window to react). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shooting", meta = (ClampMin = "0"))
	float FirstShotDelay = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shooting", meta = (ClampMin = "0.05"))
	float FireInterval = 1.5f;

	/** Bullet speed (cm/s). Slow enough to dodge at run speed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shooting", meta = (ClampMin = "1"))
	float ProjectileSpeed = 2500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shooting", meta = (ClampMin = "0"))
	float ProjectileDamage = 100.f;

	/** 0 = aim where you are, 1 = aim where you'll be if you keep running straight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shooting", meta = (ClampMin = "0", ClampMax = "1"))
	float AimLead = 0.f;

	/** Bullets per trigger pull (tommy-gun goons: 3). 1 = single shots. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shooting", meta = (ClampMin = "1", ClampMax = "12"))
	int32 ShotsPerBurst = 1;

	/** Seconds between the bullets of one burst. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shooting", meta = (ClampMin = "0.02", EditCondition = "ShotsPerBurst > 1"))
	float BurstInterval = 0.12f;

	/** Random cone (degrees) around the aim, per bullet. 0 = dead on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shooting", meta = (ClampMin = "0", ClampMax = "30"))
	float SpreadDegrees = 0.f;

	/** Seconds before each shot (or burst) that the enemy flashes WindUpColor, so you can read it coming. 0 = no warning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shooting", meta = (ClampMin = "0"))
	float WindUpTime = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shooting")
	FLinearColor WindUpColor = FLinearColor(1.f, 0.15f, 0.1f, 1.f);

	// ---------- Movement (0 = stands still, like the original gunman) ----------

	/** Once it has seen you, sidesteps across your line of fire, up to this far (cm) from where it was placed. 0 = holds still. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0"))
	float StrafeDistance = 0.f;

	/** Sidestep speed (cm/s). Your run speed is 900. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0"))
	float StrafeSpeed = 350.f;

	/** Keeps strafing while it shoots (off = stops to shoot during the wind-up and burst). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	bool bStrafeWhileShooting = false;

	// ---------- Look and sound ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UPaperFlipbook> IdleFlipbook;

	/** Held during the warning, with the barrel pointing toward the player. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UPaperFlipbook> AimFlipbook;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	float MuzzleHeight = 40.f;

	/** Horizontal offset on the sprite plane, measured from the firing cel's pivot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	float MuzzleSide = 0.f;

	/** Played once per shot, then back to idle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UPaperFlipbook> ShootFlipbook;

	/** Played once on death and held on its last frame. Empty = the sprite disappears. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UPaperFlipbook> DeathFlipbook;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UNiagaraSystem> DeathEffect;

	/** Size of DeathEffect. NS_BulletBurst is made for bullets; shrink it for a death puff. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals", meta = (ClampMin = "0.01"))
	float DeathEffectScale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UNiagaraSystem> MuzzleEffect;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TObjectPtr<USoundBase> SpotSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TObjectPtr<USoundBase> ShootSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TObjectPtr<USoundBase> DeathSound;
};
