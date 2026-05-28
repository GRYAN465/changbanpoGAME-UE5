#include "BattleBossCharacter.h"

#include "PlayerCharacter.h"
#include "UTProjectile.h"
#include "Components/BoxComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

ABattleBossCharacter::ABattleBossCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    UCharacterMovementComponent* MoveComp = GetCharacterMovement();
    if (MoveComp)
    {
        MoveComp->bConstrainToPlane = true;
        MoveComp->SetPlaneConstraintNormal(FVector(0, 1, 0));
    }

    ChargeHitBox = CreateDefaultSubobject<UBoxComponent>(TEXT("ChargeHitBox"));
    ChargeHitBox->SetupAttachment(RootComponent);
    ChargeHitBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ChargeHitBox->SetCollisionResponseToAllChannels(ECR_Ignore);
    ChargeHitBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

    NormalAttackBox = CreateDefaultSubobject<UBoxComponent>(TEXT("NormalAttackBox"));
    NormalAttackBox->SetupAttachment(RootComponent);
    NormalAttackBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    NormalAttackBox->SetCollisionResponseToAllChannels(ECR_Ignore);
    NormalAttackBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

    SlashAttackBox = CreateDefaultSubobject<UBoxComponent>(TEXT("SlashAttackBox"));
    SlashAttackBox->SetupAttachment(RootComponent);
    SlashAttackBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SlashAttackBox->SetCollisionResponseToAllChannels(ECR_Ignore);
    SlashAttackBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

void ABattleBossCharacter::BeginPlay()
{
    Super::BeginPlay();

    CurrentHealth = MaxHealth;
    bIsAlive = true;

    if (ChargeHitBox)
    {
        ChargeHitBox->OnComponentBeginOverlap.AddDynamic(this, &ABattleBossCharacter::OnChargeHitBoxOverlap);
    }
    if (NormalAttackBox)
    {
        NormalAttackBox->OnComponentBeginOverlap.AddDynamic(this, &ABattleBossCharacter::OnNormalAttackBoxOverlap);
    }
    if (SlashAttackBox)
    {
        SlashAttackBox->OnComponentBeginOverlap.AddDynamic(this, &ABattleBossCharacter::OnSlashAttackBoxOverlap);
    }
}

void ABattleBossCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!bIsAlive)
    {
        return;
    }

    if (!IsBusy())
    {
        if (MoveMode == EBossMoveMode::ChasePlayer)
        {
            MoveToPlayer();
        }
        else
        {
            MoveAwayFromPlayer();
        }
    }

    if (bIsJumpSmashing)
    {
        UpdateJumpSmash(DeltaTime);
    }

    // Update movement-based animation state when not in a special action
    if (!bIsJumpSmashing && !bIsDashing && !bIsNormalAttacking && !bIsSlashAttacking && bIsAlive)
    {
        UCharacterMovementComponent* MoveComp = GetCharacterMovement();
        if (MoveComp)
        {
            AnimState = FMath::Abs(MoveComp->Velocity.X) > KINDA_SMALL_NUMBER
                ? EBossAnimState::Walk
                : EBossAnimState::Idle;
        }
    }
}

void ABattleBossCharacter::MoveToPlayer()
{
    if (!bIsAlive || IsBusy())
    {
        return;
    }

    APlayerCharacter* Player = GetPlayerCharacter();
    if (!Player || !Player->IsAlive)
    {
        return;
    }

    const float DeltaX = Player->GetActorLocation().X - GetActorLocation().X;
    const float AbsDeltaX = FMath::Abs(DeltaX);
    const float MoveDir = (DeltaX >= 0.0f) ? 1.0f : -1.0f;
    SetFacingByDirection(MoveDir);

    if (AbsDeltaX > MoveStopDistance)
    {
        if (bUseMoveWallCheck && WouldHitWall(MoveDir))
        {
            StopBossMovement();
            return;
        }

        AddMovementInput(FVector(1.0f, 0.0f, 0.0f), MoveDir);
    }
    else
    {
        StopBossMovement();
    }
}

