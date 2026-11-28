// Fill out your copyright notice in the Description page of Project Settings.


#include "ALSBaseGroundMotionSubAnimInstance.h"
#include "KismetAnimationLibrary.h"
#include "ALSv4/ALSBlueprintFunctionLibrary.h"
#include "ALSv4/Character/ALSBaseCharacter.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"

void UALSBaseGroundMotionSubAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	if (IsValid(Character))
	{
		Character->OnJumped.AddDynamic(this, &UALSBaseGroundMotionSubAnimInstance::OnJumped);
	}
}

void UALSBaseGroundMotionSubAnimInstance::NativeUninitializeAnimation()
{
	if (IsValid(Character))
	{
		Character->OnJumped.RemoveDynamic(this, &UALSBaseGroundMotionSubAnimInstance::OnJumped);
	}
	if (GetWorld())
	{
		FTimerManager& TimerManager = GetWorld()->GetTimerManager();
		TimerManager.ClearTimer(ResetPivotTimerHandle);
		TimerManager.ClearTimer(JumpTimerHandle);
	}
	Super::NativeUninitializeAnimation();
}

void UALSBaseGroundMotionSubAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	if (!IsValid(Character))
	{
		return;
	}

	UpdateLayerValue();
	switch (MovementState)
	{
	case EALSMovementState::Grounded:
		{
			bool bOldShouldMove = bShouldMove;
			bShouldMove = ShouldMoveCheck();
			if (bOldShouldMove && bShouldMove)
			{
				// 正在移动时
				UpdateMovementValues();
				UpdateRotationValues();
			}
			else if (!bOldShouldMove && !bShouldMove)
			{
				// 没有移动时
				if (CanRotateInPlace())
				{
					RotateInPlaceCheck();
				}
				else
				{
					Rotate_L = false;
					Rotate_R = false;
				}

				if (CanTurnInPlace())
				{
					TurnInPlaceCheck();
				}
				else
				{
					ElapsedDelayTime = 0.0f;
				}

				if (CanDynamicTransition())
				{
					DynamicTransitionCheck();
				}
			}
			else if (!bOldShouldMove && bShouldMove)
			{
				// 开始移动时
				ElapsedDelayTime = 0.0f;
				Rotate_L = false;
				Rotate_R = false;
			}
			break;
		}
	case EALSMovementState::InAir:
		UpdateInAirValues();
		break;
	case EALSMovementState::Ragdoll:
		UpdateRagdollValues();
		break;
	default: ;
	}
}

void UALSBaseGroundMotionSubAnimInstance::UpdateLayerValue()
{
	Super::UpdateLayerValue();
	BasePose_N = GetCurveValue(TEXT("BasePose_N"));
	BasePose_CLF = GetCurveValue(TEXT("BasePose_CLF"));
}

void UALSBaseGroundMotionSubAnimInstance::UpdateRotationValues()
{
	MovementDirection = CalcMovementDirection();
	float YawOffset = UKismetMathLibrary::NormalizedDeltaRotator(UKismetMathLibrary::Conv_VectorToRotator(Velocity),
	                                                             Character->GetControlRotation()).Yaw;
	FVector YawOffset_FB_Val = UALSBlueprintFunctionLibrary::GetCurveVectorValue(YawOffset_FB, YawOffset);
	FVector YawOffset_LR_Val = UALSBlueprintFunctionLibrary::GetCurveVectorValue(YawOffset_LR, YawOffset);
	FYaw = YawOffset_FB_Val.X;
	BYaw = YawOffset_FB_Val.Y;
	LYaw = YawOffset_LR_Val.X;
	RYaw = YawOffset_LR_Val.Y;
}

bool UALSBaseGroundMotionSubAnimInstance::CanRotateInPlace() const
{
	return RotationMode == EALSRotationMode::Aiming || ViewMode == EALSViewMode::FirstPerson;
}

