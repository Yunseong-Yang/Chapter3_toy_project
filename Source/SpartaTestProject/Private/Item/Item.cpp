// Fill out your copyright notice in the Description page of Project Settings.


#include "Item/Item.h"

#include "Character/KnightCharacter.h"
#include "Components/BoxComponent.h"
#include "Utills/CollisionUtill.h"


// Sets default values
AItem::AItem()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	
	ItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ItemMesh"));
	SetRootComponent(ItemMesh);
		
	BoxCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxCollision"));
	BoxCollision->SetupAttachment(ItemMesh);
}

// Called when the game starts or when spawned
void AItem::BeginPlay()
{
	Super::BeginPlay();
	
	BoxCollision->OnComponentBeginOverlap.AddDynamic(this, &AItem::OnItemOverlap);
}

void AItem::OnItemOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (OtherActor->ActorHasTag("Player"))
	{
		if (AKnightCharacter* KnightCharacter = Cast<AKnightCharacter>(OtherActor))
		{
			const FHitResult& HitResult = UCollisionUtill::CalculationHitPoint(OverlappedComponent, OtherComp, bFromSweep, SweepResult);
			KnightCharacter->TakeDamageAndRagdoll(GetActorRightVector(), false, HitResult);
			BoxCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
}

// Called every frame
void AItem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}
