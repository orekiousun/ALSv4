// Fill out your copyright notice in the Description page of Project Settings.


#include "ALSBaseCharacter.h"

#include "ALSv4/Controller/ALSBasePlayerController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "ALSv4/ALSBlueprintFunctionLibrary.h"
#include "ALSv4/AbilitySystem/ALSBaseAbilitySystemComponent.h"
#include "ALSv4/Anim/ALSBaseAnimInstance.h"
#include "ALSv4/Camera/ALSBasePlayerCameraManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"

class UEnhancedInputLocalPlayerSubsystem;

AALSBaseCharacter::AALSBaseCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	AbilitySystemComponent = CreateDefaultSubobject<UALSBaseAbilitySystemComponent>("AbilitySystemComponent");
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);
}

void AALSBaseCharacter::BeginPlay()
{
	Super::BeginPlay();
	OnBeginPlay();
}

void AALSBaseCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	if (GetWorld())
	{
		FTimerManager& TimerManager = GetWorld()->GetTimerManager();
		TimerManager.ClearTimer(BreakFallTimerHandle);
		TimerManager.ClearTimer(BrakingFrictionFactorTimerHandle);
	}
}

void AALSBaseCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	// 服务器初始化ASC入欧
	InitAbilitySystemComponent();
}

void AALSBaseCharacter::OnRep_Controller()
{
	Super::OnRep_Controller();
	// 客户端初始化ASC入口
	InitAbilitySystemComponent();
}

void AALSBaseCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	SetEssentialValues(DeltaTime);
	switch (MovementState)
	{
	case EALSMovementState::Grounded:
		UpdateCharacterMovement();
		UpdateGroundedRotation();
		break;
	case EALSMovementState::InAir:
		UpdateInAirRotation();
		break;
	case EALSMovementState::Ragdoll:
		RagdollUpdate();
		break;
	}
	CacheValues();
	DrawDebugShapes();
}

UAbilitySystemComponent* AALSBaseCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AALSBaseCharacter::InitAbilitySystemComponent()
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	AbilitySystemComponent->InitAbilityActorInfo(this, this);
	if (HasAuthority() && !bAbilitiesGranted)
	{
		for (int i = 0; i < AbilityConfig.AbilityInputBindings.Num(); ++i)
		{
			const FALSAbilityInputBinding& AbilityInputBinding = AbilityConfig.AbilityInputBindings[i];
			if (AbilityInputBinding.AbilityClass)
			{
				FGameplayAbilitySpec Spec = FGameplayAbilitySpec(AbilityInputBinding.AbilityClass, 1, i);
				AbilitySystemComponent->GiveAbility(Spec);
			}
		}
		bAbilitiesGranted = true;
	}
}

void AALSBaseCharacter::BindAbilityInput(UEnhancedInputComponent* EnhancedInputComponent)
{
	for (int32 i = 0; i < AbilityConfig.AbilityInputBindings.Num(); ++i)
	{
		const FALSAbilityInputBinding& AbilityInputBinding = AbilityConfig.AbilityInputBindings[i];
		if (!AbilityInputBinding.InputAction)
		{
			continue;
		}

		// 按下激活，松开释放；不要用 Triggered，它按住时每帧都会触发
		EnhancedInputComponent->BindAction(AbilityInputBinding.InputAction, ETriggerEvent::Started, this,
		                                   &AALSBaseCharacter::OnAbilityInputPressed, i);
		EnhancedInputComponent->BindAction(AbilityInputBinding.InputAction, ETriggerEvent::Completed, this,
		                                   &AALSBaseCharacter::OnAbilityInputReleased, i);
	}
}

void AALSBaseCharacter::OnAbilityInputPressed(const FInputActionValue& InputActionValue, int32 InputId)
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (!ASC || ASC->GetAvatarActor() == nullptr) // 客户端还没 Init 时直接丢掉
	{
		return;
	}

	ASC->AbilityLocalInputPressed(InputId);
}

void AALSBaseCharacter::OnAbilityInputReleased(const FInputActionValue& InputActionValue, int32 InputId)
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (!ASC || ASC->GetAvatarActor() == nullptr)
	{
		return;
	}

	ASC->AbilityLocalInputReleased(InputId);
}

void AALSBaseCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	// Add Input Mapping Context
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<
			UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInputComponent->BindAction(InputActions.MoveAction, ETriggerEvent::Triggered, this,
		                                   &AALSBaseCharacter::OnMoveTriggered);
		EnhancedInputComponent->BindAction(InputActions.LookAction, ETriggerEvent::Triggered, this,
		                                   &AALSBaseCharacter::OnLookTriggered);
		EnhancedInputComponent->BindAction(InputActions.JumpAction, ETriggerEvent::Triggered, this,
		                                   &AALSBaseCharacter::OnJumpTriggered);
		EnhancedInputComponent->BindAction(InputActions.JumpAction, ETriggerEvent::Completed, this,
		                                   &AALSBaseCharacter::OnJumpCompleted);
		EnhancedInputComponent->BindAction(InputActions.StanceAction, ETriggerEvent::Triggered, this,
		                                   &AALSBaseCharacter::OnStanceTriggered);
		EnhancedInputComponent->BindAction(InputActions.WalkAction, ETriggerEvent::Triggered, this,
		                                   &AALSBaseCharacter::OnWalkTriggered);
		EnhancedInputComponent->BindAction(InputActions.WalkAction, ETriggerEvent::Completed, this,
		                                   &AALSBaseCharacter::OnWalkCompleted);
		EnhancedInputComponent->BindAction(InputActions.SprintAction, ETriggerEvent::Triggered, this,
		                                   &AALSBaseCharacter::OnSprintTriggered);
		EnhancedInputComponent->BindAction(InputActions.SprintAction, ETriggerEvent::Completed, this,
		                                   &AALSBaseCharacter::OnSprintCompleted);
		EnhancedInputComponent->BindAction(InputActions.SelectionRotationMode1Action, ETriggerEvent::Triggered, this,
		                                   &AALSBaseCharacter::OnSelectRotationMode1Triggered);
		EnhancedInputComponent->BindAction(InputActions.SelectionRotationMode2Action, ETriggerEvent::Triggered, this,
		                                   &AALSBaseCharacter::OnSelectRotationMode2Triggered);
		EnhancedInputComponent->BindAction(InputActions.AimAction, ETriggerEvent::Triggered, this,
		                                   &AALSBaseCharacter::OnAimTriggered);
		EnhancedInputComponent->BindAction(InputActions.AimAction, ETriggerEvent::Completed, this,
		                                   &AALSBaseCharacter::OnAimCompleted);
		EnhancedInputComponent->BindAction(InputActions.CameraAction, ETriggerEvent::Triggered, this,
		                                   &AALSBaseCharacter::OnCameraTriggered);
		EnhancedInputComponent->BindAction(InputActions.RagdollAction, ETriggerEvent::Triggered, this,
		                                   &AALSBaseCharacter::OnRagdollTriggered);
		BindAbilityInput(EnhancedInputComponent);
	}
}

void AALSBaseCharacter::OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PrevMovementMode, PreviousCustomMode);
	if (UCharacterMovementComponent* MovementComp = GetCharacterMovement())
	{
		if (MovementComp->MovementMode == MOVE_Walking || MovementComp->MovementMode == MOVE_NavWalking)
		{
			SetMovementState(EALSMovementState::Grounded);
		}
		else if (MovementComp->MovementMode == MOVE_Falling)
		{
			SetMovementState(EALSMovementState::InAir);
		}
	}
}

void AALSBaseCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	OnStanceChanged(EALSStance::Crouching);
}

void AALSBaseCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	OnStanceChanged(EALSStance::Standing);
}

void AALSBaseCharacter::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();
	InAirRotation = Speed > 100.f ? LastVelocityRotation : GetActorRotation();
	OnJumped.Broadcast();
}

void AALSBaseCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	if (bBreakFall)
	{
		BreakFall();
	}
	else
	{
		if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
		{
			MoveComp->BrakingFrictionFactor = bHasMovementInput ? 0.5 : 3.0;
			if (GetWorld())
			{
				GetWorld()->GetTimerManager().ClearTimer(BrakingFrictionFactorTimerHandle);
				GetWorld()->GetTimerManager().SetTimer(BrakingFrictionFactorTimerHandle, [this]()
				{
					if (GetCharacterMovement())
					{
						GetCharacterMovement()->BrakingFrictionFactor = 0.f;
					}
				}, 0.5, false);
			}
		}
	}
}