void UALSBaseGroundMotionSubAnimInstance::RotateInPlaceCheck()
{
	// 超过对应角度阈值需要向左/向右旋转
	Rotate_L = AimingAngle.X < RotateInPlaceSettings.RotateMinThreshold;
	Rotate_R = AimingAngle.X > RotateInPlaceSettings.RotateMaxThreshold;

	// 更新RotateRate
	if (Rotate_L || Rotate_R)
	{
		RotateRate = UKismetMathLibrary::MapRangeClamped(AimYawRate,
		                                                 RotateInPlaceSettings.AimYawRateMinRange,
		                                                 RotateInPlaceSettings.AimYawRateMaxRange,
		                                                 RotateInPlaceSettings.MinPlayRate,
		                                                 RotateInPlaceSettings.MaxPlayRate
		);
	}
}

bool UALSBaseGroundMotionSubAnimInstance::CanTurnInPlace() const
{
	return RotationMode == EALSRotationMode::LookingDirection && ViewMode == EALSViewMode::ThirdPerson && GetCurveValue(
		TEXT("Enable_Transition")) > 0.99;
}

void UALSBaseGroundMotionSubAnimInstance::TurnInPlaceCheck()
{
	if (UKismetMathLibrary::Abs(AimingAngle.X) > TurnInPlaceSettings.TurnCheckMinAngle && AimYawRate <
		TurnInPlaceSettings.AimYawRateLimit)
	{
		// 延迟一定时间再旋转
		ElapsedDelayTime += DeltaTime;
		float RangeClampedDelay = UKismetMathLibrary::MapRangeClamped(AimingAngle.X,
		                                                              TurnInPlaceSettings.TurnCheckMinAngle,
		                                                              TurnInPlaceSettings.TurnCheckMaxAngle,
		                                                              TurnInPlaceSettings.MinAngleDelay,
		                                                              TurnInPlaceSettings.MaxAngleDelay);
		if (ElapsedDelayTime > RangeClampedDelay)
		{
			TurnInPlace(
				FRotator(0.f, AimingRotation.Yaw, 0.f),
				1.f,
				0.f,
				false
			);
		}
	}
	else
	{
		ElapsedDelayTime = 0.f;
	}
}

void UALSBaseGroundMotionSubAnimInstance::TurnInPlace(FRotator TargetRotation, float PlayRateScale, float StartTime,
                                                      bool bOverrideCurrent)
{
	float TurnAngle = UKismetMathLibrary::NormalizedDeltaRotator(TargetRotation, Character->GetActorRotation()).Yaw;
	FALSTurnInPlaceAsset TargetTurnAsset;
	if (UKismetMathLibrary::Abs(TurnAngle) < TurnInPlaceSettings.Turn180Threshold)
	{
		if (TurnAngle < 0)
		{
			TargetTurnAsset = Stance == EALSStance::Standing
				                  ? TurnInPlaceSettings.N_TurnIP_L90
				                  : TurnInPlaceSettings.CLF_TurnIP_L90;
		}
		else
		{
			TargetTurnAsset = Stance == EALSStance::Standing
				                  ? TurnInPlaceSettings.N_TurnIP_R90
				                  : TurnInPlaceSettings.CLF_TurnIP_R90;
		}
	}
	else
	{
		if (TurnAngle < 0)
		{
			TargetTurnAsset = Stance == EALSStance::Standing
				                  ? TurnInPlaceSettings.N_TurnIP_L180
				                  : TurnInPlaceSettings.CLF_TurnIP_L180;
		}
		else
		{
			TargetTurnAsset = Stance == EALSStance::Standing
				                  ? TurnInPlaceSettings.N_TurnIP_R180
				                  : TurnInPlaceSettings.CLF_TurnIP_R180;
		}
	}

	if (bOverrideCurrent || !IsPlayingSlotAnimation(TargetTurnAsset.Anim, TargetTurnAsset.SlotName))
	{
		// 播放转身的脚部蒙太奇
		PlaySlotAnimationAsDynamicMontage(
			TargetTurnAsset.Anim,
			TargetTurnAsset.SlotName,
			0.2f,
			0.2f,
			PlayRateScale * TargetTurnAsset.PlayRate,
			1,
			0.f,
			StartTime
		);
		RotationScale = TargetTurnAsset.PlayRate * PlayRateScale;
		if (TargetTurnAsset.bScaleTurnAngle)
		{
			RotationScale *= (TurnAngle / TargetTurnAsset.AnimateAngle);
		}
	}
}

