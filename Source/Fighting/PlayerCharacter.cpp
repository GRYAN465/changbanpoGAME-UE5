// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerCharacter.h"
#include"EnemyCharacter.h"

#include"Camera/CameraComponent.h"
#include"GameFramework/SpringArmComponent.h"
#include"Components/BoxComponent.h"
#include"Components/TextRenderComponent.h"
#include"CollectableItem.h"
#include"PlayerHUD.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/CharacterMovementComponent.h"
//收集品的音效
#include"Sound/SoundBase.h"
//游戏实例
#include"FightingInstance.h"
#include"MuseEnemy.h"

APlayerCharacter::APlayerCharacter()
{
	//允许调用Tick函数
	PrimaryActorTick.bCanEverTick = true;

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm);

	AttackBox = CreateDefaultSubobject<UBoxComponent>(TEXT("AttackBox"));
	AttackBox->SetupAttachment(RootComponent);

	//下劈盒子的创建与绑定
	DownAttackBox = CreateDefaultSubobject<UBoxComponent>(TEXT("DownAttackBox"));
	DownAttackBox->SetupAttachment(RootComponent);
}
void APlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	UE_LOG(LogTemp, Warning, TEXT("AttackBox: %s"), AttackBox ? TEXT("OK") : TEXT("NULL"));
	UE_LOG(LogTemp, Warning, TEXT("DownAttackBox: %s"), DownAttackBox ? TEXT("OK") : TEXT("NULL"));
	UE_LOG(LogTemp, Warning, TEXT("Controller: %s"), Controller ? TEXT("OK") : TEXT("NULL"));

	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		// 先判断 LocalPlayer 不为空
		if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
		{// 获取本地玩家的增强输入子系统
		// 核心作用：通过玩家控制器拿到本地玩家，再获取输入子系统，用于管理输入映射上下文（IMC）
			UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();

			if (Subsystem && InputMappingContext)
			{
				Subsystem->AddMappingContext(InputMappingContext, 0);
			}
		}
	}
	// 2. 移动组件（已修复：判断空！）
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (MoveComp) // 必须判断！
	{
		//保存地面摩擦力
		OriginalFriction = MoveComp->GroundFriction;
	}


	//绑定 覆盖动画的委托和对应的回调函数
	OnAttackOverrideEndDelegate.BindUObject(this,&APlayerCharacter::OnAttackOverrideAnimEnd);
	OnDownAttackOverrideEndDelegate.BindUObject(this, &APlayerCharacter::OnDownAttackOverrideAnimEnd);
	OnDashOverrideEndDelegate.BindUObject(this, &APlayerCharacter::OnDashOverrideAnimEnd);


	//绑定攻击盒子的碰撞函数
	AttackBox->OnComponentBeginOverlap.AddDynamic(this, &APlayerCharacter::AttackBoxOverlapBegin);
	EnableAttackCollisionBox(false);
	//绑定下劈盒子的碰撞函数
	DownAttackBox->OnComponentBeginOverlap.AddDynamic(this, &APlayerCharacter::DownAttackBoxOverlapBegin);
	EnableDownAttackCollisionBox(false);


	//初始游戏实例
	MyGameInstance = Cast<UFightingInstance>(GetGameInstance());
	if (MyGameInstance)
	{
		HitPoint = MyGameInstance->PlayerHP;
		if (MyGameInstance->IsDashUnlock)
		{
			UnLockDash();
		}
	}

	// 创建UI实例
	if (PlayerHUDClass)
	{
		//创建UI控件
		PlayerHUDWidget = CreateWidget<UPlayerHUD>(GetWorld(), PlayerHUDClass);
		if (PlayerHUDWidget)
		{
			//添加到屏幕
			PlayerHUDWidget->AddToViewport();

			PlayerHUDWidget->UpdateRealHP(HitPoint, MaxHitPoint); 
		}
	}
}
void APlayerCharacter::Tick(float Deltatime)
{
	Super::Tick(Deltatime);

	// ======================
	// 喵斯模式自动移动
	// ======================
	if (IsMuseRunMode && IsAlive && IsActive)
	{
		UCharacterMovementComponent* MoveComp = GetCharacterMovement();
		if (MoveComp)
		{
			MoveComp->Velocity.X = MuseRunSpeed;
		}
	}

}
void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	//绑定动作 该函数ue自己创建自己调用的，他传入的是UInputComponent
	//先转成增强输入
	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (EnhancedInputComponent)
	{
		//绑定 移动动作（之前创建的MoveAction） 到Move函数上，即获取动作后，再去执行move函数
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Move);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &APlayerCharacter::JumpStarted);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &APlayerCharacter::JumpEnd);
		EnhancedInputComponent->BindAction(AttackAction, ETriggerEvent::Started, this, &APlayerCharacter::Attack);
		EnhancedInputComponent->BindAction(DownAttackAction, ETriggerEvent::Started, this, &APlayerCharacter::DownAttack);
		EnhancedInputComponent->BindAction(DashAction, ETriggerEvent::Started, this, &APlayerCharacter::Dash);

		EnhancedInputComponent->BindAction(MuseUpperAttackAction, ETriggerEvent::Started, this, &APlayerCharacter::MuseUpperAttack);
	}

}
void APlayerCharacter::Move(const FInputActionValue& Value)
{
	float MoveActionValue = Value.Get<float>();

	if (IsAlive && CanMove&&!IsStunned)
	{
		FVector Direction = FVector(1.0f, 0.0f, 0.0f);
		AddMovementInput(Direction,MoveActionValue);
		//转向
		UpdateDirection(MoveActionValue);
	}
}
void APlayerCharacter::UpdateDirection(float MoveDirection)
{
	FRotator CurrentRotation = Controller->GetControlRotation();
	if (MoveDirection < 0.0f)
	{
		if (CurrentRotation.Yaw != 180.0f)
		{
			Controller->SetControlRotation(FRotator(CurrentRotation.Pitch, 180.0f, CurrentRotation.Roll));
		}
	}
	else if (MoveDirection > 0.0f)
	{
		if (CurrentRotation.Yaw != 0.0f)
		{
			Controller->SetControlRotation(FRotator(CurrentRotation.Pitch, 0.0f, CurrentRotation.Roll));
		}
	}
}
void APlayerCharacter::JumpStarted(const FInputActionValue& Value)
{
	if (IsAlive && CanMove&&!IsStunned)
	{
		Jump();
	}

}
void APlayerCharacter::JumpEnd(const FInputActionValue& Value)
{
	StopJumping();
}