void AALSBaseCharacter::CalcCamera(float DeltaTime, struct FMinimalViewInfo& OutResult)
{
	Super::CalcCamera(DeltaTime, OutResult);
	// APlayerCameraManager::UpdateViewTargetInternal调用过来，计算Camera
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController)
	{
		return;
	}

	AALSBasePlayerCameraManager* PlayerCameraManager = Cast<AALSBasePlayerCameraManager>(
		PlayerController->PlayerCameraManager);
	if (!PlayerCameraManager)
	{
		return;
	}

	FTransform PivotTarget = GetActorTransform();

	// 计算相机的Rotation
	FRotator CameraRotation = PlayerCameraManager->GetCameraRotation();
	FRotator ControlRotation = PlayerController->GetControlRotation();
	float LerpSpeed = PlayerCameraManager->GetCameraBehaviorCurveValue(TEXT("RotationLagSpeed"));
	FRotator TargetCameraRotation =
		UKismetMathLibrary::RInterpTo(CameraRotation, ControlRotation, DeltaTime, LerpSpeed);

	// 计算SmoothedPivotTarget
	FVector PivotLagSpeed;
	PivotLagSpeed.X = PlayerCameraManager->GetCameraBehaviorCurveValue(TEXT("PivotLagSpeed_X"));
	PivotLagSpeed.Y = PlayerCameraManager->GetCameraBehaviorCurveValue(TEXT("PivotLagSpeed_Y"));
	PivotLagSpeed.Z = PlayerCameraManager->GetCameraBehaviorCurveValue(TEXT("PivotLagSpeed_Z"));
	FVector SmoothedPivotTargetLocation = UALSBlueprintFunctionLibrary::CalcAxisIndependentLag(
		SmoothedPivotTarget.GetLocation(), PivotTarget.GetLocation(), TargetCameraRotation, PivotLagSpeed, DeltaTime);
	SmoothedPivotTarget = UKismetMathLibrary::MakeTransform(SmoothedPivotTargetLocation, PivotTarget.Rotator(),
	                                                        FVector::OneVector);

	// 根据偏移叠加计算PivotLocation
	FVector ForwardOffset_Pivot = UKismetMathLibrary::GetForwardVector(
		SmoothedPivotTarget.Rotator()) * PlayerCameraManager->GetCameraBehaviorCurveValue(TEXT("PivotOffset_X"));
	FVector RightOffset_Pivot = UKismetMathLibrary::GetRightVector(
		SmoothedPivotTarget.Rotator()) * PlayerCameraManager->GetCameraBehaviorCurveValue(TEXT("PivotOffset_Y"));
	FVector UpOffset_Pivot = UKismetMathLibrary::GetUpVector(
		SmoothedPivotTarget.Rotator()) * PlayerCameraManager->GetCameraBehaviorCurveValue(TEXT("PivotOffset_Z"));
	FVector PivotLocation = SmoothedPivotTarget.GetLocation() + ForwardOffset_Pivot + RightOffset_Pivot +
		UpOffset_Pivot;

	// 叠加偏移计算TargetCameraLocation
	FVector ForwardOffset_Camera = UKismetMathLibrary::GetForwardVector(TargetCameraRotation) *
		PlayerCameraManager->GetCameraBehaviorCurveValue(TEXT("CameraOffset_X"));
	FVector RightOffset_Camera = UKismetMathLibrary::GetRightVector(TargetCameraRotation) *
		PlayerCameraManager->GetCameraBehaviorCurveValue(TEXT("CameraOffset_Y"));
	FVector UpOffset_Camera = UKismetMathLibrary::GetUpVector(TargetCameraRotation) *
		PlayerCameraManager->GetCameraBehaviorCurveValue(TEXT("CameraOffset_Z"));
	FVector TargetCameraLocation = PivotLocation + ForwardOffset_Camera + RightOffset_Camera + UpOffset_Camera;

	// 检测相机与角色位置之间的障碍物，以调整相机位置
	TArray<AActor*> ActorsToIgnore;
	FHitResult Hit;
	UKismetSystemLibrary::SphereTraceSingle(
		this,
		GetActorLocation(),
		TargetCameraLocation,
		CameraSettings.TraceRadius,
		ETraceTypeQuery::TraceTypeQuery1,
		false,
		ActorsToIgnore,
		GetTraceDebugType(EDrawDebugTrace::Type::ForOneFrame),
		Hit,
		true
	);
	// 检测到了碰撞，调整TargetCameraLocation
	if (Hit.bBlockingHit && !Hit.bStartPenetrating)
	{
		// 这里我的理解是Hit.TraceEnd就是TargetCameraLocation，所以TargetCameraLocation就是Hit.Location
		TargetCameraLocation = Hit.Location - Hit.TraceEnd + TargetCameraLocation;
	}

	// 最后再根据相机曲线的Weight_FirstPerson插值
	float Weight_FirstPerson = PlayerCameraManager->GetCameraBehaviorCurveValue(TEXT("Weight_FirstPerson"));
	FVector FPTarget = GetMesh() ? GetMesh()->GetSocketLocation(FName("FP_Camera")) : FVector::ZeroVector;
	FTransform TargetTransform = UKismetMathLibrary::MakeTransform(TargetCameraLocation, TargetCameraRotation,
	                                                               FVector::OneVector);
	FTransform FPTransform = UKismetMathLibrary::MakeTransform(FPTarget, TargetCameraRotation, FVector::OneVector);
	FTransform OutTransform = UKismetMathLibrary::TLerp(TargetTransform, FPTransform, Weight_FirstPerson);

	// 写入最终结果
	OutResult.Location = OutTransform.GetLocation();
	OutResult.Rotation = OutTransform.Rotator();
	OutResult.FOV = UKismetMathLibrary::Lerp(CameraSettings.ThirdPersonFOV, CameraSettings.FirstPersonFOV,
	                                         Weight_FirstPerson);
}

void AALSBaseCharacter::SetMovementState(EALSMovementState NewMovementState)
{
	IALSCharacterInterface::SetMovementState(NewMovementState);
	if (NewMovementState == MovementState)
	{
		return;
	}
	OnMovementStateChanged(NewMovementState);
}

void AALSBaseCharacter::SetMovementAction(EALSMovementAction NewMovementAction)
{
	IALSCharacterInterface::SetMovementAction(NewMovementAction);
	if (NewMovementAction == MovementAction)
	{
		return;
	}
	OnMovementActionChanged(NewMovementAction);
}

void AALSBaseCharacter::SetRotationMode(EALSRotationMode NewRotationMode)
{
	IALSCharacterInterface::SetRotationMode(NewRotationMode);
	if (NewRotationMode == RotationMode)
	{
		return;
	}
	OnRotationModeChanged(NewRotationMode);
}

