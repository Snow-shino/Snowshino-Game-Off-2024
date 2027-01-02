#include "NoirMovementComponent.h"

#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"

UNoirMovementComponent::UNoirMovementComponent()
{
	// Fast, momentum-friendly defaults. Tune on the Blueprint.
	MaxWalkSpeed = 900.f;
	MaxWalkSpeedCrouched = 450.f;
	MaxAcceleration = 4096.f;
	GroundFriction = 8.f;
	BrakingDecelerationWalking = 2048.f;
	BrakingDecelerationFalling = 0.f;
	FallingLateralFriction = 0.f;
	AirControl = 0.6f;
	GravityScale = 1.6f;
	JumpZVelocity = 700.f;
	SetCrouchedHalfHeight(48.f);
	NavAgentProps.bCanCrouch = true;
	bCanWalkOffLedgesWhenCrouching = true;
}

// ---------- static helpers ----------

float UNoirMovementComponent::ComputeSlopeJumpBonus(const FVector& Velocity, const FVector& FloorNormal)
{
	// Flat floor, upside-down or invalid normal: nothing to add.
	if (FloorNormal.Z <= UE_KINDA_SMALL_NUMBER || FloorNormal.Z >= 0.999)
	{
		return 0.f;
	}
	const FVector Horizontal(Velocity.X, Velocity.Y, 0.0);
	const FVector NormalHorizontal(FloorNormal.X, FloorNormal.Y, 0.0);
	// Vertical speed that keeps the velocity on the floor plane: (H + Z*Up) . N = 0  =>  Z = -(H . Nh) / Nz
	const double Rise = -FVector::DotProduct(Horizontal, NormalHorizontal) / FloorNormal.Z;
	return static_cast<float>(FMath::Max(0.0, Rise));
}

float UNoirMovementComponent::ComputeSpeedJumpAlpha(float GroundSpeed, float StartSpeed, float FullSpeed)
{
	if (FullSpeed <= StartSpeed)
	{
		return GroundSpeed >= StartSpeed ? 1.f : 0.f;
	}
	return FMath::Clamp((GroundSpeed - StartSpeed) / (FullSpeed - StartSpeed), 0.f, 1.f);
}

float UNoirMovementComponent::ComputeStrafeSpeed(float CurrentSide, float Input, float TargetSpeed, float Accel, float DeltaTime)
{
	Input = FMath::Clamp(Input, -1.f, 1.f);
	if (FMath::Abs(Input) < 0.1f || Accel <= 0.f || DeltaTime <= 0.f)
	{
		return CurrentSide; // no sideways input: normal friction/braking handles it
	}
	const float Target = Input * TargetSpeed;
	// Already moving sideways faster than the target, same direction (wall jump, knockback): keep it.
	if (Input > 0.f ? CurrentSide >= Target : CurrentSide <= Target)
	{
		return CurrentSide;
	}
	return FMath::FInterpConstantTo(CurrentSide, Target, DeltaTime, Accel);
}

bool UNoirMovementComponent::IsWallRunSurface(const FVector& Normal, float MaxNormalZ)
{
	return !Normal.IsNearlyZero() && FMath::Abs(Normal.Z) <= MaxNormalZ;
}

// ---------- queries ----------

bool UNoirMovementComponent::IsWallRunning() const
{
	return MovementMode == MOVE_Custom && CustomMovementMode == static_cast<uint8>(ENoirCustomMode::WallRun);
}

bool UNoirMovementComponent::CanCoyoteJump() const
{
	return IsMovingOnGround() || (IsFalling() && TimeSinceGrounded <= CoyoteTime);
}

float UNoirMovementComponent::GetMaxSpeed() const
{
	if (IsWallRunning())
	{
		return WallRunMaxSpeed;
	}
	if (bIsSliding && IsMovingOnGround())
	{
		return SlideMaxSpeed;
	}
	return Super::GetMaxSpeed();
}

