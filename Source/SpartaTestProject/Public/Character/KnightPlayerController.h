// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "KnightPlayerController.generated.h"

class UDeathCountWidget;
class UInputAction;
class UInputMappingContext;
/**
 * 
 */
UCLASS()
class SPARTATESTPROJECT_API AKnightPlayerController : public APlayerController
{
	GENERATED_BODY()
	
public:
	AKnightPlayerController();
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> InputMappingContext;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;
protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
private:
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UDeathCountWidget> DeathCountWidgetClass;
};
