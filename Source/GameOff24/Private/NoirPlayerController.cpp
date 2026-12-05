#include "NoirPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Components/InputComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NoirGameMode.h"
#include "NoirProgressSubsystem.h"
#include "NoirMenuWidgets.h"
#include "NoirWidgets.h"

ANoirPlayerController::ANoirPlayerController()
{
	HUDWidgetClass = UNoirHUDWidget::StaticClass();
	StartWidgetClass = UNoirStartWidget::StaticClass();
	LevelCompleteWidgetClass = UNoirLevelCompleteWidget::StaticClass();
	PauseWidgetClass = UNoirPauseWidget::StaticClass();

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
	UNoirScreenWipeWidget::PlayRevealIfPending(this);
	SetUIMode(false, nullptr);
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
	if (bMenuPaused || PauseKeys.Contains(Key) || RestartKeys.Contains(Key))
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
	TogglePause();
}

void ANoirPlayerController::HandleRestartKey()
{
	const ANoirGameMode* GM = ANoirGameMode::Get(this);
	if (!bMenuPaused && (!GM || GM->GetPhase() != ENoirRunPhase::Completed))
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
	if (bPaused == bMenuPaused)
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
	SetShowMouseCursor(true);
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(MenuWidget->TakeWidget());
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);
	UNoirScreenWipeWidget::PlayRevealIfPending(this);
}