//实现可主动控制的攻击部分（即打开攻击盒子 和 播放攻击的覆盖动画）而具体的攻击效果需要再碰撞触发函数里面
void APlayerCharacter::Attack(const FInputActionValue& Value)
{

	// 喵斯模式：强制落地
	if (IsMuseRunMode)
	{
		UCharacterMovementComponent* MoveComp = GetCharacterMovement();
		if (MoveComp)
		{
			MoveComp->Velocity.Z = -2000.0f;
		}
	}
	if (IsAlive && CanAttack && !IsStunned && !IsDash)
	{
		CanAttack = false;

		EnableAttackCollisionBox(true);

		GetAnimInstance()->PlayAnimationOverride(AttackAnimSequence, FName("DefaultSlot"), 1.0f, 0.0f, OnAttackOverrideEndDelegate);

	}
}
void APlayerCharacter::OnAttackOverrideAnimEnd(bool Completed)
{
	if (IsActive)
	{
		CanAttack = true;
		EnableAttackCollisionBox(false);
	}
}
//攻击盒子的碰撞函数 只有碰到才出发攻击效果
void APlayerCharacter::AttackBoxOverlapBegin(UPrimitiveComponent * OverlappedComponent, AActor * OtherActor, UPrimitiveComponent * OtherComp, int32 OtherBodyIndex, bool FromSweep, const FHitResult & SweepResult)
{
	AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(OtherActor);
	if (Enemy)
	{
		//attack
		GEngine->AddOnScreenDebugMessage(-1, 10.0f, FColor::White, Enemy->GetName());
		Enemy->TakeDamage(AttackDamage,AttackStunDuration);
	}
	else
	{
		AMuseEnemy* Muse = Cast<AMuseEnemy>(OtherActor);
		if (Muse)
		{
			// 怪物直接死亡
			Muse->Die();
		}
	}
}
//攻击盒子的开关
void APlayerCharacter::EnableAttackCollisionBox(bool Enabled)
{
	if (Enabled)
	{
		AttackBox->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		AttackBox->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);
	}
	else
	{
		AttackBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		AttackBox->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Ignore);
	}
}

