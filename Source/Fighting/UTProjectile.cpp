#include "UTProjectile.h"
#include "UTPlayerCharacter.h"
#include "AttackLauncher.h"
#include "PaperSpriteComponent.h"

AUTProjectile::AUTProjectile()
{
    PrimaryActorTick.bCanEverTick = true;
}

void AUTProjectile::BeginPlay()
{
    Super::BeginPlay();
    SpawnLoc = GetActorLocation();
    LifeTimer = 0;

    UPaperSpriteComponent* Sprite = GetRenderComponent();
    if (Sprite)
    {
        Sprite->SetGenerateOverlapEvents(true);
        Sprite->OnComponentBeginOverlap.AddDynamic(this, &AUTProjectile::OnOverlapBegin);
    }
}

void AUTProjectile::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    LifeTimer += DeltaTime;

    if (LifeTimer >= LifeTime)
    {
        Destroy();
        return;
    }

    switch (AttackType)
    {
    case EAttackType::Bullet:
    {
        FVector NewLoc = GetActorLocation() + MoveDirection * MoveSpeed * DeltaTime;
        SetActorLocation(NewLoc);
        break;
    }

    case EAttackType::Rotate:
    {
        // UE axis mapping: Pitch->Y axis, Yaw->Z axis, Roll->X axis.
        AddActorLocalRotation(FRotator(RotateSpeed * DeltaTime, 0.0f, 0.0f));
        break;
    }

    case EAttackType::Spike:
    {
        if (!bReachedExtend)
        {
            FVector NewLoc = GetActorLocation() + MoveDirection * MoveSpeed * DeltaTime;
            SetActorLocation(NewLoc);

            if (FVector::Distance(SpawnLoc, GetActorLocation()) >= ExtendDistance)
                bReachedExtend = true;
        }
        break;
    }

    default:
        break;
    }
}

void AUTProjectile::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    AUTPlayerCharacter* Player = Cast<AUTPlayerCharacter>(OtherActor);
    if (!Player) return;

    if (AttackType == EAttackType::FeedbackBullet)
    {
        if (BossOwner)
        {
            AAttackLauncher* Boss = Cast<AAttackLauncher>(BossOwner);
            if (Boss)
            {
                Boss->TakeDamage(DamageToBoss);
            }
        }

        if (bDestroyOnHit)
            Destroy();

        return;
    }

    Player->TakeDamage(Damage);

    if (bDestroyOnHit)
        Destroy();
}
