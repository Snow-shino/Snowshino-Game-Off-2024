#include "NoirEnemyProjectile.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NoirEnemy.h"
#include "UObject/ConstructorHelpers.h"

ANoirEnemyProjectile::ANoirEnemyProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(12.f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Collision->SetGenerateOverlapEvents(true);
	Collision->SetCanEverAffectNavigation(false);
	RootComponent = Collision;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeScale3D(FVector(0.2f));
	Mesh->SetCastShadow(false);
	Mesh->SetRenderCustomDepth(true);
	Mesh->SetCustomDepthStencilValue(1); // stays in colour through the B&W pass, so it reads as danger
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		Mesh->SetStaticMesh(SphereMesh.Object);
	}

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Ink(TEXT("/Game/Niagra/InkSlam/M_FX_Ink.M_FX_Ink"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> Drop(TEXT("/Game/Niagra/InkSlam/T_FX_InkDrop.T_FX_InkDrop"));
	InkPlane = Plane.Object;
	InkMaterial = Ink.Object;
	InkDrop = Drop.Object;
	Movement->UpdatedComponent = Collision;
	Movement->ProjectileGravityScale = 0.f;
	Movement->bRotationFollowsVelocity = true;
	Movement->InitialSpeed = 0.f;
	Movement->MaxSpeed = 0.f; // no cap
}

void ANoirEnemyProjectile::BeginPlay()
{
	Super::BeginPlay();
	SetLifeSpan(MaxLifetime);
	Collision->OnComponentBeginOverlap.AddDynamic(this, &ANoirEnemyProjectile::HandleOverlap);
	Movement->OnProjectileStop.AddDynamic(this, &ANoirEnemyProjectile::HandleStop);
	if (AActor* MyOwner = GetOwner())
	{
		Collision->IgnoreActorWhenMoving(MyOwner, true);
		if (MyOwner->IsA<ANoirEnemy>() && InkPlane && InkMaterial && InkDrop)
		{
			SetUpInkRound();
		}
	}
}

void ANoirEnemyProjectile::SetUpInkRound()
{
	// Keep the visual independent of the flight rotation and the collision sphere.
	InkOutline = NewObject<UStaticMeshComponent>(this);
	InkOutline->SetupAttachment(Collision);
	InkOutline->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	InkOutline->SetCastShadow(false);
	InkOutline->SetRenderCustomDepth(true);
	InkOutline->SetCustomDepthStencilValue(1);
	InkOutline->RegisterComponent();
	for (UStaticMeshComponent* Part : {InkOutline.Get(), Mesh.Get()})
	{
		const bool bCore = Part == Mesh;
		Part->SetStaticMesh(InkPlane);
		Part->SetAbsolute(false, true, true);
		Part->SetWorldScale3D(FVector(bCore ? 0.32f : 0.38f));
		auto* MID = Part->CreateDynamicMaterialInstance(0, InkMaterial);
		MID->SetTextureParameterValue(TEXT("Tex"), InkDrop);
		MID->SetVectorParameterValue(TEXT("OutlineColor"), bCore ? FLinearColor(1.f, 0.01f, 0.025f) : FLinearColor::Black);
		MID->SetVectorParameterValue(TEXT("FillColor"), bCore ? FLinearColor::White : FLinearColor::Black);
		MID->SetScalarParameterValue(TEXT("OutlineWidth"), 0.44f);
	}
	SetActorTickEnabled(true);
}

void ANoirEnemyProjectile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const auto* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Camera || !InkOutline) return;
	const FVector ToCamera = (Camera->GetCameraLocation() - GetActorLocation()).GetSafeNormal();
	const FRotator Facing = FRotationMatrix::MakeFromZ(ToCamera).Rotator();
	InkOutline->SetWorldRotation(Facing);
	Mesh->SetWorldLocationAndRotation(GetActorLocation() + ToCamera * 0.5f, Facing);
}

void ANoirEnemyProjectile::Launch(const FVector& Velocity, float InDamage)
{
	Damage = InDamage;
	Movement->Velocity = Velocity;
}

void ANoirEnemyProjectile::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bPopped || !OtherActor || OtherActor == GetOwner() || OtherActor->IsA<ANoirEnemy>())
	{
		return;
	}
	if (APawn* Pawn = Cast<APawn>(OtherActor))
	{
		AController* InstigatorController = GetInstigatorController();
		UGameplayStatics::ApplyDamage(Pawn, Damage, InstigatorController, this, UDamageType::StaticClass());
		Pop(GetActorLocation());
	}
}

void ANoirEnemyProjectile::HandleStop(const FHitResult& Hit)
{
	Pop(Hit.ImpactPoint);
}

void ANoirEnemyProjectile::Pop(const FVector& Where)
{
	if (bPopped)
	{
		return;
	}
	bPopped = true;
	if (ImpactEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, ImpactEffect, Where);
	}
	Destroy();
}
