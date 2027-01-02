// Main menu, level select ("case files") and the screen wipe between them and the levels.
//
// Look (Taylor, 2026-12-05): clean black-and-white noir, low-key futuristic. Buttons are thin white outlines on
// black; on hover the button turns white and a flat red cartoon blood splatter wipes in from the left over a bit
// more than half of it. Play slides over to the level select; picking a level side-swipes the screen into it.
//
// Everything is built in code, like the other screens (NoirWidgets.h). The splatter art is a plain texture:
// Project Settings > Game > Noir Runner > Menu Hover Splatter (source: AssetArtwork/UI/MenuHoverSplatter.svg).
// Redraw it at 1024x160 (or 2048x320) with a transparent background and reimport; nothing else changes.

#pragma once

#include "CoreMinimal.h"
#include "NoirWidgets.h"
#include "NoirMenuWidgets.generated.h"

class UBorder;
class UButton;
class UCanvasPanel;
class UCanvasPanelSlot;
class UHorizontalBox;
class UImage;
class USizeBox;
class UTextBlock;
class UTexture2D;
class UVerticalBox;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNoirMenuButtonClicked);

/** The menu button: outline on black; hover = white fill + red splatter wiping in from the left. */
UCLASS()
class GAMEOFF24_API UNoirMenuButton : public UNoirWidget
{
	GENERATED_BODY()

public:
	/** Transparent hit area on top; owns hover, focus and click. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> HitButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder> Fill;
	/** Clips the splatter; its width animates 0 → button width. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<USizeBox> SplatterClip;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> SplatterImage;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> IndexText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> LabelText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> DetailText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> ArrowText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu Button") FVector2D ButtonSize = FVector2D(440.f, 62.f);
	/** Empty = the project's Menu Hover Splatter. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu Button") TObjectPtr<UTexture2D> SplatterOverride;
	/** Seconds for the splatter to wipe in / out. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu Button") float RevealTime = 0.16f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu Button") float HideTime = 0.12f;

	UPROPERTY(BlueprintAssignable, Category = "Menu Button") FNoirMenuButtonClicked OnClicked;

	/** Resize the code layout (font sizes follow the height). */
	UFUNCTION(BlueprintCallable, Category = "Menu Button") void SetButtonSize(FVector2D InSize);
	UFUNCTION(BlueprintCallable, Category = "Menu Button") void SetLabel(const FText& InLabel);
	UFUNCTION(BlueprintCallable, Category = "Menu Button") void SetIndexLabel(const FText& InIndex);
	UFUNCTION(BlueprintCallable, Category = "Menu Button") void SetDetail(const FText& InDetail);
	UFUNCTION(BlueprintCallable, Category = "Menu Button") void SetLocked(bool bLocked);
	/** Tests and previews: show the hover look without a mouse. */
	UFUNCTION(BlueprintCallable, Category = "Menu Button") void SetForceHover(bool bForce) { bForceHover = bForce; }
	UFUNCTION(BlueprintPure, Category = "Menu Button") bool IsLit() const;
	UFUNCTION(BlueprintPure, Category = "Menu Button") FText GetLabel() const;
	UFUNCTION(BlueprintPure, Category = "Menu Button") UButton* GetButton() const { return HitButton; }

	/** Keyboard / gamepad navigation active (focus lights a button); the mouse moving turns it off. */
	static bool bKeyboardNavigation;

protected:
	virtual void BuildDefaultLayout() override;
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UFUNCTION() void HandleClicked();
	UFUNCTION() void HandleHovered();
	void ApplyReveal();

	UPROPERTY() TObjectPtr<USizeBox> SizeRoot;
	UPROPERTY() TObjectPtr<USizeBox> FillClip;
	UPROPERTY() TObjectPtr<UImage> OutlineImage;

	float Reveal = 0.f;
	bool bForceHover = false;
	bool bLocked = false;
	bool bWasPressed = false;
	bool bHasSplatterTexture = false;
};

/** One level in the case files. Wraps a UNoirMenuButton (EntryButton = its hit button). */
UCLASS()
class GAMEOFF24_API UNoirLevelEntryWidget : public UNoirWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> EntryButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> NameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> StatusText;
	/** The styled button the code layout uses (null in a WBP child that brings its own). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UNoirMenuButton> MenuButton;

	UFUNCTION(BlueprintCallable, Category = "Level Select")
	void SetLevel(int32 InLevelIndex);

	UFUNCTION(BlueprintPure, Category = "Level Select")
	int32 GetLevelIndex() const { return LevelIndex; }

	UFUNCTION(BlueprintPure, Category = "Level Select")
	UNoirMenuButton* GetMenuButton() const { return MenuButton; }

	/** What the button does: side-swipe into the level. */
	UFUNCTION(BlueprintCallable, Category = "Level Select")
	void HandleClicked();