bool UALSBaseGroundMotionSubAnimInstance::CanDynamicTransition()
{
	return GetCurveValue(TEXT("Enable_Transition")) == 1.f;
}

void UALSBaseGroundMotionSubAnimInstance::DynamicTransitionCheck()
{
	USkeletalMeshComponent* SkeletalMeshComponent = GetOwningComponent();
	if (!SkeletalMeshComponent)
	{
		return;
	}

	float SocketDistance_L = UKismetAnimationLibrary::K2_DistanceBetweenTwoSocketsAndMapRange(
		SkeletalMeshComponent,
		TEXT("ik_foot_l"),
		ERelativeTransformSpace::RTS_Component,
		TEXT("VB foot_target_l"),
		ERelativeTransformSpace::RTS_Component,
		false,
		0.f,
		0.f,
		0.f,
		0.f
	);
	if (SocketDistance_L > 8.f)
	{
		PlayDynamicTransition(0.1, DynamicTransitionParams_L);
	}
	float SocketDistance_R = UKismetAnimationLibrary::K2_DistanceBetweenTwoSocketsAndMapRange(
		SkeletalMeshComponent,
		TEXT("ik_foot_r"),
		ERelativeTransformSpace::RTS_Component,
		TEXT("VB foot_target_r"),
		ERelativeTransformSpace::RTS_Component,
		false,
		0.f,
		0.f,
		0.f,
		0.f
	);
	if (SocketDistance_R > 8.f)
	{
		PlayDynamicTransition(0.1, DynamicTransitionParams_R);
	}
}

void UALSBaseGroundMotionSubAnimInstance::PlayDynamicTransition(float ReTriggerDelay, FALSDynamicMontageParams Params)
{
	static float LastTime = 0.f;
	float NowTime = UGameplayStatics::GetTimeSeconds(this);
	if (NowTime > LastTime + ReTriggerDelay)
	{
		PlaySlotAnimationAsDynamicMontage(
			Params.Anim,
			TEXT("Grounded Slot"),
			Params.BlendInTime,
			Params.BlendOutTime,
			Params.PlayRate,
			1.f,
			0.f,
			Params.StartTime
		);
		LastTime = NowTime;
	}
}

void UALSBaseGroundMotionSubAnimInstance::UpdateMovementValues()
{
	VelocityBlend = UALSBlueprintFunctionLibrary::InterpolateVelocityBlend(
		VelocityBlend, CalcVelocityBlend(), VelocityBlendInterpSpeed, DeltaTime);
	DiagonalScaleAmount = CalcDiagonalScaleAmount();
	RelativeAccelerationAmount = CalcRelativeAccelerationAmount();
	// 计算倾斜
	FALSLeanAmount TargetLeanAmount = FALSLeanAmount(RelativeAccelerationAmount.Y, RelativeAccelerationAmount.X);
	LeanAmount = UALSBlueprintFunctionLibrary::InterpLeanAmount(LeanAmount, TargetLeanAmount, GroundedLeanInterpSpeed,
	                                                            DeltaTime);

	// 计算Blend和PlayRate
	WalkRunBlend = CalcWalkRunBlend();
	StrideBlend = CalcStrideBlend();
	StandingPlayRate = CalcStandingPlayRate();
	CrouchingPlayRate = CalcCrouchingPlayRate();
}

bool UALSBaseGroundMotionSubAnimInstance::ShouldMoveCheck()
{
	return (bIsMoving && bHasMovementInput) || Speed > 150.f;
}

