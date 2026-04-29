// Fill out your copyright notice in the Description page of Project Settings.


#include "Controller/KnightAIController.h"


AKnightAIController::AKnightAIController()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AKnightAIController::BeginPlay()
{
	Super::BeginPlay();
	
}

void AKnightAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
}


void AKnightAIController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

