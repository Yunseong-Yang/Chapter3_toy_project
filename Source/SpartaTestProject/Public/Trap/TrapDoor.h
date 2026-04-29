// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BaseTrap.h"
#include "TrapDoor.generated.h"

class UBoxComponent;

UCLASS()
class SPARTATESTPROJECT_API ATrapDoor : public ABaseTrap
{
	GENERATED_BODY()

public:
	ATrapDoor();
	virtual void Tick(float DeltaTime) override;
protected:
	virtual void BeginPlay() override;
	virtual void OnTrapOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;

private:
	void OpenDoor();
	void CloseDoor();
	UPROPERTY(VisibleAnywhere, Category = "Trap")
	TObjectPtr<USceneComponent> PivotScene;
	
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MainStaticMesh;
	
	UPROPERTY(VisibleAnywhere, Category = "Trap")
	TObjectPtr<UBoxComponent> TriggerBox;
	
	UPROPERTY(EditAnywhere, Category = "Trap")
	FRotator OpenRotation;
	
	UPROPERTY(EditAnywhere, Category = "Trap")
	float HorizontalMultiplier;
	
	UPROPERTY(EditAnywhere, Category = "Trap")
	float VerticalMultiplier;
	
	UPROPERTY(EditAnywhere, Category = "Trap")
	float CloseTime;
	
	bool bIsMoving;
	bool bIsStanding;
	FRotator TargetRotation;
	
	FTimerHandle CloseTimerHandle;
};
