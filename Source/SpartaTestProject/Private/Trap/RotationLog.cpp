// Fill out your copyright notice in the Description page of Project Settings.


#include "Trap/RotationLog.h"

#include "Character/KnightCharacter.h"
#include "GameFramework/RotatingMovementComponent.h"
#include "Utills/CollisionUtill.h"

ARotationLog::ARotationLog()
{
	PrimaryActorTick.bCanEverTick = true;
	
	RotationSpeed = 100.0f;
	bIsRollRotation = false;
	
	MainStaticMesh = CreateDefaultSubobject<UStaticMeshComponent>("StaticMesh");
	MainStaticMesh->SetupAttachment(RootComponent);
	
	RotatingMovement = CreateDefaultSubobject<URotatingMovementComponent>(TEXT("RotatingMovement"));
	RotatingMovement->SetUpdatedComponent(MainStaticMesh);
}

void ARotationLog::BeginPlay()
{
	Super::BeginPlay();

	if (bIsRollRotation)
	{
		RotatingMovement->RotationRate = FRotator(0.f, 0.f, RotationSpeed);
	}
	else
	{
		RotatingMovement->RotationRate = FRotator(0.f, RotationSpeed, 0.f);
	}
}

void ARotationLog::OnTrapOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	Super::OnTrapOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);
	
	AKnightCharacter* KnightCharacter = Cast<AKnightCharacter>(OtherActor);
	
	if (!IsValid(KnightCharacter) || KnightCharacter->GetIsRagdollActive()) return;
	
	const FVector& PushDirection = MainStaticMesh->GetRightVector();
	const FVector& FinalImpulse = PushDirection * 1000.f;
	const FHitResult ResolvedHit = UCollisionUtill::CalculationHitPoint(OverlappedComponent, OtherComp, bFromSweep, SweepResult);
	KnightCharacter->TakeDamageAndRagdoll(FinalImpulse, !bIsInstantKill, ResolvedHit);
}
