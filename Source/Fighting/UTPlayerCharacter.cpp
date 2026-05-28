#include "UTPlayerCharacter.h"
#include "Components/CapsuleComponent.h"

AUTPlayerCharacter::AUTPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	MoveComp->GravityScale = 0.0f;
	MoveComp->bUseControllerDesiredRotation = false;
	MoveComp->bOrientRotationToMovement = false;
	MoveComp->bConstrainToPlane = true;
	MoveComp->SetPlaneConstraintNormal(FVector(0, 1, 0));
}

void AUTPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	SetSoulState(CurrentMode, GravityDir);

	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer());
		if (Subsystem)
		{
			Subsystem->AddMappingContext(InputMappingContext, 0);
		}
	}

	MyGameInstance = Cast<UFightingInstance>(GetGameInstance());
	if (MyGameInstance)
	{
		HitPoint = MyGameInstance->PlayerHP;
	}

	if (PlayerHUDClass)
	{
		PlayerHUDWidget = CreateWidget<UPlayerHUD>(GetWorld(), PlayerHUDClass);
		if (PlayerHUDWidget)
		{
			PlayerHUDWidget->AddToViewport();
			PlayerHUDWidget->UpdateRealHP(HitPoint, MaxHitPoint);
		}
	}
}

void AUTPlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (CurrentMode == ESoulMode::RedSoul)
	{
		HandleRedSoulMovement(DeltaTime);
		MoveInput = FVector2D::ZeroVector;
	}
	else if (CurrentMode == ESoulMode::BlueSoul)
	{
		HandleBlueSoulMovement(DeltaTime);
		MoveInput = FVector2D::ZeroVector;
	}
}

void AUTPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (EnhancedInputComponent)
	{
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AUTPlayerCharacter::Move);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AUTPlayerCharacter::JumpStarted);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AUTPlayerCharacter::JumpEnd);
	}
}

void AUTPlayerCharacter::HandleRedSoulMovement(float DeltaTime)
{
	FVector CurrentLoc = GetActorLocation();
	CurrentLoc.X += MoveInput.X * MoveSpeed * DeltaTime;
	CurrentLoc.Z += MoveInput.Y * MoveSpeed * DeltaTime;
	FHitResult HitResult;
	SetActorLocation(CurrentLoc, true, &HitResult, ETeleportType::TeleportPhysics);
}

void AUTPlayerCharacter::HandleBlueSoulMovement(float DeltaTime)
{
	FVector CurrentLoc = GetActorLocation();

	float XDelta = MoveInput.X * MoveSpeed * DeltaTime;
	FVector TestLoc = CurrentLoc;
	TestLoc.X += XDelta;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	FHitResult HitResult;
	bool bWillHitWall = GetWorld()->LineTraceSingleByChannel(
		HitResult,
		CurrentLoc,
		TestLoc,
		ECC_WorldStatic,
		Params
	);

	if (bWillHitWall)
	{
		XDelta = 0.0f;
	}

	CurrentLoc.X += XDelta;

	if (bIsJumping)
	{
		if (JumpHoldTime <= 0.0f)
		{
			JumpStartZ = CurrentLoc.Z;
		}

		JumpHoldTime += DeltaTime;
		JumpHoldTime = FMath::Clamp(JumpHoldTime, 0.0f, MaxJumpHoldTime);
		float JumpRatio = JumpHoldTime / MaxJumpHoldTime;
		float JumpSpeed = JumpBaseSpeed * (1 - JumpRatio * JumpRatio);
		float JumpDelta = JumpSpeed * DeltaTime;

		float CurrentJumpHeight = 0.0f;
		if (GravityDir == EGravityDirection::Down)
		{
			CurrentLoc.Z += JumpDelta;
			CurrentJumpHeight = CurrentLoc.Z - JumpStartZ;
		}
		else
		{
			CurrentLoc.Z -= JumpDelta;
			CurrentJumpHeight = JumpStartZ - CurrentLoc.Z;
		}

		if (CurrentJumpHeight >= MaxJumpHeight)
		{
			bIsJumping = false;
			if (GravityDir == EGravityDirection::Down)
			{
				CurrentLoc.Z = JumpStartZ + MaxJumpHeight;
			}
			else
			{
				CurrentLoc.Z = JumpStartZ - MaxJumpHeight;
			}
		}

		if (JumpHoldTime >= MaxJumpHoldTime)
		{
			bIsJumping = false;
		}
	}
	else if (!bIsOnGround)
	{
		float GravityDelta = GravitySpeed * DeltaTime;
		if (GravityDir == EGravityDirection::Down)
		{
			CurrentLoc.Z -= GravityDelta;
		}
		else
		{
			CurrentLoc.Z += GravityDelta;
		}
	}

	bIsOnGround = CheckIsOnGround();
	SetActorLocation(CurrentLoc, true, &HitResult, ETeleportType::TeleportPhysics);
}

