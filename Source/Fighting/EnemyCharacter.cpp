// Fill out your copyright notice in the Description page of Project Settings.


#include "EnemyCharacter.h"
#include"Components/SphereComponent.h"
#include"PlayerCharacter.h"
#include"Components/TextRenderComponent.h"
#include"Components/BoxComponent.h"


AEnemyCharacter::AEnemyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	PlayerDetectorSphere = CreateDefaultSubobject<USphereComponent>(TEXT("PlayerDetectorSphere"));
	PlayerDetectorSphere->SetupAttachment(RootComponent);

	HPText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HPText"));
	HPText->SetupAttachment(RootComponent);

	AttackBox = CreateDefaultSubobject<UBoxComponent>(TEXT("AttackBox"));
	AttackBox->SetupAttachment(RootComponent);
}
void AEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();

	PlayerDetectorSphere->OnComponentBeginOverlap.AddDynamic(this, &AEnemyCharacter::DetectorOverlapBegin);
	PlayerDetectorSphere->OnComponentEndOverlap.AddDynamic(this, &AEnemyCharacter::DetectorOverlapEnd);
	UpdateHP(HitPoint);

	//绑定 覆盖动画的委托和对应的回调函数
	OnAttackOverrideEndDelegate.BindUObject(this, &AEnemyCharacter::OnAttackOverrideAnimEnd);
	//绑定攻击盒子和碰撞函数
	AttackBox->OnComponentBeginOverlap.AddDynamic(this, &AEnemyCharacter::AttackBoxOverlapBegin);
	EnableAttacknBox(false);
}

void AEnemyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	//保证怪物自己活着且玩家在范围
	if (IsAlive && FollowTarget&& !IsStunned)
	{
		float TempDistance = FollowTarget->GetActorLocation().X - GetActorLocation().X;
		float NowDistance = abs(TempDistance);
		float MoveDirection = TempDistance > 0.0f ? 1.0f: -1.0f;
		
		if (NowDistance > StopDistanceToTarget) 
		{
			if (CanMove)
			{
				FVector WorldDirection = FVector(1.0f, 0.0f, 0.0f);
				UpdateDirection(MoveDirection);
				AddMovementInput(WorldDirection, MoveDirection);
				
			}
		}
		else
		{
			//attack
			if (FollowTarget->IsAlive)
			{
				Attack();
			}
		}
	}
}

//转向
void AEnemyCharacter::UpdateDirection(float MoveDirection)
{
	FRotator CurrentRotation = GetActorRotation();
	if (MoveDirection < 0.0f)
	{
		if (CurrentRotation.Yaw != 180.0f)
		{
			SetActorRotation(FRotator(CurrentRotation.Pitch, 180.0f, CurrentRotation.Roll));
		}
	}
	else if (MoveDirection > 0.0f)
	{
		if (CurrentRotation.Yaw != 0.0f)
		{
			SetActorRotation(FRotator(CurrentRotation.Pitch, 0.0f, CurrentRotation.Roll));
		}
	}
}

//索敌重叠开始
void AEnemyCharacter::DetectorOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool FromSweep, const FHitResult& SweepResult)
{
	APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor);
	if (Player)
	{
		FollowTarget = Player;
	}
}

//索敌重叠结束
void AEnemyCharacter::DetectorOverlapEnd(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor);
	if (Player)
	{
		FollowTarget = NULL;
	}
}

//更新血条
void AEnemyCharacter::UpdateHP(int NewHP)
{
	HitPoint = NewHP;
	FString Str = FString::Printf(TEXT("HP: %d"), HitPoint);
	HPText->SetText(FText::FromString(Str));

}

// 受击 （传入受到的伤害和眩晕时间）
void AEnemyCharacter::TakeDamage(int DamageAmount, float StunDuration)
{
	if (!IsAlive) return;

	UpdateHP(HitPoint-DamageAmount);
	//赋予眩晕
	Stun(StunDuration);
	if (HitPoint <= 0)
	{
		//敌人似掉了
		UpdateHP(0);
		HPText->SetHiddenInGame(true); //血条归零后不想让显示 因此隐藏
		IsAlive = false;
		CanMove = false;
		CanAttack = false;

		EnableAttacknBox(false);

		//播放死亡动画
		GetAnimInstance()->JumpToNode(FName("JumpDie"), FName("New State Machine"));
	}
	else
	{
		//活着  放受击动画
		GetAnimInstance()->JumpToNode(FName("JumpTakeHit"), FName("New State Machine"));
	}
}

//眩晕
void AEnemyCharacter::Stun(float DurationInSeconds)
{
	IsStunned = true;

	//当然如果眩晕过程中再次赋予眩晕，应该重置计时器
	bool IsTimerAlreadyActive = GetWorldTimerManager().IsTimerActive(StunTimer);
	if (IsTimerAlreadyActive)
	{
		GetWorldTimerManager().ClearTimer(StunTimer);
	}

	//开始计时 结束后自动调用OnStunTimeout
	GetWorldTimerManager().SetTimer(StunTimer, this, &AEnemyCharacter::OnStunTimeout, 1.0f, false, DurationInSeconds);

	GetAnimInstance()->StopAllAnimationOverrides();
}
//结束眩晕
void AEnemyCharacter::OnStunTimeout()
{
	IsStunned = false;
}

//攻击
void AEnemyCharacter::Attack()
{
	if (IsAlive && CanAttack && !IsStunned)
	{
		CanMove = false;
		CanAttack = false;

		EnableAttacknBox(true);
		GetWorldTimerManager().SetTimer(AttackCDTimer, this, &AEnemyCharacter::OnAttackCDTimerTimeout, 1.0f, false, AttackCD);
		GetAnimInstance()->PlayAnimationOverride(AttackAnimSequence, FName("EnemyAttack"), 1.0f, 0.0f, OnAttackOverrideEndDelegate);


	}
}
//攻击cd
void AEnemyCharacter::OnAttackCDTimerTimeout()
{
	if (IsAlive)
	{
		CanAttack = true;
	}
}
//攻击覆盖动画结束
void AEnemyCharacter::OnAttackOverrideAnimEnd(bool Completed)
{
	EnableAttacknBox(false);
	if (IsAlive)
	{
		CanMove = true;
	}
}
//攻击碰撞函数
void AEnemyCharacter::AttackBoxOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool FromSweep, const FHitResult& SweepResult)
{
	APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor);
	if (Player)
	{
		GEngine->AddOnScreenDebugMessage(-1, 10.0f, FColor::White, Player->GetName());
		Player->TakeDamage(AttackDamage, AttackStunDuration);
	}
}
//开关攻击盒子
void AEnemyCharacter::EnableAttacknBox(bool Enabled)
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