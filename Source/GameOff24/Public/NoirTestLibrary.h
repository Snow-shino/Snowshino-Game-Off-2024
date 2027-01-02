// Helpers for scripted tests (editor Python calls them as unreal.NoirTestLibrary.*). Not used by gameplay.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "NoirTestLibrary.generated.h"

class ANoirEnemy;
class UNoirEnemyData;
class UPaperSprite;
class UPaperFlipbook;
class UTexture2D;

UCLASS()
class GAMEOFF24_API UNoirTestLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Editor import helpers for the four-by-four demon atlas. */
	UFUNCTION(BlueprintCallable, Category = "Noir|Editor")
	static bool BuildDemonSprite(UPaperSprite* Sprite, UTexture2D* Atlas, int32 Row, int32 Column, int32 Baseline);

	UFUNCTION(BlueprintCallable, Category = "Noir|Editor")
	static bool BuildDemonBook(UPaperFlipbook* Book, const TArray<UPaperSprite*>& Frames, const TArray<int32>& Holds);

	/**
	 * Saves the game viewport, UI included, as a PNG (HighResShot leaves UMG out, "shot showui" in the
	 * editor grabs the whole editor window). Returns the saved size, or (0,0) on failure.
	 */
	UFUNCTION(BlueprintCallable, Category = "Noir|Test", meta = (WorldContext = "WorldContext"))
	static FIntPoint SaveViewportWithUI(const UObject* WorldContext, const FString& FilePath);

	/** Editor only: starts Play In Editor in its own window of this size (in pixels). False outside the editor. */
	UFUNCTION(BlueprintCallable, Category = "Noir|Test")
	static bool StartPlayInNewWindow(int32 Width = 1280, int32 Height = 720);

	/** Feed a gamepad key into Slate in an editor test session. Never sends desktop input. */
	UFUNCTION(BlueprintCallable, Category = "Noir|Test")
	static bool TestGamepadKey(FName KeyName, float Value);

	/** Spawns the slam ink effect at Location with EndRadius set before it builds (Python can't spawn deferred). */
	UFUNCTION(BlueprintCallable, Category = "Noir|Test", meta = (WorldContext = "WorldContext"))
	static AActor* SpawnInkSlamEffect(const UObject* WorldContext, FVector Location, float EndRadius = 450.f);
	/** Spawns an enemy with this data set before BeginPlay (editor Python has no deferred spawn). */
	UFUNCTION(BlueprintCallable, Category = "Noir|Test", meta = (WorldContext = "WorldContext"))
	static ANoirEnemy* SpawnEnemyWithData(const UObject* WorldContext, TSubclassOf<ANoirEnemy> EnemyClass,
		UNoirEnemyData* Data, const FTransform& Transform);
};
