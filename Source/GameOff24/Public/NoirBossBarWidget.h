// Boss health bar at the bottom of the screen (Taylor, 2026-12-05): title, name, one segment per hit,
// the phase line and a SHIELDED line. Reads everything from its ANoirBoss; owns no state.
// Restyle with a WBP_ child: name widgets like the BindWidgetOptional properties (Segments is a
// horizontal box the code fills with one border per hit).

#pragma once

#include "CoreMinimal.h"
#include "NoirWidgets.h"
#include "NoirBossBarWidget.generated.h"

class ANoirBoss;
class UBorder;
class UHorizontalBox;
class UTextBlock;

UCLASS()
class GAMEOFF24_API UNoirBossBarWidget : public UNoirWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> TitleText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> NameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UHorizontalBox> Segments;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> PhaseText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> ShieldText;

	/** Width of the whole bar in the code layout (px at 1080p). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Bar") float BarWidth = 760.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Bar") float BarHeight = 22.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Bar") FLinearColor FullColor = FLinearColor(0.85f, 0.08f, 0.08f, 1.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Bar") FLinearColor EmptyColor = FLinearColor(0.08f, 0.08f, 0.08f, 0.85f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Bar") FLinearColor ShieldColor = FLinearColor(0.55f, 0.75f, 1.f, 1.f);
	/** A segment just lost flashes white this long. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Bar") float LostFlashTime = 0.35f;
	/** Fade out after the boss goes down. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Bar") float FadeOutTime = 1.f;

	UFUNCTION(BlueprintCallable, Category = "Boss Bar") void SetBoss(ANoirBoss* InBoss);
	UFUNCTION(BlueprintPure, Category = "Boss Bar") ANoirBoss* GetBoss() const { return Boss.Get(); }
	/** Filled segments the bar shows right now (tests read this). */
	UFUNCTION(BlueprintPure, Category = "Boss Bar") int32 GetShownHits() const { return ShownHits; }

protected:
	virtual void BuildDefaultLayout() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void RebuildSegments(int32 Total);

	TWeakObjectPtr<ANoirBoss> Boss;
	UPROPERTY() TArray<TObjectPtr<UBorder>> SegmentBorders;
	int32 ShownHits = -1;
	int32 LostIndex = -1;
	float LostFlashLeft = 0.f;
	float FadeLeft = -1.f;
};
