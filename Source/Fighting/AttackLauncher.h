#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "UTProjectile.h"
#include "AttackLauncher.generated.h"

class UPaperFlipbook;
class UPaperFlipbookComponent;
class USceneComponent;

UCLASS()
class FIGHTING_API AAttackLauncher : public APawn
{
    GENERATED_BODY()

public:
    AAttackLauncher();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
    USceneComponent* SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
    UPaperFlipbookComponent* LauncherFlipbook;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    UPaperFlipbook* IdleAnim;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    UPaperFlipbook* AttackAnim;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    UPaperFlipbook* BeAttackAnim;

    UPROPERTY(EditAnywhere)
    TSubclassOf<AActor> WarningMarkerActor;

    UPROPERTY()
    AActor* CurrentWarningMarker;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TSubclassOf<AUTProjectile> BulletBP;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TSubclassOf<AUTProjectile> RotateBP;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TSubclassOf<AUTProjectile> SpikeBP;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TSubclassOf<AUTProjectile> FeedbackBulletBP;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int MaxHealth = 100;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    int CurrentHealth;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    bool bIsDead = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
    bool bIsBeAttack = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    bool bIsAttacking = false;

    FTimerHandle FanAttackTimer;

    UFUNCTION()
    void FireFanAttack();

public:
    UFUNCTION(BlueprintCallable)
    AUTProjectile* SpawnBullet(
        FVector SpawnLocation,
        FVector Direction,
        float Speed,
        float LifeTime,
        int Damage = 1,
        bool bDestroyOnHit = true
    );

    UFUNCTION(BlueprintCallable)
    AUTProjectile* SpawnRotate(
        FVector SpawnLocation,
        float RotateSpeed,
        float LifeTime,
        int Damage = 1,
        bool bDestroyOnHit = false
    );

    UFUNCTION(BlueprintCallable)
    AUTProjectile* SpawnSpike(
        FVector SpawnLocation,
        FVector Direction,
        float ExtendDistance,
        float MoveSpeed,
        float LifeTime,
        int Damage = 1,
        bool bDestroyOnHit = false
    );

    UFUNCTION(BlueprintCallable)
    AUTProjectile* SpawnFeedback(
        FVector SpawnLocation,
        FVector Direction = FVector(0, 0, 0),
        float Speed = 0.0f,
        float LifeTime = 5.0f,
        int32 DamageToBoss = 10,
        bool bDestroyOnHit = true
    );

    UFUNCTION(BlueprintCallable)
    void TakeDamage(float Damage);

    UFUNCTION(BlueprintCallable)
    void Attack_FanShape(float BulletSpeed = 300.0f, int32 BulletCount = 5, float SpreadAngle = 30.0f);

    UFUNCTION(BlueprintCallable)
    void Attack_Grid(
        float ArenaWidth = 880.0f,
        float ArenaHeight = 440.0f,
        float GridSpacing = 100.0f,
        float BulletSpeed = 100.0f,
        float LifeTime = 10.0f
    );

    UFUNCTION(BlueprintCallable)
    void Attack_CircleSurround(
        float Radius = 250.0f,
        float StayTime = 0.8f,
        int32 BulletCount = 32,
        float GapAngle = 40.0f,
        float BulletSpeed = 500.0f
    );

    UFUNCTION(BlueprintCallable)
    void Attack_SpikeArcWave(
        float StartX = 1000.0f,
        float MidSpikeBaseZ = 100.0f,
        float OffsetZ = 100.0f,
        float MoveDir = -1.0f,
        int32 SpikeCount = 7,
        float Spacing = 120.0f,
        float MoveSpeed = 450.0f,
        float LifeTime = 5.0f
    );

    UFUNCTION(BlueprintCallable)
    void Attack_SpikeBigSingle(
        float WarningTime,
        float GroundZ,
        float ExtendDistance,
        float SpikeSpeed,
        float LifeTime
    );

    UFUNCTION(BlueprintCallable)
    void Attack_SpawnFeedback(
        float ArenaWidth,
        float ArenaHeight,
        float LifeTime = 8.0f,
        int32 DamageToBoss = 10,
        bool bDestroyOnHit = true
    );

    UFUNCTION(BlueprintCallable)
    void Attack_RotateOrbit(
        FVector OrbitCenter,
        float Duration = 3.0f,
        float AngularSpeedDeg = 360.0f,
        int Damage = 1,
        bool bDestroyOnHit = true
    );

    UFUNCTION(BlueprintCallable)
    void TogglePlayerSoulMode();

private:
    FTimerHandle FlashTimer;
    FTimerHandle SpawnTimer;
    int32 CurrentColorFlag;

    FVector SavedSpikePos;
    float SavedExtendDistance;
    float SavedSpikeSpeed;
    float SavedLifeTime;

    FTimerHandle AttackAnimTimer;
    FTimerHandle HitAnimTimer;

    void WarningFlash();
    void SpawnSpikeAfterWarning();
    void UpdateAnim();
    void PlayAttackAnim(float Duration = 0.2f);
    void EndAttackAnim();
    void EndHitAnim();

    FVector GetPlayerDirection() const;
    class AUTPlayerCharacter* Player;
};
