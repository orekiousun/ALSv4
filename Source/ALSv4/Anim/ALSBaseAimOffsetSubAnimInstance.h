// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ALSBaseSubAnimInstance.h"
#include "ALSBaseAimOffsetSubAnimInstance.generated.h"

USTRUCT(BlueprintType)
struct FALSAimOffsetAnims
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimSequence> Look_F_Sweep;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UBlendSpace> Look;
};

UCLASS()
class ALSV4_API UALSBaseAimOffsetSubAnimInstance : public UALSBaseSubAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	virtual void UpdateLayerValue() override;
	void UpdateAimOffsetValues();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Anim")
	FALSAimOffsetAnims AimOffsetAnims;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|InterpSpeed")
	float SmoothedAimingRotationInterpSpeed = 10.f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|InterpSpeed")
	float InputYawOffsetTimeInterpSpeed = 8.f;

	// LayerValues
	UPROPERTY(BlueprintReadOnly)
	float Enable_AimOffset;
	// AimOffsetValues
	FRotator SmoothedAimingRotation;
	UPROPERTY(BlueprintReadOnly)
	FRotator SpineRotation;
	// Smooth后的控制器旋转与角色旋转的差值，X代表Yaw，Y代表Pitch，用于计算AO
	UPROPERTY(BlueprintReadOnly)
	FVector2D SmoothedAimingAngle;
	UPROPERTY(BlueprintReadOnly)
	float InputYawOffsetTime;
	UPROPERTY(BlueprintReadOnly)
	float ForwardYawTime;
	UPROPERTY(BlueprintReadOnly)
	float LeftYawTime;
	UPROPERTY(BlueprintReadOnly)
	float RightYawTime;
};
