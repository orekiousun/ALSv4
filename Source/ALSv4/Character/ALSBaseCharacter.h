// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "ALSCharacterInterface.h"
#include "ALSv4/ALSTypes.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "ALSv4/AbilitySystem/ALSAbilitySystemTypes.h"
#include "GameFramework/Character.h"
#include "Kismet/KismetSystemLibrary.h"
#include "ALSBaseCharacter.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDynamicMulticastSimpleDelegate);

class UALSBaseAnimInstance;

UCLASS()
class ALSV4_API AALSBaseCharacter : public ACharacter, public IALSCharacterInterface, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AALSBaseCharacter();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_Controller() override;
	virtual void Tick(float DeltaTime) override;

public:
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

protected:
	void InitAbilitySystemComponent();
	void BindAbilityInput(UEnhancedInputComponent* EnhancedInputComponent);
	void OnAbilityInputPressed(const FInputActionValue& InputActionValue, int32 InputId);
	void OnAbilityInputReleased(const FInputActionValue& InputActionValue, int32 InputId);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Ability)
	FALSAbilityConfig AbilityConfig;

	bool bAbilitiesGranted = false;

public:
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode = 0) override;
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnJumped_Implementation() override;
	// 等效于OnLanded，只是OnLanded是BlueprintImplementableEvent，这里为了兼容不同版本的引擎，就用Landed了
	virtual void Landed(const FHitResult& Hit) override;
	virtual void CalcCamera(float DeltaTime, struct FMinimalViewInfo& OutResult) override;

	virtual void SetMovementState(EALSMovementState NewMovementState) override;
	virtual void SetMovementAction(EALSMovementAction NewMovementAction) override;
	virtual void SetRotationMode(EALSRotationMode NewRotationMode) override;
	virtual void SetGait(EALSGait NewGait) override;
	virtual void SetViewMode(EALSViewMode NewViewMode) override;

	virtual void GetEssentialValues(FVector& OutVelocity, FVector& OutAcceleration, FVector& OutMovementInput,
	                                bool& bOutIsMoving, bool& bOutHasMovementInput, float& OutSpeed,
	                                float& OutMovementInputAmount, FRotator& OutAimingRotation,
	                                float& OutAimYawRate) override;
	virtual void GetCurrentStates(EMovementMode& OutPawnMovementMode, EALSMovementState& OutMovementState,
	                              EALSMovementAction& OutMovementAction, EALSRotationMode& OutRotationMode,
	                              EALSGait& OutGait, EALSStance& OutStance, EALSViewMode& OutViewMode) override;

	FDynamicMulticastSimpleDelegate OnJumped;

protected:
	void OnBeginPlay();

	// Tick相关
	void SetEssentialValues(float DeltaTime);
	// 计算并更新步态，根据步态调用UpdateDynamicMovementSettings
	void UpdateCharacterMovement();
	// 更新CharacterMovementComponent速度、加速度等参数
	void UpdateDynamicMovementSettings(EALSGait InGait);
	// 更新在地面上的旋转
	void UpdateGroundedRotation();
	// 更新在空中的旋转
	void UpdateInAirRotation();
	void SmoothCharacterRotation(FRotator InRotation, float TargetInterpSpeed, float ActorInterpSpeed);
	void LimitRotation(float AimYawMin, float AimYawMax, float InterpSpeed);
	void CacheValues();
	void DrawDebugShapes();
	void RagdollUpdate();

	// 状态改变
	void OnMovementStateChanged(EALSMovementState NewMovementState);
	void OnMovementActionChanged(EALSMovementAction NewMovementAction);
	void OnRotationModeChanged(EALSRotationMode NewRotationMode);
	void OnGaitChanged(EALSGait NewGait);
	void OnStanceChanged(EALSStance NewStance);
	void OnViewModeChanged(EALSViewMode NewViewMode);

	// 输入
	void OnMoveTriggered(const FInputActionValue& Value);
	void OnLookTriggered(const FInputActionValue& Value);
	void OnJumpTriggered(const FInputActionValue& Value);
	void OnJumpCompleted(const FInputActionValue& Value);
	// 切换站立和下蹲
	void OnStanceTriggered(const FInputActionValue& Value);
	// 切换步态
	void OnWalkTriggered(const FInputActionValue& Value);
	void OnWalkCompleted(const FInputActionValue& Value);
	void OnSprintTriggered(const FInputActionValue& Value);
	void OnSprintCompleted(const FInputActionValue& Value);
	// 切换旋转模式
	void OnSelectRotationMode1Triggered(const FInputActionValue& Value);
	void OnSelectRotationMode2Triggered(const FInputActionValue& Value);
	void OnAimTriggered(const FInputActionValue& Value);
	void OnAimCompleted(const FInputActionValue& Value);
	void OnCameraTriggered(const FInputActionValue& Value);
	void OnRagdollTriggered(const FInputActionValue& Value);

	// 下落时攀爬
	void BreakFall();

	// 布娃娃
	void RagdollStart();
	void RagdollEnd();

	// Utils
	float GetAnimCurveValue(FName CurveName) const;
	FVector GetPlayerMovementInput();
	EALSGait GetAllowedGait() const;
	EALSGait GetActualGait(EALSGait InGait) const;
	bool CanSprint() const;
	FALSMovementSettings GetTargetMovementSettings() const;
	float GetMappedSpeed() const;
	bool CanUpdateMovingRotation() const;
	float CalcGroundedRotationRate() const;
	EDrawDebugTrace::Type GetTraceDebugType(EDrawDebugTrace::Type TraceType) const;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Config)
	FALSMovementStateSettings MovementData;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Input)
	FALSInputActions InputActions;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Input)
	UInputMappingContext* DefaultMappingContext;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Camera)
	FALSCameraSettings CameraSettings;

	UPROPERTY(Transient)
	TObjectPtr<UALSBaseAnimInstance> MainAnimInstance;

	EALSMovementState MovementState;
	EALSMovementAction MovementAction;
	EALSRotationMode RotationMode;
	EALSRotationMode DesiredRotationMode = EALSRotationMode::LookingDirection;
	EALSGait Gait;
	EALSGait DesiredGait = EALSGait::Walking;
	EALSStance Stance;
	EALSStance DesiredStance = EALSStance::Standing;
	EALSViewMode ViewMode = EALSViewMode::ThirdPerson;

	FVector Acceleration;
	FVector PrevVelocity;

	float Speed;
	bool bIsMoving;
	FRotator LastVelocityRotation;

	float MovementInputAmount;
	bool bHasMovementInput;
	FRotator LastMovementInputRotation;

	float AimYawRate;
	float PreviousAimYaw;

	FALSMovementSettings CurMovementSettings;

	FRotator TargetRotation;
	FRotator InAirRotation;
	// 标识需要在落地时翻滚
	bool bBreakFall;
	FTimerHandle BreakFallTimerHandle;
	FTimerHandle BrakingFrictionFactorTimerHandle;

	// Camera
	FTransform SmoothedPivotTarget;
};
