// Run screens in C++: HUD, start prompt, level complete, pause. Menus: NoirMenuWidgets.h.
//
// Each class builds a plain default layout in code, so the game is playable before any art.
// To restyle, make a WBP_ child in the UMG designer: name widgets as the BindWidgetOptional
// properties below (TimerText, NextButton, ...) and the C++ fills them and wires the buttons.
// Widgets only read and request; ANoirGameMode / UNoirCardComponent / UNoirProgressSubsystem own the state.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NoirRunTypes.h"
#include "NoirWidgets.generated.h"

class ANoirGameMode;
class ANoirPlayerController;
class UButton;
class UCanvasPanel;
class UPanelWidget;
class UTextBlock;
class UVerticalBox;

/** Shared helpers. */
UCLASS(Abstract)
class GAMEOFF24_API UNoirWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;

	/** Build the code layout. Only called when the widget has no designer layout (no WBP child). */
	virtual void BuildDefaultLayout() {}

	ANoirGameMode* GetNoirGameMode() const;
	ANoirPlayerController* GetNoirController() const;

	UCanvasPanel* MakeRootCanvas();
	UTextBlock* MakeText(const FText& Text, int32 Size, const FLinearColor& Color = FLinearColor::White);
	UButton* MakeButton(const FText& Label, UPanelWidget* Parent);
	/** Centred column on a dimmed background (menus). */
	UVerticalBox* MakeCentredColumn(UCanvasPanel* Root, float DimAlpha);
	void AddAnchored(UCanvasPanel* Root, class UWidget* Child, const FVector2D& Anchor, const FVector2D& Offset);
	FReply Navigate(const FKeyEvent& Event, const TArray<UButton*>& Buttons);
};

/** Always-on run HUD: timer, enemies left, card + ammo, clues, crosshair, messages. */
UCLASS()
class GAMEOFF24_API UNoirHUDWidget : public UNoirWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> TimerText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> EnemiesText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CardText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> AmmoText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CluesText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> MessageText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CrosshairText;
	/** The case: suspects left and what the clues say about the killer. Empty when the level has no case. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CaseText;

	/** Seconds a message stays up. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD") float MessageDuration = 2.f;

	UFUNCTION(BlueprintCallable, Category = "HUD") void ShowMessage(const FText& Message);

protected:
	virtual void BuildDefaultLayout() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UFUNCTION() void HandleGameMessage(const FText& Message);
	UFUNCTION() void HandleEnemyCountChanged(int32 Remaining, int32 Total);
	static FText BuildCaseLine(const class UNoirCaseComponent* Case);
	float MessageTimeLeft = 0.f;
};

/** "Press any key" over the frozen start of a level. */
UCLASS()
class GAMEOFF24_API UNoirStartWidget : public UNoirWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> LevelNameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> PromptText;
	/** Case title and brief. Collapsed when the level has no case. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CaseText;

protected:
	virtual void BuildDefaultLayout() override;
	virtual void NativeConstruct() override;
};

/** End of level: time, clues, next / restart / menu. */
UCLASS()
class GAMEOFF24_API UNoirLevelCompleteWidget : public UNoirWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> TitleText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> LevelNameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> TimeText;
	/** "RANK A | S at 0:40.000 (2.31 s faster)". From UNoirRankLibrary. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> RankText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CluesText;
	/** Who did it, the cold-case penalty, and the lead on your own murder. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CaseText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> NextButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> RestartButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> MenuButton;

	UFUNCTION(BlueprintCallable, Category = "Level Complete")
	void SetResult(const FNoirLevelResult& InResult);

	UFUNCTION(BlueprintPure, Category = "Level Complete")
	const FNoirLevelResult& GetResult() const { return Result; }

	/** Blueprint polish (animations, leaderboard panel). Called after the texts are filled. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Level Complete")
	void OnResultSet(const FNoirLevelResult& InResult);

protected:
	virtual void BuildDefaultLayout() override;
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaSeconds) override;

private:
	UPROPERTY() TObjectPtr<UWidget> Stamp;
	UPROPERTY() TObjectPtr<UTextBlock> CulpritText;
	UPROPERTY() TObjectPtr<UTextBlock> TargetText;
	UPROPERTY() TObjectPtr<UTextBlock> BestText;
	float StampTime = 0.f;

	UFUNCTION() void HandleNext();
	UFUNCTION() void HandleRestart();
	UFUNCTION() void HandleMenu();

	FNoirLevelResult Result;

protected:
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
};

/** Pause menu. */
UCLASS()
class GAMEOFF24_API UNoirPauseWidget : public UNoirWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> ResumeButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> RestartButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> MenuButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> QuitButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> SettingsButton;

protected:
	virtual void BuildDefaultLayout() override;
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	UFUNCTION() void HandleResume();
	UFUNCTION() void HandleRestart();
	UFUNCTION() void HandleMenu();
	UFUNCTION() void HandleQuit();
	UFUNCTION() void HandleSettings();
};

/** Timed, non-interactive tip for tutorial triggers and card pickups. */
UCLASS()
class GAMEOFF24_API UNoirTutorialWidget : public UNoirWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> TitleText;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> BodyText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> ContinueButton;

	void SetTip(const FText& Title, const FText& Body);

protected:
	virtual void BuildDefaultLayout() override;
};

// Main menu, level select and the screen wipe: NoirMenuWidgets.h.
