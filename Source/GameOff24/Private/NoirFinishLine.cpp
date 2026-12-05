#include "NoirFinishLine.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "NoirGameMode.h"
#include "TimerManager.h"

ANoirFinishLine::ANoirFinishLine()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->InitBoxExtent(FVector(100.f, 200.f, 150.f));
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->SetGenerateOverlapEvents(true);
	RootComponent = Trigger;

	Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual"));
	Visual->SetupAttachment(Trigger);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visual->SetRenderCustomDepth(true);
	Visual->SetCustomDepthStencilValue(1);
}

void ANoirFinishLine::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ANoirFinishLine::HandleOverlap);

	ANoirGameMode* GM = ANoirGameMode::Get(this);
	if (GM)
	{
		GM->OnLevelCleared.AddDynamic(this, &ANoirFinishLine::HandleLevelCleared);
	}
	// Enemies register in their own BeginPlay, which may run after this one; settle the state next tick.
	TWeakObjectPtr<ANoirFinishLine> WeakThis(this);
	GetWorldTimerManager().SetTimerForNextTick([WeakThis]()
	{
		if (ANoirFinishLine* Self = WeakThis.Get())
		{
			const ANoirGameMode* GameMode = ANoirGameMode::Get(Self);
			Self->SetOpen(!GameMode || !GameMode->bRequireClearToFinish || GameMode->IsLevelCleared());
		}
	});
}

void ANoirFinishLine::SetOpen(bool bNewOpen)
{
	bOpen = bNewOpen;
	if (bHideVisualWhileLocked)
	{
		Visual->SetHiddenInGame(!bOpen);
	}
	OnOpenChanged(bOpen);
}

void ANoirFinishLine::HandleLevelCleared()
{
	SetOpen(true);
	// Already standing in the exit when the last enemy dies: finish now.
	TArray<AActor*> Overlapping;
	Trigger->GetOverlappingActors(Overlapping, APawn::StaticClass());
	for (AActor* Actor : Overlapping)
	{
		TryFinish(Actor);
	}
}

void ANoirFinishLine::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	TryFinish(OtherActor);
}

void ANoirFinishLine::TryFinish(AActor* Actor)
{
	const APawn* Pawn = Cast<APawn>(Actor);
	if (!Pawn || !Pawn->IsPlayerControlled())
	{
		return;
	}
	if (ANoirGameMode* GM = ANoirGameMode::Get(this))
	{
		GM->TryCompleteLevel();
	}
}
