#include "NoirPlaySettings.h"

#include "AudioDevice.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Styling/CoreStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWindow.h"

namespace
{
	const int32 Caps[] = { 0, 30, 60, 90, 120, 144, 165, 240 };
	const TCHAR* Modes[] = { TEXT("Fullscreen"), TEXT("Borderless"), TEXT("Windowed") };
	const TCHAR* Presets[] = { TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Epic"), TEXT("Cinematic") };
	const TCHAR* Names[] = { TEXT("Display"), TEXT("Mode"), TEXT("Resolution"), TEXT("VSync"),
		TEXT("FPS limit"), TEXT("Graphics"), TEXT("Master volume"), TEXT("Mouse sensitivity"),
		TEXT("Controller sensitivity"), TEXT("Invert vertical aim") };
}

UNoirUserSettings* UNoirUserSettings::Get()
{
	return Cast<UNoirUserSettings>(UGameUserSettings::GetGameUserSettings());
}

void UNoirUserSettings::ApplyVolume(UWorld* World) const
{
	if (World)
	{
		FAudioDeviceHandle Audio = World->GetAudioDevice();
		if (Audio.IsValid())
		{
			Audio->SetTransientPrimaryVolume(FMath::Clamp(Volume, 0, 100) / 100.f);
		}
	}
}

void UNoirSettingsWidget::Open(UButton* From)
{
	if (!From || !From->GetOwningPlayer() || !UNoirUserSettings::Get()) return;
	auto* Panel = CreateWidget<UNoirSettingsWidget>(From->GetOwningPlayer(), StaticClass());
	if (!Panel) return;
	Panel->ReturnButton = From;
	Panel->AddToViewport(50);
	Panel->Rows[Panel->Rows[0]->GetIsEnabled() ? 0 : 1]->SetKeyboardFocus();
}

void UNoirSettingsWidget::BuildDefaultLayout()
{
	auto* Settings = UNoirUserSettings::Get();
	FDisplayMetrics Metrics;
	FDisplayMetrics::RebuildDisplayMetrics(Metrics);
	Monitors = MoveTemp(Metrics.MonitorInfo);
	Values[Display] = Settings->GetClosestMonitorIndex();
	// Launch arguments and OS window moves can differ from the last saved video mode.
	if (GEngine && GEngine->GameViewport && GetWorld() && GetWorld()->WorldType == EWorldType::Game)
	{
		if (auto Window = GEngine->GameViewport->GetWindow())
		{
			const FVector2D Center = Window->GetPositionInScreen() + Window->GetSizeInScreen() * 0.5f;
			const int32 CurrentDisplay = Monitors.IndexOfByPredicate([Center](const FMonitorInfo& M)
			{
				const auto& R = M.DisplayRect;
				return Center.X >= R.Left && Center.X < R.Right && Center.Y >= R.Top && Center.Y < R.Bottom;
			});
			if (Monitors.IsValidIndex(CurrentDisplay))
			{
				Values[Display] = CurrentDisplay;
				Settings->SetDisplayProperties(Monitors[CurrentDisplay].ID, CurrentDisplay);
			}
			FVector2D Size;
			GEngine->GameViewport->GetViewportSize(Size);
			if (Size.X > 0 && Size.Y > 0) Settings->SetScreenResolution(FIntPoint(Size.X, Size.Y));
			Settings->SetFullscreenMode(Window->GetWindowMode());
		}
	}
	if (!Monitors.IsValidIndex(Values[Display]))
	{
		Values[Display] = Monitors.IndexOfByPredicate([](const FMonitorInfo& M){ return M.bIsPrimary; });
	}
	Values[Mode] = Settings->GetFullscreenMode();
	Values[Resolution] = 0;
	RefreshResolutions();
	const int32 Current = Resolutions.IndexOfByKey(Settings->GetScreenResolution());
	if (Current != INDEX_NONE && Values[Mode] != EWindowMode::WindowedFullscreen) Values[Resolution] = Current;
	Values[VSync] = Settings->IsVSyncEnabled();
	Values[Limit] = FMath::Max(0, int32(TArrayView<const int32>(Caps).Find(FMath::RoundToInt(Settings->GetFrameRateLimit()))));
	Values[Quality] = Settings->GetOverallScalabilityLevel();
	Values[Volume] = FMath::Clamp(Settings->Volume, 0, 100);
	Values[Mouse] = FMath::Clamp(Settings->MouseSensitivity, 10, 250);
	Values[Stick] = FMath::Clamp(Settings->StickSensitivity, 10, 250);
	Values[Invert] = Settings->bInvertY;

	auto* Column = MakeCentredColumn(MakeRootCanvas(), 1.f);
	Column->AddChildToVerticalBox(MakeText(FText::FromString(TEXT("SETTINGS")), 34));
	for (int32 I = 0; I < Count; ++I)
	{
		auto* Row = MakeButton(FText::GetEmpty(), Column);
		CastChecked<UTextBlock>(Row->GetChildAt(0))->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFontStyle("Regular", 18)));
		Row->OnClicked.AddDynamic(this, &UNoirSettingsWidget::ClickOption);
		Rows.Add(Row);
	}
	BackButton = MakeButton(FText::FromString(TEXT("Back")), Column);
	BackButton->OnClicked.AddDynamic(this, &UNoirSettingsWidget::Cancel);
	Hint = MakeText(FText::FromString(TEXT("Left / Right to change    A / Enter to select    B / Esc to go back")), 15);
	Column->AddChildToVerticalBox(Hint);
	Column->AddChildToVerticalBox(MakeText(FText::FromString(TEXT("A Jump   B Slide   RT Fire   LT Ability   LB / RB Swap   Menu Pause   View Restart")), 14));
	Refresh();
}