void AALSBaseCharacter::SetGait(EALSGait NewGait)
{
	IALSCharacterInterface::SetGait(NewGait);
	if (NewGait == Gait)
	{
		return;
	}
	OnGaitChanged(NewGait);
}

void AALSBaseCharacter::SetViewMode(EALSViewMode NewViewMode)
{
	IALSCharacterInterface::SetViewMode(NewViewMode);
	if (NewViewMode == ViewMode)
	{
		return;
	}
	OnViewModeChanged(NewViewMode);
}

void AALSBaseCharacter::GetEssentialValues(FVector& OutVelocity, FVector& OutAcceleration, FVector& OutMovementInput,
                                           bool& bOutIsMoving, bool& bOutHasMovementInput, float& OutSpeed,
                                           float& OutMovementInputAmount,
                                           FRotator& OutAimingRotation, float& OutAimYawRate)
{
	IALSCharacterInterface::GetEssentialValues(OutVelocity, OutAcceleration, OutMovementInput, bOutIsMoving,
	                                           bOutHasMovementInput, OutSpeed,
	                                           OutMovementInputAmount, OutAimingRotation, OutAimYawRate);
	OutVelocity = GetVelocity();
	OutAcceleration = Acceleration;
	OutMovementInput = GetCharacterMovement() ? GetCharacterMovement()->GetCurrentAcceleration() : FVector();
	bOutIsMoving = bIsMoving;
	bOutHasMovementInput = bHasMovementInput;
	OutSpeed = Speed;
	OutMovementInputAmount = MovementInputAmount;
	OutAimingRotation = GetControlRotation();
	OutAimYawRate = AimYawRate;
}

void AALSBaseCharacter::GetCurrentStates(EMovementMode& OutPawnMovementMode, EALSMovementState& OutMovementState,
                                         EALSMovementAction& OutMovementAction,
                                         EALSRotationMode& OutRotationMode,
                                         EALSGait& OutGait, EALSStance& OutStance, EALSViewMode& OutViewMode)
{
	IALSCharacterInterface::GetCurrentStates(OutPawnMovementMode, OutMovementState,
	                                         OutMovementAction, OutRotationMode, OutGait,
	                                         OutStance, OutViewMode);
	if (GetCharacterMovement()) OutPawnMovementMode = GetCharacterMovement()->MovementMode;
	OutMovementState = MovementState;
	OutMovementAction = MovementAction;
	OutRotationMode = RotationMode;
	OutGait = Gait;
	OutStance = Stance;
	OutViewMode = ViewMode;
}

void AALSBaseCharacter::OnBeginPlay()
{
	// 缓存MainAnimInstance
	if (USkeletalMeshComponent* TempMesh = GetMesh())
	{
		TempMesh->AddTickPrerequisiteActor(this);
		MainAnimInstance = Cast<UALSBaseAnimInstance>(TempMesh->GetAnimInstance());
	}

	// 初始化状态值，下面的几个值都有默认值
	OnGaitChanged(DesiredGait);
	OnRotationModeChanged(DesiredRotationMode);
	OnViewModeChanged(ViewMode);
	switch (DesiredStance)
	{
	case EALSStance::Standing:
		UnCrouch();
		break;
	case EALSStance::Crouching:
		Crouch();
		break;
	}

	// 更新旋转
	FRotator ActorRotation = GetActorRotation();
	TargetRotation = ActorRotation;
	LastVelocityRotation = ActorRotation;
	LastMovementInputRotation = ActorRotation;
}

void AALSBaseCharacter::SetEssentialValues(float DeltaTime)
{
	// 1.计算加速度
	FVector Velocity = GetVelocity();
	Acceleration = (Velocity - PrevVelocity) / DeltaTime;

	// 2.计算Speed，bIsMoving，LastVelocityRotation
	FVector HorizontalVelocity(Velocity.X, Velocity.Y, 0.f);
	Speed = UKismetMathLibrary::VSize(HorizontalVelocity);
	bIsMoving = Speed > 1.0f;
	if (bIsMoving)
	{
		LastVelocityRotation = UKismetMathLibrary::Conv_VectorToRotator(Velocity);
	}

	// 3.计算MovementInputAmount、bHasMovementInput、LastMovementInputRotation
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		FVector CurAcceleration = MoveComp->GetCurrentAcceleration();
		MovementInputAmount = UKismetMathLibrary::VSize(CurAcceleration) / MoveComp->GetMaxAcceleration();
		bHasMovementInput = MovementInputAmount > 0;
		if (bHasMovementInput)
		{
			LastMovementInputRotation = UKismetMathLibrary::Conv_VectorToRotator(CurAcceleration);
		}
	}

	// 4.计算AimYawRate（用当前的Yaw和上一帧Yaw的差值除以时间，相当于计算Yaw变化的速度）
	AimYawRate = UKismetMathLibrary::Abs((GetControlRotation().Yaw - PreviousAimYaw) / DeltaTime);
}

