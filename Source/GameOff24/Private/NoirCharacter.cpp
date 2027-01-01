#include "NoirCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "NoirCardComponent.h"
#include "NoirCardData.h"
#include "NoirGameMode.h"
#include "NoirHealthComponent.h"
#include "NoirMovementComponent.h"
#include "NoirPlaySettings.h"
#include "PaperFlipbookComponent.h"

ANoirCharacter::ANoirCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UNoirMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(40.f, 92.f);
	bUseControllerRotationYaw = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	JumpMaxCount = 1; // single jump; extra jumps come from cards

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.f, 0.f, 64.f));
	Camera->bUsePawnControlRotation = true;
	Camera->SetFieldOfView(BaseFOV);

	// Flipbooks sit in front of the camera. Paper2D draws in the X-Z plane, so face them at the camera.
	Hands = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("Hands"));
	Hands->SetupAttachment(Camera);
	Hands->SetRelativeLocation(FVector(30.f, 0.f, -12.f));
	Hands->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	Hands->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Hands->SetCastShadow(false);

	HotHands = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("HotHands"));
	HotHands->SetupAttachment(Camera);
	HotHands->SetRelativeLocation(FVector(30.5f, 0.f, -12.f)); // just behind the weapon layer
	HotHands->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	HotHands->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HotHands->SetCastShadow(false);
	HotHands->SetHiddenInGame(true);

	// Stencil 2 = drawn unlit in true colour by the B&W cel post process (Docs/BW_CEL_POSTPROCESS.md),
	// so Taylor's ink hands stay readable instead of being crushed into the dark bands.
	for (UPaperFlipbookComponent* Layer : { Hands.Get(), HotHands.Get() })
	{
		Layer->SetRenderCustomDepth(true);
		Layer->SetCustomDepthStencilValue(2);
	}

	CardComponent = CreateDefaultSubobject<UNoirCardComponent>(TEXT("Cards"));

	Health = CreateDefaultSubobject<UNoirHealthComponent>(TEXT("Health"));
	Health->bCountHits = true;
	Health->MaxHealth = 4.f; // set from MaxHits in BeginPlay
}

UNoirMovementComponent* ANoirCharacter::GetNoirMovement() const
{
	return Cast<UNoirMovementComponent>(GetCharacterMovement());
}

void ANoirCharacter::BeginPlay()
{
	Super::BeginPlay();
	CardComponent->SetFlipbooks(Hands, HotHands);
	Camera->SetFieldOfView(BaseFOV);
	Health->bCountHits = true;
	Health->HitInvulnerableTime = HitInvulnerableTime;
	Health->ResetHealth(static_cast<float>(FMath::Max(1, MaxHits)));
	Health->OnDied.AddDynamic(this, &ANoirCharacter::HandleDied);
	Health->OnHealthChanged.AddDynamic(this, &ANoirCharacter::HandleHealthChanged);
	CardComponent->OnSlamLanded.AddDynamic(this, &ANoirCharacter::HandleSlamLanded);
	CameraBaseZ = Camera->GetRelativeLocation().Z;
}

void ANoirCharacter::AddCameraImpact(float DownCm)
{
	CameraImpact = FMath::Max(CameraImpact, DownCm);
	FOVKick = FMath::Max(FOVKick, DownCm * ImpactFOVPerCm);
}

void ANoirCharacter::HandleSlamLanded(UNoirCardData* Card)
{
	if (Card)
	{
		AddCameraImpact(Card->SlamCameraKick);
	}
}

void ANoirCharacter::FellOutOfWorld(const UDamageType& DmgType)
{
	if (Health && !Health->IsDead())
	{
		Health->Kill(nullptr);
	}
}

int32 ANoirCharacter::GetHitsLeft() const
{
	return Health ? FMath::CeilToInt(Health->GetHealth()) : 0;
}

void ANoirCharacter::HandleHealthChanged(float NewHealth, float Delta)
{
	if (Delta >= 0.f || NewHealth <= 0.f)
	{
		return; // refill, or the killing hit (HandleDied takes over)
	}
	if (HitCameraKick > 0.f)
	{
		AddCameraImpact(HitCameraKick);
	}
	OnPlayerHit(GetHitsLeft());
}

void ANoirCharacter::HandleDied(AActor* Killer)
{
	if (APlayerController* PC = Cast<APlayerController>(Controller))
	{
		DisableInput(PC);
	}
	CardComponent->StopAttack();
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	OnPlayerDied(Killer);

	if (ANoirGameMode* GM = ANoirGameMode::Get(this))
	{
		GM->NotifyPlayerDied();
	}
}

void ANoirCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	if (const APlayerController* PC = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}
}

void ANoirCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		return;
	}
	if (MoveAction) Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ANoirCharacter::Move);
	if (LookAction) Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ANoirCharacter::Look);
	if (JumpAction)
	{
		Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ANoirCharacter::Jump);
		Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ANoirCharacter::StopJumping);
	}
	if (SlideAction)
	{
		Input->BindAction(SlideAction, ETriggerEvent::Started, this, &ANoirCharacter::SlidePressed);
		Input->BindAction(SlideAction, ETriggerEvent::Completed, this, &ANoirCharacter::SlideReleased);
	}
	if (AttackAction)
	{
		Input->BindAction(AttackAction, ETriggerEvent::Started, this, &ANoirCharacter::AttackPressed);
		Input->BindAction(AttackAction, ETriggerEvent::Completed, this, &ANoirCharacter::AttackReleased);
	}
	if (AbilityAction) Input->BindAction(AbilityAction, ETriggerEvent::Started, this, &ANoirCharacter::AbilityPressed);
	if (SwapAction) Input->BindAction(SwapAction, ETriggerEvent::Started, this, &ANoirCharacter::Swap);

	// IMC_Default supplies mouse and keyboard. Use the same gameplay handlers for the pad.
	PlayerInputComponent->BindKey(EKeys::Gamepad_FaceButton_Bottom, IE_Pressed, this, &ANoirCharacter::Jump);
	PlayerInputComponent->BindKey(EKeys::Gamepad_FaceButton_Bottom, IE_Released, this, &ANoirCharacter::StopJumping);
	PlayerInputComponent->BindKey(EKeys::Gamepad_FaceButton_Right, IE_Pressed, this, &ANoirCharacter::SlidePressed);
	PlayerInputComponent->BindKey(EKeys::Gamepad_FaceButton_Right, IE_Released, this, &ANoirCharacter::SlideReleased);
	PlayerInputComponent->BindKey(EKeys::Gamepad_RightTrigger, IE_Pressed, this, &ANoirCharacter::AttackPressed);
	PlayerInputComponent->BindKey(EKeys::Gamepad_RightTrigger, IE_Released, this, &ANoirCharacter::AttackReleased);
	PlayerInputComponent->BindKey(EKeys::Gamepad_LeftTrigger, IE_Pressed, this, &ANoirCharacter::AbilityPressed);
	PlayerInputComponent->BindKey(EKeys::Gamepad_LeftShoulder, IE_Pressed, this, &ANoirCharacter::SwapPrevious);
	PlayerInputComponent->BindKey(EKeys::Gamepad_RightShoulder, IE_Pressed, this, &ANoirCharacter::SwapNext);
}

// ---------- input handlers ----------

void ANoirCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddMovementInput(GetActorForwardVector(), Axis.Y);
	AddMovementInput(GetActorRightVector(), Axis.X);
}

void ANoirCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	const auto* Settings = UNoirUserSettings::Get();
	const float Scale = Settings ? Settings->MouseSensitivity / 100.f : 1.f;
	AddControllerYawInput(Axis.X * Scale);
	AddControllerPitchInput(Axis.Y * Scale * (Settings && Settings->bInvertY ? -1.f : 1.f));
}

void ANoirCharacter::UpdateGamepad(float DeltaSeconds)
{
	auto* PC = Cast<APlayerController>(Controller);
	auto* GM = ANoirGameMode::Get(this);
	if (!PC || !PC->IsLocalController() || PC->IsPaused() || !GM || !InputEnabled()) return;
	FVector2D MoveAxis, LookAxis;
	PC->GetInputAnalogStickState(EControllerAnalogStick::CAS_LeftStick, MoveAxis.X, MoveAxis.Y);
	PC->GetInputAnalogStickState(EControllerAnalogStick::CAS_RightStick, LookAxis.X, LookAxis.Y);
	if (MoveAxis.IsNearlyZero(0.15f) && LookAxis.IsNearlyZero(0.15f)) return;
	if (GM->GetPhase() == ENoirRunPhase::WaitingToStart) GM->StartRun();
	if (GM->GetPhase() != ENoirRunPhase::Running) return;
	if (!MoveAxis.IsNearlyZero(0.15f))
	{
		const double Strength = FMath::Clamp((MoveAxis.Size() - 0.15) / 0.85, 0.0, 1.0);
		Move(FInputActionValue(MoveAxis.GetSafeNormal() * Strength));
	}
	if (!LookAxis.IsNearlyZero(0.15f))
	{
		const auto* Settings = UNoirUserSettings::Get();
		const float Scale = Settings ? Settings->StickSensitivity / 100.f : 0.5f;
		const double Magnitude = FMath::Clamp((LookAxis.Size() - 0.15) / 0.85, 0.0, 1.0);
		const FVector2D Turn = LookAxis.GetSafeNormal() * (180.0 * Scale * DeltaSeconds * FMath::Square(Magnitude));
		// Stick input is in degrees per second, independent of legacy mouse input scales.
		FRotator Rotation = PC->GetControlRotation();
		Rotation.Yaw += Turn.X;
		Rotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Rotation.Pitch)
			+ Turn.Y * (Settings && Settings->bInvertY ? -1.0 : 1.0), -89.0, 89.0);
		PC->SetControlRotation(Rotation);
	}
}

