// A weapon "evidence card". You pick it up, then either attack with its limited ammo
// or spend it on its ability (one use). Either way the card burns away and you're back to the cigar.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NoirCardData.generated.h"

class UPaperFlipbook;
class UPaperSprite;
class USoundBase;
class UTexture2D;

/** What right-click (Ability) does with this card. Matches the old E_AbilityType. */
UENUM(BlueprintType)
enum class ENoirAbility : uint8
{
	None		UMETA(DisplayName = "None (Unarmed)"),
	DoubleJump	UMETA(DisplayName = "Double Jump (Revolver)"),
	Slam		UMETA(DisplayName = "Ground Slam (Brass Knuckles)"),
	Dash		UMETA(DisplayName = "Dash / Lunge (Switchblade)"),
	RapidFire	UMETA(DisplayName = "Rapid Fire Burst (Tommy Gun)")
};

/**
 * How firing a card moves you (Taylor, 2026-12-05). All zero = the shot doesn't move you.
 * Brass Knuckles use the lunge (each punch is a little dash forward); the Tommy Gun uses recoil and hover
 * (in the air, holding fire pushes you away from where you aim; shooting behind you lifts you so you can
 * keep shooting while you fly backward).
 */
USTRUCT(BlueprintType)
struct FNoirAttackMovement
{
	GENERATED_BODY()

	/** Each attack dashes you forward to at least this speed (cm/s) along where you look. Never slows you down. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lunge", meta = (ClampMin = "0"))
	float LungeSpeed = 0.f;

	/** For this long (s) after a punch, ground braking can't drop you below LungeSpeed, so the dash carries you. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lunge", meta = (ClampMin = "0"))
	float LungeDuration = 0.12f;

	/** Keeps the lunge from launching you into the sky or the floor (Z of the lunge direction). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lunge", meta = (ClampMin = "0", ClampMax = "1"))
	float LungeMaxPitchZ = 0.25f;

	/** Speed (cm/s) each shot adds opposite to where you aim, while in the air. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil", meta = (ClampMin = "0"))
	float AirRecoilSpeed = 0.f;

	/** Same on the ground. 0 = running and shooting forward feels normal (Taylor). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil", meta = (ClampMin = "0"))
	float GroundRecoilSpeed = 0.f;

	/** Recoil never pushes your horizontal speed past this (cm/s). It doesn't slow you down if you're already faster. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil", meta = (ClampMin = "0"))
	float RecoilMaxHorizontalSpeed = 2200.f;

	/** Upward speed each shot adds when you shoot behind the way you're flying (scaled by how far behind). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil", meta = (ClampMin = "0"))
	float BackwardFireLift = 0.f;

	/** Lift from BackwardFireLift stops adding above this upward speed (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil", meta = (ClampMin = "0"))
	float MaxLiftSpeed = 350.f;

	/** While you hold fire in the air you fall no faster than this (cm/s). 0 = off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil", meta = (ClampMin = "0"))
	float HoverMaxFallSpeed = 0.f;
};

/** Straight-line dash settings (Switchblade right click). */
USTRUCT(BlueprintType)
struct FNoirDashSettings
{
	GENERATED_BODY()

	/** How long you fly in a straight line, no gravity (s). Speed is the card's AbilityStrength. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dash", meta = (ClampMin = "0.01"))
	float Duration = 0.22f;

	/** Speed you keep when the dash ends, as a fraction of the dash speed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dash", meta = (ClampMin = "0", ClampMax = "1"))
	float ExitSpeedFraction = 0.55f;

	/** Limits the dash direction's Z so looking up doesn't send you into the sky. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dash", meta = (ClampMin = "0", ClampMax = "1"))
	float MaxPitchZ = 0.35f;

	/** Enemies within this distance of your path take AbilityDamage (you stab through them). 0 = no damage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dash", meta = (ClampMin = "0"))
	float HitRadius = 90.f;
};

UCLASS(BlueprintType)
class GAMEOFF24_API UNoirCardData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card")
	FText CardName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card", meta = (MultiLine = true))
	FText TutorialDesc;

	// ---------- Attack (left click) ----------

	/** Ammo the card comes with. Picking up the same card again adds this much. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0"))
	int32 Ammo = 6;

	/** Ammo used per attack. 0 = unlimited (the cigar / fists). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0"))
	int32 AmmoPerAttack = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	bool bMelee = false;

	/** Hold to keep firing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	bool bFullyAutomatic = false;

	/** Seconds between attacks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0.01"))
	float FireInterval = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0"))
	float Damage = 100.f;

	/** Hitscan range for guns, reach for melee (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0"))
	float Range = 15000.f;

	/** Sphere radius of a melee swing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0", EditCondition = "bMelee"))
	float MeleeRadius = 45.f;

	/** Optional: spawn this actor (for example BP_Bullet) instead of a hitscan trace. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	TSubclassOf<AActor> ProjectileClass;

	/** Lunge, recoil and hover from attacking (rapid-fire burst shots use it too). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	FNoirAttackMovement AttackMovement;

	// ---------- Ability (right click, one use, then the card burns) ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	ENoirAbility Ability = ENoirAbility::None;

	/** Launch speed for Double Jump / Dash, downward speed for Slam (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "0"))
	float AbilityStrength = 1000.f;

	/** Damage of the slam shockwave / each rapid-fire shot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "0"))
	float AbilityDamage = 100.f;

	/** Slam shockwave radius (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "0"))
	float AbilityRadius = 450.f;

	/** Rapid Fire: number of shots in the burst. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "1"))
	int32 AbilityShots = 15;

	/** Rapid Fire: seconds between burst shots. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "0.01"))
	float AbilityFireInterval = 0.04f;

	/** Dash: straight-line settings. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (EditCondition = "Ability == ENoirAbility::Dash", EditConditionHides))
	FNoirDashSettings Dash;

	/** Slam: effect spawned at the impact (the shockwave ring). Empty = the default ANoirInkSlamEffect (green ink ripples and splats). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (EditCondition = "Ability == ENoirAbility::Slam", EditConditionHides))
	TSubclassOf<AActor> SlamEffectClass;

	/** Slam: how far the camera dips on impact (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "0", EditCondition = "Ability == ENoirAbility::Slam", EditConditionHides))
	float SlamCameraKick = 18.f;

	/** Slam: speed enemies in the ring are knocked away (they're usually dead anyway; also pushes physics props). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "0", EditCondition = "Ability == ENoirAbility::Slam", EditConditionHides))
	float SlamImpulse = 60000.f;

	// ---------- Look and sound ----------

	/** Hands holding the weapon (idle). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UPaperFlipbook> HandsFlipbook;

	/** Played once per attack. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UPaperFlipbook> AttackFlipbook;

	/** Sprite shown on the pickup in the level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UPaperSprite> PickupSprite;

	/** Card image for the HUD. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UTexture2D> Thumbnail;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TObjectPtr<USoundBase> AttackSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TObjectPtr<USoundBase> AbilitySound;
};