float UNoirMovementComponent::GetMaxAcceleration() const
{
	if (bIsSliding && IsMovingOnGround())
	{
		return SlideAcceleration;
	}
	return Super::GetMaxAcceleration();
}

void UNoirMovementComponent::CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration)
{
	if (IsMovingOnGround())
	{
		if (bIsSliding)
		{
			Friction = SlideFriction;
			BrakingDeceleration = SlideBrakingDeceleration;

			// Gravity pulls the slide down the slope.
			if (CurrentFloor.IsWalkableFloor())
			{
				const FVector Gravity(0.0, 0.0, GetGravityZ());
				const FVector Normal = CurrentFloor.HitResult.ImpactNormal;
				const FVector AlongSlope = Gravity - FVector::DotProduct(Gravity, Normal) * Normal;
				Velocity += AlongSlope * SlideGravityScale * DeltaTime;
			}
		}
		else if (TimeSinceLanded < LandingMomentumGraceTime && !Acceleration.IsNearlyZero())
		{
			// Keep speed from the air for a moment so chained hops don't get scrubbed.
			Friction = 0.f;
			BrakingDeceleration = 0.f;
		}
	}
	const double CarrySpeed = Velocity.Size2D();
	Super::CalcVelocity(DeltaTime, Friction, bFluid, BrakingDeceleration);
	// Keep the speed earned before a jump or slide when steering through a bend.
	if ((IsFalling() || bIsSliding) && !Acceleration.IsNearlyZero() && Velocity.Size2D() > 1.0
		&& Velocity.Size2D() < CarrySpeed && FVector::DotProduct(Velocity, Acceleration) > 0)
	{
		const double Scale = CarrySpeed / Velocity.Size2D();
		Velocity.X *= Scale;
		Velocity.Y *= Scale;
	}
	ApplyStrafe(DeltaTime);
}

void UNoirMovementComponent::ApplyStrafe(float DeltaTime)
{
	if (!bStrafeBoost || !CharacterOwner || !UpdatedComponent || Acceleration.IsNearlyZero())
	{
		return;
	}
	float Accel = 0.f;
	float Target = StrafeSpeed;
	if (IsMovingOnGround())
	{
		Accel = bIsSliding ? StrafeSlideAcceleration : StrafeAcceleration;
		Target = bIsSliding ? StrafeSlideSpeed : StrafeSpeed;
	}
	else if (IsFalling())
	{
		Accel = StrafeAirAcceleration;
	}
	if (Accel <= 0.f)
	{
		return;
	}

	// Sideways = the pawn's right on the ground plane (the pawn yaws with the camera).
	FVector Right = UpdatedComponent->GetRightVector();
	Right.Z = 0.0;
	if (!Right.Normalize())
	{
		return;
	}
	// Direction from the input, strength from the stick (keyboard = 1). Acceleration itself is scaled by
	// AirControl in the air and by SlideAcceleration on a slide, which would weaken the dodge.
	const float Input = static_cast<float>(FVector::DotProduct(Acceleration.GetSafeNormal2D(), Right)) * FMath::Clamp(AnalogInputModifier, 0.f, 1.f);
	const float Side = static_cast<float>(FVector::DotProduct(Velocity, Right));
	const float NewSide = ComputeStrafeSpeed(Side, Input, Target, Accel, DeltaTime);
	if (NewSide == Side) return;
	// Spend forward speed on the dodge instead of adding an uncapped diagonal boost.
	const double Budget = FMath::Max(Velocity.Size2D(), static_cast<double>(Target));
	const FVector Forward = FVector::CrossProduct(Right, FVector::UpVector);
	const double Along = FVector::DotProduct(Velocity, Forward);
	const double Remaining = FMath::Sqrt(FMath::Max(0.0, Budget * Budget - NewSide * NewSide));
	Velocity += Right * (NewSide - Side) + Forward * (FMath::Clamp(Along, -Remaining, Remaining) - Along);
}

