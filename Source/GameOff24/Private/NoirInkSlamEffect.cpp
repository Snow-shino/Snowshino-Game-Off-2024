#include "NoirInkSlamEffect.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogNoirInkSlam, Log, All);

namespace NoirInk
{
	static const TCHAR* Folder = TEXT("/Game/Niagra/InkSlam/");

	static float EaseOut(float A) { return 1.f - FMath::Square(1.f - FMath::Clamp(A, 0.f, 1.f)); }

	// Overshoot a little, then settle: reads as a "pop".
	static float EaseOutBack(float A)
	{
		A = FMath::Clamp(A, 0.f, 1.f);
		const float C1 = 1.9f, C3 = C1 + 1.f;
		return 1.f + C3 * FMath::Pow(A - 1.f, 3.f) + C1 * FMath::Pow(A - 1.f, 2.f);
	}

	template <typename T>
	static TSoftObjectPtr<T> Asset(const TCHAR* Name)
	{
		return TSoftObjectPtr<T>(FSoftObjectPath(FString::Printf(TEXT("%s%s.%s"), Folder, Name, Name)));
	}
}

ANoirInkSlamEffect::ANoirInkSlamEffect()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (Plane.Succeeded())
	{
		PlaneMesh = Plane.Object;
	}

	InkMaterial = NoirInk::Asset<UMaterialInterface>(TEXT("M_FX_Ink"));
	RingTexture = NoirInk::Asset<UTexture>(TEXT("T_FX_InkRing"));
	DropTexture = NoirInk::Asset<UTexture>(TEXT("T_FX_InkDrop"));
	for (const TCHAR* Name : {TEXT("T_FX_InkSplat_01"), TEXT("T_FX_InkSplat_02"), TEXT("T_FX_InkSplat_03"), TEXT("T_FX_InkSplat_04")})
	{
		SplatTextures.Add(NoirInk::Asset<UTexture>(Name));
	}
	NiagaraSystem = NoirInk::Asset<UNiagaraSystem>(TEXT("NS_InkSlam"));
}

FNoirInkPiece& ANoirInkSlamEffect::AddPiece(ENoirInkPieceKind Kind, UTexture* Texture, const FLinearColor& Fill, const FLinearColor& Outline)
{
	FNoirInkPiece& Piece = Pieces.AddDefaulted_GetRef();
	Piece.Kind = Kind;

	UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(this);
	Mesh->SetStaticMesh(PlaneMesh);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCastShadow(false);
	Mesh->SetRenderCustomDepth(true);
	Mesh->SetCustomDepthStencilValue(StencilValue);
	Mesh->SetHiddenInGame(true);
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetUsingAbsoluteLocation(true);
	Mesh->SetUsingAbsoluteRotation(true);
	Mesh->SetUsingAbsoluteScale(true);
	Mesh->RegisterComponent();

	if (UMaterialInterface* Mat = InkMaterial.Get())
	{
		Piece.MID = Mesh->CreateDynamicMaterialInstance(0, Mat);
		Piece.MID->SetTextureParameterValue(TEXT("Tex"), Texture);
		Piece.MID->SetVectorParameterValue(TEXT("FillColor"), Fill);
		Piece.MID->SetVectorParameterValue(TEXT("OutlineColor"), Outline);
		Piece.MID->SetScalarParameterValue(TEXT("OutlineWidth"), OutlineWidth);
		Piece.MID->SetScalarParameterValue(TEXT("Edge"), 0.5f);
	}
	Piece.Mesh = Mesh;
	return Piece;
}

