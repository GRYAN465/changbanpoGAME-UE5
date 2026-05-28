#include "AttackLauncher.h"

#include "Kismet/GameplayStatics.h"
#include "UTPlayerCharacter.h"
#include "Components/SceneComponent.h"
#include "PaperFlipbookComponent.h"
#include "PaperSprite.h"
#include "PaperSpriteComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Math/UnrealMathUtility.h"

AAttackLauncher::AAttackLauncher()
{
    PrimaryActorTick.bCanEverTick = true;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    RootComponent = SceneRoot;

    LauncherFlipbook = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("LauncherFlipbook"));
    LauncherFlipbook->SetupAttachment(RootComponent);
}

void AAttackLauncher::BeginPlay()
{
    Super::BeginPlay();

    Player = Cast<AUTPlayerCharacter>(UGameplayStatics::GetPlayerPawn(GetWorld(), 0));

    CurrentHealth = MaxHealth;
    bIsDead = false;
    bIsAttacking = false;
    bIsBeAttack = false;
    UpdateAnim();
}

void AAttackLauncher::FireFanAttack()
{
    Attack_FanShape();
    Attack_Grid();
}

void AAttackLauncher::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

void AAttackLauncher::TakeDamage(float Damage)
{
    if (bIsDead) return;

    CurrentHealth = FMath::Clamp(CurrentHealth - Damage, 0.0f, MaxHealth);
    bIsBeAttack = true;
    bIsAttacking = false;
    UpdateAnim();

    GetWorldTimerManager().ClearTimer(HitAnimTimer);
    GetWorldTimerManager().SetTimer(HitAnimTimer, this, &AAttackLauncher::EndHitAnim, 0.18f, false);

    if (CurrentHealth <= 0)
    {
        bIsDead = true;
        Destroy();
    }
}

void AAttackLauncher::Attack_FanShape(float BulletSpeed, int32 BulletCount, float SpreadAngle)
{
    if (!Player || bIsDead || !BulletBP) return;
    PlayAttackAnim();

    FVector FirePos = GetActorLocation();
    FirePos.Y = 0.0f;

    FVector CenterDir = GetPlayerDirection();

    float StepAngle = SpreadAngle / (BulletCount - 1);
    float StartAngle = -SpreadAngle / 2.0f;

    for (int32 i = 0; i < BulletCount; i++)
    {
        float CurrentAngle = StartAngle + StepAngle * i;
        FVector FinalDir = CenterDir.RotateAngleAxis(CurrentAngle, FVector(0, 1, 0));

        SpawnBullet(FirePos, FinalDir, BulletSpeed, 5.0f, 1, true);
    }
}

void AAttackLauncher::Attack_Grid(float ArenaWidth, float ArenaHeight, float GridSpacing, float BulletSpeed, float LifeTime)
{
    if (!BulletBP || bIsDead) return;
    PlayAttackAnim();

    float W = ArenaWidth;
    float H = ArenaHeight;
    float HalfW = W / 2.0f;

    for (float X = -HalfW; X <= HalfW; X += GridSpacing)
    {
        FVector SpawnPos = GetActorLocation() + FVector(X, 0, 0);
        FVector Dir = FVector(0, 0, -1);
        SpawnBullet(SpawnPos, Dir, BulletSpeed, LifeTime, 1, true);
    }

    for (float Z = 0; Z >= -H; Z -= GridSpacing)
    {
        FVector SpawnPos = GetActorLocation() + FVector(-HalfW, 0, Z);
        FVector Dir = FVector(1, 0, 0);
        SpawnBullet(SpawnPos, Dir, BulletSpeed, LifeTime, 1, true);
    }
}

