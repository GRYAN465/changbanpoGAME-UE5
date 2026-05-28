// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PlayerHUD.generated.h"

/**
 * 
 */
UCLASS()
class FIGHTING_API UPlayerHUD : public UUserWidget
{
	GENERATED_BODY()
	
public:
	//真血
	UPROPERTY(EditAnyWhere,meta=(BindWidget))
	class UProgressBar* RealHPBar;
	//缓冲血条
	UPROPERTY(EditAnyWhere, meta = (BindWidget))
	class UProgressBar* FakeHPBar;
	//血条文本
	UPROPERTY(EditAnyWhere, meta = (BindWidget))
	class UTextBlock* HPTextBlock;

	// 缓冲掉血参数（每秒下降的百分比）
	UPROPERTY(EditAnywhere)
	float BufferSpeed = 0.02f;

	
	UFUNCTION(BlueprintCallable)
	void UpdateRealHP(float CurrentHP, float MaxHP);

	virtual void NativeOnInitialized() override;
	// 每帧更新缓冲条
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	// 真实血量百分比
	float CurrentRealHPPercent = 1.0f;

	// 缓冲条当前百分比
	float CurrentFakeHPPercent = 1.0f;

	// 最大血量
	int MaxHPValue = 100;

};