void AALSBaseCharacter::CacheValues()
{
	PrevVelocity = GetVelocity();
	PreviousAimYaw = GetControlRotation().Yaw;
}

void AALSBaseCharacter::DrawDebugShapes()
{
}

void AALSBaseCharacter::UpdateCharacterMovement()
{
	EALSGait AllowedGait = GetAllowedGait();
	EALSGait ActualGait = GetActualGait(AllowedGait);
	if (ActualGait != Gait)
	{
		SetGait(ActualGait);
	}
	UpdateDynamicMovementSettings(AllowedGait);
}

void AALSBaseCharacter::UpdateDynamicMovementSettings(EALSGait InGait)
{
	CurMovementSettings = GetTargetMovementSettings();
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		switch (InGait)
		{
		case EALSGait::Walking:
			MoveComp->MaxWalkSpeed = CurMovementSettings.WalkSpeed;
			MoveComp->MaxWalkSpeedCrouched = CurMovementSettings.WalkSpeed;
			break;
		case EALSGait::Running:
			MoveComp->MaxWalkSpeed = CurMovementSettings.RunSpeed;
			MoveComp->MaxWalkSpeedCrouched = CurMovementSettings.RunSpeed;
			break;
		case EALSGait::Sprinting:
			MoveComp->MaxWalkSpeed = CurMovementSettings.SprintSpeed;
			MoveComp->MaxWalkSpeedCrouched = CurMovementSettings.SprintSpeed;
			break;
		}

		// 根据当前速度决定步态，根据步态写入MovementComp参数
		if (CurMovementSettings.MovementCurve)
		{
			FVector CurveValue = CurMovementSettings.MovementCurve->GetVectorValue(GetMappedSpeed());
			MoveComp->MaxAcceleration = CurveValue.X;
			MoveComp->BrakingDecelerationWalking = CurveValue.Y;
			MoveComp->GroundFriction = CurveValue.Z;
		}
	}
}

void AALSBaseCharacter::UpdateGroundedRotation()
{
	switch (MovementAction)
	{
	case EALSMovementAction::None:
		if (CanUpdateMovingRotation())
		{
			switch (RotationMode)
			{
			case EALSRotationMode::VelocityDirection:
				// 插值到速度方向，只保留Yaw
				SmoothCharacterRotation(FRotator(0.f, LastVelocityRotation.Yaw, 0.f), 800.f,
				                        CalcGroundedRotationRate());
				break;
			case EALSRotationMode::LookingDirection:
				switch (Gait)
				{
				case EALSGait::Walking:
				case EALSGait::Running:
					{
						// 插值到Controller方向
						float AnimYawOffset = GetAnimCurveValue(TEXT("YawOffset"));
						SmoothCharacterRotation(FRotator(0.f, GetControlRotation().Yaw + AnimYawOffset, 0.f),
						                        500.f,
						                        CalcGroundedRotationRate());
						break;
					}
				case EALSGait::Sprinting:
					// 冲刺还是插值到速度方向
					SmoothCharacterRotation(FRotator(0.f, LastVelocityRotation.Yaw, 0.f), 500.f,
					                        CalcGroundedRotationRate());
					break;
				}
				break;
			case EALSRotationMode::Aiming:
				// 插值到Controller方向
				SmoothCharacterRotation(FRotator(0.f, GetControlRotation().Yaw, 0.f), 1000.f, 20.f);
				break;
			}
		}
		else
		{
			// 第一人称或者瞄准模式下，如控制器的Yaw和角色自身的Yaw相差过大，需要纠正在合理范围内
			if (ViewMode == EALSViewMode::FirstPerson || RotationMode == EALSRotationMode::Aiming)
			{
				LimitRotation(-100.f, 100.f, 20.f);
			}
			// 应用动画曲线中的旋转值
			// NOTE：动画中会计算旋转角度并设置进RotationAmount中，这里再通过RotationAmount来调整实际胶囊体的旋转
			float TargetYaw = UGameplayStatics::GetWorldDeltaSeconds(this) * 30 * GetAnimCurveValue(
				TEXT("RotationAmount"));
			if (UKismetMathLibrary::Abs(TargetYaw) > 0.001)
			{
				AddActorWorldRotation(FRotator(0.f, TargetYaw, 0.f));
				TargetRotation = GetActorRotation();
			}
		}
		break;
	}
}

void AALSBaseCharacter::UpdateInAirRotation()
{
	switch (RotationMode)
	{
	case EALSRotationMode::VelocityDirection:
	case EALSRotationMode::LookingDirection:
		SmoothCharacterRotation(FRotator(0.f, InAirRotation.Yaw, 0.f), 0.f, 5.f);
		break;
	case EALSRotationMode::Aiming:
		SmoothCharacterRotation(FRotator(0.f, GetControlRotation().Yaw, 0.f), 0.f, 5.f);
		InAirRotation = GetActorRotation();
		break;
	}
}

