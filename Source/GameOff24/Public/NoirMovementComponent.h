// Noir Runner movement: single jump (with coyote time and slope-jump fix), slide and wall run.
// Every number here is a tuning value: edit them on the player Blueprint's Character Movement component.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NoirMovementComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNoirMoveEvent);

/** Custom movement modes used with MOVE_Custom. */
UENUM(BlueprintType)
enum class ENoirCustomMode : uint8
{
	None = 0,
	WallRun = 1
};

UCLASS(ClassGroup = (Noir), meta = (BlueprintSpawnableComponent))
class GAMEOFF24_API UNoirMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UNoirMovementComponent();

	// ---------- Jump ----------

	/** Seconds after running off a ledge during which a jump still counts as a ground jump. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Jump", meta = (ClampMin = "0"))
	float CoyoteTime = 0.12f;

	/** Running uphill and jumping keeps the uphill speed, so steep ramps don't "eat" the jump. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Jump")
	bool bSlopeJumpBoost = true;

	/** 1 = exactly the speed needed to follow the slope. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Jump", meta = (ClampMin = "0"))
	float SlopeJumpBoostScale = 1.0f;

	/** Upper limit for the extra upward speed from a slope (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Jump", meta = (ClampMin = "0"))
	float SlopeJumpMaxBoost = 1200.f;

	/** Jump higher and farther when moving fast. Scales from SpeedJumpStartSpeed (no bonus) to SpeedJumpFullSpeed (full bonus). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Jump")
	bool bSpeedJumpBoost = true;

	/** Ground speed where the speed bonus starts (cm/s). Running is about 800-900. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Jump", meta = (ClampMin = "0"))
	float SpeedJumpStartSpeed = 700.f;

	/** Ground speed where the speed bonus is at its maximum (cm/s), e.g. a fast slide. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Jump", meta = (ClampMin = "0"))
	float SpeedJumpFullSpeed = 1600.f;

	/** Extra upward speed at full bonus (cm/s). JumpZVelocity is 700, so 250 = about 35% more launch speed (roughly 1.6x the height). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Jump", meta = (ClampMin = "0"))
	float SpeedJumpMaxExtraUp = 250.f;

	/** Extra forward speed at full bonus, as a fraction of current speed (0.15 = 15% faster). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Jump", meta = (ClampMin = "0"))
	float SpeedJumpMaxForwardBoost = 0.15f;

	/** The forward boost never pushes ground speed past this, so chained hops can't snowball forever (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Jump", meta = (ClampMin = "0"))
	float SpeedJumpMaxHorizontalSpeed = 2400.f;

	/** Right after a jump, ignore walkable surfaces while still moving up, so the ramp can't catch you. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Jump", meta = (ClampMin = "0"))
	float JumpLandingGraceTime = 0.15f;

	/** After landing, no ground friction for this long, so speed carries through hops (bunny-hop friendly). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Jump", meta = (ClampMin = "0"))
	float LandingMomentumGraceTime = 0.12f;

	// ---------- Slide ----------

	/** Minimum ground speed to start a slide when crouch is pressed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Slide", meta = (ClampMin = "0"))
	float SlideEnterMinSpeed = 500.f;

	/** Speed added in the travel direction when a slide starts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Slide", meta = (ClampMin = "0"))
	float SlideBoost = 400.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Slide", meta = (ClampMin = "0"))
	float SlideMaxSpeed = 2400.f;

	/** Ground friction while sliding (normal walking uses GroundFriction). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Slide", meta = (ClampMin = "0"))
	float SlideFriction = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Slide", meta = (ClampMin = "0"))
	float SlideBrakingDeceleration = 250.f;

	/** How hard the player can steer during a slide. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Slide", meta = (ClampMin = "0"))
	float SlideAcceleration = 400.f;

	/** Multiplier for gravity pulling you down slopes while sliding (downhill slides speed up). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Slide", meta = (ClampMin = "0"))
	float SlideGravityScale = 1.0f;

	/** Slide ends when ground speed drops below this. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Slide", meta = (ClampMin = "0"))
	float SlideExitSpeed = 350.f;

	/** Minimum time between slide boosts, so spamming crouch can't stack boosts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Slide", meta = (ClampMin = "0"))
	float SlideBoostCooldown = 0.6f;

	// ---------- Strafe (left/right snap, for dodging bullets) ----------

	/** Extra left/right acceleration on top of normal movement, on foot, sliding and in the air.
	 *  Only pushes sideways (camera right axis) and never slows forward speed, so you can sidestep bullets mid-run or mid-slide. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Strafe")
	bool bStrafeBoost = true;

	/** Sideways speed the boost pushes toward when holding A or D (cm/s). It won't cut sideways speed you already have above this. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Strafe", meta = (ClampMin = "0"))
	float StrafeSpeed = 900.f;

	/** Sideways acceleration on foot (cm/s2). 12000 = full StrafeSpeed in about 0.075 s, and a left/right flip in about 0.15 s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Strafe", meta = (ClampMin = "0"))
	float StrafeAcceleration = 12000.f;

	/** Sideways acceleration while sliding (slide steering alone is SlideAcceleration, which is slow on purpose). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Strafe", meta = (ClampMin = "0"))
	float StrafeSlideAcceleration = 9000.f;

	/** Sideways speed target while sliding (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Strafe", meta = (ClampMin = "0"))
	float StrafeSlideSpeed = 850.f;

	/** Sideways acceleration in the air (jumps, falls). 0 = air uses only normal AirControl. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Strafe", meta = (ClampMin = "0"))
	float StrafeAirAcceleration = 6000.f;

	// ---------- Wall run ----------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Wall Run")
	bool bCanWallRun = true;

	/** Minimum horizontal speed to start (and keep) a wall run. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Wall Run", meta = (ClampMin = "0"))
	float WallRunMinSpeed = 550.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Wall Run", meta = (ClampMin = "0"))
	float WallRunMaxSpeed = 2000.f;

	/** Wall-run speed never drops below this while on the wall. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Wall Run", meta = (ClampMin = "0"))
	float WallRunSpeed = 950.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Wall Run", meta = (ClampMin = "0"))
	float WallRunMaxDuration = 1.75f;

	/** Fraction of normal gravity while wall running (0 = perfectly flat run). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Wall Run", meta = (ClampMin = "0"))
	float WallRunGravityScale = 0.12f;

	/** Upward speed is clamped to this when you hit the wall. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Wall Run", meta = (ClampMin = "0"))
	float WallRunEntryMaxUpSpeed = 250.f;

	/** How far past the capsule to look for a wall. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Wall Run", meta = (ClampMin = "0"))
	float WallRunTraceDistance = 45.f;

	/** Extra reach on entry only. Once attached the normal contact distance applies. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Wall Run", meta = (ClampMin = "0"))
	float WallEntryAssist = 35.f;

	/** Surfaces whose normal Z is above this are floors/ceilings, not walls. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Wall Run", meta = (ClampMin = "0", ClampMax = "1"))
	float WallRunMaxNormalZ = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Wall Run", meta = (ClampMin = "0"))
	float WallJumpOffSpeed = 650.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Wall Run", meta = (ClampMin = "0"))
	float WallJumpUpSpeed = 700.f;

	/** Extra speed toward where the camera looks on a wall jump. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Wall Run", meta = (ClampMin = "0"))
	float WallJumpLookBoost = 250.f;

	/** You can't grab the same wall again until you land or this many seconds pass after leaving it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noir|Wall Run", meta = (ClampMin = "0"))
	float SameWallCooldown = 0.6f;

	// ---------- Events (sounds, effects, camera) ----------

	UPROPERTY(BlueprintAssignable, Category = "Noir|Events") FNoirMoveEvent OnSlideStarted;
	UPROPERTY(BlueprintAssignable, Category = "Noir|Events") FNoirMoveEvent OnSlideEnded;
	UPROPERTY(BlueprintAssignable, Category = "Noir|Events") FNoirMoveEvent OnWallRunStarted;
	UPROPERTY(BlueprintAssignable, Category = "Noir|Events") FNoirMoveEvent OnWallRunEnded;
	UPROPERTY(BlueprintAssignable, Category = "Noir|Events") FNoirMoveEvent OnWallJumped;

	// ---------- Queries and commands ----------

	/** Set by the character while the slide/crouch button is held. */
	UPROPERTY(BlueprintReadWrite, Category = "Noir|Slide")
	bool bWantsToSlide = false;

	UFUNCTION(BlueprintPure, Category = "Noir") bool IsSliding() const { return bIsSliding; }
	UFUNCTION(BlueprintPure, Category = "Noir") bool IsWallRunning() const;
	/** +1 = wall on the right, -1 = wall on the left, 0 = not wall running. */
	UFUNCTION(BlueprintPure, Category = "Noir") float GetWallRunSide() const { return IsWallRunning() ? WallSide : 0.f; }
	UFUNCTION(BlueprintPure, Category = "Noir") FVector GetWallNormal() const { return WallNormal; }
	UFUNCTION(BlueprintPure, Category = "Noir") float GetTimeSinceGrounded() const { return TimeSinceGrounded; }

	/** True while a ground jump is still allowed (on the ground, or within coyote time of leaving it). */
	bool CanCoyoteJump() const;

	/** Called by the character after a jump: adds the slope boost and starts the landing grace. */
	void NotifyJumped();

	/** Jump off the wall if wall running. Returns true if a wall jump happened. */
	UFUNCTION(BlueprintCallable, Category = "Noir")
	bool TryWallJump(FVector LookDirection);

	/** Extra upward speed needed to keep following the floor when jumping (0 when going downhill or on flat ground). */
	static float ComputeSlopeJumpBonus(const FVector& Velocity, const FVector& FloorNormal);

	/** 0 at or below StartSpeed, 1 at or above FullSpeed, linear in between. */
	static float ComputeSpeedJumpAlpha(float GroundSpeed, float StartSpeed, float FullSpeed);

	/** New sideways speed after one strafe step: moves CurrentSide toward Input * TargetSpeed at Accel, but never
	 *  reduces sideways speed that is already past the target in the input's direction. Input is -1..1 (A..D). */
	static float ComputeStrafeSpeed(float CurrentSide, float Input, float TargetSpeed, float Accel, float DeltaTime);

	/** True if a surface with this normal counts as a runnable wall. */
	static bool IsWallRunSurface(const FVector& Normal, float MaxNormalZ);

	// UCharacterMovementComponent
	virtual float GetMaxSpeed() const override;
	virtual float GetMaxAcceleration() const override;
	virtual void CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration) override;
	virtual bool IsValidLandingSpot(const FVector& CapsuleLocation, const FHitResult& Hit) const override;