void ABattleBossCharacter::MoveAwayFromPlayer()
{
    if (!bIsAlive || IsBusy())
    {
        return;
    }

    APlayerCharacter* Player = GetPlayerCharacter();
    if (!Player || !Player->IsAlive)
    {
        return;
    }

    const float DeltaX = GetActorLocation().X - Player->GetActorLocation().X;
    const float MoveDir = (DeltaX >= 0.0f) ? 1.0f : -1.0f;
    SetFacingByDirection(MoveDir);

    if (bUseMoveWallCheck && WouldHitWall(MoveDir))
    {
        StopBossMovement();
        return;
    }

    AddMovementInput(FVector(1.0f, 0.0f, 0.0f), MoveDir);
}

void ABattleBossCharacter::SetMoveMode(EBossMoveMode NewMode)
{
    MoveMode = NewMode;
}

void ABattleBossCharacter::FacePlayer()
{
    APlayerCharacter* Player = GetPlayerCharacter();
    if (!Player)
    {
        return;
    }

    const float DeltaX = Player->GetActorLocation().X - GetActorLocation().X;
    const float Dir = (DeltaX >= 0.0f) ? 1.0f : -1.0f;
    SetFacingByDirection(Dir);
}

void ABattleBossCharacter::StopBossMovement()
{
    UCharacterMovementComponent* MoveComp = GetCharacterMovement();
    if (!MoveComp)
    {
        return;
    }

    FVector V = MoveComp->Velocity;
    V.X = 0.0f;
    MoveComp->Velocity = V;
}

void ABattleBossCharacter::StartJumpSmash()
{
    if (!bIsAlive || bIsJumpSmashing || bIsDashing || !bCanJumpSmash)
    {
        return;
    }

    bIsJumpSmashing = true;
    bJumpSmashGoingDown = false;
    bCanJumpSmash = false;
    AnimState = EBossAnimState::JumpSmashUp;

    StopBossMovement();

    LaunchCharacter(FVector(0.0f, 0.0f, JumpSmashUpSpeed), false, true);
}

void ABattleBossCharacter::StartDashCharge()
{
    if (!bIsAlive || bIsJumpSmashing || bIsDashing || !bCanDashCharge)
    {
        return;
    }

    APlayerCharacter* Player = GetPlayerCharacter();
    if (!Player || !Player->IsAlive)
    {
        return;
    }

    const float DeltaX = Player->GetActorLocation().X - GetActorLocation().X;
    CachedDashDirection = (DeltaX >= 0.0f) ? 1.0f : -1.0f;
    SetFacingByDirection(CachedDashDirection);

    bIsDashing = true;
    bCanDashCharge = false;
    bDashHitPlayer = false;
    AnimState = EBossAnimState::DashCharge;

    if (ChargeHitBox)
    {
        ChargeHitBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    }

    UCharacterMovementComponent* MoveComp = GetCharacterMovement();
    if (MoveComp)
    {
        FVector V = MoveComp->Velocity;
        V.X = CachedDashDirection * DashChargeSpeed;
        MoveComp->Velocity = V;
    }

    GetWorldTimerManager().SetTimer(DashChargeDurationTimer, this, &ABattleBossCharacter::StopDashCharge, DashChargeDuration, false);
}

void ABattleBossCharacter::StopDashCharge()
{
    if (!bIsDashing)
    {
        return;
    }

    bIsDashing = false;

    if (ChargeHitBox)
    {
        ChargeHitBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }

    StopBossMovement();

    if (bIsAlive)
    {
        AnimState = EBossAnimState::Idle;
    }

    GetWorldTimerManager().SetTimer(DashChargeCooldownTimer, this, &ABattleBossCharacter::EndDashChargeCooldown, DashChargeCooldown, false);
}

