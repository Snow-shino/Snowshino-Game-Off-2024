// The new Noir Runner player (C++ base). Make a Blueprint child (BP_NoirPlayer) to set
// input assets, flipbooks, the cigar card and tuning. Runs alongside the old CBP_Player.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "NoirCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UNoirCardComponent;
class UNoirHealthComponent;
class UNoirMovementComponent;
class UPaperFlipbookComponent;
struct FInputActionValue;

UCLASS(Blueprintable)
class GAMEOFF24_API ANoirCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ANoirCharacter(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> Camera;

	/** First-person hands / weapon flipbook (this is the layer that burns). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPaperFlipbookComponent> Hands;

	/** Shaking hot hands shown under the burning weapon. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPaperFlipbookComponent> HotHands;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNoirCardComponent> CardComponent;

	/** MaxHealth 1 by default: one hit kills, the level restarts (speedrun rules). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNoirHealthComponent> Health;

	/** Blueprint polish on death (sound, camera tip-over). Input is already off and the game mode restarts the level. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Noir")
	void OnPlayerDied(AActor* Killer);

	UFUNCTION(BlueprintPure, Category = "Noir")
	UNoirMovementComponent* GetNoirMovement() const;

	// ---------- Input (set on the Blueprint: reuse IMC_Default and the IA_* actions) ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputMappingContext> DefaultMappingContext;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> LookAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> JumpAction;
	/** Hold to slide (crouch key). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> SlideAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> AttackAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> AbilityAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> SwapAction;

	// ---------- Camera feel ----------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera") float BaseFOV = 100.f;
	/** FOV at SpeedForMaxFOV and above. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera") float MaxFOV = 115.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera") float SpeedForMaxFOV = 1800.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera") float FOVInterpSpeed = 8.f;
	/** Camera tilt away from the wall while wall running (degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera") float WallRunCameraRoll = 12.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera") float RollInterpSpeed = 10.f;
	/** How fast the camera springs back after an impact dip (ground slam). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera") float ImpactRecoverSpeed = 9.f;
	/** FOV punch per cm of impact dip (degrees). The slam's 18 cm dip = about +6 degrees for a moment. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera") float ImpactFOVPerCm = 0.35f;

	/** Dip the camera down by this much (cm) and spring back. The slam uses it; Blueprints can too. */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void AddCameraImpact(float DownCm);

	// ACharacter
	virtual void Tick(float DeltaSeconds) override;
	virtual void Jump() override;
	virtual void OnJumped_Implementation() override;
	virtual void Landed(const FHitResult& Hit) override;
	/** Falling out of the world counts as dying (restart), not being destroyed. */
	virtual void FellOutOfWorld(const UDamageType& DmgType) override;

protected:
	virtual void BeginPlay() override;
	virtual void NotifyControllerChanged() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual bool CanJumpInternal_Implementation() const override;

private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void SlidePressed();
	void SlideReleased();
	void AttackPressed();
	void AttackReleased();
	void AbilityPressed();
	void Swap(const FInputActionValue& Value);

	UFUNCTION()
	void HandleDied(AActor* Killer);

	UFUNCTION()
	void HandleSlamLanded(class UNoirCardData* Card);

	float CameraBaseZ = 64.f;
	float CameraImpact = 0.f;
	float FOVKick = 0.f;
	float SmoothFOV = 0.f;

	bool bJumpedSinceGrounded = false;
	float CurrentRoll = 0.f;
};