void ANoirInkSlamEffect::BeginPlay()
{
	Super::BeginPlay();

	UMaterialInterface* Mat = InkMaterial.LoadSynchronous();
	UTexture* Ring = RingTexture.LoadSynchronous();
	UTexture* Drop = DropTexture.LoadSynchronous();
	TArray<UTexture*> Splats;
	for (TSoftObjectPtr<UTexture>& T : SplatTextures)
	{
		if (UTexture* Loaded = T.LoadSynchronous())
		{
			Splats.Add(Loaded);
		}
	}
	if (!PlaneMesh || !Mat || !Ring || !Drop || Splats.Num() == 0)
	{
		UE_LOG(LogNoirInkSlam, Error, TEXT("Ink slam assets missing (plane %d, material %d, ring %d, drop %d, splats %d). Run Tools/Setup/noir_slam_fx_setup.py."),
			PlaneMesh != nullptr, Mat != nullptr, Ring != nullptr, Drop != nullptr, Splats.Num());
	}
	if (Splats.Num() == 0)
	{
		Splats.Add(Ring);
	}

	FRandomStream Rng(FMath::Rand());
	const float R = EndRadius;
	auto Splat = [&]() { return Splats[Rng.RandHelper(Splats.Num())]; };

	// Impact flash: a big white splat that's gone almost at once.
	{
		FNoirInkPiece& P = AddPiece(ENoirInkPieceKind::Ground, Splat(), WhiteInk, BlackInk);
		P.Size = R * 1.25f; P.PopTime = 0.05f; P.HoldTime = 0.03f; P.DryTime = 0.16f;
		P.Offset = FVector(0, 0, 0.8f); P.Yaw = Rng.FRandRange(0.f, 360.f);
	}
	// Black ink under you, green rim.
	{
		FNoirInkPiece& P = AddPiece(ENoirInkPieceKind::Ground, Splat(), BlackInk, InkColor);
		P.Size = R * 0.85f; P.PopTime = 0.08f; P.HoldTime = GroundInkHoldTime; P.DryTime = 0.45f;
		P.Offset = FVector(0, 0, 1.2f); P.Yaw = Rng.FRandRange(0.f, 360.f);
	}
	// Ripples: green, white, green... each a little smaller and later. Ring texture radius is 0.8 of the plane.
	for (int32 i = 0; i < RippleCount; ++i)
	{
		const bool bGreen = (i % 2) == 0;
		FNoirInkPiece& P = AddPiece(ENoirInkPieceKind::Ripple, Ring, bGreen ? InkColor : WhiteInk, BlackInk);
		const float RingRadius = R * FMath::Max(0.3f, 1.f - 0.18f * i);
		P.Size = 2.f * RingRadius / 0.8f;
		P.Delay = i * RippleInterval;
		P.PopTime = RippleDuration; P.HoldTime = 0.f; P.DryTime = 0.f;
		P.Offset = FVector(0, 0, 2.f + 0.4f * i); P.Yaw = Rng.FRandRange(0.f, 360.f);
	}
	// Splats riding the ripple.
	for (int32 i = 0; i < SplatCount; ++i)
	{
		const bool bGreen = (i % 2) == 0;
		FNoirInkPiece& P = AddPiece(ENoirInkPieceKind::Ground, Splat(), bGreen ? InkColor : BlackInk, bGreen ? BlackInk : InkColor);
		const float Ang = (i + Rng.FRandRange(-0.35f, 0.35f)) * 2.f * PI / FMath::Max(1, SplatCount);
		const float Dist = Rng.FRandRange(0.35f, 0.95f) * R;
		P.Offset = FVector(FMath::Cos(Ang) * Dist, FMath::Sin(Ang) * Dist, 1.4f + 0.05f * i);
		P.Size = Rng.FRandRange(55.f, 150.f);
		P.Delay = 0.03f + (Dist / R) * RippleDuration * 0.45f;
		P.PopTime = 0.07f; P.HoldTime = GroundInkHoldTime * Rng.FRandRange(0.6f, 1.f); P.DryTime = 0.35f;
		P.Yaw = Rng.FRandRange(0.f, 360.f);
	}
	// Crown: upright splashes around you, facing in so you see them burst up.
	for (int32 i = 0; i < CrownCount; ++i)
	{
		const bool bGreen = (i % 2) == 1;
		FNoirInkPiece& P = AddPiece(ENoirInkPieceKind::Crown, Splat(), bGreen ? InkColor : BlackInk, bGreen ? BlackInk : InkColor);
		const float Ang = (i + Rng.FRandRange(-0.25f, 0.25f)) * 2.f * PI / FMath::Max(1, CrownCount);
		const FVector Dir(FMath::Cos(Ang), FMath::Sin(Ang), 0.f);
		// Far enough out and small enough that, seen from the slammer's own eyes, they frame the view instead of covering the crosshair.
		const float Dist = Rng.FRandRange(0.4f, 0.52f) * R;
		P.Size = Rng.FRandRange(70.f, 130.f);
		P.Offset = Dir * Dist + FVector(0, 0, P.Size * 0.3f);
		P.Facing = -Dir;
		P.Delay = Rng.FRandRange(0.f, 0.05f);
		P.PopTime = 0.07f; P.HoldTime = 0.12f; P.DryTime = 0.3f;
		P.Yaw = Rng.FRandRange(-25.f, 25.f); // roll in its own plane
	}
	// Flying drops.
	for (int32 i = 0; i < DropCount; ++i)
	{
		const bool bGreen = Rng.FRand() < 0.4f;
		FNoirInkPiece& P = AddPiece(ENoirInkPieceKind::Drop, Drop, bGreen ? InkColor : BlackInk, bGreen ? BlackInk : InkColor);
		const float Ang = Rng.FRandRange(0.f, 2.f * PI);
		const FVector Dir(FMath::Cos(Ang), FMath::Sin(Ang), 0.f);
		P.Offset = Dir * Rng.FRandRange(20.f, 60.f) + FVector(0, 0, 25.f);
		P.Velocity = Dir * Rng.FRandRange(450.f, 1300.f) + FVector(0, 0, Rng.FRandRange(450.f, 1100.f));
		P.Size = Rng.FRandRange(16.f, 40.f);
		P.Delay = Rng.FRandRange(0.f, 0.04f);
		P.PopTime = 0.04f; P.HoldTime = Rng.FRandRange(0.25f, 0.5f); P.DryTime = 0.25f;
		P.Yaw = Rng.FRandRange(0.f, 360.f);
	}

	// Optional Niagara layer.
	if (UNiagaraSystem* System = NiagaraSystem.LoadSynchronous())
	{
		if (UNiagaraComponent* FX = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, System, GetActorLocation(), FRotator::ZeroRotator, FVector(1.f), true))
		{
			FX->SetRenderCustomDepth(true);
			FX->SetCustomDepthStencilValue(StencilValue);
			for (const TCHAR* Param : {TEXT("User.Color"), TEXT("User.InkColor"), TEXT("Color"), TEXT("InkColor")})
			{
				FX->SetVariableLinearColor(FName(Param), InkColor);
			}
			FX->SetVariableFloat(TEXT("User.Radius"), EndRadius);
		}
	}

	Lifetime = TotalLifetime();
	Elapsed = 0.f;
}

