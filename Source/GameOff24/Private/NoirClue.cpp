#include "NoirClue.h"

#include "Components/SphereComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "NoirClueData.h"
#include "NoirGameMode.h"
#include "NoirProgressSubsystem.h"
#include "PaperFlipbookComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogNoirClue, Log, All);

ANoirClue::ANoirClue()
{
	PrimaryActorTick.bCanEverTick = false;

	PickupSphere = CreateDefaultSubobject<USphereComponent>(TEXT("PickupSphere"));
	PickupSphere->InitSphereRadius(80.f);
	PickupSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	PickupSphere->SetGenerateOverlapEvents(true);
	RootComponent = PickupSphere;

	Sprite = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("Sprite"));
	Sprite->SetupAttachment(PickupSphere);
	Sprite->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sprite->SetRenderCustomDepth(true);
	Sprite->SetCustomDepthStencilValue(1);
}

void ANoirClue::BeginPlay()
{
	Super::BeginPlay();

	if (!Clue)
	{
		UE_LOG(LogNoirClue, Error, TEXT("%s has no Clue data; it can't be collected."), *GetName());
		return;
	}
	if (ANoirGameMode* GM = ANoirGameMode::Get(this))
	{
		GM->RegisterClue(this);
	}
	if (const UNoirProgressSubsystem* Progress = UNoirProgressSubsystem::Get(this))
	{
		if (Progress->HasFoundClue(Clue))
		{
			Sprite->SetSpriteColor(FLinearColor(1.f, 1.f, 1.f, AlreadyFoundOpacity));
		}
	}
	PickupSphere->OnComponentBeginOverlap.AddDynamic(this, &ANoirClue::HandleOverlap);
}

void ANoirClue::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn || !Pawn->IsPlayerControlled())
	{
		return;
	}
	ANoirGameMode* GM = ANoirGameMode::Get(this);
	if (GM && !GM->CollectClue(Clue))
	{
		return;
	}
	if (PickupSound)
	{
		UGameplayStatics::PlaySound2D(this, PickupSound);
	}
	OnCollected(OtherActor);
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
}