bool UNoirMovementComponent::IsValidLandingSpot(const FVector& CapsuleLocation, const FHitResult& Hit) const
{
	// Just jumped and still rising: a ramp in front of us is a surface to slide along, not a floor.
	if (TimeSinceJump < JumpLandingGraceTime && Velocity.Z > 0.0)
	{
		return false;
	}
	return Super::IsValidLandingSpot(CapsuleLocation, Hit);
}

// ---------- per-tick state ----------

void UNoirMovementComponent::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
	Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);

	TimeSinceJump += DeltaSeconds;
	TimeSinceLanded += DeltaSeconds;
	TimeSinceLeftWall += DeltaSeconds;
	if (!IsMovingOnGround())
	{
		TimeSinceGrounded += DeltaSeconds;
	}

	// Slide start / stop.
	if (IsMovingOnGround())
	{
		const float GroundSpeed = Velocity.Size2D();
		if (!bIsSliding && bWantsToSlide && GroundSpeed >= SlideEnterMinSpeed)
		{
			StartSlide();
		}
		else if (bIsSliding && (!bWantsToSlide || GroundSpeed < SlideExitSpeed))
		{
			StopSlide();
		}
	}
	else if (bIsSliding)
	{
		// Left the ground mid-slide (slide jump or ledge): momentum stays, slide state ends.
		StopSlide();
	}

	// Wall run start: in the air, holding a direction, fast enough, wall beside us.
	if (bCanWallRun && IsFalling() && TimeSinceJump > 0.05f && !GetCurrentAcceleration().IsNearlyZero()
		&& Velocity.Size2D() >= WallRunMinSpeed)
	{
		FHitResult WallHit;
		float Side = 0.f;
		if (FindWall(WallHit, Side))
		{
			StartWallRun(WallHit, Side);
		}
	}
}

void UNoirMovementComponent::UpdateCharacterStateAfterMovement(float DeltaSeconds)
{
	Super::UpdateCharacterStateAfterMovement(DeltaSeconds);

	if (IsMovingOnGround() && CurrentFloor.IsWalkableFloor())
	{
		LastFloorNormal = CurrentFloor.HitResult.ImpactNormal;
		TimeSinceGrounded = 0.f;
	}
}

void UNoirMovementComponent::ProcessLanded(const FHitResult& Hit, float RemainingTime, int32 Iterations)
{
	TimeSinceLanded = 0.f;
	TimeSinceGrounded = 0.f;
	LastWallNormal = FVector::ZeroVector; // any wall is fair game again
	Super::ProcessLanded(Hit, RemainingTime, Iterations);
}

void UNoirMovementComponent::OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PreviousMovementMode, PreviousCustomMode);

	const bool bWasWallRunning = PreviousMovementMode == MOVE_Custom
		&& PreviousCustomMode == static_cast<uint8>(ENoirCustomMode::WallRun);
	if (bWasWallRunning && !IsWallRunning())
	{
		LastWallNormal = WallNormal;
		TimeSinceLeftWall = 0.f;
		OnWallRunEnded.Broadcast();
	}
}

// ---------- jump ----------

void UNoirMovementComponent::NotifyJumped()
{
	TimeSinceJump = 0.f;
	TimeSinceGrounded = CoyoteTime + 1.f; // no second coyote jump

	// Fast = higher and farther. Measured before the slope boost so ramps and speed stack.
	if (bSpeedJumpBoost)
	{
		const float Alpha = ComputeSpeedJumpAlpha(static_cast<float>(Velocity.Size2D()), SpeedJumpStartSpeed, SpeedJumpFullSpeed);
		if (Alpha > 0.f)
		{
			const double Speed2D = Velocity.Size2D();
			const double Boosted = FMath::Max(Speed2D, FMath::Min(Speed2D * (1.0 + SpeedJumpMaxForwardBoost * Alpha), static_cast<double>(SpeedJumpMaxHorizontalSpeed)));
			if (Speed2D > UE_KINDA_SMALL_NUMBER)
			{
				Velocity.X *= Boosted / Speed2D;
				Velocity.Y *= Boosted / Speed2D;
			}
			Velocity.Z += SpeedJumpMaxExtraUp * Alpha;
		}
	}

	if (bSlopeJumpBoost)
	{
		const float Bonus = FMath::Min(ComputeSlopeJumpBonus(Velocity, LastFloorNormal) * SlopeJumpBoostScale, SlopeJumpMaxBoost);
		if (Bonus > 0.f)
		{
			Velocity.Z += Bonus;
		}
	}
}

