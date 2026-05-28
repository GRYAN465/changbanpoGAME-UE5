#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "MuseEnemy.h"
#include "MuseBoss.generated.h"

class UPaperFlipbook;
class UPaperFlipbookComponent;
class UCapsuleComponent;

UCLASS()
class FIGHTING_API AMuseBoss : public APawn
{
    GENERATED_BODY()

public:
    AMuseBoss();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
    class UPaperFlipbookComponent* BossFlipbook;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
    class UCapsuleComponent* CollisionBody;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    UPaperFlipbook* IdleAnim;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    UPaperFlipbook* SpawnAnim;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    UPaperFlipbook* ChargeAnim;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    UPaperFlipbook* HitAnim;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    UPaperFlipbook* DeathAnim;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TSubclassOf<AMuseEnemy> MuseEnemyTop;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TSubclassOf<AMuseEnemy> MuseEnemyBottom;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int MaxHealth = 300;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    int CurrentHealth;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    bool bIsDead = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    bool bIsHit = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    bool bIsSpawning = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    bool bIsInHitStagger = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float TopSpawnZ = 50.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float BottomSpawnZ = -50.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float ChargeSpeed = 1200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int ChargeDamage = 40;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    bool bIsCharging = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float FollowOffsetX = 800.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float FollowLerpSpeed = 2.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float FollowMinZ = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float FollowMaxZ = 300.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bUseFixedFollowZ = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float FixedFollowZ = 200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float HitStaggerDuration = 1.5f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float StopInFrontDistance = 120.0f;

public:
    UFUNCTION(BlueprintCallable)
    void TakeDamage(int Damage);

    UFUNCTION(BlueprintCallable)
    void SpawnTopEnemy(float ForwardDistance);

    UFUNCTION(BlueprintCallable)
    void SpawnBottomEnemy(float ForwardDistance);

    UFUNCTION(BlueprintCallable)
    void StartCharge();

    UFUNCTION(BlueprintCallable)
    void Death();

private:
    FTimerHandle HitResetTimerHandle;
    FTimerHandle SpawnAnimTimerHandle;
    FTimerHandle HitStaggerTimerHandle;

    class APlayerCharacter* Player;
    float ChargeDirectionX = -1.0f;
    float HitStaggerRelativeOffsetX = 0.0f;
    float HitStaggerFixedZ = 0.0f;

    void ResetHitState();
    void UpdateAnim();
    void FollowPlayer(float DeltaTime);
    void ChargeMovement(float DeltaTime);
    void EndSpawnState();
    void EndHitStagger();
    void EnterSpawnState();

    UFUNCTION()
    void OnBossOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
        int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
