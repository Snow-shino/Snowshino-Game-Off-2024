#include "NoirEnemyProjectile.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NoirEnemy.h"
#include "UObject/ConstructorHelpers.h"

ANoirEnemyProjectile::ANoirEnemyProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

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
	}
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
