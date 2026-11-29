// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ALSBaseSubAnimInstance.h"
#include "ALSBaseGroundMotionSubAnimInstance.generated.h"

struct FAnimNodeReference;
struct FAnimUpdateContext;

USTRUCT(BlueprintType)
struct FALSGroundMotionAnims
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UAnimSequence> N_Pose;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UAnimSequence> N_Rotate_L90;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UAnimSequence> N_Rotate_R90;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UAnimSequence> N_Walk_F;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UAnimSequence> N_Walk_B;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UAnimSequence> N_Walk_LF;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UAnimSequence> N_Walk_LB;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UAnimSequence> N_Walk_RF;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UAnimSequence> N_Walk_RB;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UBlendSpace> N_WalkRun_F;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UBlendSpace> N_WalkRun_B;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UBlendSpace> N_WalkRun_LF;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UBlendSpace> N_WalkRun_LB;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UBlendSpace> N_WalkRun_RF;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UBlendSpace> N_WalkRun_RB;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UAnimSequence> N_Sprint_F;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UAnimSequence> N_Sprint_F_Impulse;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UBlendSpace> N_Lean;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UAnimSequence> N_LocoDetail_Accel_F;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UAnimSequence> N_LocoDetail_Accel_B;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UAnimSequence> N_LocoDetail_Accel_L;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="N")
	TObjectPtr<UAnimSequence> N_LocoDetail_Accel_R;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="CLF")
	TObjectPtr<UAnimSequence> CLF_Pose;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="CLF")
	TObjectPtr<UAnimSequence> CLF_Rotate_L90;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="CLF")
	TObjectPtr<UAnimSequence> CLF_Rotate_R90;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="CLF")
	TObjectPtr<UAnimSequence> CLF_Walk_Pose;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="CLF")
	TObjectPtr<UAnimSequence> CLF_Walk_F;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="CLF")
	TObjectPtr<UAnimSequence> CLF_Walk_B;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="CLF")
	TObjectPtr<UAnimSequence> CLF_Walk_LF;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="CLF")
	TObjectPtr<UAnimSequence> CLF_Walk_LB;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="CLF")
	TObjectPtr<UAnimSequence> CLF_Walk_RF;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="CLF")
	TObjectPtr<UAnimSequence> CLF_Walk_RB;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Transition")
	TObjectPtr<UAnimSequence> N_To_CLF;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Transition")
	TObjectPtr<UAnimSequence> CLF_To_N;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump")
	TObjectPtr<UAnimSequence> N_JumpWalk_LF;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump")
	TObjectPtr<UAnimSequence> N_JumpWalk_RF;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump")
	TObjectPtr<UAnimSequence> N_JumpRun_LF;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump")
	TObjectPtr<UAnimSequence> N_JumpRun_RF;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump")
	TObjectPtr<UBlendSpace> N_Lean_Falling;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump")
	TObjectPtr<UAnimSequence> N_Land_Light;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump")
	TObjectPtr<UAnimSequence> N_Land_Heavy;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump")
	TObjectPtr<UAnimSequence> N_Land_Light_Additive;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump")
	TObjectPtr<UAnimSequence> N_Land_Heavy_Additive;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump")
	TObjectPtr<UAnimSequence> N_FallLoop;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump")
	TObjectPtr<UAnimSequence> N_FallLoop_Fast;
};

