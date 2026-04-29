// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Runtime/AIModule/Classes/AIController.h"
#include "KnightAIController.generated.h"

UCLASS()
class SPARTATESTPROJECT_API AKnightAIController : public AAIController
{
	GENERATED_BODY()

public:
	AKnightAIController();
	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	
private:
	UPROPERTY(EditAnywhere, Category = "AI")
	TObjectPtr<UBehaviorTree> AIBehaviorTree;
	
	UPROPERTY()
	TObjectPtr<UBlackboardComponent> BlackboardComponent;
};
