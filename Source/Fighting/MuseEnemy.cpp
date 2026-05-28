#include "MuseEnemy.h"
#include "PaperFlipbook.h"
#include"PlayerCharacter.h"
#include "PaperSpriteComponent.h"
#include"Components/BoxComponent.h"

AMuseEnemy::AMuseEnemy()
{
    PrimaryActorTick.bCanEverTick = true;

    FlipbookComponent = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("FlipbookComponent"));
    FlipbookComponent->SetupAttachment(GetRootComponent());
}

void AMuseEnemy::BeginPlay()
{
    Super::BeginPlay();
    LifeTimer = 0.0f;

    if (IdleAnim && FlipbookComponent)
    {
        FlipbookComponent->SetFlipbook(IdleAnim);
        FlipbookComponent->SetLooping(true);
        FlipbookComponent->Play();
    }
    GetRenderComponent()->OnComponentBeginOverlap.AddDynamic(this, &AMuseEnemy::OnOverlapBegin);
}

void AMuseEnemy::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (bIsDead) return;

    LifeTimer += DeltaTime;
    if (LifeTimer >= LifeTime)
    {
        Destroy();
        return;
    }

    FVector NewLoc = GetActorLocation() + MoveDirection * MoveSpeed * DeltaTime;
    SetActorLocation(NewLoc);
}

void AMuseEnemy::Die()
{
    if (bIsDead || !FlipbookComponent)
        return;

    bIsDead = true;

    if (DeathAnim)
    {
        FlipbookComponent->SetFlipbook(DeathAnim);
        FlipbookComponent->SetLooping(false);
        FlipbookComponent->Play();

        FTimerHandle TimerHandle;
        GetWorld()->GetTimerManager().SetTimer(
            TimerHandle,
            this,
            &AMuseEnemy::OnDeathAnimationFinished,
            DeathAnim->GetTotalDuration(),
            false
        );
    }
    else
    {
        Destroy();
    }
}

void AMuseEnemy::OnDeathAnimationFinished()
{
    Destroy();
}


void AMuseEnemy::OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor);
    if (Player && Player->IsAlive)
    {
        // 如果是【攻击盒子】碰到 → 只杀死怪物，不扣玩家血
        if (OtherComp == Player->AttackBox)
        {
            Die();
        }
        // 如果是【玩家身体】碰到 → 扣血
        else
        {
            Player->TakeDamage(50, 0.0f);
            Die();
        }
    }
}