//下劈四部
void APlayerCharacter::DownAttack(const FInputActionValue& Value)
{
	if (IsMuseRunMode) return;
	bool bIsInAir = !FMath::IsNearlyZero(GetVelocity().Z);
	if (IsAlive && CanAttack && !IsStunned  && bIsInAir)
	{
		CanAttack = false;

		EnableDownAttackCollisionBox(true);

		GetAnimInstance()->PlayAnimationOverride(DownAttackAnimSequence, FName("DefaultSlot"), 1.0f, 0.0f, OnDownAttackOverrideEndDelegate);

	}
}
void APlayerCharacter::OnDownAttackOverrideAnimEnd(bool Completed)
{
	CanAttack = true;
	EnableDownAttackCollisionBox(false);
}
void APlayerCharacter::DownAttackBoxOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool FromSweep, const FHitResult& SweepResult)
{
	AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(OtherActor);
	if (Enemy)
	{
		//attack
		GEngine->AddOnScreenDebugMessage(-1, 10.0f, FColor::White, Enemy->GetName());
		Enemy->TakeDamage(AttackDamage, AttackStunDuration);
		//下劈跳起
		UCharacterMovementComponent* MoveComp = GetCharacterMovement();
		if (MoveComp)
		{
			FVector CurrentVelocity = MoveComp->Velocity;
			CurrentVelocity.X *= 0.5;
			CurrentVelocity.Z = DownAttackBounceVelocity;
			MoveComp->Velocity = CurrentVelocity;
		}
	}
}
void APlayerCharacter::EnableDownAttackCollisionBox(bool Enabled)
{
	if (Enabled)
	{
		DownAttackBox->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		DownAttackBox->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);
	}
	else
	{
		DownAttackBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		DownAttackBox->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Ignore);
	}
}

//解锁冲刺
void APlayerCharacter::UnLockDash()
{
	GetDash = true;
	CanDash = true;
}
//冲刺
void APlayerCharacter::Dash(const FInputActionValue& Value)
{
	if (IsAlive && CanDash && !IsStunned &&!IsMuseRunMode)
	{
		IsDash = true;
		CanDash = false;

		float DashDirection = 0.0f;

		FRotator CurrentRotation = Controller->GetControlRotation();
		if (FMath::IsNearlyEqual(CurrentRotation.Yaw, 180.0f, 1.0f))
		{
			DashDirection = -1.0f; // 朝左 
		}
		else if (FMath::IsNearlyEqual(CurrentRotation.Yaw, 0.0f, 1.0f))
		{
			DashDirection = 1.0f; // 朝右 
		}
		
		UCharacterMovementComponent* MoveComp = GetCharacterMovement();
		
		//地面补偿 专门摩擦力为零+速度*1.5
		if (MoveComp->IsMovingOnGround())
		{
			MoveComp->GroundFriction = 0.0f;
			DashDirection *= 1.5;
		}

		MoveComp->Velocity = FVector(DashDirection * DashSpeed, 0.0f, MoveComp->Velocity.Z);	

		//进入冷却CD
		GetWorldTimerManager().SetTimer(DashTimer, this, &APlayerCharacter::OnDashCDTimeout, 1.0f, false, DashCD);
		GetAnimInstance()->PlayAnimationOverride(DashAnimSequence, FName("DefaultSlot"), 1.0f, 0.0f, OnDashOverrideEndDelegate);
	}
}
void APlayerCharacter::OnDashOverrideAnimEnd(bool Completed)
{
	if (IsActive) 
	{
		IsDash = false;
		UCharacterMovementComponent* MoveComp = GetCharacterMovement();
		if (MoveComp)
		{
			// 冲刺结束后恢复正常移动速度
			FVector NormalVelocity = MoveComp->Velocity;
			NormalVelocity.X = FMath::Clamp(NormalVelocity.X, -MoveComp->MaxWalkSpeed, MoveComp->MaxWalkSpeed);
			MoveComp->Velocity = NormalVelocity;
			MoveComp->GroundFriction = OriginalFriction;
		}

	}
	
}
void APlayerCharacter::OnDashCDTimeout()
{
	CanDash = true;
}


