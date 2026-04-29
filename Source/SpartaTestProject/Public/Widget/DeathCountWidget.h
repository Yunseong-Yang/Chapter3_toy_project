// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DeathCountWidget.generated.h"

class UTextBlock;

UCLASS()
class SPARTATESTPROJECT_API UDeathCountWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:

	UFUNCTION(BlueprintImplementableEvent)
	void DeathPanelVisible();
	
	UFUNCTION(BlueprintImplementableEvent)
	void DeathPanelInvisible();
	
protected:
	virtual void NativeOnInitialized() override;
private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DeathScore;
	
	UFUNCTION()
	void DeathScoreUpdated(int32 Score);
	
};