void AALSBaseCharacter::SmoothCharacterRotation(FRotator InRotation, float TargetInterpSpeed, float ActorInterpSpeed)
{
	float DeltaTime = UGameplayStatics::GetWorldDeltaSeconds(this);
	// 先将当前的目标旋转插值到新的目标旋转，刷新目标旋转的值
	TargetRotation = UKismetMathLibrary::RInterpTo_Constant(TargetRotation, InRotation, DeltaTime, TargetInterpSpeed);
	// 再将角色当前的旋转向目标旋转插值
	FRotator ActorRotation = UKismetMathLibrary::RInterpTo(GetActorRotation(), TargetRotation, DeltaTime,
	                                                       ActorInterpSpeed);
	SetActorRotation(ActorRotation);
}

void AALSBaseCharacter::LimitRotation(float AimYawMin, float AimYawMax, float InterpSpeed)
{
	FRotator ControlRotation = GetControlRotation();
	FRotator ActorRotation = GetActorRotation();
	// 计算ControlRotation和ActorRotation的差值
	FRotator DeltaRotation = UKismetMathLibrary::NormalizedDeltaRotator(ControlRotation, ActorRotation);
	// 如果当前ControlRotation和ActorRotation的Yaw不在限制的范围里面，就要旋转到范围中去
	if (!UKismetMathLibrary::InRange_FloatFloat(DeltaRotation.Yaw, AimYawMin, AimYawMax))
	{
		float TargetYaw = DeltaRotation.Yaw > 0 ? ControlRotation.Yaw + AimYawMin : ControlRotation.Yaw + AimYawMax;
		SmoothCharacterRotation(FRotator(0.f, TargetYaw, 0.f), 0.f, InterpSpeed);
	}
}

void AALSBaseCharacter::RagdollUpdate()
{
}

void AALSBaseCharacter::OnMovementStateChanged(EALSMovementState NewMovementState)
{
	MovementState = NewMovementState;
	switch (MovementState)
	{
	case EALSMovementState::InAir:
		switch (MovementAction)
		{
		case EALSMovementAction::None:
			{
				InAirRotation = GetActorRotation();
				if (Stance == EALSStance::Crouching)
				{
					UnCrouch();
				}
				break;
			}
		case EALSMovementAction::Rolling:
			RagdollStart();
			break;
		}
		break;
	}
}

void AALSBaseCharacter::OnMovementActionChanged(EALSMovementAction NewMovementAction)
{
	EALSMovementAction PrevMovementAction = MovementAction;
	MovementAction = NewMovementAction;
	if (MovementAction == EALSMovementAction::Rolling)
	{
		// 翻滚时需要蹲下
		Crouch();
	}
	if (PrevMovementAction == EALSMovementAction::Rolling)
	{
		switch (DesiredStance)
		{
		case EALSStance::Standing:
			UnCrouch();
			break;
		case EALSStance::Crouching:
			Crouch();
			break;
		}
	}
}

void AALSBaseCharacter::OnRotationModeChanged(EALSRotationMode NewRotationMode)
{
	RotationMode = NewRotationMode;
	// 第一人称不能用VelocityDirection，需要将第一人称修正为第三人称
	if (ViewMode == EALSViewMode::FirstPerson && RotationMode == EALSRotationMode::VelocityDirection)
	{
		SetViewMode(EALSViewMode::ThirdPerson);
	}
}

void AALSBaseCharacter::OnGaitChanged(EALSGait NewGait)
{
	Gait = NewGait;
}

void AALSBaseCharacter::OnStanceChanged(EALSStance NewStance)
{
	Stance = NewStance;
}

void AALSBaseCharacter::OnViewModeChanged(EALSViewMode NewViewMode)
{
	ViewMode = NewViewMode;
	switch (ViewMode)
	{
	case EALSViewMode::ThirdPerson:
		if (RotationMode == EALSRotationMode::VelocityDirection || RotationMode ==
			EALSRotationMode::LookingDirection)
		{
			SetRotationMode(DesiredRotationMode);
		}
		break;
	case EALSViewMode::FirstPerson:
		if (RotationMode == EALSRotationMode::VelocityDirection)
		{
			SetRotationMode(EALSRotationMode::LookingDirection);
		}
		break;
	}
}

void AALSBaseCharacter::OnMoveTriggered(const FInputActionValue& Value)
{
	if (MovementState == EALSMovementState::Grounded || MovementState == EALSMovementState::InAir)
	{
		FVector2D InputVector = Value.Get<FVector2D>();
		FRotator Rot = FRotator(0.f, GetControlRotation().Yaw, 0.f);
		AddMovementInput(UKismetMathLibrary::GetForwardVector(Rot), InputVector.Y);
		AddMovementInput(UKismetMathLibrary::GetRightVector(Rot), InputVector.X);
	}
}

void AALSBaseCharacter::OnLookTriggered(const FInputActionValue& Value)
{
	FVector2D InputVector = Value.Get<FVector2D>();
	AddControllerPitchInput(InputVector.Y);
	AddControllerYawInput(InputVector.X);
}

