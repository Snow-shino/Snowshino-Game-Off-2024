// The Brass Knuckles ground-slam effect (Taylor, 2026-12-05): a stylized black/white/green ink explosion.
// Vector-look ink pieces built from flat planes with M_FX_Ink (signed-distance textures thresholded to crisp
// edges with an outline), animated here:
//   - green ripple rings racing out along the floor, one after another
//   - a black ink splat under you with a green rim, and smaller splats riding the ripple
//   - upright ink splashes (a "crown") around you, and flying ink drops
//   - optional Niagara system on top (NiagaraSystem, colour set through common user parameters)
// Every piece is CustomDepth stencil 1, so the B&W cel pass keeps its colour (Docs/BW_CEL_POSTPROCESS.md).
// The card component spawns it at the impact and sets EndRadius to the slam radius. Make a Blueprint child
// to retune, or point a card's SlamEffectClass at any other actor.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NoirInkSlamEffect.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UNiagaraSystem;
class UStaticMesh;
class UStaticMeshComponent;
class UTexture;

UENUM()
enum class ENoirInkPieceKind : uint8
{
	Ripple,
	Ground,
	Crown,
	Drop
};

USTRUCT()
struct FNoirInkPiece
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh = nullptr;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MID = nullptr;

	ENoirInkPieceKind Kind = ENoirInkPieceKind::Ground;
	float Delay = 0.f;      // seconds after impact before it appears
	float PopTime = 0.1f;   // grow-in time
	float HoldTime = 0.5f;  // full size
	float DryTime = 0.4f;   // shrink/dry away
	float Size = 100.f;     // final diameter (cm)
	FVector Offset = FVector::ZeroVector;   // from the actor
	FVector Velocity = FVector::ZeroVector; // drops only
	FVector Facing = FVector::UpVector;     // plane normal for ground/crown
	float Yaw = 0.f;
};

UCLASS(Blueprintable)
class GAMEOFF24_API ANoirInkSlamEffect : public AActor
{
	GENERATED_BODY()

public:
	ANoirInkSlamEffect();

	/** Set by the card to the slam's damage radius (cm): the first ripple ends here. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink Slam", meta = (ExposeOnSpawn = true, ClampMin = "1"))
	float EndRadius = 500.f;

	/** Knuckles theme colour. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink Slam|Colour")
	FLinearColor InkColor = FLinearColor(0.02f, 0.85f, 0.22f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink Slam|Colour")
	FLinearColor BlackInk = FLinearColor(0.004f, 0.004f, 0.004f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink Slam|Colour")
	FLinearColor WhiteInk = FLinearColor(0.95f, 0.95f, 0.92f);

	/** Outline thickness in the SDF (0.04 thin ... 0.12 bold). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink Slam|Colour", meta = (ClampMin = "0", ClampMax = "0.3"))
	float OutlineWidth = 0.07f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink Slam|Ripples", meta = (ClampMin = "0", ClampMax = "8"))
	int32 RippleCount = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink Slam|Ripples", meta = (ClampMin = "0"))
	float RippleInterval = 0.09f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink Slam|Ripples", meta = (ClampMin = "0.05"))
	float RippleDuration = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink Slam|Splats", meta = (ClampMin = "0", ClampMax = "32"))
	int32 SplatCount = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink Slam|Splats", meta = (ClampMin = "0", ClampMax = "16"))
	int32 CrownCount = 7;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink Slam|Splats", meta = (ClampMin = "0", ClampMax = "64"))
	int32 DropCount = 18;

	/** How long the floor ink stays before it dries away (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink Slam|Splats", meta = (ClampMin = "0"))
	float GroundInkHoldTime = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink Slam|Splats")
	float DropGravity = -2400.f;

	/** CustomDepth stencil for every piece (1 = shown in colour by M_BNW_Cel). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink Slam")
	int32 StencilValue = 1;

	// ---------- Assets (created by Tools/Setup/noir_slam_fx_setup.py) ----------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink Slam|Assets")
	TObjectPtr<UStaticMesh> PlaneMesh;

	/** Params: Tex (texture), Edge, OutlineWidth (scalar), FillColor, OutlineColor (vector). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink Slam|Assets")
	TSoftObjectPtr<UMaterialInterface> InkMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink Slam|Assets")
	TSoftObjectPtr<UTexture> RingTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink Slam|Assets")
	TSoftObjectPtr<UTexture> DropTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink Slam|Assets")
	TArray<TSoftObjectPtr<UTexture>> SplatTextures;

	/** Extra particles on top (optional). Colour is pushed to User.Color / User.InkColor / Color if it has them. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ink Slam|Assets")
	TSoftObjectPtr<UNiagaraSystem> NiagaraSystem;

	/** Pieces built (for tests). */
	UFUNCTION(BlueprintPure, Category = "Ink Slam") int32 GetPieceCount() const { return Pieces.Num(); }
	/** Pieces currently visible (for tests). */
	UFUNCTION(BlueprintPure, Category = "Ink Slam") int32 GetVisiblePieceCount() const;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	FNoirInkPiece& AddPiece(ENoirInkPieceKind Kind, UTexture* Texture, const FLinearColor& Fill, const FLinearColor& Outline);
	void UpdatePiece(FNoirInkPiece& Piece, float Time, const FVector& CameraLocation);
	float TotalLifetime() const;

	UPROPERTY() TArray<FNoirInkPiece> Pieces;
	float Elapsed = 0.f;
	float Lifetime = 2.f;
};