void ABattleBossCharacter::TakeBossDamage(int32 DamageAmount)
{
    if (!bIsAlive)
    {
        return;
    }

    CurrentHealth = FMath::Clamp(CurrentHealth - DamageAmount, 0, MaxHealth);

    if (CurrentHealth > 0)
    {
        AnimState = EBossAnimState::Hit;
        GetWorldTimerManager().SetTimer(HitAnimTimerHandle, this, &ABattleBossCharacter::ClearHitAnimState, 0.25f, false);
    }

    if (CurrentHealth <= 0)
    {
        bIsAlive = false;
        bIsJumpSmashing = false;
        bIsDashing = false;
        AnimState = EBossAnimState::Death;

        if (ChargeHitBox)
        {
            ChargeHitBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
        EnableNormalAttackBox(false);
        EnableSlashAttackBox(false);

        GetWorldTimerManager().ClearTimer(JumpSmashCooldownTimer);
        GetWorldTimerManager().ClearTimer(DashChargeDurationTimer);
        GetWorldTimerManager().ClearTimer(DashChargeCooldownTimer);
        GetWorldTimerManager().ClearTimer(NormalAttackBoxTimer);
        GetWorldTimerManager().ClearTimer(SlashAttackBoxTimer);
    }
}

void ABattleBossCharacter::StartNormalAttack()
{
    if (!bIsAlive || IsBusy())
    {
        return;
    }

    FacePlayer();
    bIsNormalAttacking = true;
    bNormalAttackHitPlayer = false;
    AnimState = EBossAnimState::Attack;
    EnableNormalAttackBox(true);
    GetWorldTimerManager().SetTimer(NormalAttackBoxTimer, this, &ABattleBossCharacter::EndNormalAttack, NormalAttackActiveTime, false);
}

void ABattleBossCharacter::StartSlashAttack()
{
    if (!bIsAlive || IsBusy())
    {
        return;
    }

    APlayerCharacter* Player = GetPlayerCharacter();
    if (!Player || !Player->IsAlive)
    {
        return;
    }

    const float DeltaX = Player->GetActorLocation().X - GetActorLocation().X;
    const float Dir = (DeltaX >= 0.0f) ? 1.0f : -1.0f;
    SetFacingByDirection(Dir);

    bSlashAttackHitPlayer = false;
    bIsSlashAttacking = true;
    AnimState = EBossAnimState::Slash;
    EnableSlashAttackBox(true);
    SpawnSlashWave(Dir);
    GetWorldTimerManager().SetTimer(SlashAttackBoxTimer, this, &ABattleBossCharacter::EndSlashAttack, SlashActiveTime, false);
}

bool ABattleBossCharacter::IsBusy() const
{
    return bIsJumpSmashing || bIsDashing;
}

bool ABattleBossCharacter::CanUseJumpSmash() const
{
    return bIsAlive && !IsBusy() && bCanJumpSmash;
}

bool ABattleBossCharacter::CanUseDashCharge() const
{
    return bIsAlive && !IsBusy() && bCanDashCharge;
}

APlayerCharacter* ABattleBossCharacter::GetPlayerCharacter()
{
    if (IsValid(CachedPlayer))
    {
        return CachedPlayer;
    }

    CachedPlayer = Cast<APlayerCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
    return CachedPlayer;
}

void ABattleBossCharacter::UpdateJumpSmash(float DeltaTime)
{
    UCharacterMovementComponent* MoveComp = GetCharacterMovement();
    if (!MoveComp)
    {
        return;
    }

    if (!bJumpSmashGoingDown && MoveComp->Velocity.Z <= 0.0f)
    {
        bJumpSmashGoingDown = true;
        AnimState = EBossAnimState::JumpSmashDown;
        FVector V = MoveComp->Velocity;
        V.Z = -FMath::Abs(JumpSmashDownSpeed);
        MoveComp->Velocity = V;
    }

    if (bJumpSmashGoingDown && MoveComp->IsMovingOnGround())
    {
        OnJumpSmashLand();
    }
}

bool ABattleBossCharacter::WouldHitWall(float MoveDirX) const
{
    if (!GetWorld() || !bUseMoveWallCheck)
    {
        return false;
    }

    FHitResult Hit;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);

    const FVector Start = GetActorLocation();
    const FVector End = Start + FVector(MoveDirX * MoveWallCheckDistance, 0.0f, 0.0f);
    return GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_WorldStatic, Params);
}

