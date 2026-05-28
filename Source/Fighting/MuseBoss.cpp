#include "MuseBoss.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "Components/CapsuleComponent.h"
#include "PlayerCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Components/BoxComponent.h"

AMuseBoss::AMuseBoss()
{
    PrimaryActorTick.bCanEverTick = true;

    CollisionBody = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CollisionBody"));
    RootComponent = CollisionBody;

    CollisionBody->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    CollisionBody->SetCollisionObjectType(ECC_Pawn);
    CollisionBody->SetCollisionResponseToAllChannels(ECR_Ignore);
    CollisionBody->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    CollisionBody->SetSimulatePhysics(false);
    CollisionBody->SetEnableGravity(false);

    BossFlipbook = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("BossFlipbook"));
    BossFlipbook->SetupAttachment(RootComponent);
}

void AMuseBoss::BeginPlay()
{
    Super::BeginPlay();
    Player = Cast<APlayerCharacter>(UGameplayStatics::GetPlayerPawn(GetWorld(), 0));
    CurrentHealth = MaxHealth;

    if (CollisionBody)
    {
        CollisionBody->OnComponentBeginOverlap.AddDynamic(this, &AMuseBoss::OnBossOverlap);
    }

    UpdateAnim();
}

void AMuseBoss::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (bIsDead) return;

    if (bIsCharging)
    {
        ChargeMovement(DeltaTime);
    }
    else if (bIsInHitStagger)
    {
        if (Player)
        {
            FVector KeepLoc = GetActorLocation();
            KeepLoc.X = Player->GetActorLocation().X + HitStaggerRelativeOffsetX;
            KeepLoc.Z = bUseFixedFollowZ ? FixedFollowZ : HitStaggerFixedZ;
            KeepLoc.Y = 0.0f;
            SetActorLocation(KeepLoc);
        }
    }
    else
    {
        FollowPlayer(DeltaTime);
    }

    UpdateAnim();
}

void AMuseBoss::UpdateAnim()
{
    if (!BossFlipbook)
    {
        return;
    }

    if (bIsDead)
    {
        if (DeathAnim) BossFlipbook->SetFlipbook(DeathAnim);
        return;
    }

    if (bIsInHitStagger || bIsHit)
    {
        if (HitAnim) BossFlipbook->SetFlipbook(HitAnim);
        return;
    }

    if (bIsCharging)
    {
        if (ChargeAnim) BossFlipbook->SetFlipbook(ChargeAnim);
        return;
    }

    if (bIsSpawning)
    {
        if (SpawnAnim) BossFlipbook->SetFlipbook(SpawnAnim);
        return;
    }

    if (IdleAnim) BossFlipbook->SetFlipbook(IdleAnim);
}

void AMuseBoss::FollowPlayer(float DeltaTime)
{
    if (!Player) return;

    FVector TargetLoc = Player->GetActorLocation() + FVector(FollowOffsetX, 0, 0);
    if (bUseFixedFollowZ)
    {
        TargetLoc.Z = FixedFollowZ;
    }
    else
    {
        TargetLoc.Z = FMath::Clamp(TargetLoc.Z, FollowMinZ, FollowMaxZ);
    }
    TargetLoc.Y = 0;

    FVector NewLoc = FMath::Lerp(GetActorLocation(), TargetLoc, DeltaTime * FollowLerpSpeed);
    SetActorLocation(NewLoc);
}

void AMuseBoss::EnterSpawnState()
{
    bIsSpawning = true;

    float AnimDuration = 0.25f;
    if (SpawnAnim)
    {
        AnimDuration = FMath::Max(0.05f, SpawnAnim->GetTotalDuration());
    }

    GetWorldTimerManager().ClearTimer(SpawnAnimTimerHandle);
    GetWorldTimerManager().SetTimer(SpawnAnimTimerHandle, this, &AMuseBoss::EndSpawnState, AnimDuration, false);
}

void AMuseBoss::EndSpawnState()
{
    bIsSpawning = false;
}

void AMuseBoss::SpawnTopEnemy(float ForwardDistance)
{
    if (!MuseEnemyTop || !Player || bIsDead) return;

    EnterSpawnState();

    FVector SpawnLoc = Player->GetActorLocation() + FVector(ForwardDistance, 0, TopSpawnZ);
    GetWorld()->SpawnActor<AMuseEnemy>(MuseEnemyTop, SpawnLoc, FRotator::ZeroRotator);
}

