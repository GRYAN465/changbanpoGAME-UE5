// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "FightingInstance.generated.h"

/**
 * 
 */
UCLASS()
class FIGHTING_API UFightingInstance : public UGameInstance
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	int PlayerHP = 100;
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	bool IsDashUnlock = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	int CurrentLevelIndex = 1;

	UPROPERTY(BlueprintReadWrite)
	FName LastLevelExitTag = FName("OrignStart");

	// Pending spawn point used for the next level load.
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	int PendingSpawnLevelIndex = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	FName PendingSpawnTag = FName("OrignStart");

	// Last valid respawn point (checkpoint).
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	int RespawnLevelIndex = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	FName RespawnSpawnTag = FName("OrignStart");

	void SetPlayerHP(int NewHP);
	void ChangeLevel(int LevelIndex);
	void PrepareLevelTransition(int TargetLevelIndex, FName TargetSpawnTag);
	void CommitRespawnPoint(int LevelIndex, FName SpawnTag);
	void RestartGame();
};
