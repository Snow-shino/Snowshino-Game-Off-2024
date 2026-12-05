#include "NoirTutorialTrigger.h"

#include "Components/SphereComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/RotatingMovementComponent.h"
#include "NoirPlayerController.h"
#include "PaperFlipbookComponent.h"

ANoirTutorialTrigger::ANoirTutorialTrigger()
{
	PrimaryActorTick.bCanEverTick = false;

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->InitSphereRadius(150.f);
	Sphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Sphere->SetGenerateOverlapEvents(true);
	RootComponent = Sphere;

	Sprite = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("Sprite"));
	Sprite->SetupAttachment(Sphere);
	Sprite->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sprite->SetCastShadow(false);
	// Stencil 2 = true colour through the B&W cel post process, like the card pickups (Docs/BW_CEL_POSTPROCESS.md).
	Sprite->SetRenderCustomDepth(true);
	Sprite->SetCustomDepthStencilValue(2);

	RotatingMovement = CreateDefaultSubobject<URotatingMovementComponent>(TEXT("RotatingMovement"));
	RotatingMovement->RotationRate = FRotator(0.f, 90.f, 0.f);
}

void ANoirTutorialTrigger::BeginPlay()
{
	Super::BeginPlay();
	Sphere->OnComponentBeginOverlap.AddDynamic(this, &ANoirTutorialTrigger::HandleOverlap);
}

void ANoirTutorialTrigger::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	APawn* Pawn = Cast<APawn>(OtherActor);
	ANoirPlayerController* PC = Pawn ? Cast<ANoirPlayerController>(Pawn->GetController()) : nullptr;
	if (!PC || !PC->ShowTutorial(Title, Body))
	{
		return;
	}
	OnShown(Pawn);
	if (bShowOnce)
	{
		Destroy();
	}
}