void UNoirSettingsWidget::RefreshResolutions()
{
	const FIntPoint Last = Resolutions.IsValidIndex(Values[Resolution]) ? Resolutions[Values[Resolution]] : FIntPoint::ZeroValue;
	Resolutions.Reset();
	const auto* Monitor = Monitors.IsValidIndex(Values[Display]) ? &Monitors[Values[Display]] : nullptr;
	const FIntPoint Native = Monitor ? FIntPoint(Monitor->DisplayRect.Right - Monitor->DisplayRect.Left,
		Monitor->DisplayRect.Bottom - Monitor->DisplayRect.Top) : UNoirUserSettings::Get()->GetDesktopResolution();
	FIntPoint LimitSize = Native;
	if (Monitor && Values[Mode] == EWindowMode::Windowed)
	{
		const auto& Work = Monitor->WorkArea;
		LimitSize = FIntPoint(Work.Right - Work.Left, Work.Bottom - Work.Top);
	}
	for (auto Size : { FIntPoint(1280,720), FIntPoint(1600,900), FIntPoint(1920,1080), FIntPoint(1920,1200),
		FIntPoint(2560,1080), FIntPoint(2560,1440), FIntPoint(2560,1600), FIntPoint(3440,1440),
		FIntPoint(3840,1600), FIntPoint(3840,2160), FIntPoint(5120,1440), FIntPoint(5120,2160) })
	{
		if (Size.X <= LimitSize.X && Size.Y <= LimitSize.Y) Resolutions.Add(Size);
	}
	if (Values[Mode] != EWindowMode::Windowed || Resolutions.IsEmpty())
	{
		Resolutions.AddUnique(LimitSize.X > 0 && LimitSize.Y > 0 ? LimitSize : FIntPoint(1280,720));
	}
	Values[Resolution] = Resolutions.IndexOfByKey(Last);
	if (Values[Resolution] == INDEX_NONE || Values[Mode] == EWindowMode::WindowedFullscreen)
	{
		Values[Resolution] = Resolutions.Num() - 1;
	}
}

void UNoirSettingsWidget::Refresh()
{
	const auto* Monitor = Monitors.IsValidIndex(Values[Display]) ? &Monitors[Values[Display]] : nullptr;
	const FIntPoint Size = Resolutions[Values[Resolution]];
	const FString Labels[] = {
		Monitor ? FString::Printf(TEXT("%d  %s"), Values[Display]+1, *Monitor->FriendlyName.Left(26)) : TEXT("Default"),
		Modes[Values[Mode]], FString::Printf(TEXT("%d x %d"), Size.X, Size.Y),
		Values[VSync] ? TEXT("On") : TEXT("Off"), Values[Limit] ? FString::FromInt(Caps[Values[Limit]]) : TEXT("Unlimited"),
		Values[Quality] < 0 ? TEXT("Custom") : Presets[Values[Quality]],
		FString::Printf(TEXT("%d%%"), Values[Volume]), FString::Printf(TEXT("%d%%"), Values[Mouse]),
		FString::Printf(TEXT("%d%%"), Values[Stick]), Values[Invert] ? TEXT("On") : TEXT("Off")
	};
	for (int32 I = 0; I < Count; ++I)
	{
		const bool Enabled = (I != Resolution || Values[Mode] != EWindowMode::WindowedFullscreen)
			&& (I != Display || Monitors.Num() > 1);
		Rows[I]->SetIsEnabled(Enabled);
		auto* Text = CastChecked<UTextBlock>(Rows[I]->GetChildAt(0));
		Text->SetText(FText::FromString(FString::Printf(TEXT("%s     %s"), Names[I], *Labels[I])));
	}
}

