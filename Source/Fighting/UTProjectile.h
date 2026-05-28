#pragma once

#include "CoreMinimal.h"
#include "PaperSpriteActor.h"
#include "UTProjectile.generated.h"

UENUM(BlueprintType)
enum class EAttackType : uint8
{
    Bullet,
    Rotate,
    Spike,
    FeedbackBullet
};

UCLASS()
class FIGHTING_API AUTProjectile : public APaperSpriteActor
{
    GENERATED_BODY()

public:
    AUTProjectile();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    EAttackType AttackType = EAttackType::Bullet;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float MoveSpeed = 300.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FVector MoveDirection;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float LifeTime = 5.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int Damage = 5;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float RotateSpeed = 200.0f;

    // Orbit settings for Rotate type.
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FVector OrbitCenter = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float OrbitRadius = 120.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float OrbitAngleDeg = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float ExtendDistance = 500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bDestroyOnHit = true;

    UPROPERTY()
    AActor* BossOwner = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 DamageToBoss = 10;

private:
    UFUNCTION()
    void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

    FVector SpawnLoc;
    float LifeTimer;
    bool bReachedExtend = false;
};
