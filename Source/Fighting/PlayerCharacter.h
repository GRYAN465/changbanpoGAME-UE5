// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PaperZDCharacter.h"

#include"EnhancedInputComponent.h"
#include"EnhancedInputSubsystems.h"
#include"Components/InputComponent.h"
#include"InputActionValue.h"
#include"GameFramework/Controller.h"

#include "PaperFlipbookComponent.h"
#include"PaperZDAnimInstance.h"

#include "PlayerCharacter.generated.h"

class UPlayerHUD;
class UFightingInstance;
class USpringArmComponent;
class UCameraComponent;
class USoundBase;
class UBoxComponent;
enum class CollectableType : uint8;
/**
 * 
 */
UCLASS()
class FIGHTING_API APlayerCharacter : public APaperZDCharacter
{
	GENERATED_BODY()
public:

	//组件
	UPROPERTY(VisibleAnywhere,BlueprintReadWrite)
	USpringArmComponent* SpringArm;
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	UCameraComponent* Camera;

	//收集音效
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	USoundBase* ItemPickupSound;

	//上下文映射
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UInputMappingContext* InputMappingContext;

	//HUD  指定UI蓝图（在编辑器中赋值）
	UPROPERTY(EditAnywhere)
	TSubclassOf<UPlayerHUD> PlayerHUDClass;
	// 保存UI实例
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	UPlayerHUD* PlayerHUDWidget;
	
	//游戏实例
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	UFightingInstance* MyGameInstance;

	//动作部分：
	//跳跃
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UInputAction* JumpAction;
	//移动
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UInputAction* MoveAction;
	//普通攻击
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UInputAction* AttackAction;
	//下劈
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UInputAction* DownAttackAction;
	//冲刺
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UInputAction* DashAction;


	//存储动画序列
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UPaperZDAnimSequence* AttackAnimSequence;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UPaperZDAnimSequence* DownAttackAnimSequence;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UPaperZDAnimSequence* DashAnimSequence;


	//攻击覆盖动画结束的委托
	FZDOnAnimationOverrideEndSignature OnAttackOverrideEndDelegate;
	FZDOnAnimationOverrideEndSignature OnDownAttackOverrideEndDelegate;
	FZDOnAnimationOverrideEndSignature OnDashOverrideEndDelegate;


	//攻击盒子
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	UBoxComponent* AttackBox;
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	UBoxComponent* DownAttackBox;

	//攻击参数(伤害+眩晕）
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int AttackDamage = 20;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float AttackStunDuration = 0.4f;

	//下劈时获得的起跳速度
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DownAttackBounceVelocity = 600.0f;
	
	//血量（当前+最大）
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	int HitPoint = 100;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int MaxHitPoint = 100;

	// 冲刺速度
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DashSpeed = 800.0f;
	//冲刺CD
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DashCD = 2.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	bool IsAlive = true;
	//是否可动 关卡更换时保护用的
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	bool IsActive = true;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	bool CanMove = true;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	bool CanAttack = true;

	//是否眩晕+眩晕计时器
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	bool IsStunned = false;
	FTimerHandle StunTimer;

	//可否冲刺+冲刺计时器
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	bool CanDash = false;
	FTimerHandle DashTimer;

	//冲刺状态
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	bool IsDash = false;
	//获取状态
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	bool GetDash = false;


	// 保存原始物理参数
	UPROPERTY()
	float OriginalFriction; // 原始地面摩擦力


	APlayerCharacter();
	virtual void BeginPlay() override;
	void InitAfterAllReady();
	virtual void Tick(float Deltatime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	void Move(const FInputActionValue& Value);
	void JumpStarted(const FInputActionValue& Value);
	void JumpEnd(const FInputActionValue& Value);
	void UpdateDirection(float MoveDirection);
	
	void Attack(const FInputActionValue& Value);
	void OnAttackOverrideAnimEnd(bool Completed);
	
	void DownAttack(const FInputActionValue& Value);
	void OnDownAttackOverrideAnimEnd(bool Completed);

	void Dash(const FInputActionValue& Value);
	void OnDashOverrideAnimEnd(bool Completed);

	UFUNCTION()
	void AttackBoxOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool FromSweep, const FHitResult& SweepResult);
	UFUNCTION(BlueprintCallable)
	void EnableAttackCollisionBox(bool Enabled);
	UFUNCTION()
	void DownAttackBoxOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool FromSweep, const FHitResult& SweepResult);
	UFUNCTION(BlueprintCallable)
	void EnableDownAttackCollisionBox(bool Enabled);

	void UpdateHP(int NewHP);
	void TakeDamage(int DamageAmount, float StunDuration);
	void Stun(float DurationInSeconds);
	void OnStunTimeout();
	void OnDashCDTimeout();
	void UnLockDash();

	void CollectItem(CollectableType ItemType);
	void Deactivate();




		// ==============================
		// 喵斯快跑模式
		// ==============================
		UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
		bool IsMuseRunMode = false;

		UPROPERTY(EditAnywhere, BlueprintReadWrite)
		float MuseRunSpeed = 600.0f;

		UPROPERTY(EditAnywhere, BlueprintReadWrite)
		float MuseFixedZHeight = 280.0f;

		UPROPERTY(EditAnywhere, BlueprintReadOnly)
		UInputAction* MuseUpperAttackAction;

		void StartMuseRunMode();
		void StopMuseRunMode();
		void MuseUpperAttack(const FInputActionValue& Value);

		UFUNCTION(BlueprintCallable)
		bool IsAttackBox(UPrimitiveComponent* OtherComp);
};