FALSVelocityBlend UALSBaseGroundMotionSubAnimInstance::CalcVelocityBlend()
{
	FALSVelocityBlend Ret;
	FVector VelocityDirection = UKismetMathLibrary::Normal(Velocity, 0.1f);
	FRotator ActorRotation = Character->GetActorRotation();
	FVector RelativeVelocityDir = ActorRotation.UnrotateVector(VelocityDirection);
	float Sum = UKismetMathLibrary::Abs(RelativeVelocityDir.X) + UKismetMathLibrary::Abs(RelativeVelocityDir.Y) +
		UKismetMathLibrary::Abs(RelativeVelocityDir.Z);
	// 除以Sum，保证RelativeDirection几个方向的分量和为1，同时保证FBRL的和为1
	FVector RelativeDirection = RelativeVelocityDir / Sum;
	// 同一个轴上只有一个方向有效，即F*B=0，L*R=0
	Ret.F = UKismetMathLibrary::FClamp(RelativeDirection.X, 0.f, 1.f);
	Ret.B = UKismetMathLibrary::Abs(UKismetMathLibrary::FClamp(RelativeDirection.X, -1.f, 0.f));
	Ret.L = UKismetMathLibrary::Abs(UKismetMathLibrary::FClamp(RelativeDirection.Y, -1.f, 0.f));
	Ret.R = UKismetMathLibrary::FClamp(RelativeDirection.Y, 0.f, 1.f);
	return Ret;
}

float UALSBaseGroundMotionSubAnimInstance::CalcDiagonalScaleAmount()
{
	float InTime = UKismetMathLibrary::Abs(VelocityBlend.F + VelocityBlend.B);
	return UALSBlueprintFunctionLibrary::GetCurveFloatValue(DiagonalScaleAmountCurve, InTime);
}

FVector UALSBaseGroundMotionSubAnimInstance::CalcRelativeAccelerationAmount()
{
	UCharacterMovementComponent* MoveComp = Character ? Character->GetCharacterMovement() : nullptr;
	if (!MoveComp)
	{
		return FVector::ZeroVector;
	}

	// 速度和加速度夹角小于180度
	FRotator ActorRotation = Character->GetActorRotation();
	if (UKismetMathLibrary::Dot_VectorVector(Acceleration, Velocity) > 0.f)
	{
		float MaxAcceleration = MoveComp->GetMaxAcceleration();
		FVector AccelerationAmount = UKismetMathLibrary::Vector_ClampSizeMax(Acceleration, MaxAcceleration) /
			MaxAcceleration;
		return ActorRotation.UnrotateVector(AccelerationAmount);
	}
	else
	{
		float MaxBrakingDeceleration = MoveComp->GetMaxBrakingDeceleration();
		FVector AccelerationAmount = UKismetMathLibrary::Vector_ClampSizeMax(Acceleration, MaxBrakingDeceleration) /
			MaxBrakingDeceleration;
		return ActorRotation.UnrotateVector(AccelerationAmount);
	}
}

float UALSBaseGroundMotionSubAnimInstance::CalcWalkRunBlend()
{
	return Gait == EALSGait::Walking ? 0.f : 1.f;
}

float UALSBaseGroundMotionSubAnimInstance::CalcStrideBlend()
{
	// 获取当前步态
	float Weight_Gait = GetCurveValue(TEXT("Weight_Gait"));
	float Weight_Run = UKismetMathLibrary::FClamp(Weight_Gait - 1, 0.f, 1.f);

	// 混合步态对应的步幅
	float StrideBlendNWalk = UALSBlueprintFunctionLibrary::GetCurveFloatValue(StrideBlend_N_Walk, Speed);
	float StrideBlendNRun = UALSBlueprintFunctionLibrary::GetCurveFloatValue(StrideBlend_N_Run, Speed);
	float StrideBlendN = UKismetMathLibrary::Lerp(StrideBlendNWalk, StrideBlendNRun, Weight_Run);
	float StrideBlendCWalk = UALSBlueprintFunctionLibrary::GetCurveFloatValue(StrideBlend_C_Walk, Speed);

	// 混合下蹲
	float Weight_CLF = GetCurveValue(TEXT("BasePose_CLF"));
	return UKismetMathLibrary::Lerp(StrideBlendN, StrideBlendCWalk, Weight_CLF);
}

