// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/KnightAnimInstance.h"
#include "Character/KnightCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"

UKnightAnimInstance::UKnightAnimInstance()
{
}

void UKnightAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	KnightCharacter = Cast<AKnightCharacter>(TryGetPawnOwner());
	CharacterMovement = KnightCharacter ? KnightCharacter->GetCharacterMovement() : nullptr;
}

void UKnightAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	
	if (!IsValid(KnightCharacter)) return;
	 
	GroundSpeed = UKismetMathLibrary::VSizeXY(CharacterMovement->Velocity);;
	bShouldMove = CharacterMovement->GetCurrentAcceleration().SizeSquared() && GroundSpeed > 3.0f;
	IsFalling = CharacterMovement->IsFalling();
}