float ANoirInkSlamEffect::TotalLifetime() const
{
	float Max = 0.1f;
	for (const FNoirInkPiece& P : Pieces)
	{
		Max = FMath::Max(Max, P.Delay + P.PopTime + P.HoldTime + P.DryTime);
	}
	return Max + 0.05f;
}

int32 ANoirInkSlamEffect::GetVisiblePieceCount() const
{
	int32 N = 0;
	for (const FNoirInkPiece& P : Pieces)
	{
		N += (P.Mesh && P.Mesh->IsVisible() && !P.Mesh->bHiddenInGame) ? 1 : 0;
	}
	return N;
}

void ANoirInkSlamEffect::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Elapsed += DeltaSeconds;

	FVector CameraLocation = GetActorLocation() + FVector(0, 0, 150);
	if (const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		FRotator Unused;
		PC->GetPlayerViewPoint(CameraLocation, Unused);
	}
	for (FNoirInkPiece& Piece : Pieces)
	{
		UpdatePiece(Piece, Elapsed, CameraLocation);
	}
	if (Elapsed >= Lifetime)
	{
		Destroy();
	}
}

void ANoirInkSlamEffect::UpdatePiece(FNoirInkPiece& P, float Time, const FVector& CameraLocation)
{
	if (!P.Mesh)
	{
		return;
	}
	const float T = Time - P.Delay;
	const float End = P.PopTime + P.HoldTime + P.DryTime;
	if (T < 0.f || T > End)
	{
		P.Mesh->SetHiddenInGame(true);
		return;
	}

	float Scale = 1.f;
	float Edge = 0.5f;
	FVector Location = GetActorLocation() + P.Offset;
	FRotator Rotation(0.f, P.Yaw, 0.f);

	switch (P.Kind)
	{
	case ENoirInkPieceKind::Ripple:
	{
		// Races out, thins, then breaks up at the end.
		const float A = T / FMath::Max(P.PopTime, 0.01f);
		Scale = FMath::Lerp(0.08f, 1.f, NoirInk::EaseOut(A));
		Edge = 0.5f + 0.1f * A * A + (A > 0.7f ? (A - 0.7f) / 0.3f * 0.45f : 0.f);
		break;
	}
	case ENoirInkPieceKind::Drop:
	{
		const FVector Gravity(0.f, 0.f, DropGravity);
		Location += P.Velocity * T + 0.5f * Gravity * T * T;
		if (Location.Z < GetActorLocation().Z)
		{
			P.Mesh->SetHiddenInGame(true);
			return;
		}
		Rotation = FRotationMatrix::MakeFromZ(CameraLocation - Location).Rotator();
		Scale = NoirInk::EaseOutBack(T / FMath::Max(P.PopTime, 0.01f));
		break;
	}
	case ENoirInkPieceKind::Crown:
		Rotation = FRotationMatrix::MakeFromZX(P.Facing, FVector::UpVector).Rotator();
		Rotation = (FQuat(Rotation) * FQuat(FVector::UpVector, FMath::DegreesToRadians(P.Yaw))).Rotator();
		Scale = NoirInk::EaseOutBack(T / FMath::Max(P.PopTime, 0.01f));
		break;
	case ENoirInkPieceKind::Ground:
	default:
		Scale = NoirInk::EaseOutBack(T / FMath::Max(P.PopTime, 0.01f));
		break;
	}

	// Dry away: the threshold rises, so the ink shrinks into its thickest parts (stays crisp).
	if (P.Kind != ENoirInkPieceKind::Ripple && T > P.PopTime + P.HoldTime)
	{
		const float D = (T - P.PopTime - P.HoldTime) / FMath::Max(P.DryTime, 0.01f);
		Edge = 0.5f + 0.48f * D;
	}

	const float Size = FMath::Max(P.Size * Scale, 1.f) / 100.f; // engine plane is 100 cm
	P.Mesh->SetWorldLocationAndRotation(Location, Rotation);
	P.Mesh->SetWorldScale3D(FVector(Size, Size, 1.f));
	if (P.MID)
	{
		P.MID->SetScalarParameterValue(TEXT("Edge"), Edge);
	}
	P.Mesh->SetHiddenInGame(false);
}
