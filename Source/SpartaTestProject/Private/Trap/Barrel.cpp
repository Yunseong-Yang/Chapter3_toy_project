// Fill out your copyright notice in the Description page of Project Settings.


#include "Trap/Barrel.h"


ABarrel::ABarrel()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ABarrel::BeginPlay()
{
	Super::BeginPlay();
	
}

void ABarrel::OnTrapOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	Super::OnTrapOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);
}

void ABarrel::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