bool UNoirMovementComponent::TryWallJump(FVector LookDirection)
{
	if (!IsWallRunning())
	{
		return false;
	}

	const FVector Along(Velocity.X, Velocity.Y, 0.0);
	FVector Look = LookDirection;
	Look.Z = 0.0;
	Look = Look.GetSafeNormal();

	Velocity = Along + WallNormal * WallJumpOffSpeed + Look * WallJumpLookBoost;
	Velocity.Z = WallJumpUpSpeed;

	SetMovementMode(MOVE_Falling);
	TimeSinceJump = 0.f;
	OnWallJumped.Broadcast();
	return true;
}

// ---------- slide ----------

void UNoirMovementComponent::StartSlide()
{
	bIsSliding = true;
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (Now - LastSlideBoostTime >= SlideBoostCooldown)
	{
		LastSlideBoostTime = Now;
		const FVector Dir = Velocity.GetSafeNormal2D();
		Velocity += Dir * SlideBoost;
		const float Speed2D = Velocity.Size2D();
		if (Speed2D > SlideMaxSpeed)
		{
			Velocity.X *= SlideMaxSpeed / Speed2D;
			Velocity.Y *= SlideMaxSpeed / Speed2D;
		}
	}
	OnSlideStarted.Broadcast();
}

void UNoirMovementComponent::StopSlide()
{
	bIsSliding = false;
	OnSlideEnded.Broadcast();
}

// ---------- wall run ----------

bool UNoirMovementComponent::TraceWall(const FVector& Start, const FVector& End, FHitResult& OutHit) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(NoirWallRun), false, CharacterOwner);
	FCollisionResponseParams ResponseParams;
	InitCollisionParams(Params, ResponseParams);
	return GetWorld()->LineTraceSingleByChannel(OutHit, Start, End, UpdatedComponent->GetCollisionObjectType(), Params, ResponseParams);
}

bool UNoirMovementComponent::FindWall(FHitResult& OutHit, float& OutSide) const
{
	if (!CharacterOwner || !UpdatedComponent)
	{
		return false;
	}
	const FVector Start = UpdatedComponent->GetComponentLocation();
	const float Reach = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleRadius() + WallRunTraceDistance + WallEntryAssist;
	const FVector Right = CharacterOwner->GetActorRightVector();

	for (const float Side : {1.f, -1.f})
	{
		FHitResult Hit;
		if (!TraceWall(Start, Start + Right * Side * Reach, Hit) || !IsWallRunSurface(Hit.ImpactNormal, WallRunMaxNormalZ))
		{
			continue;
		}
		// Same wall we just left? Wait for the cooldown (landing resets it).
		const bool bSameWall = !LastWallNormal.IsNearlyZero()
			&& FVector::DotProduct(LastWallNormal, Hit.ImpactNormal.GetSafeNormal2D()) > 0.9;
		if (bSameWall && TimeSinceLeftWall < SameWallCooldown)
		{
			continue;
		}
		// Must be moving along the wall, not straight into it.
		const FVector Vel2D = Velocity.GetSafeNormal2D();
		if (FMath::Abs(FVector::DotProduct(Vel2D, Hit.ImpactNormal.GetSafeNormal2D())) > 0.85)
		{
			continue;
		}
		OutHit = Hit;
		OutSide = Side;
		return true;
	}
	return false;
}

