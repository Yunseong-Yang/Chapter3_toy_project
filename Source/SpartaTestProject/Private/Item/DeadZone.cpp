// Fill out your copyright notice in the Description page of Project Settings.


#include "Item/DeadZone.h"
#include "Components/BoxComponent.h"
#include "Character/KnightCharacter.h"
#include "Utills/CollisionUtill.h"

ADeadZone::ADeadZone()
{
	PrimaryActorTick.bCanEverTick = false;

	BoxCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxCollision"));
	SetRootComponent(BoxCollision);
	BoxCollision->SetCollisionProfileName(TEXT("Trigger"));
	
	BoxCollision->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Overlap);
}

void ADeadZone::BeginPlay()
{
	Super::BeginPlay();
	
	BoxCollision->OnComponentBeginOverlap.AddDynamic(this, &ADeadZone::OnDeadZoneOverlap);
}

void ADeadZone::OnDeadZoneOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (OtherActor && OtherActor->ActorHasTag("Player"))
	{
		if (AKnightCharacter* KnightCharacter = Cast<AKnightCharacter>(OtherActor))
		{
			const FHitResult& HitResult = UCollisionUtill::CalculationHitPoint(OverlappedComponent, OtherComp, bFromSweep, SweepResult);
			KnightCharacter->TakeDamageAndRagdoll(GetActorRightVector(), false, HitResult, true);
		}
	}
}
