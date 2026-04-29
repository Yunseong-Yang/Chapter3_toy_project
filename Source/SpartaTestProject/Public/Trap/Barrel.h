// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BaseTrap.h"
#include "Barrel.generated.h"

UCLASS()
class SPARTATESTPROJECT_API ABarrel : public ABaseTrap
{
	GENERATED_BODY()

public:
	ABarrel();

	virtual void Tick(float DeltaTime) override;
protected:
	virtual void BeginPlay() override;
	virtual void OnTrapOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;
private:
	UPROPERTY(VisibleAnywhere, Category = "Barrel")
	TObjectPtr<UStaticMeshComponent> BarrelMesh;
};
