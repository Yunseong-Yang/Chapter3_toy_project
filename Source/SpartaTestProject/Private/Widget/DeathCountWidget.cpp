// Fill out your copyright notice in the Description page of Project Settings.


#include "Widget/DeathCountWidget.h"

#include "Character/KnightCharacter.h"
#include "Components/TextBlock.h"

void UDeathCountWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	DeathPanelInvisible();
	if (AKnightCharacter* Knight = Cast<AKnightCharacter>(GetOwningPlayerPawn()))
	{
		Knight->OnDeathScoreUpdated.AddDynamic(this, &ThisClass::DeathScoreUpdated);
		Knight->OnDeathPanelVisible.AddDynamic(this, &ThisClass::DeathPanelVisible);
	}
}

void UDeathCountWidget::DeathScoreUpdated(int32 Score)
{
	DeathScore->SetText(FText::FromString(FString::Printf(TEXT(": %d"), Score)));
	DeathPanelInvisible();
}

