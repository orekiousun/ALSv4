// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ALSBaseSubAnimInstance.h"
#include "ALSBaseAbilitySubAnimInstance.generated.h"

/**
 * 
 */
UCLASS()
class ALSV4_API UALSBaseAbilitySubAnimInstance : public UALSBaseSubAnimInstance
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly)
	bool bBlendUpperBody;
};
