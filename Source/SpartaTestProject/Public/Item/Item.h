// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Item.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

UCLASS()
class SPARTATESTPROJECT_API AItem : public AActor
{
	GENERATED_BODY()

public:
	AItem();

	UFUNCTION(BlueprintPure, Category = "Item|Components")
	UStaticMeshComponent* GetItemMesh() const { return ItemMesh; }

	UFUNCTION(BlueprintPure, Category = "Item|Components")
	UBoxComponent* GetBoxCollision() const { return BoxCollision; }

	virtual void Tick(float DeltaTime) override;
protected:
	virtual void BeginPlay() override;
	
private:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ItemMesh;
	
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> BoxCollision;
	
	UFUNCTION()
	void OnItemOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