float UALSBaseGroundMotionSubAnimInstance::CalcStandingPlayRate()
{
	if (!GetOwningComponent())
	{
		return 0.f;
	}

	// 从曲线获取当前的步态
	float Weight_Gait = GetCurveValue(TEXT("Weight_Gait"));
	float Weight_Run = UKismetMathLibrary::FClamp(Weight_Gait - 1, 0.f, 1.f);
	float Weight_Sprint = UKismetMathLibrary::FClamp(Weight_Gait - 2, 0.f, 1.f);

	// 混合播放速率
	float Run_Percent = UKismetMathLibrary::Lerp(Speed / AnimatedSpeed.AnimatedWalkSpeed,
	                                             Speed / AnimatedSpeed.AnimatedRunSpeed, Weight_Run);
	float Sprint_Percent = UKismetMathLibrary::Lerp(Run_Percent, Speed / AnimatedSpeed.AnimatedSprintSpeed,
	                                                Weight_Sprint);
	float PlayRate = Sprint_Percent / StrideBlend;
	PlayRate /= GetOwningComponent()->GetComponentScale().Z;
	return UKismetMathLibrary::FClamp(PlayRate, 0.f, 3.f);
}

float UALSBaseGroundMotionSubAnimInstance::CalcCrouchingPlayRate()
{
	if (!GetOwningComponent())
	{
		return 0.f;
	}

	float PlayRate = Speed / AnimatedSpeed.AnimatedCrouchSpeed;
	PlayRate /= StrideBlend;
	PlayRate /= GetOwningComponent()->GetComponentScale().Z;
	return UKismetMathLibrary::FClamp(PlayRate, 0.f, 2.f);
}

EALSMovementDirection UALSBaseGroundMotionSubAnimInstance::CalcMovementDirection()
{
	if (Gait == EALSGait::Sprinting || RotationMode == EALSRotationMode::VelocityDirection)
	{
		return EALSMovementDirection::Forward;
	}
	float YawOffset = UKismetMathLibrary::NormalizedDeltaRotator(UKismetMathLibrary::Conv_VectorToRotator(Velocity),
	                                                             AimingRotation).Yaw;
	return UALSBlueprintFunctionLibrary::CalcQuadrant(
		MovementDirection, 70.f, -70.f, 110.f, -110.f, 5.f, YawOffset);
}

void UALSBaseGroundMotionSubAnimInstance::UpdateInAirValues()
{
	FallSpeed = Velocity.Z;
	LandPrediction = CalcLandPrediction();
	LeanAmount = UALSBlueprintFunctionLibrary::InterpLeanAmount(LeanAmount, CalcInAirLeanAmount(), InAirLeanInterpSpeed,
	                                                            DeltaTime);
}

float UALSBaseGroundMotionSubAnimInstance::CalcLandPrediction()
{
	if (FallSpeed >= -200.f)
	{
		return 0.f;
	}

	UCapsuleComponent* CapsuleComponent = Character->GetCapsuleComponent();
	UCharacterMovementComponent* MoveComp = Character->GetCharacterMovement();
	if (!CapsuleComponent || !MoveComp)
	{
		return 0.f;
	}

	FVector TraceStart = CapsuleComponent->GetComponentLocation();
	FVector Direction = UKismetMathLibrary::Vector_NormalUnsafe(FVector(Velocity.X, Velocity.Y,
	                                                                    UKismetMathLibrary::FClamp(
		                                                                    Velocity.Z, -4000.f, -200.f)));

	FVector TraceEnd = TraceStart + Direction * UKismetMathLibrary::MapRangeClamped(
		Velocity.Z, 0.f, -4000.f, 50.f, 2000.f);
	TArray<AActor*> IgnoreActors;
	FHitResult Hit;
	UKismetSystemLibrary::CapsuleTraceSingleByProfile(
		this,
		TraceStart,
		TraceEnd,
		CapsuleComponent->GetScaledCapsuleRadius(),
		CapsuleComponent->GetScaledCapsuleHalfHeight(),
		TEXT("ALS_Character"),
		false,
		IgnoreActors,
		GetTraceDebugType(EDrawDebugTrace::ForOneFrame),
		Hit,
		true,
		FColor::Red,
		FColor::Green
	);
	if (MoveComp->IsWalkable(Hit) && Hit.bBlockingHit)
	{
		float CurveValue = UALSBlueprintFunctionLibrary::GetCurveFloatValue(LandPredictionCurve, Hit.Time);
		return UKismetMathLibrary::Lerp(CurveValue, 0.f, GetCurveValue("Mask_LandPrediction"));
	}
	return 0.f;;
}