//更新血条
void APlayerCharacter::UpdateHP(int NewHP)
{
	HitPoint = NewHP;
	
	MyGameInstance->SetPlayerHP(NewHP);

	// 核心：同步到UI血条
	if (PlayerHUDWidget)
	{
		// 传入当前血量和最大血量（比如MaxHitPoint=5）
		PlayerHUDWidget->UpdateRealHP((float)HitPoint, (float)MaxHitPoint);
	}
}
// 受击 （传入受到的伤害和眩晕时间）
void APlayerCharacter::TakeDamage(int DamageAmount, float StunDuration)
{
	//似了或冲刺期间不受伤
	if (!IsAlive || IsDash || !IsActive) return;

	UpdateHP(HitPoint - DamageAmount);
	//赋予眩晕
	Stun(StunDuration);
	if (HitPoint <= 0)
	{
		//似掉了
		UpdateHP(0);
		IsAlive = false;
		CanMove = false;
		CanAttack = false;

		EnableAttackCollisionBox(false);

		//播放死亡动画
		GetAnimInstance()->JumpToNode(FName("JumpDie"), FName("PlayerStateMachine"));
		
		//重置游戏
		MyGameInstance->RestartGame();


	}
	else
	{
		//活着  放受击动画
		GetAnimInstance()->JumpToNode(FName("JumpTakeHit"), FName("PlayerStateMachine"));
	}
}
//眩晕
void APlayerCharacter::Stun(float DurationInSeconds)
{
	IsStunned = true;

	//当然如果眩晕过程中再次赋予眩晕，应该重置计时器
	bool IsTimerAlreadyActive = GetWorldTimerManager().IsTimerActive(StunTimer);
	if (IsTimerAlreadyActive)
	{
		GetWorldTimerManager().ClearTimer(StunTimer);
	}

	//开始计时 结束后自动调用OnStunTimeout
	GetWorldTimerManager().SetTimer(StunTimer, this, &APlayerCharacter::OnStunTimeout, 1.0f, false, DurationInSeconds);

	GetAnimInstance()->StopAllAnimationOverrides();
}
//结束眩晕
void APlayerCharacter::OnStunTimeout()
{
	IsStunned = false;
}

//获取收集物
void APlayerCharacter::CollectItem(CollectableType ItemType)
{
	UGameplayStatics::PlaySound2D(GetWorld(), ItemPickupSound);
	switch (ItemType)
	{
		case CollectableType::SmallStone:
		{
			if (!MyGameInstance->IsDashUnlock)
			{
				UnLockDash();
				MyGameInstance->IsDashUnlock = true;
			}
			
		}break;
		case CollectableType::BigStone:
		{
			StartMuseRunMode();
		}break;
		default:
		{

		}
	}
}


void APlayerCharacter::Deactivate()
{
	if (IsActive)
	{
		IsActive = false;
		CanMove = false;
		CanAttack = false;
		CanDash = false;

		GetCharacterMovement()->StopMovementImmediately();
	}
}

// ==============================================================
// 喵斯快跑模式
// ==============================================================
void APlayerCharacter::StartMuseRunMode()
{
	IsMuseRunMode = true;
	CanMove = false;
	CanDash = false;
	JumpMaxCount = 0;

	if (Controller)
	{
		Controller->SetControlRotation(FRotator(0, 0, 0));
	}
}

void APlayerCharacter::StopMuseRunMode()
{
	IsMuseRunMode = false;
	CanMove = true;
	CanDash = true;
	JumpMaxCount = 2;
}

void APlayerCharacter::MuseUpperAttack(const FInputActionValue& Value)
{
	if (!IsMuseRunMode || !CanAttack || IsStunned)
		return;

	// 固定高度，不会叠加
	FVector Loc = GetActorLocation();
	Loc.Z = MuseFixedZHeight;
	SetActorLocation(Loc);

	CanAttack = false;

	EnableAttackCollisionBox(true);

	GetAnimInstance()->PlayAnimationOverride(AttackAnimSequence, FName("DefaultSlot"), 1.0f, 0.0f, OnAttackOverrideEndDelegate);

}

bool APlayerCharacter::IsAttackBox(UPrimitiveComponent* OtherComp)
{
	return (OtherComp == AttackBox);
}