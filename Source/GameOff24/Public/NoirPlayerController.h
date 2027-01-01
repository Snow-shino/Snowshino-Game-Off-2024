// Shows the run's screens (HUD, start prompt, level complete, pause) and handles the
// menu keys (pause, restart, any key to start). Owns no run state: that's ANoirGameMode.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "NoirRunTypes.h"
#include "NoirPlayerController.generated.h"

class UNoirDamageVignetteWidget;
class UNoirHUDWidget;
class UNoirLevelCompleteWidget;
class UNoirPauseWidget;
class UNoirStartWidget;
class UNoirTutorialWidget;
class UUserWidget;

UCLASS()
class GAMEOFF24_API ANoirPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ANoirPlayerController();

	// ---------- Screens (swap for WBP_ children to restyle) ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI") TSubclassOf<UNoirHUDWidget> HUDWidgetClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI") TSubclassOf<UNoirStartWidget> StartWidgetClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI") TSubclassOf<UNoirLevelCompleteWidget> LevelCompleteWidgetClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI") TSubclassOf<UNoirPauseWidget> PauseWidgetClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI") TSubclassOf<UNoirTutorialWidget> TutorialWidgetClass;
	/** Red toon side vignette when the player is hit (under the HUD). None = no vignette. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI") TSubclassOf<UNoirDamageVignetteWidget> DamageVignetteClass;

	// ---------- Keys ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Keys") TArray<FKey> PauseKeys;
	/** Instant restart, any time during a run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Keys") TArray<FKey> RestartKeys;

	// ---------- Actions (buttons call these) ----------

	UFUNCTION(BlueprintCallable, Category = "Noir|UI") void TogglePause();
	UFUNCTION(BlueprintCallable, Category = "Noir|UI") void SetMenuPaused(bool bPaused);
	UFUNCTION(BlueprintCallable, Category = "Noir|UI") void RestartRun();
	UFUNCTION(BlueprintCallable, Category = "Noir|UI") void GoToNextLevel();
	UFUNCTION(BlueprintCallable, Category = "Noir|UI") void GoToMainMenu();
	UFUNCTION(BlueprintCallable, Category = "Noir|UI") void QuitToDesktop();

	UFUNCTION(BlueprintPure, Category = "Noir|UI") bool IsMenuPaused() const { return bMenuPaused; }

	/** Pause the game (the run timer stops) and show a tip until Continue. False if a menu, the
	 *  complete screen or another tip is up. */
	UFUNCTION(BlueprintCallable, Category = "Noir|UI") bool ShowTutorial(const FText& Title, const FText& Body);
	UFUNCTION(BlueprintCallable, Category = "Noir|UI") void HideTutorial();
	UFUNCTION(BlueprintPure, Category = "Noir|UI") bool IsTutorialShowing() const { return bTutorialShowing; }
	UFUNCTION(BlueprintPure, Category = "Noir|UI") UNoirHUDWidget* GetHUDWidget() const { return HUDWidget; }
	UFUNCTION(BlueprintPure, Category = "Noir|UI") UNoirDamageVignetteWidget* GetDamageVignette() const { return DamageVignette; }

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	void HandleAnyKey(FKey Key);
	void HandlePauseKey();
	void HandleRestartKey();

	UFUNCTION() void HandlePhaseChanged(ENoirRunPhase NewPhase);
	UFUNCTION() void HandleLevelCompleted(const FNoirLevelResult& Result);

	void ShowStartPrompt(bool bShow);
	void SetUIMode(bool bUI, UUserWidget* Focus);

	UPROPERTY() TObjectPtr<UNoirHUDWidget> HUDWidget;
	UPROPERTY() TObjectPtr<UNoirDamageVignetteWidget> DamageVignette;
	UPROPERTY() TObjectPtr<UNoirStartWidget> StartWidget;
	UPROPERTY() TObjectPtr<UNoirLevelCompleteWidget> LevelCompleteWidget;
	UPROPERTY() TObjectPtr<UNoirPauseWidget> PauseWidget;
	UPROPERTY() TObjectPtr<UNoirTutorialWidget> TutorialWidget;

	bool bMenuPaused = false;
	bool bTutorialShowing = false;
	FTimerHandle TutorialTimer;
};

/** Main menu map: shows UNoirMainMenuWidget with the mouse. */
UCLASS()
class GAMEOFF24_API ANoirMenuPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ANoirMenuPlayerController();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI") TSubclassOf<UUserWidget> MainMenuWidgetClass;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY() TObjectPtr<UUserWidget> MenuWidget;
};
