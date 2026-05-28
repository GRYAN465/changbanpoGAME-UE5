#include "LevelExit.h"
#include "PlayerCharacter.h"
#include "FightingInstance.h"
#include "Kismet/GameplayStatics.h"

ALevelExit::ALevelExit()
{
	PrimaryActorTick.bCanEverTick = true;
	BoxComp = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxComp"));
	SetRootComponent(BoxComp);

	ExitFlipbookComp = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("ExitFlipbookComp"));
	ExitFlipbookComp->SetupAttachment(RootComponent);
}

void ALevelExit::BeginPlay()
{
	Super::BeginPlay();
	BoxComp->OnComponentBeginOverlap.AddDynamic(this, &ALevelExit::OverlapBegin);
}

void ALevelExit::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ALevelExit::OverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool FromSweep, const FHitResult& SweepResult)
{
	APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor);

	if (Player && Player->IsAlive)
	{
		if (IsActive)
		{
			Player->Deactivate();
			IsActive = false;

			UGameplayStatics::PlaySound2D(GetWorld(), ExitSound);
			GetWorldTimerManager().SetTimer(WaitTimer, this, &ALevelExit::OnWaitTimerTimeout, 1.0f, false, WaitTimeInSeconds);
		}
	}
}

void ALevelExit::OnWaitTimerTimeout()
{
	UFightingInstance* MyGameInstance = Cast<UFightingInstance>(GetGameInstance());
	if (MyGameInstance)
	{
		MyGameInstance->PrepareLevelTransition(ExitToIndex, this->DoorIdentifier);
	}
}
