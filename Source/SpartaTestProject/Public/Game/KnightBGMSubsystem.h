// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/AudioComponent.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "KnightBGMSubsystem.generated.h"

/**
 * 
 */
UCLASS()
class SPARTATESTPROJECT_API UKnightBGMSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
	UFUNCTION(BlueprintCallable, Category = "Audio")
	void PlayBGM(USoundBase* NewBGM, float VolumeMultiplier = 1.0f);


	UFUNCTION(BlueprintCallable, Category = "Audio")
	void StopBGM();

private:
	UFUNCTION()
	void BGMFinished(UAudioComponent* FinishedAudioComponent);

	UPROPERTY()
	TObjectPtr<UAudioComponent> CurrentBGMComponent;

	UPROPERTY()
	TObjectPtr<USoundBase> CurrentBGMSound;

	float CurrentVolumeMultiplier = 1.0f;
};
