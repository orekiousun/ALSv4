// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ALSv4/ALSTypes.h"
#include "Animation/AnimInstance.h"
#include "Kismet/KismetSystemLibrary.h"
#include "ALSBaseAnimInstance.generated.h"

class AALSBaseCharacter;

UCLASS()
class ALSV4_API UALSBaseAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUninitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	EDrawDebugTrace::Type GetTraceDebugType(EDrawDebugTrace::Type TraceType) const;

protected:
	void UpdateCharacterInfo();
	virtual void UpdateLayerValue();
	void UpdateAimingValues();

	TObjectPtr<AALSBaseCharacter> Character;
	float DeltaTime;

	// CharacterInfo
	FVector Velocity;
	FVector Acceleration;
	FVector MovementInput;
	bool bIsMoving;
	UPROPERTY(BlueprintReadOnly)
	bool bHasMovementInput;
	UPROPERTY(BlueprintReadOnly)
	float Speed;
	float MovementInputAmount;
	FRotator AimingRotation;
	float AimYawRate;
	UPROPERTY(BlueprintReadOnly)
	EALSMovementState MovementState;
	UPROPERTY(BlueprintReadOnly)
	EALSMovementAction MovementAction;
	UPROPERTY(BlueprintReadOnly)
	EALSRotationMode RotationMode;
	UPROPERTY(BlueprintReadOnly)
	EALSGait Gait;
	UPROPERTY(BlueprintReadOnly)
	EALSStance Stance;
	EALSViewMode ViewMode;

	// AimingValues
	// 实际控制器旋转和当前角色旋转的差值，X代表Yaw，Y代表Pitch
	UPROPERTY(BlueprintReadOnly)
	FVector2D AimingAngle;
};
