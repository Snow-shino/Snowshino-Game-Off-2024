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
