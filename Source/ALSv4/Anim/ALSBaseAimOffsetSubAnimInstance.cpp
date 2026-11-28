// Fill out your copyright notice in the Description page of Project Settings.


#include "ALSBaseAimOffsetSubAnimInstance.h"

#include "ALSv4/Character/ALSBaseCharacter.h"
#include "Kismet/KismetMathLibrary.h"

void UALSBaseAimOffsetSubAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	if (!IsValid(Character))
	{
		return;
	}

	UpdateAimOffsetValues();
}

void UALSBaseAimOffsetSubAnimInstance::UpdateLayerValue()
{
	Super::UpdateLayerValue();
	Enable_AimOffset = UKismetMathLibrary::Lerp(1, 0, GetCurveValue(TEXT("Mask_AimOffset")));
}

void UALSBaseAimOffsetSubAnimInstance::UpdateAimOffsetValues()
{
	FRotator ActorRotation = Character->GetActorRotation();
	// 插值SmoothedAimingRotation到AimingRotation
	SmoothedAimingRotation = UKismetMathLibrary::RInterpTo(SmoothedAimingRotation, AimingRotation, DeltaTime,
	                                                       SmoothedAimingRotationInterpSpeed);

	FRotator SmoothedAimingDeltaRotation = UKismetMathLibrary::NormalizedDeltaRotator(
		SmoothedAimingRotation, ActorRotation);
	SmoothedAimingAngle = FVector2D(SmoothedAimingDeltaRotation.Yaw, SmoothedAimingDeltaRotation.Pitch);

	switch (RotationMode)
	{
	case EALSRotationMode::LookingDirection:
	case EALSRotationMode::Aiming:
		// 瞄准方向朝向摄像机
		// Pelvis-Spine_01-Spine_02-Spine_04 四根骨骼分摊Yaw方向的旋转
		SpineRotation = FRotator(0.f, AimingAngle.X / 4, 0.f);
		break;
	case EALSRotationMode::VelocityDirection:
		// 瞄准方向朝向移动方向
		if (bHasMovementInput)
		{
			// 计算InputYawOffsetTime，从0-1表示Yaw朝向-90度到90度
			FRotator MovementRotation = UKismetMathLibrary::Conv_VectorToRotator(MovementInput);
			float DeltaYaw = UKismetMathLibrary::NormalizedDeltaRotator(MovementRotation, ActorRotation).Yaw;
			// 计算出移动方向与角色旋转的Yaw差值，使角色的头朝向移动的方向
			float TargetYawOffsetTime = UKismetMathLibrary::MapRangeClamped(DeltaYaw, -180.f, 180.f, 0.f, 1.f);
			InputYawOffsetTime = UKismetMathLibrary::FInterpTo(InputYawOffsetTime, TargetYawOffsetTime, DeltaTime,
			                                                   InputYawOffsetTimeInterpSpeed);
		}
		break;
	}

	// 计算LeftYawTime、RightYawTime、ForwardYawTime
	LeftYawTime = UKismetMathLibrary::MapRangeClamped(UKismetMathLibrary::Abs(SmoothedAimingAngle.X), 0.f, 180.f, 0.5f,
	                                                  0.f);
	RightYawTime = UKismetMathLibrary::MapRangeClamped(UKismetMathLibrary::Abs(SmoothedAimingAngle.X), 0.f, 180.f, 0.5f,
	                                                   1.f);
	ForwardYawTime = UKismetMathLibrary::MapRangeClamped(SmoothedAimingAngle.X, -180.f, 180.f, 0.f, 1.f);
}