void AAttackLauncher::Attack_CircleSurround(float Radius, float StayTime, int32 BulletCount, float GapAngle, float BulletSpeed)
{
    if (!Player || !BulletBP || bIsDead || BulletCount <= 0 || BulletSpeed <= 0)
        return;
    PlayAttackAnim(0.3f);

    FVector Center = Player->GetActorLocation();
    Center.Y = 0.0f;

    float FlyTime = Radius / BulletSpeed;
    float LifeTime = StayTime + FlyTime + 0.1f;

    float AngleStep = 360.0f / BulletCount;
    float GapStartAngle = FMath::RandRange(0.0f, 360.0f);

    for (int32 i = 0; i < BulletCount; i++)
    {
        float CurrentAngle = i * AngleStep;

        bool InGap = (CurrentAngle >= GapStartAngle && CurrentAngle <= GapStartAngle + GapAngle);
        if (InGap)
            continue;

        FVector Dir = FVector(1, 0, 0).RotateAngleAxis(CurrentAngle, FVector(0, 1, 0));
        FVector SpawnPos = Center + Dir * Radius;

        AUTProjectile* P = SpawnBullet(SpawnPos, FVector::ZeroVector, 0.0f, LifeTime, 1, false);
        if (!P) continue;

        FTimerHandle TimerHandle;
        FVector ShootDir = (Center - SpawnPos).GetSafeNormal();

        GetWorld()->GetTimerManager().SetTimer(
            TimerHandle,
            [P, ShootDir, BulletSpeed]()
            {
                if (IsValid(P))
                {
                    P->MoveDirection = ShootDir;
                    P->MoveSpeed = BulletSpeed;
                }
            },
            StayTime,
            false
        );
    }
}

void AAttackLauncher::Attack_SpikeArcWave(float StartX, float MidSpikeBaseZ, float OffsetZ, float MoveDir, int32 SpikeCount, float Spacing, float MoveSpeed, float LifeTime)
{
    if (!SpikeBP || bIsDead || SpikeCount <= 0)
        return;
    PlayAttackAnim();

    int32 MidIndex = SpikeCount / 2;

    for (int32 i = 0; i < SpikeCount; i++)
    {
        int32 DistFromMid = FMath::Abs(i - MidIndex);
        float Z = MidSpikeBaseZ - OffsetZ * DistFromMid;
        float X = StartX + i * Spacing;

        FVector SpawnPos(X, 0.0f, Z);
        FVector MoveDirection = FVector(MoveDir, 0, 0);

        AUTProjectile* P = GetWorld()->SpawnActor<AUTProjectile>(SpikeBP, SpawnPos, FRotator::ZeroRotator);
        if (P)
        {
            P->AttackType = EAttackType::Bullet;
            P->MoveDirection = MoveDirection;
            P->MoveSpeed = MoveSpeed;
            P->LifeTime = LifeTime;
            P->Damage = 1;
            P->bDestroyOnHit = true;
        }
    }
}

void AAttackLauncher::Attack_SpawnFeedback(float ArenaWidth, float ArenaHeight, float LifeTime, int32 DamageToBoss, bool bDestroyOnHit)
{
    if (!GetWorld() || !FeedbackBulletBP || bIsDead) return;
    PlayAttackAnim();

    FVector LauncherLocation = GetActorLocation();

    float HalfWidth = ArenaWidth / 2.0f;
    float Dis = 5.0f;

    float RandomX = FMath::RandRange(-HalfWidth + Dis, HalfWidth - Dis);
    float RandomZ = FMath::RandRange(-ArenaHeight + Dis, -Dis);

    FVector SpawnPosition = LauncherLocation + FVector(RandomX, 0.0f, RandomZ);

    AUTProjectile* P = GetWorld()->SpawnActor<AUTProjectile>(FeedbackBulletBP, SpawnPosition, FRotator::ZeroRotator);

    if (P)
    {
        P->AttackType = EAttackType::FeedbackBullet;
        P->MoveDirection = FVector::ZeroVector;
        P->MoveSpeed = 0.0f;
        P->LifeTime = LifeTime;
        P->DamageToBoss = DamageToBoss;
        P->bDestroyOnHit = bDestroyOnHit;
        P->BossOwner = this;
    }
}

