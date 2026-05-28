// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SendmodComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class FIGHTING_API USendmodComponent : public UActorComponent
{
	GENERATED_BODY()

public:	

	USendmodComponent();
	virtual void BeginPlay() override;	
	void ScanPlayerStartAndMove();
};
