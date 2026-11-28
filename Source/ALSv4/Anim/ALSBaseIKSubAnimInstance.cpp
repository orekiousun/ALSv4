// Fill out your copyright notice in the Description page of Project Settings.


#include "ALSBaseIKSubAnimInstance.h"

#include "ALSv4/Character/ALSBaseCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"

class UCharacterMovementComponent;

void UALSBaseIKSubAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	if (!IsValid(Character))
	{
		return;
	}

	UpdateFootIK();
}

void UALSBaseIKSubAnimInstance::UpdateLayerValue()
{
	Super::UpdateLayerValue();
	Enable_HandIK_L = UKismetMathLibrary::Lerp(0.f, GetCurveValue(TEXT("Enable_HandIK_L")),
	                                           GetCurveValue(TEXT("Layering_Arm_L")));
	Enable_HandIK_R = UKismetMathLibrary::Lerp(0.f, GetCurveValue(TEXT("Enable_HandIK_R")),
	                                           GetCurveValue(TEXT("Layering_Arm_R")));
}

void UALSBaseIKSubAnimInstance::UpdateFootIK()
{
	SetFootLocking(TEXT("Enable_FootIK_L"), TEXT("FootLock_L"), TEXT("ik_foot_l"), FootLock_L_Alpha,
	               FootLock_L_Location, FootLock_L_Rotation);
	SetFootLocking(TEXT("Enable_FootIK_R"), TEXT("FootLock_R"), TEXT("ik_foot_r"), FootLock_R_Alpha,
	               FootLock_R_Location, FootLock_R_Rotation);

	switch (MovementState)
	{
	case EALSMovementState::None:
	case EALSMovementState::Grounded:
	case EALSMovementState::Mantling:
		{
			// 计算脚部偏移
			FVector FootOffset_L_Target;
			FVector FootOffset_R_Target;
			SetFootOffset(TEXT("Enable_FootIK_L"), TEXT("ik_foot_l"), TEXT("root"), FootOffset_L_Target,
			              FootOffset_L_Location, FootOffset_L_Rotation);
			SetFootOffset(TEXT("Enable_FootIK_R"), TEXT("ik_foot_r"), TEXT("root"), FootOffset_R_Target,
			              FootOffset_R_Location, FootOffset_R_Rotation);
			// 脚部偏移了，盆骨也要做出相应偏移
			SetPelvisIKOffset(FootOffset_L_Target, FootOffset_R_Target);
			break;
		}
	case EALSMovementState::InAir:
		{
			SetPelvisIKOffset(FVector::ZeroVector, FVector::ZeroVector);
			ResetIKOffset();
			break;
		}
	case EALSMovementState::Ragdoll:
		break;
	}
}

void UALSBaseIKSubAnimInstance::SetFootLocking(FName EnableFootIKCurve, FName FootLockCurve, FName IKFootBone,
                                               float& CurFootLockAlpha, FVector& CurFootLockLocation,
                                               FRotator& CurFootLockRotation)
{
	if (GetCurveValue(EnableFootIKCurve) <= 0.f)
	{
		return;
	}

	// 这里只能混出，不能混入，除非lock到了一个新的位置（即曲线值被设置为了1）
	float FootLockCurveValue = GetCurveValue(FootLockCurve);
	if (FootLockCurveValue >= 0.99f || FootLockCurveValue < CurFootLockAlpha)
	{
		CurFootLockAlpha = FootLockCurveValue;
	}

	if (CurFootLockAlpha >= 0.99f)
	{
		if (USkeletalMeshComponent* OwningComp = GetOwningComponent())
		{
			FTransform SocketTransform = OwningComp->GetSocketTransform(IKFootBone, RTS_Component);
			CurFootLockLocation = SocketTransform.GetLocation();
			CurFootLockRotation = SocketTransform.Rotator();
		}
	}

	if (CurFootLockAlpha > 0.f)
	{
		SetFootLockOffset(CurFootLockLocation, CurFootLockRotation);
	}
}

void UALSBaseIKSubAnimInstance::SetFootLockOffset(FVector& LocalLocation, FRotator& LocalRotation)
{
	UCharacterMovementComponent* MoveComp = Character->GetCharacterMovement();
	if (!MoveComp)
	{
		return;
	}

	FVector LocationDifference = FVector::ZeroVector;
	FRotator RotationDifference = FRotator::ZeroRotator;
	if (MoveComp->IsMovingOnGround())
	{
		// 从上一帧的Rotation和当前Rotation获取旋转差量
		RotationDifference = UKismetMathLibrary::NormalizedDeltaRotator(Character->GetActorRotation(),
		                                                                MoveComp->GetLastUpdateRotation());
	}

	if (USkeletalMeshComponent* OwingComp = GetOwningComponent())
	{
		// 计算位移差量（相对于根骨骼位置）
		LocationDifference = OwingComp->GetComponentRotation().UnrotateVector(Velocity * DeltaTime);
	}

	// 设置FootLock为上一帧的位置
	LocalLocation = UKismetMathLibrary::RotateAngleAxis(LocalLocation - LocationDifference, RotationDifference.Yaw,
	                                                    FVector::DownVector);
	LocalRotation = UKismetMathLibrary::NormalizedDeltaRotator(LocalRotation, RotationDifference);
}