void AAttackLauncher::Attack_SpikeBigSingle(float WarningTime, float GroundZ, float ExtendDistance, float SpikeSpeed, float LifeTime)
{
    if (!SpikeBP || !Player || bIsDead)
        return;
    PlayAttackAnim(0.3f);

    UWorld* World = GetWorld();
    if (!World) return;

    AUTProjectile* DefaultSpike = SpikeBP->GetDefaultObject<AUTProjectile>();
    if (!DefaultSpike) return;

    UPaperSpriteComponent* SpikeSprite = DefaultSpike->GetRenderComponent();
    if (!SpikeSprite) return;

    FVector Scale = SpikeSprite->GetComponentScale();
    FVector2D SpriteSize = SpikeSprite->GetSprite()->GetSourceSize();

    float PlayerX = Player->GetActorLocation().X;
    FVector SpikeSpawnPos = FVector(PlayerX, 0.0f, GroundZ - SpriteSize.Y * Scale.Z * 0.5f);
    FVector WarningPos = SpikeSpawnPos + FVector(0, 0, SpriteSize.Y * Scale.Z);

    CurrentWarningMarker = World->SpawnActor<AActor>(WarningMarkerActor, WarningPos, FRotator::ZeroRotator);

    if (CurrentWarningMarker)
    {
        if (UPaperSpriteComponent* SpriteComp = CurrentWarningMarker->FindComponentByClass<UPaperSpriteComponent>())
        {
            SpriteComp->SetWorldScale3D(FVector(1, 1, 1));
        }
    }

    CurrentColorFlag = 0;

    World->GetTimerManager().SetTimer(FlashTimer, this, &AAttackLauncher::WarningFlash, 0.2f, true);
    World->GetTimerManager().SetTimer(SpawnTimer, this, &AAttackLauncher::SpawnSpikeAfterWarning, WarningTime, false);

    SavedSpikePos = SpikeSpawnPos;
    SavedExtendDistance = ExtendDistance;
    SavedSpikeSpeed = SpikeSpeed;
    SavedLifeTime = LifeTime;
}

void AAttackLauncher::WarningFlash()
{
    if (!CurrentWarningMarker) return;

    UPaperSpriteComponent* SpriteComp = CurrentWarningMarker->FindComponentByClass<UPaperSpriteComponent>();
    if (!SpriteComp) return;

    if (CurrentColorFlag == 0)
    {
        SpriteComp->SetSpriteColor(FLinearColor::Red);
        CurrentColorFlag = 1;
    }
    else
    {
        SpriteComp->SetSpriteColor(FLinearColor::Yellow);
        CurrentColorFlag = 0;
    }
}

void AAttackLauncher::SpawnSpikeAfterWarning()
{
    GetWorld()->GetTimerManager().ClearTimer(FlashTimer);

    if (CurrentWarningMarker)
    {
        CurrentWarningMarker->Destroy();
        CurrentWarningMarker = nullptr;
    }

    AUTProjectile* Spike = GetWorld()->SpawnActor<AUTProjectile>(SpikeBP, SavedSpikePos, FRotator::ZeroRotator);

    if (Spike)
    {
        Spike->AttackType = EAttackType::Spike;
        Spike->MoveDirection = FVector(0, 0, 1);
        Spike->MoveSpeed = SavedSpikeSpeed;
        Spike->LifeTime = SavedLifeTime;
        Spike->ExtendDistance = SavedExtendDistance;
        Spike->Damage = 1;
        Spike->bDestroyOnHit = false;
    }
}

FVector AAttackLauncher::GetPlayerDirection() const
{
    if (!Player) return FVector(1, 0, 0);

    FVector BossLoc = GetActorLocation();
    FVector PlayerLoc = Player->GetActorLocation();

    BossLoc.Y = 0.0f;
    PlayerLoc.Y = 0.0f;

    FVector Dir = PlayerLoc - BossLoc;
    return Dir.GetSafeNormal();
}

AUTProjectile* AAttackLauncher::SpawnBullet(FVector SpawnLocation, FVector Direction, float Speed, float LifeTime, int Damage, bool bDestroyOnHit)
{
    if (!GetWorld() || !BulletBP) return nullptr;

    AUTProjectile* P = GetWorld()->SpawnActor<AUTProjectile>(BulletBP, SpawnLocation, FRotator::ZeroRotator);
    if (!P) return nullptr;

    P->AttackType = EAttackType::Bullet;
    P->MoveDirection = Direction.GetSafeNormal();
    P->MoveSpeed = Speed;
    P->LifeTime = LifeTime;
    P->Damage = Damage;
    P->bDestroyOnHit = bDestroyOnHit;

    return P;
}

