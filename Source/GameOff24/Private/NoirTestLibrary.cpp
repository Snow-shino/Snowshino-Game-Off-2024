#include "NoirTestLibrary.h"

#include "NoirInkSlamEffect.h"

#include "Kismet/GameplayStatics.h"
#include "NoirEnemy.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Widgets/SViewport.h"

#if WITH_EDITOR
#include "Editor.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#endif

FIntPoint UNoirTestLibrary::SaveViewportWithUI(const UObject* WorldContext, const FString& FilePath)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	UGameViewportClient* ViewportClient = World ? World->GetGameViewport() : nullptr;
	if (!ViewportClient || !FSlateApplication::IsInitialized())
	{
		return FIntPoint::ZeroValue;
	}
	TSharedPtr<SViewport> ViewportWidget = ViewportClient->GetGameViewportWidget();
	if (!ViewportWidget.IsValid())
	{
		return FIntPoint::ZeroValue;
	}

	TArray<FColor> Pixels;
	FIntVector Size;
	if (!FSlateApplication::Get().TakeScreenshot(ViewportWidget.ToSharedRef(), Pixels, Size) || Pixels.Num() != Size.X * Size.Y)
	{
		return FIntPoint::ZeroValue;
	}
	for (FColor& Pixel : Pixels)
	{
		Pixel.A = 255;
	}

	TArray64<uint8> Png;
	FImageUtils::PNGCompressImageArray(Size.X, Size.Y, Pixels, Png);
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(FilePath), true);
	if (!FFileHelper::SaveArrayToFile(Png, *FilePath))
	{
		return FIntPoint::ZeroValue;
	}
	return FIntPoint(Size.X, Size.Y);
}

bool UNoirTestLibrary::TestGamepadKey(FName KeyName, float Value)
{
#if WITH_EDITOR
	const FKey Key(KeyName);
	if (!Key.IsGamepadKey() || !FSlateApplication::IsInitialized()) return false;
	auto& Slate = FSlateApplication::Get();
	if (Key.IsAnalog())
	{
		return Slate.ProcessAnalogInputEvent(FAnalogInputEvent(Key, FModifierKeysState(), 0u, false, 0, 0, Value));
	}
	const FKeyEvent Event(Key, FModifierKeysState(), 0u, false, 0, 0);
	return Value > 0.f ? Slate.ProcessKeyDownEvent(Event) : Slate.ProcessKeyUpEvent(Event);
#else
	return false;
#endif
}

bool UNoirTestLibrary::StartPlayInNewWindow(int32 Width, int32 Height)
{
#if WITH_EDITOR
	if (!GEditor || GEditor->PlayWorld)
	{
		return false;
	}
	ULevelEditorPlaySettings* Settings = DuplicateObject(GetDefault<ULevelEditorPlaySettings>(), GetTransientPackage());
	Settings->NewWindowWidth = Width;
	Settings->NewWindowHeight = Height;
	Settings->CenterNewWindow = true;

	FRequestPlaySessionParams Params; // no DestinationSlateViewport: PIE opens its own window
	Params.EditorPlaySettings = Settings;
	GEditor->RequestPlaySession(Params);
	return true;
#else
	return false;
#endif
}

AActor* UNoirTestLibrary::SpawnInkSlamEffect(const UObject* WorldContext, FVector Location, float EndRadius)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!World)
	{
		return nullptr;
	}
	const FTransform At(FRotator::ZeroRotator, Location);
	ANoirInkSlamEffect* Effect = World->SpawnActorDeferred<ANoirInkSlamEffect>(ANoirInkSlamEffect::StaticClass(), At, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Effect)
	{
		Effect->EndRadius = EndRadius;
		Effect->FinishSpawning(At);
	}
	return Effect;
}
ANoirEnemy* UNoirTestLibrary::SpawnEnemyWithData(const UObject* WorldContext, TSubclassOf<ANoirEnemy> EnemyClass, UNoirEnemyData* Data, const FTransform& Transform)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	if (!World || !EnemyClass)
	{
		return nullptr;
	}
	ANoirEnemy* Enemy = World->SpawnActorDeferred<ANoirEnemy>(EnemyClass, Transform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (Enemy)
	{
		Enemy->EnemyData = Data;
		UGameplayStatics::FinishSpawningActor(Enemy, Transform);
	}
	return Enemy;
}