protected:
	virtual void BuildDefaultLayout() override;
	virtual void NativeOnInitialized() override;

private:
	int32 LevelIndex = INDEX_NONE;
};

/** Main menu: title + Play / Continue / Quit; Play slides to the case files (level select). */
UCLASS()
class GAMEOFF24_API UNoirMainMenuWidget : public UNoirWidget
{
	GENERATED_BODY()

public:
	UNoirMainMenuWidget(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu")
	TSubclassOf<UNoirLevelEntryWidget> LevelEntryClass;

	/** Seconds for the main ↔ case files slide. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu") float PanelSlideTime = 0.38f;
	/** How far (px) the panels travel during the slide. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu") float PanelSlideDistance = 280.f;
	/** Title font (Taylor's Noir font); empty or missing = Roboto Bold. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu") TSoftObjectPtr<UObject> TitleFont;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> TitleText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> PlayButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> ContinueButton;
	/** Old name kept for WBP children; the code layout has no separate level select button (Play opens it). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> LevelSelectButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> QuitButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> SettingsButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> BackButton;
	/** Main buttons and title; slides out left when the case files open. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> MainPanel;
	/** Case files; slides in from the right. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> LevelPanel;
	/** Filled with one UNoirLevelEntryWidget per level, one column per chapter when it is a horizontal box. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UPanelWidget> LevelList;

	UFUNCTION(BlueprintCallable, Category = "Menu") void ShowLevelSelect();
	UFUNCTION(BlueprintCallable, Category = "Menu") void ShowMainPanel();
	UFUNCTION(BlueprintPure, Category = "Menu") bool IsLevelSelectOpen() const { return bLevelSelect; }
	UFUNCTION(BlueprintPure, Category = "Menu") TArray<UNoirLevelEntryWidget*> GetLevelEntries() const { return ObjectPtrDecay(Entries); }

protected:
	virtual void BuildDefaultLayout() override;
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	UFUNCTION() void HandlePlay();
	UFUNCTION() void HandleContinue();
	UFUNCTION() void HandleQuit();
	UFUNCTION() void HandleSettings();
	UFUNCTION() void HandleBack();
	void FillLevelList();
	void ApplyPanels();
	UNoirMenuButton* AddMenuButton(UVerticalBox* Column, const FText& Index, const FText& Label, FVector2D Size, float PadBottom);
	bool FocusFirstButton();

	UPROPERTY() TArray<TObjectPtr<UNoirLevelEntryWidget>> Entries;
	UPROPERTY() TObjectPtr<UNoirMenuButton> ContinueMenuButton;
	UPROPERTY() TObjectPtr<UNoirMenuButton> QuitMenuButton;
	UPROPERTY() TObjectPtr<UNoirMenuButton> SettingsMenuButton;
	UPROPERTY() TObjectPtr<UTextBlock> HintText;

	bool bLevelSelect = false;
	float PanelT = 0.f;  // 0 = main, 1 = case files
	float IntroT = 0.f;  // menu entrance
	FVector2D LastCursor = FVector2D::ZeroVector;
};

/**
 * Full-screen side swipe: a black band with a red and white leading edge sweeps left → right.
 * Cover() runs it until the screen is black, then calls back (open the level). The next map's controller calls
 * PlayRevealIfPending(), which sweeps the band off to the right over the new level.
 */
UCLASS()
class GAMEOFF24_API UNoirScreenWipeWidget : public UNoirWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wipe") float CoverTime = 0.42f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wipe") float RevealTime = 0.5f;
	/** Lean of the band's edges, degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wipe") float EdgeLean = 14.f;

	/** Swipe the screen black, then open the level (UNoirProgressSubsystem::OpenLevelByIndex). */
	UFUNCTION(BlueprintCallable, Category = "Noir|UI", meta = (WorldContext = "WorldContext"))
	static void WipeToLevel(const UObject* WorldContext, int32 LevelIndex);

	/** Called by the menu and run controllers on BeginPlay: finishes a wipe started on the previous map. */
	static void PlayRevealIfPending(APlayerController* Controller);

	static UNoirScreenWipeWidget* Cover(APlayerController* Controller, TFunction<void()> OnCovered);

	UFUNCTION(BlueprintPure, Category = "Noir|UI") static bool IsRevealPending() { return bRevealPending; }

protected:
	virtual void BuildDefaultLayout() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void Layout(float Progress, const FVector2D& Size);

	UPROPERTY() TObjectPtr<UWidget> Band;
	TFunction<void()> OnCoveredCallback;
	bool bRevealing = false;
	bool bDone = false;
	float T = 0.f;
	int32 FramesWaited = 0;

	static bool bRevealPending;
	static bool bCoverInProgress;
};