AUTProjectile* AAttackLauncher::SpawnRotate(FVector SpawnLocation, float RotateSpeed, float LifeTime, int Damage, bool bDestroyOnHit)
{
    if (!GetWorld() || !RotateBP) return nullptr;

    AUTProjectile* P = GetWorld()->SpawnActor<AUTProjectile>(RotateBP, SpawnLocation, FRotator::ZeroRotator);
    if (!P) return nullptr;

    P->AttackType = EAttackType::Rotate;
    P->RotateSpeed = RotateSpeed;
    P->LifeTime = LifeTime;
    P->Damage = Damage;
    P->bDestroyOnHit = bDestroyOnHit;

    return P;
}

AUTProjectile* AAttackLauncher::SpawnSpike(FVector SpawnLocation, FVector Direction, float ExtendDistance, float MoveSpeed, float LifeTime, int Damage, bool bDestroyOnHit)
{
    if (!GetWorld() || !SpikeBP) return nullptr;

    AUTProjectile* P = GetWorld()->SpawnActor<AUTProjectile>(SpikeBP, SpawnLocation, FRotator::ZeroRotator);
    if (!P) return nullptr;

    P->AttackType = EAttackType::Spike;
    P->MoveDirection = Direction.GetSafeNormal();
    P->ExtendDistance = ExtendDistance;
    P->MoveSpeed = MoveSpeed;
    P->LifeTime = LifeTime;
    P->Damage = Damage;
    P->bDestroyOnHit = bDestroyOnHit;

    return P;
}

AUTProjectile* AAttackLauncher::SpawnFeedback(FVector SpawnLocation, FVector Direction, float Speed, float LifeTime, int32 DamageToBoss, bool bDestroyOnHit)
{
    if (!GetWorld() || !FeedbackBulletBP) return nullptr;

    AUTProjectile* P = GetWorld()->SpawnActor<AUTProjectile>(FeedbackBulletBP, SpawnLocation, FRotator::ZeroRotator);

    if (!P) return nullptr;

    P->AttackType = EAttackType::FeedbackBullet;
    P->MoveDirection = Direction;
    P->MoveSpeed = Speed;
    P->LifeTime = LifeTime;
    P->bDestroyOnHit = bDestroyOnHit;
    P->BossOwner = this;
    P->DamageToBoss = DamageToBoss;

    return P;
}

void AAttackLauncher::Attack_RotateOrbit(FVector OrbitCenter, float Duration, float AngularSpeedDeg, int Damage, bool bDestroyOnHit)
{
    if (!RotateBP || bIsDead)
    {
        return;
    }
    PlayAttackAnim();

    AUTProjectile* P = SpawnRotate(OrbitCenter, AngularSpeedDeg, Duration, Damage, bDestroyOnHit);
    if (P)
    {
        P->SetActorLocation(OrbitCenter);
        P->MoveDirection = FVector::ZeroVector;
        P->MoveSpeed = 0.0f;
    }
}

void AAttackLauncher::TogglePlayerSoulMode()
{
    if (!Player || bIsDead)
    {
        return;
    }

    Player->SwitchSoulState();
}

void AAttackLauncher::UpdateAnim()
{
    if (!LauncherFlipbook)
    {
        return;
    }

    if (bIsBeAttack)
    {
        if (BeAttackAnim)
        {
            LauncherFlipbook->SetFlipbook(BeAttackAnim);
        }
        return;
    }

    if (bIsAttacking)
    {
        if (AttackAnim)
        {
            LauncherFlipbook->SetFlipbook(AttackAnim);
        }
        return;
    }

    if (IdleAnim)
    {
        LauncherFlipbook->SetFlipbook(IdleAnim);
    }
}

void AAttackLauncher::PlayAttackAnim(float Duration)
{
    if (bIsDead || bIsBeAttack)
    {
        return;
    }

    bIsAttacking = true;
    UpdateAnim();

    GetWorldTimerManager().ClearTimer(AttackAnimTimer);
    GetWorldTimerManager().SetTimer(AttackAnimTimer, this, &AAttackLauncher::EndAttackAnim, Duration, false);
}

void AAttackLauncher::EndAttackAnim()
{
    bIsAttacking = false;
    UpdateAnim();
}

void AAttackLauncher::EndHitAnim()
{
    UpdateAnim();
}