void UNoirMovementComponent::StartWallRun(const FHitResult& WallHit, float Side)
{
	WallNormal = WallHit.ImpactNormal.GetSafeNormal2D();
	WallSide = Side;
	WallRunTime = 0.f;

	const FVector Along = FVector::VectorPlaneProject(FVector(Velocity.X, Velocity.Y, 0.0), WallNormal).GetSafeNormal();
	const float Speed = FMath::Clamp(static_cast<float>(Velocity.Size2D()), WallRunSpeed, WallRunMaxSpeed);
	const double Z = FMath::Clamp(Velocity.Z, 0.0, static_cast<double>(WallRunEntryMaxUpSpeed));
	Velocity = Along * Speed;
	Velocity.Z = Z;

	SetMovementMode(MOVE_Custom, static_cast<uint8>(ENoirCustomMode::WallRun));
	OnWallRunStarted.Broadcast();
}

void UNoirMovementComponent::EndWallRun()
{
	SetMovementMode(MOVE_Falling);
}

void UNoirMovementComponent::PhysCustom(float DeltaTime, int32 Iterations)
{
	if (CustomMovementMode == static_cast<uint8>(ENoirCustomMode::WallRun))
	{
		PhysWallRun(DeltaTime, Iterations);
		return;
	}
	Super::PhysCustom(DeltaTime, Iterations);
}

void UNoirMovementComponent::PhysWallRun(float DeltaTime, int32 Iterations)
{
	if (DeltaTime < MIN_TICK_TIME || !CharacterOwner)
	{
		return;
	}

	WallRunTime += DeltaTime;

	// Is the wall still there, on the same side?
	const FVector Start = UpdatedComponent->GetComponentLocation();
	const float Radius = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleRadius();
	FHitResult WallHit;
	const bool bHasWall = TraceWall(Start, Start - WallNormal * (Radius + WallRunTraceDistance), WallHit)
		&& IsWallRunSurface(WallHit.ImpactNormal, WallRunMaxNormalZ);
	const bool bHasInput = !Acceleration.IsNearlyZero();

	if (!bHasWall || !bHasInput || WallRunTime > WallRunMaxDuration || Velocity.Size2D() < WallRunMinSpeed * 0.5f)
	{
		EndWallRun();
		StartNewPhysics(DeltaTime, Iterations);
		return;
	}

	WallNormal = WallHit.ImpactNormal.GetSafeNormal2D();

	// Run along the wall, keeping speed, with light gravity.
	const FVector Along = FVector::VectorPlaneProject(FVector(Velocity.X, Velocity.Y, 0.0), WallNormal).GetSafeNormal();
	const float Speed = FMath::Clamp(static_cast<float>(Velocity.Size2D()), WallRunSpeed, WallRunMaxSpeed);
	const double NewZ = Velocity.Z + GetGravityZ() * WallRunGravityScale * DeltaTime;
	Velocity = Along * Speed;
	Velocity.Z = NewZ;

	// Stay snapped to the wall.
	const float Gap = FMath::Max(0.f, static_cast<float>(WallHit.Distance) - Radius - 2.f);
	FVector Delta = Velocity * DeltaTime - WallNormal * Gap;

	FHitResult Hit;
	SafeMoveUpdatedComponent(Delta, UpdatedComponent->GetComponentQuat(), true, Hit);
	if (Hit.IsValidBlockingHit())
	{
		HandleImpact(Hit, DeltaTime, Delta);
		SlideAlongSurface(Delta, 1.f - Hit.Time, Hit.Normal, Hit, true);
	}

	// Touched down?
	FFindFloorResult Floor;
	FindFloor(UpdatedComponent->GetComponentLocation(), Floor, false);
	if (Velocity.Z <= 0.0 && Floor.IsWalkableFloor() && Floor.GetDistanceToFloor() < 5.f)
	{
		SetMovementMode(MOVE_Walking);
	}
}