UCLASS()
class ALSV4_API UALSBaseGroundMotionSubAnimInstance : public UALSBaseSubAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUninitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	virtual void UpdateLayerValue() override;

	// Rotation
	void UpdateRotationValues();
	// RotateInPlace
	bool CanRotateInPlace() const;
	void RotateInPlaceCheck();
	// TurnInPlace
	bool CanTurnInPlace() const;
	void TurnInPlaceCheck();
	void TurnInPlace(FRotator TargetRotation, float PlayRateScale, float StartTime, bool bOverrideCurrent);
	// DynamicTransition
	bool CanDynamicTransition();
	void DynamicTransitionCheck();
	void PlayDynamicTransition(float ReTriggerDelay, FALSDynamicMontageParams Params);
	// Movement
	void UpdateMovementValues();
	bool ShouldMoveCheck();
	FALSVelocityBlend CalcVelocityBlend();
	float CalcDiagonalScaleAmount();
	FVector CalcRelativeAccelerationAmount();
	float CalcWalkRunBlend();
	float CalcStrideBlend();
	float CalcStandingPlayRate();
	float CalcCrouchingPlayRate();
	EALSMovementDirection CalcMovementDirection();
	// InAir
	void UpdateInAirValues();
	float CalcLandPrediction();
	FALSLeanAmount CalcInAirLeanAmount();

	// Ragdoll
	void UpdateRagdollValues();
	UFUNCTION()
	void OnJumped();

	// AnimNodeFunctions
	UFUNCTION(BlueprintCallable, Category = "ALS|Anim|NodeFunctions", meta = (BlueprintThreadSafe))
	void ANF_EnterState_Move_F(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);
	UFUNCTION(BlueprintCallable, Category = "ALS|Anim|NodeFunctions", meta = (BlueprintThreadSafe))
	void ANF_EnterState_Move_B(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);
	UFUNCTION(BlueprintCallable, Category = "ALS|Anim|NodeFunctions", meta = (BlueprintThreadSafe))
	void ANF_EnterState_Move_RF(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);
	UFUNCTION(BlueprintCallable, Category = "ALS|Anim|NodeFunctions", meta = (BlueprintThreadSafe))
	void ANF_EnterState_Move_RB(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);
	UFUNCTION(BlueprintCallable, Category = "ALS|Anim|NodeFunctions", meta = (BlueprintThreadSafe))
	void ANF_EnterState_Move_LF(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);
	UFUNCTION(BlueprintCallable, Category = "ALS|Anim|NodeFunctions", meta = (BlueprintThreadSafe))
	void ANF_EnterState_Move_LB(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);
	UFUNCTION(BlueprintCallable, Category = "ALS|Anim|NodeFunctions", meta = (BlueprintThreadSafe))
	void ANF_StopTransition(const FAnimUpdateContext& Context, const FAnimNodeReference& Node);
	UFUNCTION()
	void AnimNotify_Pivot();

	// Config
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Anim")
	FALSGroundMotionAnims GroundMotionAnims;
	// InterpSpeed
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|InterpSpeed")
	float VelocityBlendInterpSpeed = 12.f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|InterpSpeed")
	float GroundedLeanInterpSpeed = 4.f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|InterpSpeed")
	float InAirLeanInterpSpeed;
	// Curve
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Curve")
	UCurveFloat* DiagonalScaleAmountCurve;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Curve")
	UCurveFloat* StrideBlend_N_Walk;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Curve")
	UCurveFloat* StrideBlend_N_Run;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Curve")
	UCurveFloat* StrideBlend_C_Walk;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Curve")
	UCurveFloat* LandPredictionCurve;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Curve")
	UCurveFloat* LeanInAirCurve;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Curve")
	UCurveVector* YawOffset_FB;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Curve")
	UCurveVector* YawOffset_LR;
	// Pivot
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Pivot")
	float TriggerPivotSpeedLimit = 200.f;
	// AnimatedSpeed
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config")
	FALSAnimatedSpeed AnimatedSpeed;
	// RotateInPlace
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config")
	FALSRotateInPlaceSettings RotateInPlaceSettings;
	// TurnInPlace
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config")
	FALSTurnInPlaceSettings TurnInPlaceSettings;
	// DynamicTransition
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config")
	FALSDynamicMontageParams DynamicTransitionParams_L;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config")
	FALSDynamicMontageParams DynamicTransitionParams_R;

	// LayerValues
	UPROPERTY(BlueprintReadOnly)
	float BasePose_N;
	UPROPERTY(BlueprintReadOnly)
	float BasePose_CLF;
	// MovementValues
	UPROPERTY(BlueprintReadOnly)
	bool bShouldMove;
	UPROPERTY(BlueprintReadOnly)
	FALSVelocityBlend VelocityBlend;
	UPROPERTY(BlueprintReadOnly)
	float DiagonalScaleAmount;
	UPROPERTY(BlueprintReadOnly)
	FVector RelativeAccelerationAmount;
	UPROPERTY(BlueprintReadOnly)
	FALSLeanAmount LeanAmount;
	UPROPERTY(BlueprintReadOnly)
	float WalkRunBlend;
	UPROPERTY(BlueprintReadOnly)
	float StrideBlend;
	UPROPERTY(BlueprintReadOnly)
	float StandingPlayRate;
	UPROPERTY(BlueprintReadOnly)
	float CrouchingPlayRate;
	UPROPERTY(BlueprintReadOnly)
	EALSMovementDirection MovementDirection;

	// RotationValues
	UPROPERTY(BlueprintReadOnly)
	float FYaw;
	UPROPERTY(BlueprintReadOnly)
	float BYaw;
	UPROPERTY(BlueprintReadOnly)
	float LYaw;
	UPROPERTY(BlueprintReadOnly)
	float RYaw;
	UPROPERTY(BlueprintReadOnly)
	bool Rotate_L;
	UPROPERTY(BlueprintReadOnly)
	bool Rotate_R;
	UPROPERTY(BlueprintReadOnly)
	float RotateRate;
	float ElapsedDelayTime;
	UPROPERTY(BlueprintReadOnly)
	float RotationScale;
	// InAirValues
	UPROPERTY(BlueprintReadOnly)
	float FallSpeed;
	UPROPERTY(BlueprintReadOnly)
	float LandPrediction;
	// RagdollValues
	float FlailRate;
	// AnimNodeFunctionValues
	UPROPERTY(BlueprintReadOnly)
	EALSHipsDirection HipsDirection;
	FTimerHandle ResetPivotTimerHandle;
	UPROPERTY(BlueprintReadOnly)
	bool Pivot;
	// Jump
	FTimerHandle JumpTimerHandle;
	UPROPERTY(BlueprintReadOnly)
	bool bJumped;
	UPROPERTY(BlueprintReadOnly)
	float JumpPlayRate;
};
