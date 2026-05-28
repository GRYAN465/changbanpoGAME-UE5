#pragma once

#include "CoreMinimal.h"
#include "PaperSpriteActor.h"
#include "PaperFlipbookComponent.h"
#include "MuseEnemy.generated.h"

UENUM(BlueprintType)
enum class EMuseTrackType :uint8
{
	TopTrack,
	BottomTrack
};

UCLASS()
class FIGHTING_API AMuseEnemy : public APaperSpriteActor
{
	GENERATED_BODY()

public:
	//Flipbook 动画组件
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	UPaperFlipbookComponent* FlipbookComponent;
	// 动画资源
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UPaperFlipbook* IdleAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UPaperFlipbook* DeathAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EMuseTrackType TrackType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector MoveDirection = FVector(-1, 0, 0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MoveSpeed = 280.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float LifeTime = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int Damage = 1;

	
	AMuseEnemy();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable)
	void Die();

	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

private:
	float LifeTimer;
	bool bIsDead = false;
	UFUNCTION()
	void OnDeathAnimationFinished();
};