void ABattleBossCharacter::OnJumpSmashLand()
{
    APlayerCharacter* Player = GetPlayerCharacter();
    if (Player && Player->IsAlive)
    {
        const float Dist = FMath::Abs(Player->GetActorLocation().X - GetActorLocation().X);
        const float DistZ = FMath::Abs(Player->GetActorLocation().Z - GetActorLocation().Z);
        if (Dist <= JumpSmashDamageRadius && DistZ <= 120.0f)
        {
            Player->TakeDamage(JumpSmashDamage, JumpSmashStunDuration);
        }
    }

    bIsJumpSmashing = false;
    bJumpSmashGoingDown = false;
    StopBossMovement();

    if (bIsAlive)
    {
        AnimState = EBossAnimState::Idle;
    }

    GetWorldTimerManager().SetTimer(JumpSmashCooldownTimer, this, &ABattleBossCharacter::EndJumpSmashCooldown, JumpSmashCooldown, false);
}

void ABattleBossCharacter::EndJumpSmashCooldown()
{
    bCanJumpSmash = true;
}

void ABattleBossCharacter::EndDashChargeCooldown()
{
    bCanDashCharge = true;
}

void ABattleBossCharacter::ClearHitAnimState()
{
    if (bIsAlive)
    {
        AnimState = EBossAnimState::Idle;
    }
}

void ABattleBossCharacter::SetFacingByDirection(float DirectionX)
{
    FRotator CurrentRotation = GetActorRotation();
    if (DirectionX < 0.0f)
    {
        SetActorRotation(FRotator(CurrentRotation.Pitch, 180.0f, CurrentRotation.Roll));
    }
    else if (DirectionX > 0.0f)
    {
        SetActorRotation(FRotator(CurrentRotation.Pitch, 0.0f, CurrentRotation.Roll));
    }
}

void ABattleBossCharacter::EndNormalAttack()
{
    bIsNormalAttacking = false;
    EnableNormalAttackBox(false);
    if (bIsAlive)
    {
        AnimState = EBossAnimState::Idle;
    }
}

void ABattleBossCharacter::EndSlashAttack()
{
    bIsSlashAttacking = false;
    EnableSlashAttackBox(false);
    if (bIsAlive)
    {
        AnimState = EBossAnimState::Idle;
    }
}

void ABattleBossCharacter::EnableNormalAttackBox(bool bEnabled)
{
    if (!NormalAttackBox) return;
    NormalAttackBox->SetCollisionEnabled(bEnabled ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

void ABattleBossCharacter::EnableSlashAttackBox(bool bEnabled)
{
    if (!SlashAttackBox) return;
    SlashAttackBox->SetCollisionEnabled(bEnabled ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

void ABattleBossCharacter::SpawnSlashWave(float MoveDirX)
{
    if (!SlashWaveClass || !GetWorld())
    {
        return;
    }

    FVector SpawnLoc = GetActorLocation();
    SpawnLoc.X += MoveDirX * SlashWaveSpawnDistance;
    SpawnLoc.Y = 0.0f;

    AUTProjectile* Wave = GetWorld()->SpawnActor<AUTProjectile>(SlashWaveClass, SpawnLoc, FRotator::ZeroRotator);
    if (!Wave)
    {
        return;
    }

    Wave->AttackType = EAttackType::Bullet;
    Wave->MoveDirection = FVector(MoveDirX, 0.0f, 0.0f);
    Wave->MoveSpeed = SlashWaveSpeed;
    Wave->LifeTime = SlashWaveLifeTime;
    Wave->Damage = SlashDamage;
    Wave->bDestroyOnHit = true;
}

void ABattleBossCharacter::OnChargeHitBoxOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    if (!bIsDashing || bDashHitPlayer)
    {
        return;
    }

    APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor);
    if (!Player || !Player->IsAlive)
    {
        return;
    }

    Player->TakeDamage(DashChargeDamage, DashChargeStunDuration);
    bDashHitPlayer = true;
}

void ABattleBossCharacter::OnNormalAttackBoxOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    if (bNormalAttackHitPlayer)
    {
        return;
    }

    APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor);
    if (!Player || !Player->IsAlive)
    {
        return;
    }

    Player->TakeDamage(NormalAttackDamage, NormalAttackStunDuration);
    bNormalAttackHitPlayer = true;
}

void ABattleBossCharacter::OnSlashAttackBoxOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    if (bSlashAttackHitPlayer)
    {
        return;
    }

    APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor);
    if (!Player || !Player->IsAlive)
    {
        return;
    }

    Player->TakeDamage(SlashDamage, SlashStunDuration);
    bSlashAttackHitPlayer = true;
}
