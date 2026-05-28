// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include"Components/BoxComponent.h"
#include"PaperFlipbookComponent.h"
#include"Sound/SoundBase.h"
#include"Engine/TimerHandle.h"

#include "LevelExit.generated.h"

UCLASS()
class FIGHTING_API ALevelExit : public AActor
{
	GENERATED_BODY()
	
public:	

	// 自定义门的标识名
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Transition")
	FName DoorIdentifier = FName("Level1To2");

	UPROPERTY(VisibleAnywhere,BlueprintReadWrite)
	UBoxComponent* BoxComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	UPaperFlipbookComponent* ExitFlipbookComp;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	USoundBase* ExitSound;

	//目标层索引
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int ExitToIndex = 1;

	FTimerHandle WaitTimer;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float WaitTimeInSeconds = 2.0f;

	//出口是否可见 玩家触碰后修改，防止多次触发
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	bool IsActive = true;



	ALevelExit();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION()
	void OverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool FromSweep, const FHitResult& SweepResult);
	
	void OnWaitTimerTimeout();

};