void UNoirSettingsWidget::ChangeOption(int32 Option, int32 Direction)
{
	if (!Rows.IsValidIndex(Option) || !Rows[Option]->GetIsEnabled() || !Direction) return;
	const int32 Sizes[] = { Monitors.Num(), 3, Resolutions.Num(), 2, UE_ARRAY_COUNT(Caps), 5, 11, 25, 25, 2 };
	const int32 Step = Direction < 0 ? -1 : 1;
	int32& Value = Values[Option];
	if (Option == Mouse || Option == Stick || Option == Volume)
	{
		Value = FMath::Clamp(Value + Step*10, Option == Volume ? 0 : 10, Option == Volume ? 100 : 250);
	}
	else
	{
		Value = (Value + Step + Sizes[Option]) % Sizes[Option];
	}
	auto* Settings = UNoirUserSettings::Get();
	if (!Settings) return;
	if (Option == Mode || Option == Display)
	{
		Values[Resolution] = INDEX_NONE;
		RefreshResolutions();
	}
	if (Option <= Resolution)
	{
		const int32 Target = Values[Display];
		if (Monitors.IsValidIndex(Target)) Settings->SetDisplayProperties(Monitors[Target].ID, Target);
		Settings->SetFullscreenMode(static_cast<EWindowMode::Type>(Values[Mode]));
		Settings->SetScreenResolution(Resolutions[Values[Resolution]]);
		Settings->ApplyResolutionSettings(false);
		Settings->ConfirmVideoMode();
	}
	else if (Option <= Quality)
	{
		if (Option == VSync) Settings->SetVSyncEnabled(Value != 0);
		if (Option == Limit) Settings->SetFrameRateLimit(Caps[Value]);
		if (Option == Quality) Settings->SetOverallScalabilityLevel(Value);
		Settings->ApplyNonResolutionSettings();
	}
	else if (Option == Volume)
	{
		Settings->Volume = Value;
		Settings->ApplyVolume(GetWorld());
	}
	else if (Option == Mouse) Settings->MouseSensitivity = Value;
	else if (Option == Stick) Settings->StickSensitivity = Value;
	else if (Option == Invert) Settings->bInvertY = Value != 0;
	Settings->SaveSettings();
	Refresh();
	Rows[Option]->SetKeyboardFocus();
}

void UNoirSettingsWidget::ClickOption()
{
	for (int32 I = 0; I < Count; ++I)
	{
		if (Rows[I]->IsHovered()) { ChangeOption(I, 1); return; }
	}
	for (int32 I = 0; I < Count; ++I)
	{
		if (Rows[I]->HasKeyboardFocus()) { ChangeOption(I, 1); return; }
	}
}

FReply UNoirSettingsWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const auto Key = Event.GetKey();
	if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right || Key == EKeys::Gamepad_Special_Right || Key == EKeys::P)
	{
		Cancel();
		return FReply::Handled();
	}
	const bool Left = Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left;
	const bool Right = Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right;
	if (Left || Right)
	{
		for (int32 I = 0; I < Count; ++I)
		{
			if (Rows[I]->HasKeyboardFocus()) ChangeOption(I, Left ? -1 : 1);
		}
		return FReply::Handled();
	}
	TArray<UButton*> Buttons = ObjectPtrDecay(Rows);
	Buttons.Add(BackButton);
	const FReply Reply = Navigate(Event, Buttons);
	if (Reply.IsEventHandled()) return Reply;
	return Super::NativeOnPreviewKeyDown(Geometry, Event);
}

void UNoirSettingsWidget::NativeTick(const FGeometry& Geometry, float DeltaSeconds)
{
	Super::NativeTick(Geometry, DeltaSeconds);
	TArray<UButton*> Buttons = ObjectPtrDecay(Rows);
	Buttons.Add(BackButton);
	for (UButton* Row : Buttons)
	{
		Row->SetBackgroundColor(Row->HasKeyboardFocus() || Row->IsHovered() ? FLinearColor(0.8f,0.01f,0.02f) : FLinearColor(0.06f,0.06f,0.06f));
	}
}

void UNoirSettingsWidget::Cancel()
{
	Close();
}

void UNoirSettingsWidget::Close()
{
	RemoveFromParent();
	if (ReturnButton) ReturnButton->SetKeyboardFocus();
}