void AMuseBoss::SpawnBottomEnemy(float ForwardDistance)
{
    if (!MuseEnemyBottom || !Player || bIsDead) return;

    EnterSpawnState();

    FVector SpawnLoc = Player->GetActorLocation() + FVector(ForwardDistance, 0, BottomSpawnZ);
    GetWorld()->SpawnActor<AMuseEnemy>(MuseEnemyBottom, SpawnLoc, FRotator::ZeroRotator);
}

void AMuseBoss::StartCharge()
{
    if (!Player || bIsDead || bIsCharging || bIsInHitStagger)
    {
        return;
    }

    const float DeltaX = Player->GetActorLocation().X - GetActorLocation().X;
    ChargeDirectionX = (DeltaX >= 0.0f) ? 1.0f : -1.0f;
    bIsCharging = true;
}

void AMuseBoss::ChargeMovement(float DeltaTime)
{
    AddActorWorldOffset(FVector(ChargeDirectionX, 0, 0) * ChargeSpeed * DeltaTime);
}

void AMuseBoss::TakeDamage(int Damage)
{
    if (bIsDead) return;

    CurrentHealth = FMath::Clamp(CurrentHealth - Damage, 0, MaxHealth);

    // No internal hit cooldown: every hit applies.
    bIsHit = true;
    GetWorldTimerManager().ClearTimer(HitResetTimerHandle);
    GetWorldTimerManager().SetTimer(HitResetTimerHandle, this, &AMuseBoss::ResetHitState, 0.12f, false);

    // If player interrupts charge with attack box, boss stops in front and enters stagger window.
    if (bIsCharging && Player)
    {
        bIsCharging = false;
        bIsInHitStagger = true;

        FVector StopLoc = GetActorLocation();
        StopLoc.X = Player->GetActorLocation().X + (ChargeDirectionX > 0.0f ? -StopInFrontDistance : StopInFrontDistance);
        StopLoc.Y = 0.0f;
        SetActorLocation(StopLoc);

        // During stagger, keep boss relatively static against the constantly moving player.
        HitStaggerRelativeOffsetX = StopLoc.X - Player->GetActorLocation().X;
        HitStaggerFixedZ = StopLoc.Z;

        GetWorldTimerManager().ClearTimer(HitStaggerTimerHandle);
        GetWorldTimerManager().SetTimer(HitStaggerTimerHandle, this, &AMuseBoss::EndHitStagger, HitStaggerDuration, false);
    }

    if (CurrentHealth <= 0)
    {
        Death();
    }
}

void AMuseBoss::ResetHitState()
{
    bIsHit = false;
}

void AMuseBoss::EndHitStagger()
{
    bIsInHitStagger = false;
}

void AMuseBoss::OnBossOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    if (bIsDead || !OtherActor || !Player)
    {
        return;
    }

    APlayerCharacter* HitPlayer = Cast<APlayerCharacter>(OtherActor);
    if (!HitPlayer || !HitPlayer->IsAlive)
    {
        return;
    }

    // Player attack box hits boss: allow immediate damage and possible charge interrupt.
    if (OtherComp && OtherComp == HitPlayer->AttackBox)
    {
        TakeDamage(HitPlayer->AttackDamage);
        return;
    }

    // Charge body hit: pass through player, deal damage, then disappear.
    if (bIsCharging)
    {
        HitPlayer->TakeDamage(ChargeDamage, 0.25f);
        Death();
    }
}

void AMuseBoss::Death()
{
    bIsDead = true;
    bIsCharging = false;
    bIsInHitStagger = false;
    bIsSpawning = false;

    GetWorldTimerManager().ClearTimer(HitResetTimerHandle);
    GetWorldTimerManager().ClearTimer(SpawnAnimTimerHandle);
    GetWorldTimerManager().ClearTimer(HitStaggerTimerHandle);

    if (CollisionBody)
    {
        CollisionBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }

    SetActorHiddenInGame(true);
    SetActorEnableCollision(false);
    SetActorTickEnabled(false);
    Destroy();
}
