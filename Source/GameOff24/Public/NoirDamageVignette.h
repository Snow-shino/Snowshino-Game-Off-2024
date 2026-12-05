// Red toon vignette on the left and right screen edges when the player is hit.
//
// Drawn in UMG, so it sits on top of the B&W cel post process and stays red. The look is made in code
// (no assets): hard-stepped ink bands that hug the corners, a black ink line on the inner edge and a
// halftone dot fringe, like a comic panel. It throbs on a hit, stays faintly on as hits run out, and
// beats like a heart on the last hit. ANoirPlayerController adds it under the HUD.
// Tuning: on BP_NoirPlayerController > Damage Vignette Class, make a Blueprint child of this and edit the numbers.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateBrush.h"
#include "NoirDamageVignette.generated.h"

class ANoirCharacter;
class UTexture2D;

UCLASS()
class GAMEOFF24_API UNoirDamageVignetteWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Width of each side's ink at rest, as a fraction of the screen width. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vignette", meta = (ClampMin = "0", ClampMax = "0.5"))
	float SideWidth = 0.19f;

	/** How much wider the ink swells at the top of each throb (0.15 = 15%). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vignette", meta = (ClampMin = "0"))
	float ThrobScale = 0.18f;

	/** Seconds the hit flash takes to fade out. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vignette", meta = (ClampMin = "0.05"))
	float HitFlashTime = 1.0f;

	/** Throbs per second while the hit flash fades. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vignette", meta = (ClampMin = "0"))
	float HitPulseRate = 3.5f;

	/** Faint ink that stays on as you lose hits (opacity at one hit left). 0 = only flash on hits. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vignette", meta = (ClampMin = "0", ClampMax = "1"))
	float WoundedOpacity = 0.45f;

	/** Heartbeats per second on the last hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vignette", meta = (ClampMin = "0"))
	float LastHitHeartRate = 1.3f;

	/** Tint over the drawn ink (keep alpha 1; opacity comes from the hit state). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vignette")
	FLinearColor Tint = FLinearColor::White;

	/** Play the hit flash now (tests, previews, scripted damage). */
	UFUNCTION(BlueprintCallable, Category = "Vignette")
	void PlayHit();

	/** Current overall opacity, 0..1 (tests). */
	UFUNCTION(BlueprintPure, Category = "Vignette")
	float GetCurrentOpacity() const { return CurrentOpacity; }

	/** Fill a BGRA pixel buffer with one side's ink (screen edge at x = 0). Public for tests. */
	static void PaintInk(TArray<FColor>& Pixels, int32 Width, int32 Height, uint32 Seed);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	UFUNCTION()
	void HandleHealthChanged(float NewHealth, float Delta);

	UTexture2D* MakeInkTexture(bool bMirror, uint32 Seed);
	void BindToPawn();

	UPROPERTY(Transient) TObjectPtr<UTexture2D> LeftTexture;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> RightTexture;
	FSlateBrush LeftBrush;
	FSlateBrush RightBrush;

	TWeakObjectPtr<ANoirCharacter> BoundCharacter;
	float Flash = 0.f;          // 1 right after a hit, fades to 0
	float Wounded = 0.f;        // 0 at full health, 1 at one hit left
	bool bLastHit = false;
	bool bDead = false;
	float Clock = 0.f;
	float CurrentOpacity = 0.f;
	float CurrentWidthScale = 1.f;
};
