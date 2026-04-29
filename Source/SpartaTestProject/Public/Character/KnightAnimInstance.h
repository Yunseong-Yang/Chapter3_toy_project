// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "KnightAnimInstance.generated.h"

class UCharacterMovementComponent;
class AKnightCharacter;

UCLASS()
class SPARTATESTPROJECT_API UKnightAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
	
public:
	UKnightAnimInstance();

	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	
	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	TObjectPtr<AKnightCharacter> KnightCharacter;
	
	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	TObjectPtr<UCharacterMovementComponent> CharacterMovement;
	
	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	float GroundSpeed;
	
	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	bool bShouldMove;
	
	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	bool IsFalling;
};
