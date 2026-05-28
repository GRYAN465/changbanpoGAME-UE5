#pragma once

#include "CoreMinimal.h"
#include "PaperZDCharacter.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Components/InputComponent.h"
#include "InputActionValue.h"
#include "GameFramework/Controller.h"

#include "Kismet/GameplayStatics.h"

#include "PlayerHUD.h"
#include "FightingInstance.h"
#include "GameFramework/CharacterMovementComponent.h"

#include "UTPlayerCharacter.generated.h"

UENUM(BlueprintType)
enum class ESoulMode : uint8
{
	RedSoul,
	BlueSoul
};

UENUM(BlueprintType)
enum class EGravityDirection : uint8
{
	Down,
	Up
};

UCLASS()
class FIGHTING_API AUTPlayerCharacter : public APaperZDCharacter
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere)
	TSubclassOf<UPlayerHUD> PlayerHUDClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	UPlayerHUD* PlayerHUDWidget;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	UFightingInstance* MyGameInstance;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UInputMappingContext* InputMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UInputAction* MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UInputAction* JumpAction;

	UPROPERTY(BlueprintReadOnly)
	FVector2D MoveInput;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ESoulMode CurrentMode = ESoulMode::RedSoul;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EGravityDirection GravityDir = EGravityDirection::Down;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	bool bIsInvulnerable = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float InvulnerableTime = 1.0f;

	FTimerHandle InvulnerableTimer;
	FTimerHandle DeathTimer;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	bool IsAlive = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	int HitPoint = 100;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	int MaxHitPoint = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MoveSpeed = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float GravitySpeed = 400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxJumpHoldTime = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxJumpHeight = 200.0f;

	UPROPERTY()
	float JumpStartZ = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float JumpBaseSpeed = 400.0f;

	UPROPERTY(BlueprintReadOnly)
	bool bIsJumping = false;

	UPROPERTY(BlueprintReadOnly)
	bool bIsOnGround = true;

	UPROPERTY(BlueprintReadOnly)
	float JumpHoldTime = 0.0f;

	float BlueJumpHoldTimeElapsed = 0.0f;
	bool bIsHoldingJump = false;

	AUTPlayerCharacter();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	void Move(const FInputActionValue& Value);
	void JumpStarted(const FInputActionValue& Value);
	void JumpEnd(const FInputActionValue& Value);

	UFUNCTION(BlueprintCallable)
	void SetSoulState(ESoulMode Mod, EGravityDirection Direction);

	UFUNCTION(BlueprintCallable)
	void SwitchToRedSoul();

	UFUNCTION(BlueprintCallable)
	void SwitchToBlueSoul(EGravityDirection Direction = EGravityDirection::Down);

	UFUNCTION(BlueprintCallable)
	void SwitchSoulState();

	void UpdateHP(int NewHP);
	void HandleRedSoulMovement(float DeltaTime);
	void HandleBlueSoulMovement(float DeltaTime);
	bool CheckIsOnGround();

	UFUNCTION(BlueprintCallable)
	void TakeDamage(int DamageAmount);

	void EndInvulnerability();
	void Die();
};