void UALSBaseIKSubAnimInstance::SetFootOffset(FName EnableFootIKCurve, FName IKFootBone, FName RootBone,
                                              FVector& CurLocationTarget, FVector& CurLocationOffset,
                                              FRotator& CurRotationOffset)
{
	if (GetCurveValue(EnableFootIKCurve) <= 0.f)
	{
		CurLocationOffset = FVector::ZeroVector;
		CurRotationOffset = FRotator::ZeroRotator;
		return;
	}

	USkeletalMeshComponent* OwningComp = GetOwningComponent();
	if (!OwningComp)
	{
		return;
	}

	FVector FootLocation = OwningComp->GetSocketLocation(IKFootBone);
	FVector RootLocation = OwningComp->GetSocketLocation(RootBone);
	FVector IKFootFloorLocation = FVector(FootLocation.X, FootLocation.Y, RootLocation.Z);
	FRotator TargetRotationOffset;
	TArray<AActor*> ActorsToIgnore;
	FHitResult Hit;
	// 从上到下做Trace检测地面
	UKismetSystemLibrary::LineTraceSingle(
		this,
		IKFootFloorLocation + FVector(0.f, 0.f, FootIKSettings.IK_TraceDistanceAboveFoot),
		IKFootFloorLocation - FVector(0.f, 0.f, FootIKSettings.IK_TraceDistanceBelowFoot),
		ETraceTypeQuery::TraceTypeQuery1,
		false,
		ActorsToIgnore,
		GetTraceDebugType(EDrawDebugTrace::Type::ForOneFrame),
		Hit,
		true,
		FColor::Red,
		FColor::Green,
		5.f
	);

	UCharacterMovementComponent* MoveComp = Character->GetCharacterMovement();
	if (MoveComp && MoveComp->IsWalkable(Hit))
	{
		FVector ImpactPoint = Hit.ImpactPoint;
		FVector ImpactNormal = Hit.ImpactNormal;
		// 这里计算的是OffsetSet，所以要用目标位置和和当前位置相减
		// 目标位置：ImpactPoint + ImpactNormal * FootHeight
		// 当前位置：IKFootFloorLocation + FVector::UpVector * FootHeight
		CurLocationTarget = ImpactPoint + ImpactNormal * FootIKSettings.FootHeight - (IKFootFloorLocation +
			FVector::UpVector * FootIKSettings.FootHeight);
		// 本质上是让这个目标旋转的（0, 0, 1）对齐到ImpactNormal
		// 这里限制Yaw为0是为了保证脚朝向身体前方，使得最终脚部Yaw不变的情况下，对其Pitch和Roll
		TargetRotationOffset = FRotator(
			-UKismetMathLibrary::DegAtan2(ImpactNormal.X, ImpactNormal.Z),
			0,
			UKismetMathLibrary::DegAtan2(ImpactNormal.Y, ImpactNormal.Z)
		);
	}

	float InterpSpeed = CurLocationOffset.Z > CurLocationTarget.Z ? 30.f : 15.f;
	CurLocationOffset = UKismetMathLibrary::VInterpTo(CurLocationOffset, CurLocationTarget, DeltaTime, InterpSpeed);
	CurRotationOffset = UKismetMathLibrary::RInterpTo(CurRotationOffset, TargetRotationOffset, DeltaTime, 30.f);
}

void UALSBaseIKSubAnimInstance::SetPelvisIKOffset(FVector FootOffsetLTarget, FVector FootOffsetRTarget)
{
	PelvisAlpha = GetCurveValue(TEXT("Enable_FootIK_L")) + GetCurveValue(TEXT("Enable_FootIK_R")) / 2;
	if (PelvisAlpha <= 0.f)
	{
		PelvisOffset = FVector::ZeroVector;
	}

	// Z轴偏移量大的作为最终偏移量
	FVector PelvisTarget = FootOffsetLTarget.Z < FootOffsetRTarget.Z ? FootOffsetLTarget : FootOffsetRTarget;
	float InterpSpeed = PelvisTarget.Z > PelvisOffset.Z ? 10.f : 15.f;
	PelvisOffset = UKismetMathLibrary::VInterpTo(PelvisOffset, PelvisTarget, DeltaTime, InterpSpeed);
}

void UALSBaseIKSubAnimInstance::ResetIKOffset()
{
	FootOffset_L_Location = UKismetMathLibrary::VInterpTo(FootOffset_L_Location, FVector::ZeroVector, DeltaTime, 15.f);
	FootOffset_R_Location = UKismetMathLibrary::VInterpTo(FootOffset_R_Location, FVector::ZeroVector, DeltaTime, 15.f);
	FootOffset_L_Rotation =
		UKismetMathLibrary::RInterpTo(FootOffset_L_Rotation, FRotator::ZeroRotator, DeltaTime, 15.f);
	FootOffset_R_Rotation =
		UKismetMathLibrary::RInterpTo(FootOffset_R_Rotation, FRotator::ZeroRotator, DeltaTime, 15.f);
}
