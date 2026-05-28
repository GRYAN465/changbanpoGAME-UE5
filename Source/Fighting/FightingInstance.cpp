#include "FightingInstance.h"
#include "Kismet/GameplayStatics.h"

void UFightingInstance::SetPlayerHP(int NewHP)
{
	PlayerHP = NewHP;
}

void UFightingInstance::ChangeLevel(int LevelIndex)
{
	if (LevelIndex <= 0) return;
	CurrentLevelIndex = LevelIndex;

	FString LevelName = FString::Printf(TEXT("Level_%d"), LevelIndex);
	UGameplayStatics::OpenLevel(GetWorld(), FName(LevelName));
}

void UFightingInstance::PrepareLevelTransition(int TargetLevelIndex, FName TargetSpawnTag)
{
	if (TargetLevelIndex <= 0 || TargetSpawnTag.IsNone())
	{
		return;
	}

	PendingSpawnLevelIndex = TargetLevelIndex;
	PendingSpawnTag = TargetSpawnTag;

	// Keep compatibility with existing spawn mover behavior.
	LastLevelExitTag = TargetSpawnTag;

	ChangeLevel(TargetLevelIndex);
}

void UFightingInstance::CommitRespawnPoint(int LevelIndex, FName SpawnTag)
{
	if (LevelIndex <= 0 || SpawnTag.IsNone())
	{
		return;
	}

	RespawnLevelIndex = LevelIndex;
	RespawnSpawnTag = SpawnTag;
	LastLevelExitTag = SpawnTag;
}

void UFightingInstance::RestartGame()
{
	PlayerHP = 100;

	// Respawn at the last committed checkpoint.
	if (RespawnLevelIndex > 0 && !RespawnSpawnTag.IsNone())
	{
		PrepareLevelTransition(RespawnLevelIndex, RespawnSpawnTag);
		return;
	}

	// Safety fallback.
	PrepareLevelTransition(1, FName("OrignStart"));
}
