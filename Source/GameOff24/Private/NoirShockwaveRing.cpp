#include "NoirShockwaveRing.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ANoirShockwaveRing::ANoirShockwaveRing()
{
	PrimaryActorTick.bCanEverTick = true;

	Segments = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Segments"));
	RootComponent = Segments;
	Segments->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Segments->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Segments->SetStaticMesh(Cube.Object);
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (Mat.Succeeded())
	{
		Segments->SetMaterial(0, Mat.Object);
	}
}

void ANoirShockwaveRing::BeginPlay()
{
	Super::BeginPlay();
	Segments->ClearInstances();
	for (int32 i = 0; i < SegmentCount; ++i)
	{
		Segments->AddInstance(FTransform::Identity);
	}
	Layout(0.f);
}

void ANoirShockwaveRing::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Elapsed += DeltaSeconds;
	const float Alpha = FMath::Clamp(Elapsed / Duration, 0.f, 1.f);
	Layout(Alpha);
	if (Alpha >= 1.f)
	{
		Destroy();
	}
}

void ANoirShockwaveRing::Layout(float Alpha)
{
	// Fast out, slow at the end; the band thins and flattens as it goes.
	const float Ease = 1.f - FMath::Square(1.f - Alpha);
	const float Radius = FMath::Lerp(StartRadius, EndRadius, Ease);
	const float Fade = 1.f - Alpha;
	const float SegLen = 2.f * PI * Radius / SegmentCount * 1.08f; // small overlap, no gaps
	const FVector Scale(FMath::Max(SegLen, 1.f) / 100.f, FMath::Max(Thickness * Fade, 0.5f) / 100.f, FMath::Max(Height * Fade, 0.5f) / 100.f);

	for (int32 i = 0; i < Segments->GetInstanceCount(); ++i)
	{
		const float Angle = 2.f * PI * i / SegmentCount;
		const FVector Dir(FMath::Cos(Angle), FMath::Sin(Angle), 0.f);
		const FVector Pos = Dir * Radius + FVector(0.f, 0.f, Height * Fade * 0.5f);
		// Cube X runs along the ring (tangent).
		const FRotator Rot(0.f, FMath::RadiansToDegrees(Angle) + 90.f, 0.f);
		Segments->UpdateInstanceTransform(i, FTransform(Rot, Pos, Scale), false, false, true);
	}
	Segments->MarkRenderStateDirty();
}
