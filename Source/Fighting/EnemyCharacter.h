// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PaperZDCharacter.h"

#include"Engine/TimerHandle.h"
#include"PaperZDAnimInstance.h"

#include "EnemyCharacter.generated.h"

/**
 * 
 */
UCLASS()
class FIGHTING_API AEnemyCharacter : public APaperZDCharacter
{
	GENERATED_BODY()
public:
	//球体组件
	UPROPERTY(VisibleAnywhere,BlueprintReadWrite)
	class USphereComponent* PlayerDetectorSphere;

	//显血文本
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	class UTextRenderComponent* HPText;

	//玩家角色指针（用于指向要跟随的目标）
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	class APlayerCharacter* FollowTarget;

	//攻击盒子
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	class UBoxComponent* AttackBox;
	//存储攻击动画序列
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UPaperZDAnimSequence* AttackAnimSequence;
	//攻击覆盖动画结束的委托
	FZDOnAnimationOverrideEndSignature OnAttackOverrideEndDelegate;
	//能否攻击+攻击cd
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	bool CanAttack = true;
	FTimerHandle AttackCDTimer;
	//攻击CD
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float AttackCD = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float StopDistanceToTarget = 70.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	bool IsAlive = true;
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	bool CanMove = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int HitPoint = 100;
	//攻击参数(伤害+眩晕）
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int AttackDamage = 25;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float AttackStunDuration = 0.3f;

	//是否眩晕+眩晕计时器
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	bool IsStunned = false;
	FTimerHandle StunTimer;

	AEnemyCharacter();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION()
	void DetectorOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, 
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool FromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void DetectorOverlapEnd(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, 
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	void UpdateDirection(float MoveDirection);
	void UpdateHP(int NewHP);
	void TakeDamage(int DamageAmount, float StunDuration);
	void Stun(float DurationInSeconds);
	void OnStunTimeout();
	void Attack();
	void OnAttackCDTimerTimeout();
	void OnAttackOverrideAnimEnd(bool Completed);
	UFUNCTION()
	void AttackBoxOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool FromSweep, const FHitResult& SweepResult);
	UFUNCTION(BlueprintCallable)
	void EnableAttacknBox(bool Enabled);
};
