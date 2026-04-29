// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/KnightPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Widget/DeathCountWidget.h"

AKnightPlayerController::AKnightPlayerController()
{
}

void AKnightPlayerController::BeginPlay()
{
	Super::BeginPlay();
	
	if (ULocalPlayer* LocalPlayer = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			if (InputMappingContext)
			{
				Subsystem->AddMappingContext(InputMappingContext, 0);
			}
		}
	}
}

void AKnightPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (UDeathCountWidget* Widget = CreateWidget<UDeathCountWidget>(GetWorld(), DeathCountWidgetClass))
	{
		Widget->AddToViewport();
	}
}
