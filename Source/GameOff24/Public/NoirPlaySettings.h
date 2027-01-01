#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "GenericPlatform/GenericApplication.h"
#include "NoirWidgets.h"
#include "NoirPlaySettings.generated.h"

UCLASS(Config=GameUserSettings)
class GAMEOFF24_API UNoirUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	static UNoirUserSettings* Get();
	void ApplyVolume(UWorld* World) const;

	UPROPERTY(Config) int32 Volume = 100;
	UPROPERTY(Config) int32 MouseSensitivity = 100;
	UPROPERTY(Config) int32 StickSensitivity = 100;
	UPROPERTY(Config) bool bInvertY = false;
};

/** A temporary selection until Apply. Only confirmed changes reach the saved settings. */
UCLASS()
class GAMEOFF24_API UNoirSettingsWidget : public UNoirWidget
{
	GENERATED_BODY()

public:
	static void Open(UButton* From);
	UFUNCTION(BlueprintCallable) void Apply();
	UFUNCTION(BlueprintCallable) void Cancel();
	UFUNCTION(BlueprintCallable) void ChangeOption(int32 Option, int32 Direction);

protected:
	virtual void BuildDefaultLayout() override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaSeconds) override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual void NativeDestruct() override;

private:
	enum EOption { Display, Mode, Resolution, VSync, Limit, Quality, Volume, Mouse, Stick, Invert, Count };
	void Refresh();
	void RefreshResolutions();
	void Close();
	void RestoreDisplay();
	UFUNCTION() void ClickOption();

	UPROPERTY() TObjectPtr<UButton> ReturnButton;
	UPROPERTY() TArray<TObjectPtr<UButton>> Rows;
	UPROPERTY() TObjectPtr<UButton> ApplyButton;
	UPROPERTY() TObjectPtr<UButton> BackButton;
	UPROPERTY() TObjectPtr<UTextBlock> Hint;

	TArray<FMonitorInfo> Monitors;
	TArray<FIntPoint> Resolutions;
	int32 Values[Count] = {};
	double ConfirmUntil = 0;
};