void ANoirCharacter::SwapNext() { CardComponent->CycleCard(1); }
void ANoirCharacter::SwapPrevious() { CardComponent->CycleCard(-1); }

void ANoirCharacter::SlidePressed()
{
	Crouch();
	if (UNoirMovementComponent* Move = GetNoirMovement())
	{
		Move->bWantsToSlide = true;
	}
}

void ANoirCharacter::SlideReleased()
{
	UnCrouch();
	if (UNoirMovementComponent* Move = GetNoirMovement())
	{
		Move->bWantsToSlide = false;
	}
}

void ANoirCharacter::AttackPressed() { CardComponent->StartAttack(); }
void ANoirCharacter::AttackReleased() { CardComponent->StopAttack(); }
void ANoirCharacter::AbilityPressed() { CardComponent->UseAbility(); }

void ANoirCharacter::Swap(const FInputActionValue& Value)
{
	const float Axis = Value.Get<float>();
	CardComponent->CycleCard(Axis < 0.f ? -1 : 1);
}

// ---------- jumping ----------

void ANoirCharacter::Jump()
{
	BufferedJumpUntil = -1.0;
	UNoirMovementComponent* Move = GetNoirMovement();
	if (Move && Move->TryWallJump(GetControlRotation().Vector()))
	{
		bJumpedSinceGrounded = true;
		return;
	}
	if (Move && Move->IsFalling() && !CanJump())
	{
		BufferedJumpUntil = GetWorld()->GetTimeSeconds() + 0.12;
		return;
	}
	Super::Jump();
}

bool ANoirCharacter::CanJumpInternal_Implementation() const
{
	const UNoirMovementComponent* Move = GetNoirMovement();
	if (!Move)
	{
		return Super::CanJumpInternal_Implementation();
	}
	// On the ground you can always jump, crouched too (that's the slide jump).
	if (Move->IsMovingOnGround())
	{
		return Move->IsJumpAllowed();
	}
	// Coyote time: just ran off a ledge and haven't jumped yet. Extra air jumps only come from cards.
	return Move->IsFalling() && !bJumpedSinceGrounded && Move->CanCoyoteJump();
}

void ANoirCharacter::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();
	bJumpedSinceGrounded = true;
	if (UNoirMovementComponent* Move = GetNoirMovement())
	{
		Move->NotifyJumped();
	}
}

void ANoirCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	bJumpedSinceGrounded = false;
}

// ---------- camera feel ----------

void ANoirCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateGamepad(DeltaSeconds);
	if (BufferedJumpUntil >= GetWorld()->GetTimeSeconds() && GetCharacterMovement()->IsMovingOnGround())
	{
		Jump();
	}

	const UNoirMovementComponent* Move = GetNoirMovement();
	if (!Move)
	{
		return;
	}

	// Speed FOV.
	const float Speed = GetVelocity().Size2D();
	const float SpeedAlpha = FMath::Clamp((Speed - Move->MaxWalkSpeed) / FMath::Max(1.f, SpeedForMaxFOV - Move->MaxWalkSpeed), 0.f, 1.f);
	const float TargetFOV = FMath::Lerp(BaseFOV, MaxFOV, SpeedAlpha);
	if (SmoothFOV <= 0.f)
	{
		SmoothFOV = Camera->FieldOfView;
	}
	SmoothFOV = FMath::FInterpTo(SmoothFOV, TargetFOV, DeltaSeconds, FOVInterpSpeed);
	FOVKick = FOVKick > 0.01f ? FMath::FInterpTo(FOVKick, 0.f, DeltaSeconds, ImpactRecoverSpeed) : 0.f;
	Camera->SetFieldOfView(SmoothFOV + FOVKick);

	// Impact dip (slam): drop instantly, spring back.
	if (CameraImpact > 0.01f)
	{
		CameraImpact = FMath::FInterpTo(CameraImpact, 0.f, DeltaSeconds, ImpactRecoverSpeed);
		FVector Rel = Camera->GetRelativeLocation();
		Rel.Z = CameraBaseZ - CameraImpact;
		Camera->SetRelativeLocation(Rel);
	}
	else if (CameraImpact != 0.f)
	{
		CameraImpact = 0.f;
		FVector Rel = Camera->GetRelativeLocation();
		Rel.Z = CameraBaseZ;
		Camera->SetRelativeLocation(Rel);
	}

	// Tilt away from the wall while wall running.
	const float TargetRoll = -Move->GetWallRunSide() * WallRunCameraRoll;
	CurrentRoll = FMath::FInterpTo(CurrentRoll, TargetRoll, DeltaSeconds, RollInterpSpeed);
	if (AController* C = GetController())
	{
		FRotator Rot = C->GetControlRotation();
		Rot.Roll = CurrentRoll;
		C->SetControlRotation(Rot);
	}
}
