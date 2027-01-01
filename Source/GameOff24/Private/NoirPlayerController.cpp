#include "NoirPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Components/InputComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NoirDamageVignette.h"
#include "NoirGameMode.h"
#include "NoirProgressSubsystem.h"
#include "NoirMenuWidgets.h"
#include "NoirWidgets.h"
#include "NoirPlaySettings.h"
#include "Components/Button.h"

ANoirPlayerController::ANoirPlayerController()
{
	HUDWidgetClass = UNoirHUDWidget::StaticClass();
	StartWidgetClass = UNoirStartWidget::StaticClass();
	LevelCompleteWidgetClass = UNoirLevelCompleteWidget::StaticClass();
	PauseWidgetClass = UNoirPauseWidget::StaticClass();
	TutorialWidgetClass = UNoirTutorialWidget::StaticClass();
	DamageVignetteClass = UNoirDamageVignetteWidget::StaticClass();

	PauseKeys = { EKeys::Escape, EKeys::P, EKeys::Gamepad_Special_Right };
	RestartKeys = { EKeys::R, EKeys::Gamepad_Special_Left };
}

void ANoirPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController())
	{
		return;
	}

	// Finish the side swipe started in the menu (on top of everything added below).
	if (auto* Settings = UNoirUserSettings::Get()) Settings->ApplyVolume(GetWorld());
	UNoirScreenWipeWidget::PlayRevealIfPending(this);
	SetUIMode(false, nullptr);
	if (DamageVignetteClass)
	{
		DamageVignette = CreateWidget<UNoirDamageVignetteWidget>(this, DamageVignetteClass);
		if (DamageVignette)
		{
			DamageVignette->AddToViewport(-1); // under the HUD so the timer and card text stay readable
		}
	}
	if (HUDWidgetClass)
	{
		HUDWidget = CreateWidget<UNoirHUDWidget>(this, HUDWidgetClass);
		if (HUDWidget)
		{
			HUDWidget->AddToViewport(0);
		}
	}

	if (ANoirGameMode* GM = ANoirGameMode::Get(this))
	{
		GM->OnRunPhaseChanged.AddDynamic(this, &ANoirPlayerController::HandlePhaseChanged);
		GM->OnLevelCompleted.AddDynamic(this, &ANoirPlayerController::HandleLevelCompleted);
		HandlePhaseChanged(GM->GetPhase());
	}
}

void ANoirPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	for (const FKey& Key : PauseKeys)
	{
		InputComponent->BindKey(Key, IE_Pressed, this, &ANoirPlayerController::HandlePauseKey).bExecuteWhenPaused = true;
	}
	for (const FKey& Key : RestartKeys)
	{
		InputComponent->BindKey(Key, IE_Pressed, this, &ANoirPlayerController::HandleRestartKey);
	}
	// Don't consume: the same press also jumps / moves / shoots.
	FInputKeyBinding& AnyKey = InputComponent->BindKey(EKeys::AnyKey, IE_Pressed, this, &ANoirPlayerController::HandleAnyKey);
	AnyKey.bConsumeInput = false;
}

void ANoirPlayerController::HandleAnyKey(FKey Key)
{
	if (bMenuPaused || bTutorialShowing || Key.IsAnalog() || PauseKeys.Contains(Key) || RestartKeys.Contains(Key))
	{
		return;
	}
	if (ANoirGameMode* GM = ANoirGameMode::Get(this))
	{
		if (GM->GetPhase() == ENoirRunPhase::WaitingToStart)
		{
			GM->StartRun();
		}
	}
}

void ANoirPlayerController::HandlePauseKey()
{
	if (bTutorialShowing)
	{
		HideTutorial(); // Esc closes the tip instead of opening the pause menu over it
		return;
	}
	TogglePause();
}

void ANoirPlayerController::HandleRestartKey()
{
	const ANoirGameMode* GM = ANoirGameMode::Get(this);
	if (!bMenuPaused && !bTutorialShowing && (!GM || GM->GetPhase() != ENoirRunPhase::Completed))
	{
		RestartRun();
	}
}

void ANoirPlayerController::HandlePhaseChanged(ENoirRunPhase NewPhase)
{
	ShowStartPrompt(NewPhase == ENoirRunPhase::WaitingToStart);
	if (NewPhase == ENoirRunPhase::Failed)
	{
		if (APawn* MyPawn = GetPawn())
		{
			MyPawn->DisableInput(this);
		}
	}
}

void ANoirPlayerController::ShowStartPrompt(bool bShow)
{
	if (bShow && !StartWidget && StartWidgetClass)
	{
		StartWidget = CreateWidget<UNoirStartWidget>(this, StartWidgetClass);
		if (StartWidget)
		{
			StartWidget->AddToViewport(10);
		}
	}
	else if (!bShow && StartWidget)
	{
		StartWidget->RemoveFromParent();
		StartWidget = nullptr;
	}
}