protected:
	virtual void UpdateCharacterStateBeforeMovement(float DeltaSeconds) override;
	virtual void UpdateCharacterStateAfterMovement(float DeltaSeconds) override;
	virtual void PhysCustom(float DeltaTime, int32 Iterations) override;
	virtual void ProcessLanded(const FHitResult& Hit, float RemainingTime, int32 Iterations) override;
	virtual void OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode) override;

private:
	void ApplyStrafe(float DeltaTime);
	void StartSlide();
	void StopSlide();
	bool FindWall(FHitResult& OutHit, float& OutSide) const;
	bool TraceWall(const FVector& Start, const FVector& End, FHitResult& OutHit) const;
	void StartWallRun(const FHitResult& WallHit, float Side);
	void EndWallRun();
	void PhysWallRun(float DeltaTime, int32 Iterations);

	bool bIsSliding = false;
	float LastSlideBoostTime = -100.f;

	FVector LastFloorNormal = FVector::UpVector;
	float TimeSinceGrounded = 0.f;
	float TimeSinceJump = 100.f;
	float TimeSinceLanded = 100.f;

	FVector WallNormal = FVector::ZeroVector;
	float WallSide = 0.f;
	float WallRunTime = 0.f;
	FVector LastWallNormal = FVector::ZeroVector;
	float TimeSinceLeftWall = 100.f;
};
