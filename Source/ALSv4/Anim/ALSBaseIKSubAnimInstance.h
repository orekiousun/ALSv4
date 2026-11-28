// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ALSBaseSubAnimInstance.h"
#include "ALSBaseIKSubAnimInstance.generated.h"

/**
 * 
 */
UCLASS()
class ALSV4_API UALSBaseIKSubAnimInstance : public UALSBaseSubAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	virtual void UpdateLayerValue() override;

	void UpdateFootIK();
	void SetFootLocking(FName EnableFootIKCurve, FName FootLockCurve, FName IKFootBone, float& CurFootLockAlpha,
	                    FVector& CurFootLockLocation, FRotator& CurFootLockRotation);
	void SetFootLockOffset(FVector& LocalLocation, FRotator& LocalRotation);
	void SetFootOffset(FName EnableFootIKCurve, FName IKFootBone, FName RootBone, FVector& CurLocationTarget,
	                   FVector& CurLocationOffset, FRotator& CurRotationOffset);
	void SetPelvisIKOffset(FVector FootOffsetLTarget, FVector FootOffsetRTarget);
	void ResetIKOffset();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|FootIK")
	FALSFootIKSettings FootIKSettings;

	// LayerValues
	UPROPERTY(BlueprintReadOnly)
	float Enable_HandIK_L;
	UPROPERTY(BlueprintReadOnly)
	float Enable_HandIK_R;

	//Foot IK
	UPROPERTY(BlueprintReadOnly)
	float FootLock_L_Alpha;
	UPROPERTY(BlueprintReadOnly)
	float FootLock_R_Alpha;
	UPROPERTY(BlueprintReadOnly)
	FVector FootLock_L_Location;
	UPROPERTY(BlueprintReadOnly)
	FVector FootLock_R_Location;
	UPROPERTY(BlueprintReadOnly)
	FRotator FootLock_L_Rotation;
	UPROPERTY(BlueprintReadOnly)
	FRotator FootLock_R_Rotation;
	UPROPERTY(BlueprintReadOnly)
	FVector FootOffset_L_Location;
	UPROPERTY(BlueprintReadOnly)
	FVector FootOffset_R_Location;
	UPROPERTY(BlueprintReadOnly)
	FRotator FootOffset_L_Rotation;
	UPROPERTY(BlueprintReadOnly)
	FRotator FootOffset_R_Rotation;
	UPROPERTY(BlueprintReadOnly)
	FVector PelvisOffset;
	UPROPERTY(BlueprintReadOnly)
	float PelvisAlpha;
};