bool AUTPlayerCharacter::CheckIsOnGround()
{
	float CapsuleHalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	FVector StartLoc = GetActorLocation();
	FVector EndLoc = StartLoc;
	if (GravityDir == EGravityDirection::Down)
	{
		EndLoc.Z -= (CapsuleHalfHeight + 5.0f);
	}
	else
	{
		EndLoc.Z += (CapsuleHalfHeight + 5.0f);
	}

	FHitResult HitResult;
	FCollisionQueryParams CollisionParams;
	CollisionParams.AddIgnoredActor(this);

	bool bHitGround = GetWorld()->LineTraceSingleByChannel(
		HitResult,
		StartLoc,
		EndLoc,
		ECC_WorldStatic,
		CollisionParams
	);

	return bHitGround;
}

void AUTPlayerCharacter::Move(const FInputActionValue& Value)
{
	MoveInput = Value.Get<FVector2D>();
	if (!MoveInput.IsNearlyZero())
	{
		MoveInput.Normalize();
	}
}

void AUTPlayerCharacter::JumpStarted(const FInputActionValue& Value)
{
	if (CurrentMode == ESoulMode::BlueSoul && bIsOnGround)
	{
		bIsJumping = true;
		JumpHoldTime = 0.0f;
	}
}

void AUTPlayerCharacter::JumpEnd(const FInputActionValue& Value)
{
	if (CurrentMode == ESoulMode::BlueSoul && bIsJumping)
	{
		bIsJumping = false;
		JumpHoldTime = 0.0f;
	}
}

void AUTPlayerCharacter::SetSoulState(ESoulMode Mod, EGravityDirection Direction)
{
	CurrentMode = Mod;
	GravityDir = Direction;

	MoveInput = FVector2D::ZeroVector;
	bIsJumping = false;
	JumpHoldTime = 0.0f;

	if (CurrentMode == ESoulMode::RedSoul)
	{
		bIsOnGround = false;
	}
	else
	{
		bIsOnGround = CheckIsOnGround();
	}
}

void AUTPlayerCharacter::SwitchToRedSoul()
{
	SetSoulState(ESoulMode::RedSoul, GravityDir);
}

void AUTPlayerCharacter::SwitchToBlueSoul(EGravityDirection Direction)
{
	SetSoulState(ESoulMode::BlueSoul, Direction);
}

void AUTPlayerCharacter::SwitchSoulState()
{
	if (CurrentMode == ESoulMode::RedSoul)
	{
		SwitchToBlueSoul(GravityDir);
	}
	else
	{
		SwitchToRedSoul();
	}
}

void AUTPlayerCharacter::UpdateHP(int NewHP)
{
	HitPoint = NewHP;

	MyGameInstance->SetPlayerHP(NewHP);

	if (PlayerHUDWidget)
	{
		PlayerHUDWidget->UpdateRealHP((float)HitPoint, (float)MaxHitPoint);
	}
}

void AUTPlayerCharacter::TakeDamage(int DamageAmount)
{
	if (!IsAlive || bIsInvulnerable)
		return;

	int NewHP = FMath::Clamp(HitPoint - DamageAmount, 0, MaxHitPoint);
	UpdateHP(NewHP);

	bIsInvulnerable = true;
	GetWorldTimerManager().SetTimer(
		InvulnerableTimer,
		this,
		&AUTPlayerCharacter::EndInvulnerability,
		InvulnerableTime,
		false
	);

	if (HitPoint <= 0)
	{
		Die();
	}
}

void AUTPlayerCharacter::EndInvulnerability()
{
	bIsInvulnerable = false;
}

void AUTPlayerCharacter::Die()
{
	IsAlive = false;
	MoveInput = FVector2D::ZeroVector;
	bIsJumping = false;

	GetWorldTimerManager().ClearTimer(InvulnerableTimer);
	GetWorldTimerManager().ClearTimer(DeathTimer);

	if (MyGameInstance)
	{
		// MyGameInstance->RestartGame();
	}
}
