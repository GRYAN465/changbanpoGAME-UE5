// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CollectableItem.generated.h"


//Ã¶¾Ù
UENUM(BlueprintType)
enum class CollectableType :uint8
{
	SmallStone,
	BigStone
};



UCLASS()
class FIGHTING_API ACollectableItem : public AActor
{
	GENERATED_BODY()
	
public:	
	
	UPROPERTY(VisibleAnyWhere,BlueprintReadWrite)
	class UCapsuleComponent* Capsulecomp;
	UPROPERTY(VisibleAnyWhere,BlueprintReadWrite)
	class UPaperFlipbookComponent* Flipbook;
	UPROPERTY(EditAnyWhere, BlueprintReadWrite)
	CollectableType Type;

	ACollectableItem();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	UFUNCTION()
	void OverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool FromSweep, const FHitResult& SweepResult);
};