FALSLeanAmount UALSBaseGroundMotionSubAnimInstance::CalcInAirLeanAmount()
{
	FALSLeanAmount InAirLeanAmount;
	FVector RelativeVelocity = Character->GetActorRotation().UnrotateVector(Velocity);
	float CurveValue = UALSBlueprintFunctionLibrary::GetCurveFloatValue(LeanInAirCurve, FallSpeed);
	InAirLeanAmount.LR = RelativeVelocity.X / 350.f * CurveValue;
	InAirLeanAmount.FB = RelativeVelocity.Y / 350.f * CurveValue;
	return InAirLeanAmount;
}

void UALSBaseGroundMotionSubAnimInstance::UpdateRagdollValues()
{
	USkeletalMeshComponent* SkeletalMeshComponent = GetOwningComponent();
	if (!SkeletalMeshComponent)
	{
		return;
	}

	FVector RootVelocity = SkeletalMeshComponent->GetPhysicsLinearVelocity(TEXT("root"));
	FlailRate = UKismetMathLibrary::MapRangeClamped(RootVelocity.Length(), 0.f, 1000.f, 0.f, 1.f);
}

void UALSBaseGroundMotionSubAnimInstance::OnJumped()
{
	bJumped = true;
	JumpPlayRate = UKismetMathLibrary::MapRangeClamped(Speed, 0.f, 600.f, 1.5f, 2.f);
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().SetTimer(JumpTimerHandle, [this] { bJumped = false; }, 0.1f, false);
	}
}

void UALSBaseGroundMotionSubAnimInstance::ANF_EnterState_Move_F(const FAnimUpdateContext& Context,
                                                                const FAnimNodeReference& Node)
{
	HipsDirection = EALSHipsDirection::F;
}

void UALSBaseGroundMotionSubAnimInstance::ANF_EnterState_Move_B(const FAnimUpdateContext& Context,
                                                                const FAnimNodeReference& Node)
{
	HipsDirection = EALSHipsDirection::B;
}

void UALSBaseGroundMotionSubAnimInstance::ANF_EnterState_Move_RF(const FAnimUpdateContext& Context,
                                                                 const FAnimNodeReference& Node)
{
	HipsDirection = EALSHipsDirection::RF;
}

void UALSBaseGroundMotionSubAnimInstance::ANF_EnterState_Move_RB(const FAnimUpdateContext& Context,
                                                                 const FAnimNodeReference& Node)
{
	HipsDirection = EALSHipsDirection::RB;
}

void UALSBaseGroundMotionSubAnimInstance::ANF_EnterState_Move_LF(const FAnimUpdateContext& Context,
                                                                 const FAnimNodeReference& Node)
{
	HipsDirection = EALSHipsDirection::LF;
}

void UALSBaseGroundMotionSubAnimInstance::ANF_EnterState_Move_LB(const FAnimUpdateContext& Context,
                                                                 const FAnimNodeReference& Node)
{
	HipsDirection = EALSHipsDirection::LB;
}

void UALSBaseGroundMotionSubAnimInstance::ANF_StopTransition(const FAnimUpdateContext& Context,
                                                             const FAnimNodeReference& Node)
{
	StopSlotAnimation(.2f, TEXT("Grounded Slot"));
	StopSlotAnimation(.2f, TEXT("(N) Turn/Rotate"));
	StopSlotAnimation(.2f, TEXT("(CLF) Turn/Rotate"));
}

void UALSBaseGroundMotionSubAnimInstance::AnimNotify_Pivot()
{
	Pivot = Speed < TriggerPivotSpeedLimit;
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().SetTimer(ResetPivotTimerHandle, [this] { Pivot = false; }, 0.1f, false);
	}
}
