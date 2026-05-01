// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BaseTrap.h"
#include "RotationLog.generated.h"

class URotatingMovementComponent;

UCLASS()
class SPARTATESTPROJECT_API ARotationLog : public ABaseTrap
{
	GENERATED_BODY()

public:
	ARotationLog();

protected:
	virtual void BeginPlay() override;
	virtual void OnTrapOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Trap")
	TObjectPtr<URotatingMovementComponent> RotatingMovement;
	
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MainStaticMesh;
	
	UPROPERTY(EditAnywhere, Category = "Trap")
	float RotationSpeed;

	UPROPERTY(EditAnywhere, Category = "Trap")
	bool bIsRollRotation;
};
