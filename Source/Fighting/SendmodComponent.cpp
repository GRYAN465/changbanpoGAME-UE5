#include "SendmodComponent.h"
#include "FightingInstance.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerController.h"

USendmodComponent::USendmodComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USendmodComponent::BeginPlay()
{
	Super::BeginPlay();
	this->ScanPlayerStartAndMove();
}

void USendmodComponent::ScanPlayerStartAndMove()
{
	UGameInstance* GI_Base = GetWorld()->GetGameInstance();
	if (!GI_Base)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Sendmod] GameInstance is null!"));
		return;
	}

	UFightingInstance* GI = Cast<UFightingInstance>(GI_Base);
	if (!GI)
	{
		return;
	}

	FName TargetTag = GI->PendingSpawnTag;
	if (TargetTag.IsNone())
	{
		TargetTag = GI->LastLevelExitTag;
	}
	if (TargetTag.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("[Sendmod] No pending/last spawn tag."));
		return;
	}

	TArray<AActor*> AllStarts;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APlayerStart::StaticClass(), AllStarts);

	APlayerStart* TargetStart = nullptr;
	for (AActor* Start : AllStarts)
	{
		APlayerStart* PS = Cast<APlayerStart>(Start);
		if (PS && PS->PlayerStartTag == TargetTag)
		{
			TargetStart = PS;
			break;
		}
	}

	if (TargetStart)
	{
		APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
		if (PC && PC->GetPawn())
		{
			PC->GetPawn()->SetActorLocationAndRotation(TargetStart->GetActorLocation(), TargetStart->GetActorRotation());

			// Spawn succeeded: checkpoint is now committed.
			GI->CommitRespawnPoint(GI->CurrentLevelIndex, TargetTag);
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[Sendmod] No PlayerStart with tag: %s"), *TargetTag.ToString());
	}
}
