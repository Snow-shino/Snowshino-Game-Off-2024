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

	// ACharacter
	virtual void Tick(float DeltaSeconds) override;
	virtual void Jump() override;
	virtual void OnJumped_Implementation() override;
	virtual void Landed(const FHitResult& Hit) override;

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

	bool bJumpedSinceGrounded = false;
	float CurrentRoll = 0.f;
};
