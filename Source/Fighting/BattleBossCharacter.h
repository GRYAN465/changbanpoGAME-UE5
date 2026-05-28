#pragma once

#include "CoreMinimal.h"
#include "PaperZDCharacter.h"
#include "BattleBossCharacter.generated.h"

class APlayerCharacter;
class UBoxComponent;
class AUTProjectile;

UENUM(BlueprintType)
enum class EBossAnimState : uint8
{
    Idle,
    Walk,
    Attack,
    Slash,
    DashCharge,
    JumpSmashUp,
    JumpSmashDown,
    Hit,
    Death
};

UENUM(BlueprintType)
enum class EBossMoveMode : uint8
{
    ChasePlayer,
    FleeFromPlayer
};

UCLASS()
class FIGHTING_API ABattleBossCharacter : public APaperZDCharacter
{
    GENERATED_BODY()

public:
    ABattleBossCharacter();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    // Animation state (exposed to AnimBP)
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Boss|Animation")
    EBossAnimState AnimState = EBossAnimState::Idle;

    // Basic stats
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Stats")
    int32 MaxHealth = 500;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Boss|Stats")
    int32 CurrentHealth = 500;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Boss|Stats")
    bool bIsAlive = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Move")
    float MoveSpeed = 260.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Move")
    float MoveStopDistance = 220.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Move")
    EBossMoveMode MoveMode = EBossMoveMode::ChasePlayer;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Move")
    bool bUseMoveWallCheck = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Move")
    float MoveWallCheckDistance = 80.0f;

    // Hitbox used during dash
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Boss|Combat")
    UBoxComponent* ChargeHitBox;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Boss|Combat")
    UBoxComponent* NormalAttackBox;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Boss|Combat")
    UBoxComponent* SlashAttackBox;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Combat")
    int32 NormalAttackDamage = 18;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Combat")
    float NormalAttackStunDuration = 0.2f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Combat")
    float NormalAttackActiveTime = 0.2f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Combat")
    int32 SlashDamage = 15;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Combat")
    float SlashStunDuration = 0.15f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Combat")
    float SlashActiveTime = 0.2f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Combat")
    TSubclassOf<AUTProjectile> SlashWaveClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Combat")
    float SlashWaveSpawnDistance = 120.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Combat")
    float SlashWaveSpeed = 700.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|Combat")
    float SlashWaveLifeTime = 2.0f;

    // Jump smash settings
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|JumpSmash")
    float JumpSmashUpSpeed = 1050.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|JumpSmash")
    float JumpSmashDownSpeed = 1500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|JumpSmash")
    float JumpSmashDamageRadius = 180.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|JumpSmash")
    int32 JumpSmashDamage = 30;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|JumpSmash")
    float JumpSmashStunDuration = 0.4f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|JumpSmash")
    float JumpSmashCooldown = 3.0f;

    // Dash charge settings
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|DashCharge")
    float DashChargeSpeed = 1200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|DashCharge")
    float DashChargeDuration = 0.55f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|DashCharge")
    int32 DashChargeDamage = 25;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|DashCharge")
    float DashChargeStunDuration = 0.25f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss|DashCharge")
    float DashChargeCooldown = 2.5f;

public:
    // BT callable: movement helpers
    UFUNCTION(BlueprintCallable, Category = "Boss|AI")
    void MoveToPlayer();

    UFUNCTION(BlueprintCallable, Category = "Boss|AI")
    void MoveAwayFromPlayer();

    UFUNCTION(BlueprintCallable, Category = "Boss|AI")
    void SetMoveMode(EBossMoveMode NewMode);

    UFUNCTION(BlueprintCallable, Category = "Boss|AI")
    void FacePlayer();

    UFUNCTION(BlueprintCallable, Category = "Boss|AI")
    void StopBossMovement();

    // BT callable: attacks
    UFUNCTION(BlueprintCallable, Category = "Boss|AI")
    void StartJumpSmash();

    UFUNCTION(BlueprintCallable, Category = "Boss|AI")
    void StartDashCharge();

    UFUNCTION(BlueprintCallable, Category = "Boss|AI")
    void StopDashCharge();

    UFUNCTION(BlueprintCallable, Category = "Boss|AI")
    void TakeBossDamage(int32 DamageAmount);

    UFUNCTION(BlueprintCallable, Category = "Boss|AI")
    void StartNormalAttack();

    UFUNCTION(BlueprintCallable, Category = "Boss|AI")
    void StartSlashAttack();

    // BT callable: state checks
    UFUNCTION(BlueprintPure, Category = "Boss|AI")
    bool IsBusy() const;

    UFUNCTION(BlueprintPure, Category = "Boss|AI")
    bool CanUseJumpSmash() const;

    UFUNCTION(BlueprintPure, Category = "Boss|AI")
    bool CanUseDashCharge() const;

private:
    UPROPERTY()
    APlayerCharacter* CachedPlayer = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "Boss|State")
    bool bIsJumpSmashing = false;

    UPROPERTY(VisibleAnywhere, Category = "Boss|State")
    bool bJumpSmashGoingDown = false;

    UPROPERTY(VisibleAnywhere, Category = "Boss|State")
    bool bIsDashing = false;

    UPROPERTY(VisibleAnywhere, Category = "Boss|State")
    bool bCanJumpSmash = true;

    UPROPERTY(VisibleAnywhere, Category = "Boss|State")
    bool bCanDashCharge = true;

    bool bDashHitPlayer = false;
    float CachedDashDirection = 1.0f;

    bool bIsNormalAttacking = false;
    bool bIsSlashAttacking = false;
    bool bNormalAttackHitPlayer = false;
    bool bSlashAttackHitPlayer = false;

    FTimerHandle JumpSmashCooldownTimer;
    FTimerHandle DashChargeDurationTimer;
    FTimerHandle DashChargeCooldownTimer;
    FTimerHandle NormalAttackBoxTimer;
    FTimerHandle SlashAttackBoxTimer;
    FTimerHandle HitAnimTimerHandle;

private:
    APlayerCharacter* GetPlayerCharacter();
    void ClearHitAnimState();
    void UpdateJumpSmash(float DeltaTime);
    bool WouldHitWall(float MoveDirX) const;
    void OnJumpSmashLand();
    void EndJumpSmashCooldown();
    void EndDashChargeCooldown();
    void SetFacingByDirection(float DirectionX);
    void EndNormalAttack();
    void EndSlashAttack();
    void EnableNormalAttackBox(bool bEnabled);
    void EnableSlashAttackBox(bool bEnabled);
    void SpawnSlashWave(float MoveDirX);

    UFUNCTION()
    void OnChargeHitBoxOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComp,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult
    );

    UFUNCTION()
    void OnNormalAttackBoxOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComp,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult
    );

    UFUNCTION()
    void OnSlashAttackBoxOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComp,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult
    );
};
