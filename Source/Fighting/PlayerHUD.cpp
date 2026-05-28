// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerHUD.h"
#include"PlayerCharacter.h"

//血条
#include"Components/ProgressBar.h"
#include "Components/TextBlock.h"


void UPlayerHUD::NativeOnInitialized()
{
    Super::NativeOnInitialized(); // 调用父类初始化

    // 初始化血条为满值
    if (RealHPBar) RealHPBar->SetPercent(1.0f);
    if (FakeHPBar) FakeHPBar->SetPercent(1.0f);

    CurrentRealHPPercent = 1.0f;
    CurrentFakeHPPercent = 1.0f;
}

void UPlayerHUD::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    // 缓冲掉血逻辑
    if (CurrentFakeHPPercent > CurrentRealHPPercent && FakeHPBar)
    {
        CurrentFakeHPPercent -= BufferSpeed * InDeltaTime;
        CurrentFakeHPPercent = FMath::Max(CurrentFakeHPPercent, CurrentRealHPPercent);
        FakeHPBar->SetPercent(CurrentFakeHPPercent);
    }
}

void UPlayerHUD::UpdateRealHP(float CurrentHP, float MaxHP)
{
    if (!RealHPBar || MaxHP <= 0) return;

    CurrentRealHPPercent = CurrentHP / MaxHP;
    RealHPBar->SetPercent(CurrentRealHPPercent);
    FString HPDisplayText = FString::Printf(TEXT("%d/%d"), (int)CurrentHP, (int)MaxHP);
    HPTextBlock->SetText(FText::FromString(HPDisplayText));
}