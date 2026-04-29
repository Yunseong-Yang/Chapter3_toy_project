// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "KnightGameStateBase.generated.h"

/**
 * 
 */
UCLASS()
class SPARTATESTPROJECT_API AKnightGameStateBase : public AGameStateBase
{
	GENERATED_BODY()
	
public:
	AKnightGameStateBase();
	
private:
	UPROPERTY()
	int32 DeadScore;
};