void AALSBaseCharacter::OnJumpTriggered(const FInputActionValue& Value)
{
	// 只有在MovementAction为None时才能跳起
	if (MovementAction != EALSMovementAction::None)
	{
		return;
	}

	switch (MovementState)
	{
	case EALSMovementState::Grounded:
		// 如果是站立就跳起，如果是蹲下就回到站立
		switch (Stance)
		{
		case EALSStance::Standing:
			Jump();
			break;
		case EALSStance::Crouching:
			UnCrouch();
			break;
		}
		break;
	case EALSMovementState::Ragdoll:
		RagdollStart();
		break;
	}
}

void AALSBaseCharacter::OnJumpCompleted(const FInputActionValue& Value)
{
	StopJumping();
}

void AALSBaseCharacter::OnStanceTriggered(const FInputActionValue& Value)
{
	// 单击切换站立和下蹲
	switch (MovementState)
	{
	case EALSMovementState::Grounded:
		switch (Stance)
		{
		case EALSStance::Standing:
			DesiredStance = EALSStance::Crouching;
			Crouch();
			break;
		case EALSStance::Crouching:
			DesiredStance = EALSStance::Standing;
			UnCrouch();
			break;
		}
		break;
	case EALSMovementState::InAir:
		// 在空中单击了下蹲，短时间内需要在着地时翻滚
		if (GetWorld())
		{
			bBreakFall = true;
			// 这里延迟0.4s后将bBreakFall改回来，避免在空中只要按了下蹲过了很长时间后仍然翻滚
			FTimerManager& TimerManager = GetWorld()->GetTimerManager();
			TimerManager.ClearTimer(BreakFallTimerHandle);
			TimerManager.SetTimer(
				BreakFallTimerHandle, [this]() { bBreakFall = false; }, 0.4, false);
		}
		break;
	}
}

void AALSBaseCharacter::OnWalkTriggered(const FInputActionValue& Value)
{
	// 切换移动模式
	DesiredGait = EALSGait::Running;
}

void AALSBaseCharacter::OnWalkCompleted(const FInputActionValue& Value)
{
	DesiredGait = EALSGait::Walking;
}

void AALSBaseCharacter::OnSprintTriggered(const FInputActionValue& Value)
{
	DesiredGait = EALSGait::Sprinting;
}

void AALSBaseCharacter::OnSprintCompleted(const FInputActionValue& Value)
{
	DesiredGait = EALSGait::Walking;
}

void AALSBaseCharacter::OnSelectRotationMode1Triggered(const FInputActionValue& Value)
{
	DesiredRotationMode = EALSRotationMode::VelocityDirection;
	SetRotationMode(DesiredRotationMode);
}

void AALSBaseCharacter::OnSelectRotationMode2Triggered(const FInputActionValue& Value)
{
	DesiredRotationMode = EALSRotationMode::LookingDirection;
	SetRotationMode(DesiredRotationMode);
}

void AALSBaseCharacter::OnAimTriggered(const FInputActionValue& Value)
{
	SetRotationMode(EALSRotationMode::Aiming);
}

void AALSBaseCharacter::OnAimCompleted(const FInputActionValue& Value)
{
	switch (ViewMode)
	{
	case EALSViewMode::ThirdPerson:
		SetRotationMode(DesiredRotationMode);
		break;
	case EALSViewMode::FirstPerson:
		SetRotationMode(EALSRotationMode::LookingDirection);
		break;
	}
}

void AALSBaseCharacter::OnCameraTriggered(const FInputActionValue& Value)
{
	// TODO: 切镜头后面再处理
}

void AALSBaseCharacter::OnRagdollTriggered(const FInputActionValue& Value)
{
	switch (MovementState)
	{
	case EALSMovementState::None:
	case EALSMovementState::Grounded:
	case EALSMovementState::InAir:
	case EALSMovementState::Mantling:
		RagdollStart();
		break;
	case EALSMovementState::Ragdoll:
		RagdollEnd();
		break;
	}
}

void AALSBaseCharacter::BreakFall()
{
	// TODO: 待实现，播放蒙太奇
	if (MainAnimInstance)
	{
	}
}

void AALSBaseCharacter::RagdollStart()
{
	// TODO: 待实现
}

void AALSBaseCharacter::RagdollEnd()
{
	// TODO: 待实现
}

float AALSBaseCharacter::GetAnimCurveValue(FName CurveName) const
{
	if (MainAnimInstance)
	{
		return MainAnimInstance->GetCurveValue(CurveName);
	}
	return 0.f;
}

FVector AALSBaseCharacter::GetPlayerMovementInput()
{
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
	{
		FRotator ControlHorizontal = FRotator(0.f, GetControlRotation().Yaw, 0.f);
		FVector2D InputVector = EnhancedInputComponent->GetBoundActionValue(InputActions.MoveAction).Get<FVector2D>();
		FVector ControlForwardWithInput = UKismetMathLibrary::GetForwardVector(ControlHorizontal) * InputVector.Y;
		FVector ControlRightWithInput = UKismetMathLibrary::GetRightVector(ControlHorizontal) * InputVector.X;
		return UKismetMathLibrary::Normal(ControlForwardWithInput + ControlRightWithInput, 0.001);
	}
	return FVector::ZeroVector;
}

