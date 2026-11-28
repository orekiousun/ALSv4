// Fill out your copyright notice in the Description page of Project Settings.


#include "ALSBaseAnimInstance.h"

#include "ALSv4/ALSBlueprintFunctionLibrary.h"
#include "ALSv4/Controller/ALSControllerInterface.h"
#include "KismetAnimationLibrary.h"
#include "SequenceEvaluatorLibrary.h"
#include "ALSv4/Character/ALSBaseCharacter.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"

class IALSControllerInterface;
class AALSBasePlayerController;

void UALSBaseAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	Character = Cast<AALSBaseCharacter>(TryGetPawnOwner());
}

void UALSBaseAnimInstance::NativeUninitializeAnimation()
{
	Character = nullptr;
	Super::NativeUninitializeAnimation();
}

void UALSBaseAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	DeltaTime = DeltaSeconds;
	if (!IsValid(Character))
	{
		return;
	}

	UpdateCharacterInfo();
	UpdateAimingValues();
	UpdateLayerValue();
}

EDrawDebugTrace::Type UALSBaseAnimInstance::GetTraceDebugType(EDrawDebugTrace::Type TraceType) const
{
	if (!Character)
	{
		return EDrawDebugTrace::Type::None;
	}

	if (IALSControllerInterface* Interface = Character->GetController<IALSControllerInterface>())
	{
		if (Interface->GetShowTraces())
		{
			return TraceType;
		}
	}

	return EDrawDebugTrace::Type::None;
}

void UALSBaseAnimInstance::UpdateCharacterInfo()
{
	IALSCharacterInterface* CharacterInterface = Cast<IALSCharacterInterface>(Character);
	if (!CharacterInterface)
	{
		return;
	}

	CharacterInterface->GetEssentialValues(Velocity, Acceleration, MovementInput, bIsMoving, bHasMovementInput, Speed,
	                                       MovementInputAmount, AimingRotation, AimYawRate);
	EMovementMode PawnMovementMode;
	CharacterInterface->GetCurrentStates(PawnMovementMode, MovementState, MovementAction, RotationMode, Gait, Stance,
	                                     ViewMode);
}


void UALSBaseAnimInstance::UpdateLayerValue()
{
}

void UALSBaseAnimInstance::UpdateAimingValues()
{
	// 计算控制器旋转和当前角色旋转的差值，计算AimingAngle和SmoothedAimingAngle
	FRotator AimingDeltaRotation = UKismetMathLibrary::NormalizedDeltaRotator(
		AimingRotation, Character->GetActorRotation());
	AimingAngle = FVector2D(AimingDeltaRotation.Yaw, AimingDeltaRotation.Pitch);
}
