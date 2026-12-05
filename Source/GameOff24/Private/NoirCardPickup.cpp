#include "NoirCardPickup.h"

#include "Components/SphereComponent.h"
#include "GameFramework/Pawn.h"
#include "NoirPlayerController.h"
#include "GameFramework/RotatingMovementComponent.h"
#include "NoirCardComponent.h"
#include "NoirCardData.h"
#include "PaperSpriteComponent.h"
#include "TimerManager.h"

ANoirCardPickup::ANoirCardPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	PickupSphere = CreateDefaultSubobject<USphereComponent>(TEXT("PickupSphere"));
	PickupSphere->InitSphereRadius(90.f);
	PickupSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	PickupSphere->SetGenerateOverlapEvents(true);
	RootComponent = PickupSphere;

	Sprite = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("Sprite"));
	Sprite->SetupAttachment(PickupSphere);
	Sprite->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sprite->SetCastShadow(false);
	// Card pickups keep their true colours through the B&W post process (stencil 2 like the old card pickups, Taylor 2026-12-04/05).
	Sprite->SetRenderCustomDepth(true);
	Sprite->SetCustomDepthStencilValue(2);

	RotatingMovement = CreateDefaultSubobject<URotatingMovementComponent>(TEXT("RotatingMovement"));
	RotatingMovement->RotationRate = FRotator(0.f, 120.f, 0.f);
}

void ANoirCardPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (Card && Card->PickupSprite)
	{
		Sprite->SetSprite(Card->PickupSprite);
	}
}

void ANoirCardPickup::BeginPlay()
{
	Super::BeginPlay();
	PickupSphere->OnComponentBeginOverlap.AddDynamic(this, &ANoirCardPickup::HandleOverlap);
}

void ANoirCardPickup::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor || !Card)
	{
		return;
	}
	UNoirCardComponent* Cards = OtherActor->FindComponentByClass<UNoirCardComponent>();
	if (!Cards || !Cards->TryAddCard(Card))
	{
		return;
	}

	OnPickedUp(OtherActor);

	if (bShowTutorial && !Card->TutorialDesc.IsEmpty())
	{
		const APawn* Pawn = Cast<APawn>(OtherActor);
		if (ANoirPlayerController* PC = Pawn ? Cast<ANoirPlayerController>(Pawn->GetController()) : nullptr)
		{
			PC->ShowTutorial(Card->CardName, Card->TutorialDesc);
		}
	}

	if (bRespawns)
	{
		SetAvailable(false);
		GetWorldTimerManager().SetTimer(RespawnTimer, this, &ANoirCardPickup::Respawn, RespawnDelay, false);
	}
	else
	{
		Destroy();
	}
}

void ANoirCardPickup::SetAvailable(bool bAvailable)
{
	SetActorHiddenInGame(!bAvailable);
	PickupSphere->SetCollisionEnabled(bAvailable ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

void ANoirCardPickup::Respawn()
{
	SetAvailable(true);
}