EALSGait AALSBaseCharacter::GetAllowedGait() const
{
	if (Stance == EALSStance::Standing && (RotationMode == EALSRotationMode::VelocityDirection || RotationMode ==
		EALSRotationMode::LookingDirection))
	{
		// 站立姿态且不瞄准
		switch (DesiredGait)
		{
		case EALSGait::Walking:
			return EALSGait::Walking;
		case EALSGait::Running:
			return EALSGait::Running;
		case EALSGait::Sprinting:
			return CanSprint() ? EALSGait::Sprinting : EALSGait::Running;
		}
	}
	else if (Stance == EALSStance::Crouching && RotationMode == EALSRotationMode::Aiming)
	{
		// 蹲下瞄准时不允许冲刺
		return (DesiredGait == EALSGait::Walking || DesiredGait == EALSGait::Running)
			       ? EALSGait::Walking
			       : EALSGait::Running;
	}
	return EALSGait::Walking;
}

EALSGait AALSBaseCharacter::GetActualGait(EALSGait InGait) const
{
	// 根据当前速度计算一下实际的步态
	float WalkSpeed = CurMovementSettings.WalkSpeed;
	float RunSpeed = CurMovementSettings.RunSpeed;
	if (Speed >= RunSpeed + 10)
	{
		return InGait == EALSGait::Sprinting ? EALSGait::Sprinting : EALSGait::Running;
	}
	else if (Speed >= WalkSpeed + 10)
	{
		return EALSGait::Running;
	}
	else
	{
		return EALSGait::Walking;
	}
}

bool AALSBaseCharacter::CanSprint() const
{
	if (!bHasMovementInput)
	{
		return false;
	}

	switch (RotationMode)
	{
	case EALSRotationMode::VelocityDirection:
		// 速度方向需要满足输入足够大
		return MovementInputAmount > 0.9;
	case EALSRotationMode::LookingDirection:
		if (UCharacterMovementComponent* MovementComp = GetCharacterMovement())
		{
			FRotator VelocityRotation =
				UKismetMathLibrary::Conv_VectorToRotator(MovementComp->GetCurrentAcceleration());
			FRotator ControlRotation = GetControlRotation();
			FRotator DeltaRotation = UKismetMathLibrary::NormalizedDeltaRotator(VelocityRotation, ControlRotation);
			// 需满足速度方向与控制器方向的Yaw差值小于一定值才能冲刺
			return MovementInputAmount > 0.9 && UKismetMathLibrary::Abs(DeltaRotation.Yaw) < 50.f;
		}
		break;
	case EALSRotationMode::Aiming:
		return false;
	}
	return false;
}

FALSMovementSettings AALSBaseCharacter::GetTargetMovementSettings() const
{
	switch (RotationMode)
	{
	case EALSRotationMode::VelocityDirection:
		return Stance == EALSStance::Standing
			       ? MovementData.VelocityDirection.Standing
			       : MovementData.VelocityDirection.Crouching;
	case EALSRotationMode::LookingDirection:
		return Stance == EALSStance::Standing
			       ? MovementData.LookingDirection.Standing
			       : MovementData.LookingDirection.Crouching;
	case EALSRotationMode::Aiming:
		return Stance == EALSStance::Standing
			       ? MovementData.Aiming.Standing
			       : MovementData.Aiming.Crouching;
	}
	return FALSMovementSettings();
}

float AALSBaseCharacter::GetMappedSpeed() const
{
	float WalkSpeed = CurMovementSettings.WalkSpeed;
	float RunSpeed = CurMovementSettings.RunSpeed;
	float SprintSpeed = CurMovementSettings.SprintSpeed;
	if (Speed > RunSpeed)
	{
		return UKismetMathLibrary::MapRangeClamped(Speed, RunSpeed, SprintSpeed, 2, 3);
	}
	else if (Speed > WalkSpeed)
	{
		return UKismetMathLibrary::MapRangeClamped(Speed, WalkSpeed, RunSpeed, 1, 2);
	}
	else
	{
		return UKismetMathLibrary::MapRangeClamped(Speed, 0, WalkSpeed, 0, 1);
	}
}

bool AALSBaseCharacter::CanUpdateMovingRotation() const
{
	return ((bIsMoving && bHasMovementInput) || Speed > 150.f) && !HasAnyRootMotion();
}

float AALSBaseCharacter::CalcGroundedRotationRate() const
{
	if (CurMovementSettings.RotationRateCurve)
	{
		float ClampedAimYawRate = UKismetMathLibrary::MapRangeClamped(AimYawRate, 0, 300, 1, 3);
		return ClampedAimYawRate * CurMovementSettings.RotationRateCurve->GetFloatValue(GetMappedSpeed());
	}
	return 0.f;
}

EDrawDebugTrace::Type AALSBaseCharacter::GetTraceDebugType(EDrawDebugTrace::Type TraceType) const
{
	if (IALSControllerInterface* Interface = GetController<IALSControllerInterface>())
	{
		if (Interface->GetShowTraces())
		{
			return TraceType;
		}
	}

	return EDrawDebugTrace::Type::None;
}
