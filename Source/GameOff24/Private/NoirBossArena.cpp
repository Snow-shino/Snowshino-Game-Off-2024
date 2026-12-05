#include "NoirBossArena.h"

#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"
#include "NoirGameMode.h"

ANoirBossArena::ANoirBossArena()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->InitBoxExtent(FVector(1500.f, 1500.f, 600.f));
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->SetGenerateOverlapEvents(true);
	Trigger->SetCanEverAffectNavigation(false);
	Trigger->ShapeColor = FColor(220, 30, 30);
	RootComponent = Trigger;

	BossPoints = { FVector(800.f, 0.f, 0.f), FVector(0.f, 900.f, 0.f), FVector(0.f, -900.f, 0.f) };
}

void ANoirBossArena::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ANoirBossArena::HandleOverlap);
}

FVector ANoirBossArena::GetBossPoint(int32 Index) const
{
	return BossPoints.IsValidIndex(Index) ? GetActorTransform().TransformPosition(BossPoints[Index]) : GetActorLocation();
}

FVector ANoirBossArena::GetMinionPoint(int32 Index) const
{
	return MinionPoints.IsValidIndex(Index) ? GetActorTransform().TransformPosition(MinionPoints[Index]) : GetActorLocation();
}

void ANoirBossArena::TriggerEnter()
{
	if (bEntered)
	{
		return;
	}
	bEntered = true;
	OnPlayerEntered.Broadcast();
}

void ANoirBossArena::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn || !Pawn->IsPlayerControlled())
	{
		return;
	}
	// Walking in before the first key press starts the run, like touching the finish does.
	if (ANoirGameMode* GM = ANoirGameMode::Get(this))
	{
		GM->StartRun();
		if (!GM->IsRunning())
		{
			return;
		}
	}
	TriggerEnter();
}
