// The ring that rushes out along the ground when the Brass Knuckles slam lands.
// Built from engine cubes so it works before any art exists; make a Blueprint child to swap the
// mesh/material, or set the card's SlamEffectClass to any actor (a Niagara one works too).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NoirShockwaveRing.generated.h"

class UInstancedStaticMeshComponent;

UCLASS(Blueprintable)
class GAMEOFF24_API ANoirShockwaveRing : public AActor
{
	GENERATED_BODY()

public:
	ANoirShockwaveRing();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> Segments;

	/** The card sets this to its slam radius when it spawns the ring (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ring", meta = (ExposeOnSpawn = true, ClampMin = "1"))
	float EndRadius = 450.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ring", meta = (ClampMin = "0"))
	float StartRadius = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ring", meta = (ClampMin = "0.05"))
	float Duration = 0.35f;

	/** Ring band width and height at the start (cm); both shrink to nothing as it grows. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ring", meta = (ClampMin = "1"))
	float Thickness = 28.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ring", meta = (ClampMin = "1"))
	float Height = 22.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ring", meta = (ClampMin = "8", ClampMax = "128"))
	int32 SegmentCount = 40;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	void Layout(float Alpha);
	float Elapsed = 0.f;
};