void ANoirPlayerController::HandleLevelCompleted(const FNoirLevelResult& Result)
{
	if (APawn* MyPawn = GetPawn())
	{
		MyPawn->DisableInput(this);
		MyPawn->SetActorHiddenInGame(true); // the hands read as a black blob behind the dimmed complete screen
	}
	if (HUDWidget)
	{
		HUDWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (!LevelCompleteWidget && LevelCompleteWidgetClass)
	{
		LevelCompleteWidget = CreateWidget<UNoirLevelCompleteWidget>(this, LevelCompleteWidgetClass);
	}
	if (LevelCompleteWidget)
	{
		LevelCompleteWidget->SetResult(Result);
		LevelCompleteWidget->AddToViewport(20);
		SetUIMode(true, LevelCompleteWidget);
		if (LevelCompleteWidget->NextButton) LevelCompleteWidget->NextButton->SetKeyboardFocus();
	}
}

void ANoirPlayerController::TogglePause()
{
	SetMenuPaused(!bMenuPaused);
}

void ANoirPlayerController::SetMenuPaused(bool bPaused)
{
	const ANoirGameMode* GM = ANoirGameMode::Get(this);
	if (bPaused && GM && (GM->GetPhase() == ENoirRunPhase::Completed || GM->GetPhase() == ENoirRunPhase::Failed))
	{
		return; // the complete screen has its own buttons; death restarts by itself
	}
	if (bPaused == bMenuPaused || (bPaused && bTutorialShowing))
	{
		return;
	}
	bMenuPaused = bPaused;
	SetPause(bPaused);
	if (HUDWidget)
	{
		// Hide the HUD under the pause menu: its centre message would sit under the pause title.
		HUDWidget->SetRenderOpacity(bPaused ? 0.f : 1.f);
	}

	if (bPaused)
	{
		if (!PauseWidget && PauseWidgetClass)
		{
			PauseWidget = CreateWidget<UNoirPauseWidget>(this, PauseWidgetClass);
		}
		if (PauseWidget)
		{
			PauseWidget->AddToViewport(30);
		}
		SetUIMode(true, PauseWidget);
		if (PauseWidget && PauseWidget->ResumeButton) PauseWidget->ResumeButton->SetKeyboardFocus();
	}
	else
	{
		if (PauseWidget)
		{
			PauseWidget->RemoveFromParent();
		}
		SetUIMode(false, nullptr);
	}
}

bool ANoirPlayerController::ShowTutorial(const FText& Title, const FText& Body)
{
	const ANoirGameMode* GM = ANoirGameMode::Get(this);
	if (bMenuPaused || bTutorialShowing || !TutorialWidgetClass
		|| (GM && (GM->GetPhase() == ENoirRunPhase::Completed || GM->GetPhase() == ENoirRunPhase::Failed)))
	{
		return false;
	}
	if (!TutorialWidget)
	{
		TutorialWidget = CreateWidget<UNoirTutorialWidget>(this, TutorialWidgetClass);
		if (!TutorialWidget)
		{
			return false;
		}
	}
	bTutorialShowing = true;
	SetPause(true); // game time stops, so the run timer does too
	TutorialWidget->SetTip(Title, Body);
	TutorialWidget->AddToViewport(25);
	SetUIMode(true, TutorialWidget);
	if (TutorialWidget->ContinueButton) TutorialWidget->ContinueButton->SetKeyboardFocus();
	return true;
}

void ANoirPlayerController::HideTutorial()
{
	if (!bTutorialShowing)
	{
		return;
	}
	bTutorialShowing = false;
	if (TutorialWidget)
	{
		TutorialWidget->RemoveFromParent();
	}
	SetPause(false);
	SetUIMode(false, nullptr);
}

void ANoirPlayerController::SetUIMode(bool bUI, UUserWidget* Focus)
{
	SetShowMouseCursor(bUI);
	if (bUI)
	{
		FInputModeGameAndUI Mode; // GameAndUI so the pause key still reaches us
		Mode.SetHideCursorDuringCapture(false);
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		if (Focus)
		{
			Mode.SetWidgetToFocus(Focus->TakeWidget());
		}
		SetInputMode(Mode);
	}
	else
	{
		SetInputMode(FInputModeGameOnly());
	}
}

void ANoirPlayerController::RestartRun()
{
	SetPause(false);
	if (UNoirProgressSubsystem* Progress = UNoirProgressSubsystem::Get(this))
	{
		Progress->RestartCurrentLevel(this);
	}
}

void ANoirPlayerController::GoToNextLevel()
{
	SetPause(false);
	if (UNoirProgressSubsystem* Progress = UNoirProgressSubsystem::Get(this))
	{
		Progress->OpenNextLevel(this);
	}
}

void ANoirPlayerController::GoToMainMenu()
{
	SetPause(false);
	if (UNoirProgressSubsystem* Progress = UNoirProgressSubsystem::Get(this))
	{
		Progress->OpenMainMenu(this);
	}
}

void ANoirPlayerController::QuitToDesktop()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

// ---------- Main menu ----------

ANoirMenuPlayerController::ANoirMenuPlayerController()
{
	MainMenuWidgetClass = UNoirMainMenuWidget::StaticClass();
}

void ANoirMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController() || !MainMenuWidgetClass)
	{
		return;
	}
	MenuWidget = CreateWidget<UUserWidget>(this, MainMenuWidgetClass);
	if (!MenuWidget)
	{
		return;
	}
	MenuWidget->AddToViewport();
	if (auto* Settings = UNoirUserSettings::Get()) Settings->ApplyVolume(GetWorld());
	SetShowMouseCursor(true);
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(MenuWidget->TakeWidget());
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);
	if (auto* Main = Cast<UNoirMainMenuWidget>(MenuWidget))
	{
		if (Main->PlayButton) Main->PlayButton->SetKeyboardFocus();
	}
	UNoirScreenWipeWidget::PlayRevealIfPending(this);
}
